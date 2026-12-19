// SPDX-License-Identifier: MIT
//
// Startup diagnostics.
//
// The primary instance records startup stages, Qt warning levels and crash
// locations next to the settings. Keep user data out of this local log.

#pragma once

#include <QString>

namespace st::diagnostics {

/// Install after acquiring the instance lock to avoid truncating an active log.
void install();

/// Absolute path of the log file. Empty when it could not be opened.
[[nodiscard]] QString logFilePath();

/// Only pass fixed, nonpersonal stage descriptions or aggregate counts.
void milestone(const QString& what);

} // namespace st::diagnostics
