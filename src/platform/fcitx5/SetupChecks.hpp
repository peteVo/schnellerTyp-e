// SPDX-License-Identifier: MIT
#pragma once
#include <QJsonObject>
#include <QString>
#include <QList>

namespace st::fcitx5 {
struct SetupCheck {
    QString title;
    QString state;
    QString detail;
};
struct SetupReport {
    QString status;
    QList<SetupCheck> checks;
    QJsonObject toJson() const;
};
SetupReport collectSetupReport();
} // namespace st::fcitx5
