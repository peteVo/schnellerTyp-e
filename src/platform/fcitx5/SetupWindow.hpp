// SPDX-License-Identifier: MIT
#pragma once

#include <memory>

class QWidget;

namespace st::fcitx5 {
std::unique_ptr<QWidget> makeSettingsWindow();
}
