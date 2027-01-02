// SPDX-License-Identifier: MIT
//
// schnellerTyp-e — entry point.
//
// QApplication (not QGuiApplication) because QSystemTrayIcon lives in
// QtWidgets. The settings window itself is QML; the only widget in the process
// is the tray icon and its context menu, which is the right trade: native menus
// on all three platforms for about forty lines of C++.
//
// Startup is deliberately narrated through st::diagnostics::milestone(). This
// is a windowless, console-less tray application: when it dies early the only
// thing the host can tell you is that it "terminated abnormally", and the
// milestone log is what turns that into a location.

#include "app/AppController.hpp"
#include "app/Diagnostics.hpp"
#include "app/TrayController.hpp"
#include "app/WorkbenchIcon.hpp"
#ifdef SCHNELLERTYPE_ENABLE_SMOKE_TEST
#include "qt_smoke.hpp"
#endif

#include <QApplication>
#include <QFont>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCryptographicHash>
#include <QDir>
#include <QIcon>
#include <QLocalServer>
#include <QLocalSocket>
#include <QLockFile>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickImageProvider>
#include <QQuickStyle>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTimer>
#include <QThread>
#include <QWindow>

#include <memory>

namespace {

constexpr auto kSingleInstanceKey = "schnellerTyp-e.instance";

class WorkbenchIcons final : public QQuickImageProvider {
public:
    WorkbenchIcons() : QQuickImageProvider(Image) {}

    QImage requestImage(const QString& id, QSize* size, const QSize& requestedSize) override
    {
        const QColor ink(QStringLiteral("#") + id.section('/', 1));
        const auto image = st::retro::workbenchIcon(id.section('/', 0, 0), ink, requestedSize.width());
        if (size)
            *size = image.size();
        return image;
    }
};

bool revealExistingInstance(const QString& key)
{
    QLocalSocket probe;
    probe.connectToServer(key);
    return probe.state() == QLocalSocket::ConnectedState || probe.waitForConnected(200);
}

enum class InstanceClaim { Primary, Existing, Failed };

InstanceClaim claimSingleInstance(QLockFile& lock, QLocalServer& server, const QString& key)
{
    if (!lock.tryLock(0)) {
        if (lock.error() != QLockFile::LockFailedError)
            return InstanceClaim::Failed;
        // A primary launched at the same time may still be opening its socket.
        for (int attempt = 0; attempt < 5; ++attempt) {
            if (revealExistingInstance(key))
                return InstanceClaim::Existing;
            QThread::msleep(100);
        }
        return InstanceClaim::Failed;
    }

    // An older version of the app can own the endpoint without holding the lock.
    if (revealExistingInstance(key))
        return InstanceClaim::Existing;
    server.setSocketOptions(QLocalServer::UserAccessOption);
    if (server.listen(key))
        return InstanceClaim::Primary;
#ifndef Q_OS_WIN
    // Recover a stale filesystem socket while holding the primary's lock.
    if (server.serverError() == QAbstractSocket::AddressInUseError) {
        if (revealExistingInstance(key))
            return InstanceClaim::Existing;
        if (QLocalServer::removeServer(key) && server.listen(key))
            return InstanceClaim::Primary;
    }
#endif
    return InstanceClaim::Failed;
}

} // namespace

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("schnellerTyp-e"));
    QCoreApplication::setApplicationName(QStringLiteral("schnellerTyp-e"));
    QCoreApplication::setApplicationVersion(QStringLiteral(SCHNELLERTYPE_VERSION));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("Offline typing assistance for Vietnamese, German, French, Spanish and mixed English text."));
    const QCommandLineOption noHookOption(
        QStringLiteral("no-hook"),
        QStringLiteral("Start without installing the keyboard hook. Use this to tell a fault in "
                       "the Qt/QML half from one in the hook and injection half."));
    const QCommandLineOption noTrayOption(
        QStringLiteral("no-tray"),
        QStringLiteral("Do not create the system tray icon at all; show the settings window "
                       "instead. Pairs with --no-hook to bisect a startup fault."));
    parser.addOption(noHookOption);
    parser.addOption(noTrayOption);
#ifdef SCHNELLERTYPE_ENABLE_SMOKE_TEST
    parser.addOption({QStringLiteral("smoke-test"),
                      QStringLiteral("Run isolated synthetic UI checks and save window-only screenshots; requires --no-hook --no-tray."),
                      QStringLiteral("output-directory")});
    parser.addOption({QStringLiteral("smoke-dark"), QStringLiteral("Use a dark test palette (only with --smoke-test).")});
    parser.addOption({QStringLiteral("smoke-large-text"),
                      QStringLiteral("Use a larger test font (only with --smoke-test).")});
#endif
    parser.addHelpOption();
    parser.addVersionOption();
    parser.process(app);

    const bool startHook = !parser.isSet(noHookOption);
    const bool useTray   = !parser.isSet(noTrayOption);
    QString instanceKey = QString::fromLatin1(kSingleInstanceKey);
    const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QString instanceLockPath;
#ifdef SCHNELLERTYPE_ENABLE_SMOKE_TEST
    std::unique_ptr<QTemporaryDir> smokeProfile;
    const bool smoke = parser.isSet(QStringLiteral("smoke-test"));
    const bool largeSmokeText = parser.isSet(QStringLiteral("smoke-large-text"));
    if ((parser.isSet(QStringLiteral("smoke-dark")) || largeSmokeText) && !smoke)
        return 2;
    if (smoke) {
        if (startHook || useTray) {
            qCritical("UI smoke requires both --no-hook and --no-tray");
            return 2;
        }
        smokeProfile = std::make_unique<QTemporaryDir>(
            QDir(parser.value(QStringLiteral("smoke-test"))).absolutePath() + QStringLiteral("-profile-XXXXXX"));
        if (!smokeProfile->isValid() || !st::Settings::useIsolatedDirectory(smokeProfile->path()))
            return 2;
        // The same scratch output identifies a test instance across launches.
        // Its key can never resolve to the owner's normal instance.
        const QString output = QDir::cleanPath(QDir(parser.value(QStringLiteral("smoke-test"))).absolutePath());
        const auto key = QCryptographicHash::hash(output.toUtf8(), QCryptographicHash::Sha256).toHex().left(24);
        instanceKey += QStringLiteral(".smoke.") + QString::fromLatin1(key);
        instanceLockPath = output + QStringLiteral(".instance.lock");
        st::smoke::setPalette(parser.isSet(QStringLiteral("smoke-dark")));
        if (largeSmokeText) {
            auto font = app.font();
            font.setPointSize(14);
            app.setFont(font);
        }
    }
#endif
    if (instanceLockPath.isEmpty()) {
        if (appData.isEmpty() || !QDir().mkpath(appData)) {
            qCritical("Cannot create the app data directory for the instance lock");
            return 1;
        }
        instanceLockPath = QDir(appData).filePath(QStringLiteral("instance.lock"));
    }
    // Let the settings window decide whether to quit based on tray availability.
    QApplication::setQuitOnLastWindowClosed(false);
    QQuickStyle::setStyle(QStringLiteral("Basic"));  // we style everything ourselves

    QLockFile instanceLock(instanceLockPath);
    instanceLock.setStaleLockTime(0);
    QLocalServer instanceServer;
    const auto claim = claimSingleInstance(instanceLock, instanceServer, instanceKey);
    if (claim == InstanceClaim::Existing) {
        qInfo("another instance is already running; asked it to show its window");
        return 0;
    }
    if (claim == InstanceClaim::Failed) {
        qCritical("Cannot establish a single instance: lock status %d, local server: %s",
                  static_cast<int>(instanceLock.error()), qPrintable(instanceServer.errorString()));
        return 1;
    }
#ifdef SCHNELLERTYPE_ENABLE_SMOKE_TEST
    // Keep smoke logging on stderr: open crash-log handles prevent temporary
    // profile cleanup on Windows. CTest retains this synthetic output.
    if (!smoke)
#endif
        st::diagnostics::install();
    if (!startHook)
        st::diagnostics::milestone(QStringLiteral("--no-hook: the keyboard hook will not be installed"));
    if (!useTray)
        st::diagnostics::milestone(QStringLiteral("--no-tray: the tray icon will not be created"));

#ifdef SCHNELLERTYPE_ENABLE_SMOKE_TEST
    if (smoke && qEnvironmentVariableIntValue("SCHNELLERTYPE_SMOKE_FIRST_LAUNCH") != 1) {
        st::Settings saved;
        saved.setLanguageId(QStringLiteral("unsupported-smoke-profile"));
        saved.setEngineOptions(QStringLiteral("vi"), {{"method", "invalid"}, {"spellCheck", "invalid"}});
        saved.setEngineOptions(QStringLiteral("de"), {{"sharpS", "invalid"}});
        saved.setWindowLayout(QRect(100000, 100000, 820, 740), QStringLiteral("unavailable-smoke-page"));
        saved.sync();
    }
#endif

    st::diagnostics::milestone(QStringLiteral("constructing AppController"));
    st::AppController controller(startHook);
#ifdef SCHNELLERTYPE_ENABLE_SMOKE_TEST
    if (smoke && qEnvironmentVariableIntValue("SCHNELLERTYPE_SMOKE_CAPTURE") == 1)
        st::smoke::configureCapture(controller);
#endif

    st::diagnostics::milestone(QStringLiteral("rendering window icon"));
    QApplication::setWindowIcon(st::TrayController::renderBadge(QStringLiteral("ST"), true, 128));

    std::unique_ptr<st::TrayController> tray;
    if (useTray) {
        tray = std::make_unique<st::TrayController>(controller);
        controller.setTrayAvailable(tray->isAvailable());
    }

    st::diagnostics::milestone(QStringLiteral("loading QML"));
    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("workbench"), new WorkbenchIcons);
    qmlRegisterSingletonInstance("SchnellerTypE.Backend", 1, 0, "App", &controller);
    // The URL form rather than loadFromModule() so the project also builds
    // against Qt 6.4, which is what Debian 12 and Ubuntu 24.04 ship.
    engine.load(QUrl(QStringLiteral("qrc:/qt/qml/SchnellerTypE/Main.qml")));
    if (engine.rootObjects().isEmpty()) {
        st::diagnostics::milestone(QStringLiteral("QML failed to load"));
        return 1;
    }
    if (auto* window = qobject_cast<QWindow*>(engine.rootObjects().first())) {
        QObject::connect(&app, &QCoreApplication::aboutToQuit, window, [window, &controller] {
            const auto bounds = window->windowState() == Qt::WindowNoState ? window->geometry() : QRect{};
            controller.saveWindowLayout(bounds, window->property("page").toString());
        });
    }

    if (controller.trayAvailable()) {
        st::diagnostics::milestone(QStringLiteral("creating tray icon"));
        tray->show();
        st::diagnostics::milestone(QStringLiteral("tray icon created"));
    }

    // Bring the window up when a second launch asks for it.
    QObject::connect(&instanceServer, &QLocalServer::newConnection, &controller, [&] {
        if (QLocalSocket* socket = instanceServer.nextPendingConnection()) {
            socket->deleteLater();
            controller.showSettings();
        }
    });

    // Start the hook after the event loop is up so the first status callback
    // has somewhere to land.
    QTimer::singleShot(0, &controller, [&controller] {
        st::diagnostics::milestone(QStringLiteral("initialising"));
        controller.initialise();
        st::diagnostics::milestone(QStringLiteral("initialised"));

        if (!controller.trayAvailable() || controller.firstLaunch())
            controller.showSettings();
    });

    st::diagnostics::milestone(QStringLiteral("entering event loop"));
#ifdef SCHNELLERTYPE_ENABLE_SMOKE_TEST
    if (smoke)
        st::smoke::schedule(controller, engine, parser.value(QStringLiteral("smoke-test")));
#endif
    return QApplication::exec();
}
