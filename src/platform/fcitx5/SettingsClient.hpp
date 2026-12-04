// SPDX-License-Identifier: MIT
#pragma once

#include <QList>
#include <QString>
#include <QVariantMap>

namespace st::fcitx5 {

struct InputSource {
    QString id;
    QString label;
};

struct SettingsSnapshot {
    QVariantMap values;
    QList<InputSource> sources;
    QString currentSource;
    QString error;
};

SettingsSnapshot readTypingSettings();
// Changes are a patch against current settings. Empty return means success.
QString applyTypingSettings(const QVariantMap& changes);
QString selectInputSource(const QString& id);
QString addTypingSource();
// The addon's last eligible application, when provided by the running build.
QString lastApplicationId();

} // namespace st::fcitx5
