// SPDX-License-Identifier: MIT
#pragma once
#include <QString>
class QQmlApplicationEngine;
namespace st { class AppController; }
namespace st::smoke {
void setPalette(bool dark);
void configureCapture(AppController& controller);
void schedule(AppController& controller, QQmlApplicationEngine& engine, const QString& output);
}
