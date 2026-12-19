// SPDX-License-Identifier: MIT
#pragma once

#include <QByteArray>
#include <QList>
#include <QString>

namespace st::fcitx5 {

// One user-confirmed repair. Only paths and digests survive the operation.
class SetupRepair {
public:
    bool apply(const QString& configDirectory, QString& message);
    bool undo(QString& message);
    bool canUndo() const { return !changes_.empty(); }

private:
    struct Change {
        QString path;
        QString backup;
        QByteArray originalHash;
        QByteArray repairedHash;
    };
    QList<Change> changes_;
};

} // namespace st::fcitx5
