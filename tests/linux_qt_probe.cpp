// SPDX-License-Identifier: MIT
// Scratch editor for opt-in desktop verification. Never opens user documents.
#include <QApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QInputMethodEvent>
#include <QSaveFile>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>
#include <chrono>
#include <cstdio>

class Field final : public QLineEdit {
public:
    QString preedit;
protected:
    void inputMethodEvent(QInputMethodEvent* event) override {
        preedit = event->preeditString();
        QLineEdit::inputMethodEvent(event);
    }
};

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    if (argc != 2 && argc != 3)
        return 1;
    app.setApplicationName(QStringLiteral("schnellertype-qt-probe"));
    QWidget window;
    window.setWindowTitle(QStringLiteral("schnellerTyp-e scratch editor"));
    QVBoxLayout layout(&window);
    Field normal, second, password;
    password.setEchoMode(QLineEdit::Password);
    for (auto *field : {&normal, &second, &password})
        layout.addWidget(field);
    if (argc == 3) {
        const auto manual = QString::fromLocal8Bit(argv[2]);
        window.setWindowTitle(QStringLiteral("Physical typing test — type each example, then Tab"));
        normal.setPlaceholderText(manual == QStringLiteral("--manual-automatic")
            ? QStringLiteral("Type: heens nuawx ww New York Strasse [Space, Tab]")
            : QStringLiteral("Type: tooi ddeens Berlin und moechte coffee [Space, Tab]"));
        second.setPlaceholderText(QStringLiteral("Type: hoom [Space, Tab]"));
        password.setPlaceholderText(QStringLiteral("Synthetic password only: hoom nuawx"));
    }
    window.resize(760, 220);
    window.show();
    normal.setFocus();
    QByteArray lastSnapshot;
    const bool traceFocus = argc == 2 && qEnvironmentVariableIsSet("SCHNELLERTYPE_TRACE_SCRATCH_FOCUS");
    QTimer timer;
    const auto publish = [&] {
        QJsonObject state{{"normal", normal.text()}, {"second", second.text()},
                          {"normalPreedit", normal.preedit},
                          {"password", password.text()},
                          {"focus", normal.hasFocus() ? "normal" : second.hasFocus() ? "second"
                                    : password.hasFocus() ? "password" : "none"}};
        const auto position = normal.mapTo(&window, QPoint(0, 0));
        state.insert(QStringLiteral("normalRect"), QJsonObject{{"x", position.x()}, {"y", position.y()},
                     {"width", normal.width()}, {"height", normal.height()}});
        state.insert(QStringLiteral("cursor"), normal.cursorPosition());
        state.insert(QStringLiteral("undoAvailable"), normal.isUndoAvailable());
        state.insert(QStringLiteral("redoAvailable"), normal.isRedoAvailable());
        const auto snapshot = QJsonDocument(state).toJson(QJsonDocument::Compact);
        if (snapshot != lastSnapshot) {
            QSaveFile file(QString::fromLocal8Bit(argv[1]));
            if (file.open(QIODevice::WriteOnly) && file.write(snapshot) == snapshot.size() && file.commit())
                lastSnapshot = snapshot;
        }
    };
    QObject::connect(&timer, &QTimer::timeout, publish);
    // A Tab can arrive just after the periodic snapshot. Publish the new
    // target as soon as the focus event has finished. Keep the timer for
    // ordinary text, caret and preedit changes.
    QObject::connect(&app, &QApplication::focusChanged, &timer, publish, Qt::QueuedConnection);
    if (traceFocus) {
        QObject::connect(&app, &QApplication::focusChanged, &timer, [&](QWidget*, QWidget* target) {
            const auto time = std::chrono::steady_clock::now().time_since_epoch();
            const auto us = std::chrono::duration_cast<std::chrono::microseconds>(time).count();
            const auto* name = target == &normal ? "normal" : target == &second ? "second"
                             : target == &password ? "password" : "none";
            std::fprintf(stderr, "scratch-focus %lld %s second_empty=%d password_empty=%d\n",
                         static_cast<long long>(us), name, second.text().isEmpty(), password.text().isEmpty());
        });
    }
    timer.start(30);
    return app.exec();
}
