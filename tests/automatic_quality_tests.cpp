// SPDX-License-Identifier: MIT
#include "core/CompositionSession.hpp"
#include "core/RuleEngineRegistry.hpp"
#include "core/Unicode.hpp"
#include "core/auto/AutomaticProfile.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>

namespace {

struct Category {
    const char* name;
    unsigned target;
    unsigned total = 0;
    unsigned exact = 0;
    unsigned changed = 0;
};

std::u32string type(st::CompositionSession& session, std::string_view keys, bool recover)
{
    using st::KeyEvent;
    using st::KeyKind;
    session.reset();
    std::u32string visible;
    const auto press = [&](KeyEvent key) {
        const auto result = session.processKey(key);
        if (result.commit)
            visible += result.text;
    };
    for (const auto character : st::unicode::fromUtf8(keys))
        press(character == U' ' ? KeyEvent::of(KeyKind::Space) : KeyEvent::character_(character));
    if (recover)
        press(KeyEvent::of(KeyKind::Escape));
    press(KeyEvent::of(KeyKind::Space));
    return visible;
}

} // namespace

int main(int argc, char** argv)
{
    const bool reportOnly = argc == 4 && std::string_view(argv[3]) == "--report-only";
    if (argc != 3 && !reportOnly) {
        std::cerr << "Usage: schnellertype_automatic_quality_tests MODE CORPUS.tsv [--report-only]\n";
        return 2;
    }
    const auto* profile = st::automaticProfile(argv[1]);
    if (!profile || (reportOnly && !profile->experimental)) {
        std::cerr << "Report-only evaluation requires a registered experimental profile\n";
        return 2;
    }
    auto& registry = st::RuleEngineRegistry::instance();
    registry.registerBuiltins();
    auto engine = registry.create(argv[1]);
    std::ifstream corpus(argv[2], std::ios::binary);
    if (!engine || !corpus) {
        std::cerr << "Could not load " << argv[1] << " or " << argv[2] << '\n';
        return 2;
    }
    st::CompositionSession session(std::move(engine));
    std::array categories{Category{"positive", 95}, Category{"literal", 99},
                          Category{"ambiguous", 100}, Category{"disabled", 100}, Category{"recovery", 100}};
    unsigned lineNumber = 0;
    for (std::string line; std::getline(corpus, line);) {
        ++lineNumber;
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty() || line.front() == '#')
            continue;
        const auto first = line.find('\t');
        const auto second = first == std::string::npos ? std::string::npos : line.find('\t', first + 1);
        const auto category = std::find_if(categories.begin(), categories.end(), [&](const auto& entry) {
            return entry.name == std::string_view(line).substr(0, first);
        });
        if (category == categories.end() || second == std::string::npos
            || second == first + 1 || second + 1 == line.size() || line.find('\t', second + 1) != std::string::npos) {
            std::cerr << argv[2] << ':' << lineNumber << " invalid corpus row\n";
            return 2;
        }
        const auto input = std::string_view(line).substr(first + 1, second - first - 1);
        auto raw = st::unicode::fromUtf8(input);
        raw += U' ';
        auto expected = st::unicode::fromUtf8(std::string_view(line).substr(second + 1));
        expected += U' ';
        const std::string_view label(category->name);
        if ((expected != raw) != (label == "positive")) {
            std::cerr << argv[2] << ':' << lineNumber << " expected output contradicts its category\n";
            return 2;
        }
        const auto actual = type(session, input, label == "recovery");
        ++category->total;
        category->changed += actual != raw;
        if (actual == expected) {
            ++category->exact;
        } else {
            std::cerr << argv[2] << ':' << lineNumber << " [" << category->name << "] "
                      << input << " -> " << st::unicode::toUtf8(actual)
                      << "(expected " << st::unicode::toUtf8(expected) << ")\n";
        }
    }

    bool passed = true;
    unsigned changes = 0;
    for (const auto& category : categories) {
        const bool met = category.total != 0 && 100u * category.exact >= category.target * category.total;
        std::cout << argv[1] << ' ' << category.name << ' ' << category.exact << '/' << category.total
                  << (met ? " passed" : " below target") << '\n';
        passed = passed && met;
        changes += category.changed;
    }
    const auto& positive = categories.front();
    std::cout << argv[1] << " exact-conversion precision " << positive.exact << '/' << changes
              << ", recall " << positive.exact << '/' << positive.total
              << ", ambiguity abstention " << categories[2].exact << '/' << categories[2].total << '\n';
    if (reportOnly)
        std::cout << "Experimental quality thresholds " << (passed ? "met" : "missed") << '\n';
    return passed || reportOnly ? 0 : 1;
}
