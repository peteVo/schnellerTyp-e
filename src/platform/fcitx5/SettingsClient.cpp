// SPDX-License-Identifier: MIT
#include "SettingsClient.hpp"

#include <QCoreApplication>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusVariant>
#include <QRegularExpression>

#include <algorithm>
#include <optional>
#include <utility>

namespace st::fcitx5 {
namespace {

const auto addonUri = QStringLiteral("fcitx://config/addon/schnellerTyp-e-fcitx5");
const auto addonSource = QStringLiteral("schnellerTyp-e");
using GroupEntry = std::pair<QString, QString>;

struct Group {
    QString name;
    QString layout;
    QList<GroupEntry> entries;
};

class FcitxSettings {
    Q_DECLARE_TR_FUNCTIONS(FcitxSettings)
};

QDBusMessage controller(const QString& method, const QVariantList& arguments = {})
{
    auto request = QDBusMessage::createMethodCall(QStringLiteral("org.fcitx.Fcitx5"),
        QStringLiteral("/controller"), QStringLiteral("org.fcitx.Fcitx.Controller1"), method);
    request.setAutoStartService(false);
    request.setArguments(arguments);
    return QDBusConnection::sessionBus().call(request, QDBus::Block, 750);
}

QVariantMap getConfig(const QString& uri)
{
    const auto reply = controller(QStringLiteral("GetConfig"), {uri});
    return qdbus_cast<QVariantMap>(qdbus_cast<QDBusVariant>(reply.arguments().value(0)).variant());
}

QString currentInputSource()
{
    return controller(QStringLiteral("CurrentInputMethod")).arguments().value(0).toString();
}

std::optional<Group> currentGroup()
{
    const auto group = controller(QStringLiteral("CurrentInputMethodGroup")).arguments().value(0).toString();
    if (group.isEmpty())
        return std::nullopt;
    const auto reply = controller(QStringLiteral("InputMethodGroupInfo"), {group});
    const auto entries = reply.arguments().value(1);
    if (entries.metaType() != QMetaType::fromType<QDBusArgument>())
        return std::nullopt;

    Group result{group, reply.arguments().value(0).toString(), {}};
    const auto array = entries.value<QDBusArgument>();
    if (array.currentSignature() != QStringLiteral("a(ss)"))
        return std::nullopt;
    array.beginArray();
    while (!array.atEnd()) {
        GroupEntry entry;
        array >> entry;
        result.entries.append(std::move(entry));
    }
    array.endArray();
    return result;
}

bool containsSource(const Group& group, const QString& id)
{
    return std::any_of(group.entries.begin(), group.entries.end(),
        [&id](const GroupEntry& entry) { return entry.first == id; });
}

QMap<QString, QString> sourceLabels()
{
    const auto reply = controller(QStringLiteral("AvailableInputMethods"));
    const auto entries = reply.arguments().value(0);
    QMap<QString, QString> labels;
    if (entries.metaType() != QMetaType::fromType<QDBusArgument>())
        return labels;

    const auto array = entries.value<QDBusArgument>();
    if (array.currentSignature() != QStringLiteral("a(ssssssb)"))
        return labels;
    array.beginArray();
    while (!array.atEnd()) {
        QString id;
        QString label;
        QString unused;
        bool configurable = false;
        array.beginStructure();
        array >> id >> label >> unused >> unused >> unused >> unused >> configurable;
        array.endStructure();
        labels.insert(id, label);
    }
    array.endArray();
    return labels;
}

QStringList applicationPairs(const QString& value)
{
    // Fcitx saves map entries in sorted order and formats them with semicolons.
    // Compare the entries, ignoring whitespace and the draft's row delimiters.
    static const QRegularExpression separator(QStringLiteral("[;\n]"));
    QStringList result;
    for (const auto& entry : value.split(separator, Qt::SkipEmptyParts)) {
        if (entry.trimmed().isEmpty())
            continue;
        auto parts = entry.split(QLatin1Char('='));
        for (auto& part : parts)
            part = part.trimmed();
        result.append(parts.join(QLatin1Char('=')));
    }
    result.sort();
    return result;
}

std::optional<QString> wireValue(const QString& key, const QVariant& value)
{
    const auto text = value.toString();
    static const QStringList switches{
        QStringLiteral("Enabled"), QStringLiteral("ModernTone"), QStringLiteral("SpellCheck"),
        QStringLiteral("AutoRestore"), QStringLiteral("Umlauts"), QStringLiteral("SharpS"),
        QStringLiteral("CapitalSharpS"), QStringLiteral("DoubleKeyRevert"), QStringLiteral("UseExceptions"),
        QStringLiteral("FrenchRestoreAccents"), QStringLiteral("SpanishRestoreAccents")};
    if (!switches.contains(key)) {
        if (key == QStringLiteral("Method") && text != QStringLiteral("Telex") && text != QStringLiteral("VNI"))
            return std::nullopt;
        return text;
    }
    if (text.compare(QStringLiteral("true"), Qt::CaseInsensitive) == 0)
        return QStringLiteral("True");
    if (text.compare(QStringLiteral("false"), Qt::CaseInsensitive) == 0)
        return QStringLiteral("False");
    return std::nullopt;
}

bool matches(const QString& key, const QString& expected, const QVariant& actual)
{
    if (!actual.isValid())
        return false;
    return key == QStringLiteral("ApplicationModes")
        ? applicationPairs(expected) == applicationPairs(actual.toString())
        : expected == actual.toString();
}

} // namespace

SettingsSnapshot readTypingSettings()
{
    SettingsSnapshot snapshot;
    snapshot.values = getConfig(addonUri);
    if (snapshot.values.isEmpty()) {
        snapshot.error = FcitxSettings::tr("Could not read typing settings from Fcitx. Check the connection in Setup.");
        return snapshot;
    }
    snapshot.currentSource = currentInputSource();
    if (const auto group = currentGroup()) {
        const auto labels = sourceLabels();
        for (const auto& entry : group->entries)
            snapshot.sources.append({entry.first, labels.value(entry.first, entry.first)});
    }
    return snapshot;
}

QString applyTypingSettings(const QVariantMap& changes)
{
    if (changes.isEmpty())
        return {};
    const auto before = getConfig(addonUri);
    if (before.isEmpty())
        return FcitxSettings::tr("Could not read typing settings from Fcitx. Check the connection in Setup.");

    QVariantMap patch;
    for (auto change = changes.cbegin(); change != changes.cend(); ++change) {
        const auto old = before.value(change.key());
        if (!old.isValid())
            return FcitxSettings::tr("The running Fcitx addon does not support one of these settings.");
        const auto value = wireValue(change.key(), change.value());
        if (!value)
            return FcitxSettings::tr("This setting has a value Fcitx cannot use.");
        if (!matches(change.key(), *value, old))
            patch.insert(change.key(), *value);
    }
    if (patch.isEmpty())
        return {};

    const auto reply = controller(QStringLiteral("SetConfig"),
        {addonUri, QVariant::fromValue(QDBusVariant(QVariant::fromValue(patch)))});
    if (reply.type() != QDBusMessage::ReplyMessage)
        return FcitxSettings::tr("Fcitx could not save typing settings. Check the connection in Setup.");

    // Some add-on validation failures return a successful D-Bus reply.
    const auto after = getConfig(addonUri);
    for (auto setting = patch.cbegin(); setting != patch.cend(); ++setting) {
        if (!matches(setting.key(), setting.value().toString(), after.value(setting.key())))
            return FcitxSettings::tr("Fcitx did not confirm these settings. Reload them and try again.");
    }
    return {};
}

QString selectInputSource(const QString& id)
{
    const auto group = currentGroup();
    if (!group)
        return FcitxSettings::tr("Could not read the active Fcitx input group.");
    if (!containsSource(*group, id))
        return FcitxSettings::tr("Add this input source to the current group in Fcitx settings first.");

    const auto reply = controller(QStringLiteral("SetCurrentIM"), {id});
    if (reply.type() != QDBusMessage::ReplyMessage)
        return FcitxSettings::tr("Fcitx could not switch input sources.");
    if (currentInputSource() != id)
        return FcitxSettings::tr("Fcitx did not confirm the switch. Focus a text field and try again.");
    return {};
}

QString addTypingSource()
{
    auto group = currentGroup();
    if (!group)
        return FcitxSettings::tr("Could not read the active Fcitx input group.");
    if (containsSource(*group, addonSource))
        return {};
    if (!sourceLabels().contains(addonSource))
        return FcitxSettings::tr("Fcitx has not discovered schnellerTyp-e. Check that the addon is installed.");
    qDBusRegisterMetaType<GroupEntry>();
    qDBusRegisterMetaType<QList<GroupEntry>>();
    group->entries.append({addonSource, {}});
    const auto reply = controller(QStringLiteral("SetInputMethodGroupInfo"),
        {group->name, group->layout, QVariant::fromValue(group->entries)});
    if (reply.type() != QDBusMessage::ReplyMessage)
        return FcitxSettings::tr("Fcitx could not add schnellerTyp-e to the active group.");
    const auto saved = currentGroup();
    if (!saved || saved->name != group->name || saved->layout != group->layout || saved->entries != group->entries)
        return FcitxSettings::tr("Fcitx did not confirm the updated group. Check the input source list.");
    return {};
}

QString lastApplicationId()
{
    return getConfig(addonUri + QStringLiteral("/application")).value(QStringLiteral("Program")).toString();
}

} // namespace st::fcitx5
