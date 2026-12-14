// SPDX-License-Identifier: MIT
// Link to a Release build of libschnellertype_core.a with the matching src
// include path. Run as benchmark-typing <profile-id> [corpus-repetitions].

#include "core/RuleEngineRegistry.hpp"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#endif

namespace {

using Clock = std::chrono::steady_clock;

constexpr std::u32string_view corpus[] = {
    U"Please send the schedule for tomorrow. I will resume after coffee. ",
    U"The gross total includes each street address and all previous payments. ",
    U"Ich moechte schoene Aepfel und kaltes Wasser. Die Strasse war gross. ",
    U"Fuer das Fruehstueck gibt es Kaese und frische Broetchen. ",
    U"Bonjour, comment ca va? Je suis etudiant, c'est tres interessant. ",
    U"L'ete est deja la. L'etudiante a prepare un gateau au cafe. ",
    U"Buenos dias! Manana tambien hablo espanol, corazon y pinguino. ",
    U"Quiza podamos escuchar musica y tomar cafe despues. ",
    U"Tooi ddang ddi ddeens truowngf. Hoosm nay awn com vowis banj. ",
    U"To6i 9ang 9i 9e6n1 tru7o7ng2. Ho6m nay a8n co7m vo7i1 ba5n. ",
    U"New York heens nuawx Strasse. Guten Morgen, etudiant! Hasta manana. ",
    U"https://example.org/etudiant C:\\work\\manana.txt first.last@strasse.example moechte() ",
    U"TRES INTeressant. MANANA despueS. MOECHTE FuEr STRASSE. ",
    U"etudiant\x1b manana\x1b Strasse\x1b nosf\b ",
};

std::vector<std::vector<st::KeyEvent>> makeEvents()
{
    std::vector<std::vector<st::KeyEvent>> events;
    for (const auto line : corpus) {
        auto& keys = events.emplace_back();
        keys.reserve(line.size());
        for (const auto character : line) {
            auto key = st::KeyEvent::character_(character, character >= U'A' && character <= U'Z');
            switch (character) {
            case U' ': key.kind = st::KeyKind::Space; break;
            case U'\b': key = st::KeyEvent::of(st::KeyKind::Backspace); break;
            case U'\x1b': key = st::KeyEvent::of(st::KeyKind::Escape); break;
            default: break;
            }
            keys.push_back(key);
        }
    }
    return events;
}

[[nodiscard]] std::optional<std::uint64_t> replay(st::LanguageRuleEngine& engine,
    const std::vector<std::vector<st::KeyEvent>>& events, std::vector<std::int64_t>* samples)
{
    std::uint64_t checksum = 14695981039346656037ULL;
    constexpr std::uint64_t prime = 1099511628211ULL;
    std::u32string visible;
    for (const auto& line : events) {
        engine.reset();
        visible.clear();
        for (const auto& key : line) {
            const auto start = Clock::now();
            const auto edit = engine.processKey(key);
            const auto stop = Clock::now();
            if (samples) {
                const auto nanos = std::chrono::duration_cast<std::chrono::nanoseconds>(stop - start);
                samples->push_back(nanos.count());
            }
            if (edit.handled) {
                if (edit.backspaces < 0 || static_cast<std::size_t>(edit.backspaces) > visible.size())
                    return std::nullopt;
                visible.resize(visible.size() - static_cast<std::size_t>(edit.backspaces));
                visible += edit.text;
            } else if (key.kind == st::KeyKind::Backspace && !visible.empty()) {
                visible.pop_back();
            } else if (key.kind == st::KeyKind::Character || key.kind == st::KeyKind::Space) {
                visible += key.character;
            }
        }
        for (const auto character : visible)
            checksum = (checksum ^ character) * prime;
        checksum = (checksum ^ 0xffffffff) * prime;
    }
    return checksum;
}

std::optional<std::size_t> peakRssKiB()
{
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS counters{};
    counters.cb = sizeof(counters);
    if (GetProcessMemoryInfo(GetCurrentProcess(), &counters, counters.cb))
        return counters.PeakWorkingSetSize / 1024;
#else
    std::ifstream status("/proc/self/status");
    for (std::string label; status >> label; status.ignore(1024, '\n')) {
        std::size_t size = 0;
        if (label == "VmHWM:" && status >> size)
            return size;
    }
#endif
    return std::nullopt;
}

double percentile(const std::vector<std::int64_t>& sortedNanos, unsigned rank)
{
    return static_cast<double>(sortedNanos[(sortedNanos.size() * rank + 99) / 100 - 1]) / 1000.0;
}

} // namespace

int main(int argc, char* argv[])
{
    unsigned repetitions = 160;
    if (argc == 3) {
        const std::string_view text(argv[2]);
        const auto* end = text.data() + text.size();
        const auto result = std::from_chars(text.data(), end, repetitions);
        if (result.ec != std::errc{} || result.ptr != end)
            repetitions = 0;
    }
    if (argc < 2 || argc > 3 || repetitions == 0 || repetitions > 1000) {
        std::cerr << "Usage: benchmark-typing <profile-id> [1-1000 repetitions]\n";
        return 2;
    }
    const std::string_view profile(argv[1]);
    const auto startup = Clock::now();
    auto& registry = st::RuleEngineRegistry::instance();
    registry.registerBuiltins();
    auto engine = registry.create(profile);
    const auto engineReady = Clock::now();
    if (!engine) {
        std::cerr << "Unknown profile: " << profile << '\n';
        return 2;
    }

    const auto events = makeEvents();
    const auto keys = std::accumulate(events.begin(), events.end(), std::size_t{0},
        [](std::size_t count, const auto& line) { return count + line.size(); });
    const auto checksum = replay(*engine, events, nullptr);
    if (!checksum) {
        std::cerr << "Invalid edit during benchmark warm-up\n";
        return 1;
    }
    std::vector<std::int64_t> samples;
    samples.reserve(keys * repetitions);
    for (unsigned i = 0; i < repetitions; ++i) {
        if (replay(*engine, events, &samples) != checksum) {
            std::cerr << "Benchmark edit or output changed between repetitions\n";
            return 1;
        }
    }
    std::sort(samples.begin(), samples.end());
    const std::chrono::duration<double, std::micro> startupUs = engineReady - startup;
    std::cout << std::fixed << std::setprecision(3)
              << "{\"profile\":\"" << profile << "\",\"keys_per_corpus\":" << keys
              << ",\"samples\":" << samples.size() << ",\"repetitions\":" << repetitions
              << ",\"startup_us\":" << startupUs.count()
              << ",\"p50_us\":" << percentile(samples, 50) << ",\"p95_us\":" << percentile(samples, 95)
              << ",\"p99_us\":" << percentile(samples, 99) << ",\"peak_rss_kib\":";
    if (const auto rss = peakRssKiB())
        std::cout << *rss;
    else
        std::cout << "null";
    std::cout << ",\"checksum\":\"" << std::hex << *checksum << "\"}\n";
}
