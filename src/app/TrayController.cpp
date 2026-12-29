// SPDX-License-Identifier: MIT
#include "app/TrayController.hpp"

#include "app/AppController.hpp"
#include "app/Diagnostics.hpp"
#include "app/RetroPalette.hpp"

#include <QAction>
#include <QActionGroup>
#include <QFont>
#include <QFontMetricsF>
#include <QMenu>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QVariantMap>

#include <algorithm>

namespace st {
namespace {

const QColor kActiveBackground(retro::light.select);
const QColor kActiveText(retro::light.onSelect);
const QColor kInactiveBackground(retro::dark.raised);
const QColor kInactiveText(retro::dark.ink);

} // namespace

// ---------------------------------------------------------------------------

TrayController::TrayController(AppController& controller, QObject* parent)
    : QObject(parent), controller_(controller)
{
    menu_ = new QMenu();

    statusAction_ = menu_->addAction(QString());
    statusAction_->setObjectName(QStringLiteral("trayStatus"));
    statusAction_->setEnabled(false);
    auto* settingsAction = menu_->addAction(tr("Open Settings…"));
    settingsAction->setObjectName(QStringLiteral("traySettings"));
    connect(settingsAction, &QAction::triggered, &controller_, &AppController::showSettings);

    menu_->addSeparator();

    enabledAction_ = menu_->addAction(QString());
    enabledAction_->setObjectName(QStringLiteral("trayAssistance"));
    connect(enabledAction_, &QAction::triggered, &controller_, &AppController::toggleEnabled);

    languageMenu_  = menu_->addMenu(tr("Language"));
    languageMenu_->setObjectName(QStringLiteral("trayLanguages"));
    languageGroup_ = new QActionGroup(this);
    languageGroup_->setExclusive(true);
    // Populate both groups before giving the menu a native counterpart.
    // Changing the structure of the attached Windows menu caused a crash.
    individualActions_ = createLanguageActions(*languageMenu_->addMenu(tr("Individual and custom")), 24);
    automaticActions_ = createLanguageActions(*languageMenu_->addMenu(tr("Automatic")), 8);
    extraLanguages_ = languageMenu_->addAction(tr("More modes in Settings…"));
    connect(extraLanguages_, &QAction::triggered, &controller_, &AppController::showSettings);

    menu_->addSeparator();

    auto* reloadAction = menu_->addAction(tr("Reload custom rules"));
    connect(reloadAction, &QAction::triggered, &controller_, &AppController::reloadCustomRules);

    auto* configAction = menu_->addAction(tr("Open config folder"));
    connect(configAction, &QAction::triggered, &controller_, &AppController::openConfigDirectory);

    menu_->addSeparator();

    auto* quitAction = menu_->addAction(tr("Quit schnellerTyp-e"));
    quitAction->setObjectName(QStringLiteral("trayQuit"));
    connect(quitAction, &QAction::triggered, &controller_, &AppController::quitRequested);

    connect(&controller_, &AppController::languageChanged, this, &TrayController::refresh);
    connect(&controller_, &AppController::statusChanged, this, &TrayController::refresh);
    connect(&controller_, &AppController::unsavedPreferencesChanged, this, &TrayController::refresh);
    connect(&controller_, &AppController::languagesChanged, this,
            &TrayController::rebuildLanguageMenu);
    // The submenu title carries the shortcut, so it has to follow it.
    connect(&controller_, &AppController::cycleChordChanged, this,
            &TrayController::rebuildLanguageMenu);

    rebuildLanguageMenu();
}

TrayController::~TrayController()
{
    delete tray_;
    delete menu_;
}

bool TrayController::isAvailable() const { return QSystemTrayIcon::isSystemTrayAvailable(); }

void TrayController::show()
{
    if (!tray_) {
        tray_ = new QSystemTrayIcon(this);
        tray_->setContextMenu(menu_);
        connect(tray_, &QSystemTrayIcon::activated, this, &TrayController::onActivated);
        refresh();
    }
    tray_->show();
}

// ---------------------------------------------------------------------------

void TrayController::onActivated(QSystemTrayIcon::ActivationReason reason)
{
    switch (reason) {
    case QSystemTrayIcon::Trigger:
        controller_.showSettings();
        break;
    case QSystemTrayIcon::MiddleClick:  // middle click: next language
        controller_.cycleLanguage();
        break;
    case QSystemTrayIcon::DoubleClick:
        controller_.showSettings();
        break;
    default:
        break;
    }
}

QList<QAction*> TrayController::createLanguageActions(QMenu& menu, qsizetype count)
{
    QList<QAction*> actions;
    for (qsizetype i = 0; i < count; ++i) {
        auto* action = menu.addAction(QString());
        action->setCheckable(true);
        action->setVisible(false);
        languageGroup_->addAction(action);
        connect(action, &QAction::triggered, this,
                [this, action] { controller_.setLanguageId(action->data().toString()); });
        actions.append(action);
    }
    return actions;
}

void TrayController::rebuildLanguageMenu()
{
    qsizetype individual = 0;
    qsizetype automatic = 0;
    bool overflow = false;
    for (QAction* action : languageGroup_->actions()) {
        action->setData(QString());
        action->setVisible(false);
    }
    for (const auto& language : controller_.languages()) {
        const auto mode = language.toMap();
        const auto id = mode.value(QStringLiteral("id")).toString();
        const bool isAutomatic = mode.value(QStringLiteral("automatic")).toBool();
        const auto& group = isAutomatic ? automaticActions_ : individualActions_;
        auto& next = isAutomatic ? automatic : individual;
        if (next >= group.size()) {
            overflow = true;
            continue;
        }
        auto* action = group.at(next++);
        action->setData(id);
        action->setText(mode.value(QStringLiteral("name")).toString().replace(u'&', QStringLiteral("&&")));
        action->setVisible(true);
    }
    extraLanguages_->setVisible(overflow);

    // Advertise the shortcut where people look for it. Empty when the chord is
    // switched off, so the submenu just reads "Language".
    const QString chord = controller_.cycleChordName();
    languageMenu_->setTitle(chord == QStringLiteral("None")
                                ? tr("Language")
                                : tr("Language  (%1)").arg(chord));

    diagnostics::milestone(QStringLiteral("      tray: menu items created"));
    refresh();
    diagnostics::milestone(QStringLiteral("      tray: language menu rebuilt"));
}

void TrayController::refresh()
{
    const auto capture = controller_.unsavedPreferences()
        ? tr("%1 · Preferences not saved").arg(controller_.captureStatus())
        : controller_.captureStatus();
    statusAction_->setText(capture);
    if (tray_) {
        const auto badge = controller_.trayBadge();
        const bool active = controller_.enabled() && controller_.hookRunning();
        QIcon icon;
        for (const int size : {16, 20, 24, 32, 64})
            icon.addPixmap(renderBadge(badge, active, size).pixmap(size, size));
        tray_->setIcon(icon);
        tray_->setToolTip(tr("schnellerTyp-e — Default: %1\n%2").arg(controller_.languageName(), capture));
    }
    enabledAction_->setText(controller_.enabled() ? tr("Pause assistance") : tr("Resume assistance"));

    diagnostics::milestone(QStringLiteral("      tray: syncing check states"));
    const auto actions = languageGroup_->actions();
    // QActionGroup and the native menu both need the change notification.
    // Only triggered() applies a user choice, so setChecked() cannot reapply it.
    for (QAction* action : actions)
        action->setChecked(action->data().toString() == controller_.languageId());
    diagnostics::milestone(QStringLiteral("      tray: refreshed"));
}

// ---------------------------------------------------------------------------

QIcon TrayController::renderBadge(const QString& text, bool active, int size)
{
    QString label = text;
    if (size <= 24) {
        if (const auto separator = label.indexOf(u'+'); separator >= 0)
            label.truncate(separator + 1);
        else if (label.size() > 3)
            label.truncate(3);
    }

    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    const qreal      radius = std::max(1.0, size * 0.08);
    const QRectF     body(size * 0.06, size * 0.06, size * 0.88, size * 0.88);
    QPainterPath     path;
    path.addRoundedRect(body, radius, radius);

    painter.fillPath(path, active ? kActiveBackground : kInactiveBackground);

    QFont font;
    font.setBold(true);
    const int fontSize = std::max(1, static_cast<int>(size * (label.size() > 2 ? 0.42 : 0.52)));
    font.setPixelSize(fontSize);
    const qreal textWidth = QFontMetricsF(font, &pixmap).horizontalAdvance(label);
    const qreal availableWidth = body.width() - size * 0.08;
    if (availableWidth > 0 && textWidth > availableWidth)
        font.setPixelSize(std::max(1, static_cast<int>(fontSize * availableWidth / textWidth)));
    painter.setFont(font);
    painter.setPen(active ? kActiveText : kInactiveText);
    painter.drawText(body, Qt::AlignCenter, label);
    painter.end();

    QIcon icon(pixmap);
    icon.setIsMask(false);
    return icon;
}

} // namespace st
