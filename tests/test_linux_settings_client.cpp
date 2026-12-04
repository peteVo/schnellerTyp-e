// SPDX-License-Identifier: MIT
#include "platform/fcitx5/SettingsClient.hpp"

#include <QCoreApplication>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusVariant>
#include <QDBusVirtualObject>
#include <QProcess>

#include <algorithm>
#include <cstdio>

namespace {

struct GroupEntry {
    QString id;
    QString layout;
};

QDBusArgument& operator<<(QDBusArgument& argument, const GroupEntry& entry)
{
    argument.beginStructure();
    argument << entry.id << entry.layout;
    argument.endStructure();
    return argument;
}

const QDBusArgument& operator>>(const QDBusArgument& argument, GroupEntry& entry)
{
    argument.beginStructure();
    argument >> entry.id >> entry.layout;
    argument.endStructure();
    return argument;
}

// Use an empty, correctly typed Fcitx configuration schema in the reply.
struct SchemaOption {};
struct SchemaSection {};
struct SourceEntry {};

QDBusArgument& operator<<(QDBusArgument& argument, const SourceEntry&)
{
    argument.beginStructure();
    argument << QStringLiteral("schnellerTyp-e") << QStringLiteral("schnellerTyp-e")
             << QString() << QString() << QString() << QString() << true;
    argument.endStructure();
    return argument;
}

const QDBusArgument& operator>>(const QDBusArgument& argument, SourceEntry&)
{
    argument.beginStructure();
    QString unused;
    bool configurable = false;
    argument >> unused >> unused >> unused >> unused >> unused >> unused >> configurable;
    argument.endStructure();
    return argument;
}

QDBusArgument& operator<<(QDBusArgument& argument, const SchemaOption&)
{
    argument.beginStructure();
    argument << QString() << QString() << QString()
             << QDBusVariant(QString()) << QVariantMap();
    argument.endStructure();
    return argument;
}

const QDBusArgument& operator>>(const QDBusArgument& argument, SchemaOption&)
{
    argument.beginStructure();
    QString name, label, type;
    QDBusVariant defaultValue;
    QVariantMap attributes;
    argument >> name >> label >> type >> defaultValue >> attributes;
    argument.endStructure();
    return argument;
}

QDBusArgument& operator<<(QDBusArgument& argument, const SchemaSection&)
{
    argument.beginStructure();
    argument << QString() << QList<SchemaOption>();
    argument.endStructure();
    return argument;
}

const QDBusArgument& operator>>(const QDBusArgument& argument, SchemaSection&)
{
    argument.beginStructure();
    QString name;
    QList<SchemaOption> options;
    argument >> name >> options;
    argument.endStructure();
    return argument;
}

class MockController final : public QDBusVirtualObject {
public:
    QString introspect(const QString&) const override { return {}; }

    bool handleMessage(const QDBusMessage& request, const QDBusConnection& bus) override
    {
        const auto method = request.member();
        const auto args = request.arguments();
        if (request.interface() != QStringLiteral("org.fcitx.Fcitx.Controller1"))
            return false;
        if (method == QStringLiteral("GetConfig") && args.size() == 1) {
            if (validConfigUri(args[0]))
                return sendConfig(request, bus, values_);
            if (args[0].toString() == QStringLiteral("fcitx://config/addon/schnellerTyp-e-fcitx5/application"))
                return sendConfig(request, bus, {{QStringLiteral("Program"), QStringLiteral("org.example.Editor")}});
        }
        if (method == QStringLiteral("SetConfig") && args.size() == 2 && validConfigUri(args[0])) {
            const auto update = qdbus_cast<QVariantMap>(args[1].value<QDBusVariant>().variant());
            if (update.size() != 1 || !values_.contains(update.firstKey()))
                return bus.send(request.createErrorReply(QDBusError::InvalidArgs, QStringLiteral("Expected one known setting")));
            const auto key = update.firstKey();
            const auto value = update.first().toString();
            if (key == QStringLiteral("ApplicationModes")) {
                if (value == QStringLiteral("org.example.Writer=fr\norg.example.Editor=literal"))
                    values_[key] = QStringLiteral("org.example.Editor=literal; org.example.Writer=fr");
            } else if (key != QStringLiteral("Mode") || value == QStringLiteral("French")) {
                values_[key] = value;
            }
            return bus.send(request.createReply());
        }
        if (method == QStringLiteral("CurrentInputMethod"))
            return bus.send(request.createReply(QVariant(current_)));
        if (method == QStringLiteral("CurrentInputMethodGroup"))
            return bus.send(request.createReply(QVariant(QStringLiteral("Default"))));
        if (method == QStringLiteral("InputMethodGroupInfo")
            && args.size() == 1 && args[0].toString() == QStringLiteral("Default")) {
            QList<GroupEntry> group;
            group.append(GroupEntry{QStringLiteral("keyboard-us"), QStringLiteral("us-dvorak")});
            if (groupUpdated_)
                group.append(GroupEntry{QStringLiteral("schnellerTyp-e"), {}});
            return bus.send(request.createReply(QVariantList{QStringLiteral("us"), QVariant::fromValue(group)}));
        }
        if (method == QStringLiteral("AvailableInputMethods")) {
            return bus.send(request.createReply(QVariant::fromValue(QList<SourceEntry>{SourceEntry{}})));
        }
        if (method == QStringLiteral("SetInputMethodGroupInfo") && args.size() == 3) {
            const auto entries = qdbus_cast<QList<GroupEntry>>(args[2]);
            if (groupUpdated_ || args[0].toString() != QStringLiteral("Default") || args[1].toString() != QStringLiteral("us")
                || entries.size() != 2 || entries[0].id != QStringLiteral("keyboard-us")
                || entries[0].layout != QStringLiteral("us-dvorak") || entries[1].id != QStringLiteral("schnellerTyp-e")
                || !entries[1].layout.isEmpty())
                return bus.send(request.createErrorReply(QDBusError::InvalidArgs, QStringLiteral("Unexpected group update")));
            groupUpdated_ = true;
            return bus.send(request.createReply());
        }
        if (method == QStringLiteral("SetCurrentIM") && args.size() == 1) {
            const auto id = args[0].toString();
            if (id == QStringLiteral("keyboard-us") || id == QStringLiteral("schnellerTyp-e"))
                current_ = id;
            return bus.send(request.createReply());
        }
        return false;
    }

private:
    static bool sendConfig(const QDBusMessage& request, const QDBusConnection& bus, const QVariantMap& values)
    {
        return bus.send(request.createReply(QVariantList{
            QVariant::fromValue(QDBusVariant(values)), QVariant::fromValue(QList<SchemaSection>())}));
    }

    static bool validConfigUri(const QVariant& uri)
    {
        return uri.toString() == QStringLiteral("fcitx://config/addon/schnellerTyp-e-fcitx5");
    }

    QVariantMap values_{{QStringLiteral("Mode"), QStringLiteral("Automatic")},
                        {QStringLiteral("Enabled"), QStringLiteral("True")},
                        {QStringLiteral("Method"), QStringLiteral("VNI")},
                        {QStringLiteral("LiteralWords"), QStringLiteral("True")},
                        {QStringLiteral("ApplicationModes"), QString()}};
    QString current_ = QStringLiteral("keyboard-us");
    bool groupUpdated_ = false;
};

// A test launched directly still gets its own bus. Never register the mock or
// call the settings client with an inherited desktop bus.
bool hasPrivateBus()
{
    return qEnvironmentVariableIsSet("SCHNELLERTYPE_TEST_PARENT_BUS")
        && !qEnvironmentVariableIsEmpty("DBUS_SESSION_BUS_ADDRESS")
        && qgetenv("DBUS_SESSION_BUS_ADDRESS") != qgetenv("SCHNELLERTYPE_TEST_PARENT_BUS");
}

int runMock()
{
    qDBusRegisterMetaType<GroupEntry>();
    qDBusRegisterMetaType<QList<GroupEntry>>();
    qDBusRegisterMetaType<SchemaOption>();
    qDBusRegisterMetaType<QList<SchemaOption>>();
    qDBusRegisterMetaType<SchemaSection>();
    qDBusRegisterMetaType<QList<SchemaSection>>();
    qDBusRegisterMetaType<SourceEntry>();
    qDBusRegisterMetaType<QList<SourceEntry>>();

    MockController controller;
    auto bus = QDBusConnection::sessionBus();
    if (!bus.registerVirtualObject(QStringLiteral("/controller"), &controller)
        || !bus.registerService(QStringLiteral("org.fcitx.Fcitx5")))
        return 1;
    std::puts("ready");
    std::fflush(stdout);
    return QCoreApplication::exec();
}

int runChecks()
{
    using namespace st::fcitx5;
    QProcess mock;
    mock.setProcessChannelMode(QProcess::ForwardedErrorChannel);
    mock.start(QCoreApplication::applicationFilePath(), {QStringLiteral("--mock-server")});
    if (!mock.waitForReadyRead(5000) || mock.readAllStandardOutput().trimmed() != "ready") {
        std::fputs("Private Fcitx mock did not start.\n", stderr);
        mock.kill();
        mock.waitForFinished();
        return 1;
    }

    int checks = 0;
    int failures = 0;
    const auto check = [&](const char* description, bool passed) {
        ++checks;
        if (!passed) {
            ++failures;
            std::fprintf(stderr, "FAIL %s\n", description);
        }
    };
    const auto initial = readTypingSettings();
    check("reads saved Fcitx settings", initial.error.isEmpty()
          && initial.values.value(QStringLiteral("Mode")).toString() == QStringLiteral("Automatic"));
    check("reads the current keyboard before the addon is added", initial.currentSource == QStringLiteral("keyboard-us")
          && initial.sources.size() == 1);
    check("adds the addon preserving group and keyboard layouts", addTypingSource().isEmpty());
    const auto added = readTypingSettings();
    check("reports both input sources", added.sources.size() == 2
          && std::any_of(added.sources.cbegin(), added.sources.cend(), [](const InputSource& source) {
              return source.id == QStringLiteral("schnellerTyp-e");
          }));
    check("adding an existing source is idempotent", addTypingSource().isEmpty());
    check("applies a single mode patch", applyTypingSettings({{QStringLiteral("Mode"), QStringLiteral("French")}}).isEmpty());
    const auto edited = readTypingSettings();
    check("mode round-trips and unrelated keys are preserved",
          edited.values.value(QStringLiteral("Mode")).toString() == QStringLiteral("French")
          && edited.values.value(QStringLiteral("Method")).toString() == QStringLiteral("VNI")
          && edited.values.value(QStringLiteral("LiteralWords")).toString() == QStringLiteral("True"));
    check("formats bools to the Fcitx wire spelling",
          applyTypingSettings({{QStringLiteral("Enabled"), false}}).isEmpty()
          && readTypingSettings().values.value(QStringLiteral("Enabled")).toString() == QStringLiteral("False"));
    check("keeps literal words case-sensitive even when they resemble bools",
          applyTypingSettings({{QStringLiteral("LiteralWords"), QStringLiteral("true")}}).isEmpty()
          && readTypingSettings().values.value(QStringLiteral("LiteralWords")).toString() == QStringLiteral("true"));
    check("matches the application's canonical rule order and separator",
          applyTypingSettings({{QStringLiteral("ApplicationModes"),
                                QStringLiteral("org.example.Writer=fr\norg.example.Editor=literal")}}).isEmpty()
          && readTypingSettings().values.value(QStringLiteral("ApplicationModes")).toString()
          == QStringLiteral("org.example.Editor=literal; org.example.Writer=fr"));
    check("reads the editor's last eligible application ID",
          lastApplicationId() == QStringLiteral("org.example.Editor"));
    check("detects config writes that did not take effect",
          !applyTypingSettings({{QStringLiteral("Mode"), QStringLiteral("Vietnamese")}}).isEmpty());
    check("switches to the addon and reports the active source",
          selectInputSource(QStringLiteral("schnellerTyp-e")).isEmpty()
          && readTypingSettings().currentSource == QStringLiteral("schnellerTyp-e"));
    check("rejects input sources outside the group",
          !selectInputSource(QStringLiteral("unknown")).isEmpty()
          && readTypingSettings().currentSource == QStringLiteral("schnellerTyp-e"));
    check("returns to the existing English keyboard",
          selectInputSource(QStringLiteral("keyboard-us")).isEmpty()
          && readTypingSettings().currentSource == QStringLiteral("keyboard-us"));
    mock.terminate();
    if (!mock.waitForFinished(5000)) {
        mock.kill();
        mock.waitForFinished();
    }
    check("reports an unavailable controller", !readTypingSettings().error.isEmpty());
    std::printf("%d Linux settings client checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}

} // namespace

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    const auto arguments = app.arguments().mid(1);
    if (arguments.isEmpty()) {
        qputenv("SCHNELLERTYPE_TEST_PARENT_BUS", qgetenv("DBUS_SESSION_BUS_ADDRESS"));
        return QProcess::execute(QStringLiteral("dbus-run-session"),
                                 {QStringLiteral("--"), app.applicationFilePath(), QStringLiteral("--private-test")});
    }
    if (!hasPrivateBus())
        return 1;
    if (arguments == QStringList{QStringLiteral("--mock-server")})
        return runMock();
    if (arguments == QStringList{QStringLiteral("--private-test")})
        return runChecks();
    return 1;
}
