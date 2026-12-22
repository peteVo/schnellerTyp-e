// SPDX-License-Identifier: MIT
#pragma once

#include <QTemporaryFile>
#include <chrono>
#include <cstdio>
#include <filesystem>

namespace scratch {

inline long long nowUs()
{
    const auto time = std::chrono::steady_clock::now().time_since_epoch();
    return static_cast<long long>(std::chrono::duration_cast<std::chrono::microseconds>(time).count());
}

// The observer reads a live value, never a persistent document. Publish
// atomically without waiting for durable storage on the editor event loop.
inline bool publish(const char* path, const QByteArray& snapshot, QByteArray& previous, bool trace)
{
    if (snapshot == previous)
        return true;
    const auto start = trace ? nowUs() : 0;
    const auto target = QString::fromLocal8Bit(path);
    std::filesystem::path source;
    {
        QTemporaryFile file(target + QStringLiteral(".XXXXXX"));
        if (!file.open() || file.write(snapshot) != snapshot.size() || !file.flush())
            return false;
        source = file.filesystemFileName();
        if (source.empty())
            return false;
        // Release the native handle before renaming the temporary file.
        file.setAutoRemove(false);
    }
    std::error_code error;
    std::filesystem::rename(source, QFile(target).filesystemFileName(), error);
    if (error) {
        std::filesystem::remove(source, error);
        return false;
    }
    previous = snapshot;
    if (trace) {
        const auto elapsed = nowUs() - start;
        if (elapsed >= 30000)
            std::fprintf(stderr, "scratch-slow-snapshot %lld duration_us=%lld\n", start, elapsed);
    }
    return true;
}

} // namespace scratch
