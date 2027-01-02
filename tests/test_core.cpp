// SPDX-License-Identifier: MIT
//
// Engine tests. No Qt, no hook, no display server: the core is a pure state
// machine, so the whole rule set can be exercised in-process.
//
//   cmake -DSCHNELLERTYPE_BUILD_TESTS=ON .. && ctest --output-on-failure
//
// The simulator below models what the OS actually does with an EngineResult —
// swallow the key and apply (backspaces, text), or let the key through — so a
// passing test means the visible text is right, not merely that the engine
// returned some plausible struct.

#include "core/RuleEngineRegistry.hpp"
#include "core/CompositionSession.hpp"
#include "core/auto/AutoRuleEngine.hpp"
#include "core/custom/RuleSetEngine.hpp"
#include "core/german/GermanRuleEngine.hpp"
#include "core/vietnamese/VietnameseRuleEngine.hpp"

#include <algorithm>
#include <cstdio>
#include <iterator>
#include <random>
#include <string>
#include <vector>

namespace {

int gFailures = 0;
int gChecks   = 0;

/// Feed a keystroke sequence and return what would be on screen.
/// '\b' is Backspace, ' ' is the space bar, everything else is a character key.
std::u32string typeKeys(st::LanguageRuleEngine& engine, std::u32string_view keys)
{
    std::u32string screen;
    for (char32_t c : keys) {
        st::KeyEvent ev;
        if (c == U'\b') {
            ev = st::KeyEvent::of(st::KeyKind::Backspace);
        } else if (c == U' ') {
            ev           = st::KeyEvent::of(st::KeyKind::Space);
            ev.character = U' ';
        } else {
            ev = st::KeyEvent::character_(c, st::unicode::isAsciiUpper(c));
        }

        const st::EngineResult r = engine.processKey(ev);
        if (!r.handled) {
            if (ev.kind == st::KeyKind::Backspace) {
                if (!screen.empty())
                    screen.pop_back();
            } else if (ev.character != 0) {
                screen.push_back(ev.character);
            }
        } else {
            for (int i = 0; i < r.backspaces && !screen.empty(); ++i)
                screen.pop_back();
            screen += r.text;
        }
    }
    return screen;
}

void check(const char* label, std::u32string_view keys, std::u32string_view expected,
           st::LanguageRuleEngine& engine)
{
    engine.reset();
    ++gChecks;
    const std::u32string got = typeKeys(engine, keys);
    if (got != expected) {
        ++gFailures;
        std::printf("FAIL  %-28s keys=\"%s\"  expected=\"%s\"  got=\"%s\"\n", label,
                    st::unicode::toUtf8(keys).c_str(), st::unicode::toUtf8(expected).c_str(),
                    st::unicode::toUtf8(got).c_str());
    }
}

void checkTrue(const char* label, bool condition)
{
    ++gChecks;
    if (!condition) {
        ++gFailures;
        std::printf("FAIL  %-28s condition was false\n", label);
    }
}

// ---------------------------------------------------------------------------

void testGerman()
{
    st::GermanRuleEngine de;

    check("de/ae", U"aepfel", U"äpfel", de);
    check("de/Ae", U"Aepfel", U"Äpfel", de);
    check("de/AE", U"AEPFEL", U"ÄPFEL", de);
    check("de/oe", U"oel", U"öl", de);
    check("de/ue", U"ueber", U"über", de);
    check("de/Ue", U"Ueber", U"Über", de);
    check("de/ss", U"strasse", U"straße", de);
    check("de/mixed", U"Fuellmenge", U"Füllmenge", de);
    check("de/multi", U"Aussenmoebel", U"Außenmöbel", de);

    // Exception dictionary, including the self-correcting behaviour.
    check("de/exception-dauer", U"dauer", U"dauer", de);
    check("de/exception-duell", U"duell", U"duell", de);
    check("de/diverge-duester", U"duester", U"düster", de);
    check("de/exception-wasser", U"wasser", U"wasser", de);
    check("de/exception-muessen", U"muessen", U"müssen", de);
    check("de/exception-aussehen", U"aussehen", U"aussehen", de);
    check("de/diverge-aussen", U"aussen", U"außen", de);
    check("de/exception-neue", U"neue", U"neue", de);

    // Double-key undo and escape key.
    check("de/undo-ue", U"mueede", U"muede", de);
    check("de/undo-keeps-pinned", U"mueedee", U"muedee", de);
    check("de/undo-not-needed", U"muede", U"müde", de);
    check("de/undo-ss", U"ssss", U"sss", de);
    check("de/escape", U"mu\\esli", U"muesli", de);

    // Word boundaries and editing.
    check("de/two-words", U"aepfel oel", U"äpfel öl", de);
    check("de/backspace", U"ueber\b\b", U"üb", de);
    check("de/backspace-digraph", U"ue\b", U"", de);

    // Options.
    st::GermanRuleEngine noSharp({/*umlauts*/ true, /*sharpS*/ false});
    check("de/sharpS-off", U"strasse", U"strasse", noSharp);

    st::GermanRuleEngine noDict;
    st::EngineOptions    opt = noDict.options();
    opt["useExceptions"]     = "false";
    noDict.applyOptions(opt);
    check("de/dict-off", U"dauer", U"daür", noDict);
}

// ---------------------------------------------------------------------------

void testVietnameseTelex()
{
    st::VietnameseRuleEngine vi;

    // Marks
    check("vi/aa", U"aa", U"â", vi);
    check("vi/aw", U"aw", U"ă", vi);
    check("vi/ee", U"ee", U"ê", vi);
    check("vi/oo", U"oo", U"ô", vi);
    check("vi/ow", U"ow", U"ơ", vi);
    check("vi/uw", U"uw", U"ư", vi);
    check("vi/dd", U"dd", U"đ", vi);
    check("vi/w-alone", U"w", U"ư", vi);

    // Tones on a simple syllable
    check("vi/as", U"as", U"á", vi);
    check("vi/af", U"af", U"à", vi);
    check("vi/ar", U"ar", U"ả", vi);
    check("vi/ax", U"ax", U"ã", vi);
    check("vi/aj", U"aj", U"ạ", vi);
    check("vi/remove-tone", U"asz", U"a", vi);

    // Words
    check("vi/tieng", U"tieengs", U"tiếng", vi);
    check("vi/viet", U"Vieejt", U"Việt", vi);
    check("vi/nuoc", U"nuwowcs", U"nước", vi);
    check("vi/nuoc-free", U"nuocws", U"nước", vi);
    check("vi/duong", U"dduwowngf", U"đường", vi);
    check("vi/nguoi", U"nguowif", U"người", vi);
    check("vi/quaf", U"quaf", U"quà", vi);
    check("vi/quas", U"quas", U"quá", vi);
    check("vi/gif", U"gif", U"gì", vi);
    check("vi/gius", U"giuwxa", U"giữa", vi);
    check("vi/hoaf-classic", U"hoaf", U"hòa", vi);
    check("vi/thuyr", U"thuyr", U"thủy", vi);
    check("vi/toans", U"toans", U"toán", vi);
    check("vi/toasn", U"toasn", U"toán", vi);
    check("vi/cuoins", U"cuoosi", U"cuối", vi);
    check("vi/hoafng", U"hoangf", U"hoàng", vi);
    check("vi/nhieeuf", U"nhieeuf", U"nhiều", vi);
    check("vi/khuyr", U"khuyru", U"khuỷu", vi);

    // Sentence with word boundaries
    check("vi/sentence", U"tooi yeeu Vieejt Nam", U"tôi yêu Việt Nam", vi);

    // Double-key undo
    check("vi/undo-tone", U"ass", U"as", vi);
    check("vi/undo-tone-3", U"asss", U"ass", vi);
    check("vi/undo-aa", U"aaa", U"aa", vi);
    check("vi/undo-aa-4", U"aaaa", U"aaa", vi);
    check("vi/undo-w", U"uww", U"uw", vi);

    // Spelling check refuses an impossible diacritic and types the key.
    check("vi/spell-reject-tone", U"batf", U"batf", vi);
    check("vi/mark-literal", U"kew", U"kew", vi);
    check("vi/w-after-consonant", U"bws", U"bứ", vi);

    // Auto-restore: an English word typed in Telex comes back intact.
    check("vi/restore-away", U"away ", U"away ", vi);
    check("vi/restore-tools", U"tools ", U"tools ", vi);
    check("vi/keep-valid", U"toans ", U"toán ", vi);

    // Modern tone placement
    st::VietnameseRuleEngine modern({st::VnInputMethod::Telex, /*modernTone=*/true});
    check("vi/hoaf-modern", U"hoaf", U"hoà", modern);
    check("vi/thuyr-modern", U"thuyr", U"thuỷ", modern);
}

void testVietnameseVni()
{
    st::VietnameseRuleEngine vi({st::VnInputMethod::Vni});

    check("vni/a6", U"a6", U"â", vi);
    check("vni/a8", U"a8", U"ă", vi);
    check("vni/o7", U"o7", U"ơ", vi);
    check("vni/u7", U"u7", U"ư", vi);
    check("vni/d9", U"d9", U"đ", vi);
    check("vni/tone1", U"a1", U"á", vi);
    check("vni/tone5", U"a5", U"ạ", vi);
    check("vni/tieng", U"tie6ng1", U"tiếng", vi);
    check("vni/viet", U"Vie6t5", U"Việt", vi);
    check("vni/nuoc", U"nu7o7c1", U"nước", vi);
    check("vni/duong", U"d9u7o7ng2", U"đường", vi);
    check("vni/remove", U"a1 0", U"á 0", vi);
}

// ---------------------------------------------------------------------------

void testRuleSet()
{
    st::RuleSetDefinition def;
    def.id          = "custom:test";
    def.displayName = "Test";
    def.badge       = "TS";
    def.rules       = {
        {st::unicode::fromUtf8("e'"), st::unicode::fromUtf8("é"), false, false, false},
        {st::unicode::fromUtf8("a`"), st::unicode::fromUtf8("à"), false, false, false},
        {st::unicode::fromUtf8("btw"), st::unicode::fromUtf8("by the way"), false, true, false},
    };
    st::RuleSetEngine engine(def);

    check("rs/accent", U"cafe'", U"café", engine);
    check("rs/grave", U"a`", U"à", engine);
    check("rs/expansion", U"btw", U"by the way", engine);
    check("rs/smartcase", U"Btw", U"By the way", engine);
    check("rs/undo", U"e''", U"e'", engine);
    check("rs/escape", U"e\\'", U"e'", engine);
}

void testRegistry()
{
    auto& registry = st::RuleEngineRegistry::instance();
    registry.registerBuiltins();
    checkTrue("registry/auto", registry.contains("auto"));
    checkTrue("registry/auto-first", registry.descriptors().front().id == "auto");
    checkTrue("registry/de", registry.contains("de"));
    checkTrue("registry/vi", registry.contains("vi"));
    checkTrue("registry/create", registry.create("vi") != nullptr);
    checkTrue("registry/unknown", registry.create("nope") == nullptr);

    st::RuleSetDefinition def;
    def.id          = "custom:fr";
    def.displayName = "French";
    def.badge       = "FR";
    registry.registerRuleSet(def);
    checkTrue("registry/ruleset", registry.contains("custom:fr"));
    registry.clearRuleSets();
    checkTrue("registry/clear", !registry.contains("custom:fr"));
    checkTrue("registry/keeps-builtins", registry.contains("de"));
}

void testAutomatic()
{
    st::AutoRuleEngine engine;
    st::AutoRuleEngine bilingual(st::AutoRuleEngine::Languages::VietnameseEnglish);
    check("auto-vi-en/committed-sample", U"heens nuawx ww New York Strasse ",
          U"hến nữa w New York Strasse ", bilingual);
    check("auto/committed-sample", U"heens nuawx ww New York Strasse ",
          U"hến nữa w New York Straße ", engine);
    check("auto/requested-example", U"hoom nay tooi ddeens New York ",
          U"hôm nay tôi đến New York ", engine);
    check("auto/Vietnamese-priority", U"I have been using new tools at work. ",
          U"I have bên using new tools at work. ", engine);
    check("auto/Vietnamese-priority-triggers", U"as is or of for were own our power flower street class ",
          U"á í or of for were ơn our power flower street class ", engine);
    check("auto-vi-en/priority", U"teen queen Strasse ", U"tên quên Strasse ", bilingual);
    check("auto/priority", U"teen queen ", U"tên quên ", engine);
    check("auto/names", U"New York Berlin Microsoft Firefox Robert ",
          U"New York Berlin Microsoft Firefox Robert ", engine);
    check("auto/vietnamese", U"tooi yeeu tieengs Vieejt ", U"tôi yêu tiếng Việt ", engine);
    check("auto/vietnamese-free", U"nuocws nguowif toasn ", U"nước người toán ", engine);
    check("auto/german", U"Ich moechte schoene Aepfel und Wasser. ",
          U"Ich möchte schöne Äpfel und Wasser. ", engine);
    check("auto/german-exceptions", U"Dauer Duell Wasser aussehen muessen ",
          U"Dauer Duell Wasser aussehen müssen ", engine);
    check("auto/three-languages", U"tooi ddeens Berlin und moechte coffee ",
          U"tôi đến Berlin und möchte coffee ", engine);
    check("auto/unknown", U"Zyqwert Fjordson Qwark ", U"Zyqwert Fjordson Qwark ", engine);
    check("auto/email", U"hoom@tooi.com ", U"hoom@tooi.com ", engine);
    check("auto/path", U"C:\\users\\tooi\\hoom ", U"C:\\users\\tooi\\hoom ", engine);
    check("auto/url", U"https://example.com/hoom ", U"https://example.com/hoom ", engine);
    check("auto/identifier", U"hoom_test ", U"hoom_test ", engine);
    check("auto/contraction", U"we're don't it's ", U"we're don't it's ", engine);
    check("auto/number", U"hoom123 ", U"hoom123 ", engine);
    check("auto/precomposed", U"hôm nay tôi đến New York ", U"hôm nay tôi đến New York ", engine);
    check("auto/backspace", U"tooi\b ", U"tô ", engine);
    check("auto/backspace-composed", U"oo\b ", U" ", engine);
    check("auto/punctuation", U"tooi,New York!", U"tôi,New York!", engine);

    engine.applyOptions({{"method", "vni"}});
    check("auto/vni", U"ho6m nay to6i d9e6n1 New York ",
          U"hôm nay tôi đến New York ", engine);
    engine.applyOptions({{"method", "telex"}, {"literalWords", "hoom\ntooi"}});
    check("auto/personal-literal", U"Hoom tooi tieengs ", U"Hoom tooi tiếng ", engine);

    engine.applyOptions({{"literalWords", ""}});
    engine.reset();
    const auto before = typeKeys(engine, U"tooi");
    const auto undo = engine.processKey(st::KeyEvent::of(st::KeyKind::Escape));
    auto screen = before;
    screen.resize(screen.size() - static_cast<std::size_t>(undo.backspaces));
    screen += undo.text;
    checkTrue("auto/escape-restores", undo.handled && screen == U"tooi");

    engine.reset();
    (void)typeKeys(engine, U"tooi");
    engine.reset();  // new window/input field must never edit the old word
    const auto fresh = engine.processKey(st::KeyEvent::character_(U'a'));
    checkTrue("auto/reset-safe", fresh.backspaces == 0);

    auto chord = st::KeyEvent::character_(U'c');
    chord.ctrl = true;
    checkTrue("auto/shortcuts", !engine.processKey(chord).handled);
    check("auto/bounded-word", std::u32string(1024, U'a') + U" ",
          std::u32string(1024, U'a') + U" ", engine);
}

void testAutomaticProfiles()
{
    using st::AutoLanguage;
    const auto* legacy = st::automaticProfile("auto");
    const auto* bilingual = st::automaticProfile("auto-vi-en");
    checkTrue("profiles/three-language capability", legacy && legacy->includes(AutoLanguage::Vietnamese)
             && legacy->includes(AutoLanguage::English) && legacy->includes(AutoLanguage::German)
             && !legacy->includes(AutoLanguage::French) && legacy->badge == "AUTO");
    checkTrue("profiles/two-language capability", bilingual && bilingual->includes(AutoLanguage::Vietnamese)
             && bilingual->includes(AutoLanguage::English) && !bilingual->includes(AutoLanguage::German)
             && !bilingual->includes(AutoLanguage::Spanish) && bilingual->badge == "VI+EN");
    checkTrue("profiles/standalone IDs stay manual", !st::automaticProfile("fr") && !st::automaticProfile("es"));

    // Exercise the arbitration seam without adding a selectable pairwise mode.
    constexpr st::AutomaticProfile sample{"test-european", "Test", "TEST",
        AutoLanguage::English | AutoLanguage::French, st::AutoPolicy::European};
    st::AutoRuleEngine european(sample);
    check("profiles/enabled lexicon", U"Bonjour ca etudiant ", U"Bonjour ça étudiant ", european);
    check("profiles/disabled candidates", U"moechte heens manana ", U"moechte heens manana ", european);
    check("profiles/ties preserve raw", U"ou a du sur ", U"ou a du sur ", european);
    checkTrue("profiles/test fixture stays unregistered",
              !st::RuleEngineRegistry::instance().contains(sample.id));
}

void testGermanEnglish()
{
    auto& registry = st::RuleEngineRegistry::instance();
    auto engine = registry.create("auto-de-en");
    checkTrue("auto-de-en/identity", engine && engine->badge() == "DE+EN");
    if (!engine)
        return;
    check("auto-de-en/mixed", U"Ich moechte coffee. Die Strasse ist fuer today. ",
          U"Ich möchte coffee. Die Straße ist für today. ", *engine);
    check("auto-de-en/literal ss", U"Mein Wasser Kuss Masse Borussia ",
          U"Mein Wasser Kuss Masse Borussia ", *engine);
    check("auto-de-en/English words", U"The gross total caused a fuss. Coffee street address. ",
          U"The gross total caused a fuss. Coffee street address. ", *engine);
    check("auto-de-en/case", U"MOECHTE Fuer Strasse STRASSE ",
          U"MÖCHTE Für Straße STRASSE ", *engine);
    check("auto-de-en/disabled languages", U"heens nuawx ww etudiant manana ",
          U"heens nuawx ww etudiant manana ", *engine);
    check("German mode preserves French after strong cue", U"Le gouvernement russe. Une grosse pierre. ",
          U"Le gouvernement russe. Une grosse pierre. ", *engine);
    check("German mode returns to German", U"Une grosse pierre. Eine grosse Stadt. ",
          U"Une grosse pierre. Eine große Stadt. ", *engine);
    check("German mode ignores foreign cue after reset", U"Une. Grosse Stadt. ",
          U"Une. Große Stadt. ", *engine);
    check("auto-de-en/technical literals",
          U"strasse.cpp https://strasse.test/fuer moechte() strasse[0] fuer+shop@strasse.net moechte_count ",
          U"strasse.cpp https://strasse.test/fuer moechte() strasse[0] fuer+shop@strasse.net moechte_count ",
          *engine);
    check("auto-de-en/Unicode token", U"ñmoechte x\u0301strasse schon für ",
          U"ñmoechte x\u0301strasse schon für ", *engine);
    check("German independent umlaut and ss", U"Die Schuesse. Die Nuesse. Die Schloesser. ",
          U"Die Schüsse. Die Nüsse. Die Schlösser. ", *engine);
    check("German attested sharp s and umlaut", U"Viele Gruesse. Die Fuesse. ",
          U"Viele Grüße. Die Füße. ", *engine);
    check("German technical ss", U"Nuesse.csv Schuesse_1 ", U"Nuesse.csv Schuesse_1 ", *engine);
    check("German lowercase past forms", U"Das Wasser floss ruhig. Sie schoss ein Tor. ",
          U"Das Wasser floss ruhig. Sie schoss ein Tor. ", *engine);
    check("German lowercase participle", U"Er hat geschossen. Sie schossen. ",
          U"Er hat geschossen. Sie schossen. ", *engine);
    check("German distinct noun", U"Das Floss schwimmt. ", U"Das Floß schwimmt. ", *engine);
    check("German literal noun", U"Die Rasse. Die Rassen. ", U"Die Rasse. Die Rassen. ", *engine);
    check("German noun families with literal ss", U"Die Russen. Die Flossen. Die Geschosse. ",
          U"Die Russen. Die Flossen. Die Geschosse. ", *engine);
    check("German sharp s without competing family", U"Die Strassen. Der Fuss. ",
          U"Die Straßen. Der Fuß. ", *engine);
    check("German sharp s after a literal pair", U"Wir arbeiten ausschliesslich hier. Die Bundesstrasse. ",
          U"Wir arbeiten ausschließlich hier. Die Bundesstraße. ", *engine);
    check("German sharp s before a literal pair", U"Der Reissverschluss. Das Suesswasser. ",
          U"Der Reißverschluss. Das Süßwasser. ", *engine);
    check("German mixed pairs in a technical token", U"Die Bundesstrasse.txt ausschliesslich_2 ",
          U"Die Bundesstrasse.txt ausschliesslich_2 ", *engine);
    check("German multiple pairs remain literal without evidence", U"Die Wassermassen. Assessments. ",
          U"Die Wassermassen. Assessments. ", *engine);
    check("German mixed pairs respect uppercase", U"DIE BUNDESSTRASSE. AUSSCHLIESSLICH. ",
          U"DIE BUNDESSTRASSE. AUSSCHLIESSLICH. ", *engine);
    check("German mixed pairs respect internal capitals", U"Die BundesStrasse. ",
          U"Die BundesStrasse. ", *engine);
    check("German rare sharp s noun", U"Die Schotterstrasse. Die Fussballmannschaft. ",
          U"Die Schotterstraße. Die Fußballmannschaft. ", *engine);
    check("German rare sharp s needs German context", U"Open Schotterstrasse. Fussballmannschaft. ",
          U"Open Schotterstrasse. Fussballmannschaft. ", *engine);
    check("German rare sharp s needs a listed word", U"Die Musterbeispielstrasse. ",
          U"Die Musterbeispielstrasse. ", *engine);
    check("German rare sharp s protects case", U"Die fussballmannschaft. Die FussBallmannschaft. ",
          U"Die fussballmannschaft. Die FussBallmannschaft. ", *engine);
    check("German rare sharp s path", U"Die Fussballmannschaft.csv ", U"Die Fussballmannschaft.csv ", *engine);
    check("German compound linking s", U"Die Fruehlingsrolle. Die Ausstellungsraeume. ",
          U"Die Frühlingsrolle. Die Ausstellungsräume. ", *engine);
    check("German compound with less frequent second part", U"Die Kirchtuerme. Die Gartenabfaelle. ",
          U"Die Kirchtürme. Die Gartenabfälle. ", *engine);
    check("German compound with less frequent first part", U"Der Duenenpark. ",
          U"Der Dünenpark. ", *engine);
    check("German component guards", U"Open Duenenpark. Die DuenenPark. Der Duenenpark.exe ",
          U"Open Duenenpark. Die DuenenPark. Der Duenenpark.exe ", *engine);
    check("German incomplete components", U"Der Duenenxyz. Die Xyzabfaelle. ",
          U"Der Duenenxyz. Die Xyzabfaelle. ", *engine);
    check("German competing plain compound", U"Die Caesaraugusta. ",
          U"Die Caesaraugusta. ", *engine);
    check("German weak compound with ambiguous ss", U"Die Gefaesswaende. ",
          U"Die Gefaesswaende. ", *engine);
    check("German genitive compound", U"Des Geschaeftsfuehrers. ", U"Des Geschäftsführers. ", *engine);
    check("German inflected adjective", U"Die unverschaemte Frage. ", U"Die unverschämte Frage. ", *engine);
    check("German attested adjective stem", U"Das ist undurchfuehrbar. ", U"Das ist undurchführbar. ", *engine);
    check("German attested adjective endings", U"Die fuenfstellige Zahl. Ein baeuerliches Fest. ",
          U"Die fünfstellige Zahl. Ein bäuerliches Fest. ", *engine);
    check("German adjective needs context", U"fuenfstellige. Open undurchfuehrbar. ",
          U"fuenfstellige. Open undurchfuehrbar. ", *engine);
    check("German adjective protects capitals", U"Die Fuenfstellige. Die fuenfStellige. ",
          U"Die Fuenfstellige. Die fuenfStellige. ", *engine);
    check("German adjective protects identifiers", U"Die fuenfstellige.txt Die fuenfstellige_2 ",
          U"Die fuenfstellige.txt Die fuenfstellige_2 ", *engine);
    check("German adjective with a rare stem", U"Eine fuehlbare Verbesserung. ",
          U"Eine fühlbare Verbesserung. ", *engine);
    check("German adjective with a rare inflection", U"Die abfaelligen Worte. ",
          U"Die abfälligen Worte. ", *engine);
    check("German compound with a rare noun", U"Die Waermepumpentechnik. ",
          U"Die Wärmepumpentechnik. ", *engine);
    check("German whole noun with an attested inflection", U"Die Lueftungstechnik. ",
          U"Die Lüftungstechnik. ", *engine);
    check("German noun needs case and context", U"Die lueftungstechnik. Die LueftungsTechnik. Open Lueftungstechnik. ",
          U"Die lueftungstechnik. Die LueftungsTechnik. Open Lueftungstechnik. ", *engine);
    check("German noun cannot serve as a prefix", U"Die Lueftungstechnikmarkt. ",
          U"Die Lueftungstechnikmarkt. ", *engine);
    check("German whole noun in a file name", U"Die Lueftungstechnik.pdf ",
          U"Die Lueftungstechnik.pdf ", *engine);
    check("German connector alone cannot authorize a rare noun", U"Es war in Lueftungstechnik. ",
          U"Es war in Lueftungstechnik. ", *engine);
    check("German rare stem limits", U"Open fuehlbare. Die Waermepumpenxyzz. Die WaermepumpenTechnik. ",
          U"Open fuehlbare. Die Waermepumpenxyzz. Die WaermepumpenTechnik. ", *engine);
    check("German rare form stays literal in a path", U"Die Waermepumpentechnik.pdf ",
          U"Die Waermepumpentechnik.pdf ", *engine);
    check("German infrequent umlauts", U"Mein Lebensgefaehrte. Ich veraendere mich. ",
          U"Mein Lebensgefährte. Ich verändere mich. ", *engine);
    check("German infrequent noun", U"Die Pensionaere warten. ", U"Die Pensionäre warten. ", *engine);
    check("German short connector and uncommon word", U"Es war in ueberfuellten Hallen. ",
          U"Es war in überfüllten Hallen. ", *engine);
    check("German connector preserves English and names", U"Es war in gross numbers. Es war in Mueller. ",
          U"Es war in gross numbers. Es war in Mueller. ", *engine);
    check("German connector cannot chain", U"Es war in in ueberfuellten Hallen. ",
          U"Es war in in ueberfuellten Hallen. ", *engine);
    check("German connector needs previous German", U"Read in ueberfuellten files. ",
          U"Read in ueberfuellten files. ", *engine);
    typeKeys(*engine, U"Es war in ");
    engine->reset();
    checkTrue("German connector ends on reset", typeKeys(*engine, U"ueberfuellten ") == U"ueberfuellten ");
    check("German supplemental guards", U"Open Pensionaere. Die Pensionaere.pdf Die PensiOnaere. ",
          U"Open Pensionaere. Die Pensionaere.pdf Die PensiOnaere. ", *engine);
    typeKeys(*engine, U"Die ");
    engine->reset();
    checkTrue("German supplemental focus reset", typeKeys(*engine, U"Pensionaere ") == U"Pensionaere ");
    check("German derived spellings need context", U"Open Fruehlingsrolle. Die Ausstellungsraeume.jpg ",
          U"Open Fruehlingsrolle. Die Ausstellungsraeume.jpg ", *engine);
    check("German mixed case stays literal", U"Die FruehlingsRolle. ", U"Die FruehlingsRolle. ", *engine);
    check("German compound needs both parts", U"Die Fruehlingsxyz. Die Xyzsraeume. ",
          U"Die Fruehlingsxyz. Die Xyzsraeume. ", *engine);
    check("German family with dative plural", U"Das Anlegemanoever. Mit den Anlegemanoevern. ",
          U"Das Anlegemanöver. Mit den Anlegemanövern. ", *engine);
    check("German family needs capitalization and context", U"Open Anlegemanoever. Das anlegemanoever. ",
          U"Open Anlegemanoever. Das anlegemanoever. ", *engine);
    check("German family requires an attested ending", U"Das Anlegemanoeveren. ",
          U"Das Anlegemanoeveren. ", *engine);
    check("German names can preserve ASCII digraphs", U"Frau Irmgard Schwaetzer. ",
          U"Frau Irmgard Schwaetzer. ", *engine);
    check("German noun family needs one separator", U"Das  Anlegemanoever. ",
          U"Das  Anlegemanoever. ", *engine);
    engine->applyOptions({{"literalWords", "Anlegemanoever"}});
    check("German noun family literal", U"Das Anlegemanoever. ", U"Das Anlegemanoever. ", *engine);
    engine->applyOptions({{"literalWords", "Fruehlingsrolle"}});
    check("German compound literal preference", U"Die Fruehlingsrolle. ", U"Die Fruehlingsrolle. ", *engine);
    engine->applyOptions({{"literalWords", "pensionaere"}});
    check("German supplement respects personal literals", U"Die Pensionaere ", U"Die Pensionaere ", *engine);
    engine->applyOptions({{"literalWords", "Fussballmannschaft"}});
    check("German rare sharp s literal", U"Die Fussballmannschaft. ", U"Die Fussballmannschaft. ", *engine);
    engine->applyOptions({{"literalWords", "fuenfstellige"}});
    check("German adjective literal", U"Die fuenfstellige ", U"Die fuenfstellige ", *engine);
    engine->applyOptions({{"literalWords", "Bundesstrasse"}});
    check("German mixed pairs respect personal literals", U"Die Bundesstrasse. ", U"Die Bundesstrasse. ", *engine);
    engine->applyOptions({{"sharpS", "false"}, {"literalWords", ""}});
    check("German rare sharp s disabled", U"Die Fussballmannschaft. ", U"Die Fussballmannschaft. ", *engine);
    check("German mixed pairs respect disabled sharp s", U"Der Reissverschluss. Die Bundesstrasse. ",
          U"Der Reissverschluss. Die Bundesstrasse. ", *engine);
    engine->applyOptions({{"sharpS", "true"}});
    engine->applyOptions({});
    engine->applyOptions({{"umlauts", "false"}});
    check("German supplement respects options", U"Die Pensionaere. ", U"Die Pensionaere. ", *engine);
    check("German derived umlaut disabled", U"Die Fruehlingsrolle. ", U"Die Fruehlingsrolle. ", *engine);
    check("German whole noun umlaut disabled", U"Die Lueftungstechnik. ", U"Die Lueftungstechnik. ", *engine);
    check("German family umlaut disabled", U"Das Anlegemanoever. ", U"Das Anlegemanoever. ", *engine);
    check("German disabled umlaut", U"Die Schuesse. ", U"Die Schuesse. ", *engine);
    check("German adjective umlaut disabled", U"Die fuenfstellige ", U"Die fuenfstellige ", *engine);
    engine->applyOptions({{"umlauts", "true"}});
    engine->applyOptions({{"literalWords", "Strasse"}, {"method", "vni"}});
    check("auto-de-en/personal literals", U"Die Strasse. fuer ",
          U"Die Strasse. für ", *engine);
    engine->applyOptions({});

    st::CompositionSession composition(std::move(engine));
    for (const auto letter : std::u32string_view(U"Die"))
        (void)composition.processKey(st::KeyEvent::character_(letter));
    (void)composition.processKey(st::KeyEvent::of(st::KeyKind::Space));
    for (const auto letter : std::u32string_view(U"Pensionaere"))
        (void)composition.processKey(st::KeyEvent::character_(letter));
    (void)composition.processKey(st::KeyEvent::of(st::KeyKind::Escape));
    const auto recovered = composition.processKey(st::KeyEvent::of(st::KeyKind::Space));
    checkTrue("Escape restores a German supplemental word", recovered.commit && recovered.text == U"Pensionaere ");
    composition.reset();
    for (const auto letter : std::u32string_view(U"Die"))
        (void)composition.processKey(st::KeyEvent::character_(letter));
    (void)composition.processKey(st::KeyEvent::of(st::KeyKind::Space));
    for (const auto letter : std::u32string_view(U"Lueftungstechnik"))
        (void)composition.processKey(st::KeyEvent::character_(letter));
    checkTrue("Escape restores a German whole noun",
              composition.processKey(st::KeyEvent::of(st::KeyKind::Escape)).text == U"Lueftungstechnik");
    composition.reset();
    for (const auto letter : std::u32string_view(U"Die Bundesstrasse"))
        (void)composition.processKey(letter == U' ' ? st::KeyEvent::of(st::KeyKind::Space)
                                                    : st::KeyEvent::character_(letter));
    checkTrue("Escape restores both German digraphs",
              composition.processKey(st::KeyEvent::of(st::KeyKind::Escape)).text == U"Bundesstrasse");
    composition.reset();
    for (const auto letter : std::u32string_view(U"Die Fussballmannschaft"))
        (void)composition.processKey(letter == U' ' ? st::KeyEvent::of(st::KeyKind::Space)
                                                    : st::KeyEvent::character_(letter));
    checkTrue("Escape restores rare German noun",
              composition.processKey(st::KeyEvent::of(st::KeyKind::Escape)).text == U"Fussballmannschaft");
    composition.reset();
    for (const auto letter : std::u32string_view(U"Die fuenfstellige"))
        (void)composition.processKey(letter == U' ' ? st::KeyEvent::of(st::KeyKind::Space)
                                                    : st::KeyEvent::character_(letter));
    checkTrue("Escape restores German adjective",
              composition.processKey(st::KeyEvent::of(st::KeyKind::Escape)).text == U"fuenfstellige");
    composition.reset();
    for (const auto letter : std::u32string_view(U"fuer"))
        (void)composition.processKey(st::KeyEvent::character_(letter));
    auto altGr = st::KeyEvent::character_(U'@');
    altGr.altGr = true;
    const auto address = composition.processKey(altGr);
    checkTrue("auto-de-en/AltGr protects native address prefix",
              address.commit && !address.handled && address.text == U"fuer");
    std::u32string visible;
    for (const auto letter : std::u32string_view(U"fuer")) {
        const auto result = composition.processKey(st::KeyEvent::character_(letter));
        if (result.commit)
            visible += result.text;
    }
    visible += composition.processKey(st::KeyEvent::of(st::KeyKind::Space)).text;
    checkTrue("auto-de-en/AltGr protects native address suffix", visible == U"fuer ");
    for (const auto letter : std::u32string_view(U"heens"))
        (void)composition.processKey(st::KeyEvent::character_(letter));
    auto force = st::KeyEvent::character_(U'v');
    force.ctrl = force.alt = true;
    const auto forced = composition.processKey(force);
    checkTrue("auto-de-en/force VI disabled",
              forced.commit && !forced.handled && forced.text == U"heens" && !composition.vietnameseOverride());
    for (const auto letter : std::u32string_view(U"fuer"))
        (void)composition.processKey(st::KeyEvent::character_(letter));
    auto shiftedEscape = st::KeyEvent::of(st::KeyKind::Escape);
    shiftedEscape.shift = true;
    const auto forwarded = composition.processKey(shiftedEscape);
    checkTrue("auto-de-en/Shift+Escape forwarded",
              forwarded.commit && !forwarded.handled && forwarded.text == U"für");
}

void testCombinedProfiles()
{
    using st::AutoLanguage;
    auto& registry = st::RuleEngineRegistry::instance();
    const auto* european = st::automaticProfile("auto-european");
    const auto* experimental = st::automaticProfile("auto-multilingual");
    const auto listed = registry.descriptors();
    checkTrue("combined/European advertised", european && !european->includes(AutoLanguage::Vietnamese)
              && std::any_of(listed.begin(), listed.end(), [](const auto& profile) {
                  return profile.id == "auto-european";
              }));
    checkTrue("combined/all-five hidden", experimental && experimental->experimental
              && experimental->includes(AutoLanguage::Vietnamese)
              && std::none_of(listed.begin(), listed.end(), [](const auto& profile) {
                  return profile.id == "auto-multilingual";
              }));
    auto spanish = registry.create("auto-es-en");
    auto western = registry.create("auto-european");
    check("European shared article", U"La orquidea. Un abecedaire. ",
          U"La orquídea. Un abécédaire. ", *western);
    check("European shared article conflict", U"La decision ", U"La decision ", *western);
    check("European names after German words", U"Der Autor war Peres. Die Familie von Rios. ",
          U"Der Autor war Peres. Die Familie von Rios. ", *western);
    check("European German after article", U"Die Raeder. Der Koerner. ",
          U"Die Räder. Der Körner. ", *western);
    check("European mixed sharp s", U"Die Bundesstrasse. Wir koennen ausschliessen. ",
          U"Die Bundesstraße. Wir können ausschließen. ", *western);
    check("European rare German nouns", U"Die Fussballmannschaft. Die Durchgangsstrasse. ",
          U"Die Fußballmannschaft. Die Durchgangsstraße. ", *western);
    check("European names after French or Spanish", U"Le livre de Raeder. Pedro y Koerner. ",
          U"Le livre de Raeder. Pedro y Koerner. ", *western);
    check("German pair avoids accents in foreign names", U"Pierre et Koerner. Libro de Raeder. ",
          U"Pierre et Koerner. Libro de Raeder. ", *registry.create("auto-de-en"));
    check("German pair preserves sharp S after a foreign cue", U"tres Strasse ",
          U"tres Straße ", *registry.create("auto-de-en"));
    check("Spanish mode protects a German name", U"Die Familie von Rios. ",
          U"Die Familie von Rios. ", *spanish);
    check("European German noun before a language change", U"Die Periode. Les Peres. El Rios. ",
          U"Die Periode. Les Pères. El Ríos. ", *western);
    check("European loanword with competing German spelling", U"Im Departement. Der Fluss Rhone. ",
          U"Im Département. Der Fluss Rhône. ", *western);
    check("European weak prior language", U"Eine intime Atmosphaere. Mercure Saarbruecken. ",
          U"Eine intime Atmosphäre. Mercure Saarbrücken. ", *western);
    check("European name protection respects case and explicit accents", U"Von rios. Von Ríos. ",
          U"Von ríos. Von Ríos. ", *western);
    typeKeys(*western, U"Von ");
    western->reset();
    check("European name cue ends on reset", U"Rios. ", U"Ríos. ", *western);
    check("European context carries over article", U"Voici la decision. Tomamos la decision. ",
          U"Voici la décision. Tomamos la decisión. ", *western);
    check("European preserve French homograph", U"Il faut tuer le temps. ",
          U"Il faut tuer le temps. ", *western);
    check("European German noun", U"Eine Tuer aus Holz. ", U"Eine Tür aus Holz. ", *western);
    check("European German compound", U"Die Fruehlingsrolle. ", U"Die Frühlingsrolle. ", *western);
    check("European German whole noun", U"Die Muellverbrennungsanlagen. ",
          U"Die Müllverbrennungsanlagen. ", *western);
    check("European German adjective with a rare stem", U"Die einsatzfaehige Gruppe. ",
          U"Die einsatzfähige Gruppe. ", *western);
    check("European German inflected stem", U"Die feinfühlige Person. Die feinfuehligen Kinder. ",
          U"Die feinfühlige Person. Die feinfühligen Kinder. ", *western);
    check("European German noun with a rare component", U"Die Luftwaermepumpen. ",
          U"Die Luftwärmepumpen. ", *western);
    check("European German family with two umlauts", U"Das Abhoergeraet. Die Abhoergeraete. ",
          U"Das Abhörgerät. Die Abhörgeräte. ", *western);
    check("European German family avoids filenames and mixed case", U"Die Abhoergeraete.csv Das AbhoerGeraet. ",
          U"Die Abhoergeraete.csv Das AbhoerGeraet. ", *western);
    check("European rare stem outside German", U"Read Waermepumpentechnik. Les Luftwaermepumpen. ",
          U"Read Waermepumpentechnik. Les Luftwaermepumpen. ", *western);
    check("European German component evidence", U"Der Duenenpark. Die Gartenabfaelle. ",
          U"Der Dünenpark. Die Gartenabfälle. ", *western);
    check("European compound after English", U"Open Gartenabfaelle. ",
          U"Open Gartenabfaelle. ", *western);
    check("European German genitive after a shared article", U"Die Wahl des Kapitaens. ",
          U"Die Wahl des Kapitäns. ", *western);
    check("European German connector respects technical tokens", U"Die Wahl des Kapitaens.txt ",
          U"Die Wahl des Kapitaens.txt ", *western);
    check("European French plural after a shared article", U"Des decorations. Des decisions. ",
          U"Des décorations. Des décisions. ", *western);
    check("European French singular and extra space", U"Des decoration. Des  decorations. ",
          U"Des decoration. Des  decorations. ", *western);
    check("European competing article after German or English", U"Die Wahl des decisions. Open des decisions. ",
          U"Die Wahl des decisions. Open des decisions. ", *western);
    check("European shared article and technical tokens", U"Des decisions.pdf DES decisions. ",
          U"Des decisions.pdf DES decisions. ", *western);
    check("European name before English verbs", U"Des defends his work. Des pretends to read. ",
          U"Des defends his work. Des pretends to read. ", *western);
    check("European English verbs with noun endings", U"Des petitions the board. Des complements the team. ",
          U"Des petitions the board. Des complements the team. ", *western);
    check("European French plural with a rare singular", U"Des repercussions. Des differences. ",
          U"Des répercussions. Des différences. ", *western);
    western->applyOptions({{"literalWords", "des"}});
    check("European literal article does not supply plural context", U"Des decisions. ", U"Des decisions. ", *western);
    western->applyOptions({});
    typeKeys(*western, U"Des ");
    western->reset();
    checkTrue("European plural context ends on reset", typeKeys(*western, U"decisions ") == U"decisions ");
    check("European German adjective", U"Die hintergruendige Frage. ", U"Die hintergründige Frage. ", *western);
    check("European German adjective after a switch", U"Les hintergruendige. El fuenfstellige. ",
          U"Les hintergruendige. El fuenfstellige. ", *western);
    check("European German connector does not force sharp S", U"Es war in gross numbers. ",
          U"Es war in gross numbers. ", *western);
    check("European German context supplement", U"Die Pensionaere. Das ist unpersoenlich. ",
          U"Die Pensionäre. Das ist unpersönlich. ", *western);
    check("European supplement needs German context", U"Voici Pensionaere. Los Pensionaere. ",
          U"Voici Pensionaere. Los Pensionaere. ", *western);
    check("European German casing", U"Es floss. Ein Floss. ", U"Es floss. Ein Floß. ", *western);
    check("European context across cognates", U"El plan de la region. Une radio de la region. ",
          U"El plan de la región. Une radio de la région. ", *western);
    check("European shared adjective", U"Esta simple decision. Cette simple decision. ",
          U"Esta simple decisión. Cette simple décision. ", *western);
    check("European neutral and switched context", U"Un plan de la region. El plan is our final decision. ",
          U"Un plan de la region. El plan is our final decision. ", *western);
    check("European sentence resets evidence", U"El plan. La region. ", U"El plan. La region. ", *western);
    check("European Spanish location and noun stress", U"En la region. En la decision. En la version. ",
          U"En la región. En la decisión. En la versión. ", *western);
    check("European French noun stress and plain ending", U"Dans la region. Dans la decision. Dans la version. ",
          U"Dans la région. Dans la décision. Dans la version. ", *western);
    check("European article cannot carry across separators", U"En. La region. En  la decision. En la  version. ",
          U"En. La region. En  la decision. En la  version. ", *western);
    check("European Spanish location protects names and files", U"En la Region. En la version.txt En la decision_id ",
          U"En la Region. En la version.txt En la decision_id ", *western);
    check("European shared article alone cannot decide", U"La region. De la decision. En la reunion. ",
          U"La region. De la decision. En la reunion. ", *western);
    check("European explicit French context survives shared words", U"Nous en la region. ",
          U"Nous en la région. ", *western);
    western->applyOptions({{"literalWords", "decision"}});
    check("European location respects literal spelling", U"En la decision. ", U"En la decision. ", *western);
    western->applyOptions({});
    typeKeys(*western, U"En la ");
    western->reset();
    checkTrue("European location ends on focus reset", typeKeys(*western, U"region ") == U"region ");
    check("European Spanish nouns stay literal", U"La serie. Una serie. El general. ",
          U"La serie. Una serie. El general. ", *western);
    check("European French and Spanish nouns", U"Une serie. Una serie. Une version. ",
          U"Une série. Una serie. Une version. ", *western);
    check("auto-es-en/option argument and following prose",
          U"grep --pattern  manana manana ", U"grep --pattern  manana mañana ", *spanish);
    check("auto-es-en/attached option value has no spillover",
          U"grep --pattern=manana manana ", U"grep --pattern=manana mañana ", *spanish);
    typeKeys(*spanish, U"grep -n ");
    spanish->reset();
    checkTrue("auto-es-en/focus reset drops option context", typeKeys(*spanish, U"manana ") == U"mañana ");
    auto french = registry.create("auto-fr-en");
    check("French pair protects Spanish through a preposition and article",
          U"Ciudad de la region. Ubicado en la region. ", U"Ciudad de la region. Ubicado en la region. ", *french);
    check("Spanish pair protects French through a preposition and article",
          U"Maison de la region. Ouverture de la television. ",
          U"Maison de la region. Ouverture de la television. ", *spanish);
    check("French pair still recognizes French after shared connectors",
          U"Maison de la region. ", U"Maison de la région. ", *french);
    check("Spanish pair still recognizes Spanish after shared connectors",
          U"Ciudad de la region. ", U"Ciudad de la región. ", *spanish);
    check("French pair connector cue ends after the article",
          U"Ciudad de la la region. Ciudad de  la region. Ciudad de la  region. ",
          U"Ciudad de la la région. Ciudad de  la région. Ciudad de la  région. ", *french);
    check("French pair connector needs a nearby word", U"Ciudad  de la region. Ciudad. De la region. ",
          U"Ciudad  de la région. Ciudad. De la région. ", *french);
    check("French pair allows an unrelated switch", U"Ciudad de la securite. ",
          U"Ciudad de la sécurité. ", *french);
    check("Spanish pair protects explicit accents", U"Maison de la région. ",
          U"Maison de la région. ", *spanish);
    typeKeys(*french, U"Ciudad de ");
    french->reset();
    check("Connector protection ends on reset", U"la region. ", U"la région. ", *french);
    check("French mode keeps German quantifier", U"Wenn alle gehen. Nur alles zusammen. ",
          U"Wenn alle gehen. Nur alles zusammen. ", *french);
    check("French mode recognizes German digraph context", U"Fuer alle. Ueber fast alles. ",
          U"Fuer alle. Ueber fast alles. ", *french);
    check("French mode keeps German precomposed context", U"Für alle. Über fast alles. ",
          U"Für alle. Über fast alles. ", *french);
    check("French mode leaves German verb alone", U"Ich moechte alles sehen. ",
          U"Ich moechte alles sehen. ", *french);
    check("German digraph cannot select German", U"Fuer schoene Haeuser. ",
          U"Fuer schoene Haeuser. ", *french);
    check("French continues after a German cue", U"Fuer securite. Fuer. Idee fixe. ",
          U"Fuer sécurité. Fuer. Idée fixe. ", *french);
    check("French mode keeps German adjective", U"Eine geniale Idee. ", U"Eine geniale Idee. ", *french);
    check("German adjective cue expires at sentence end", U"Eine geniale Idee. Idee fixe. ",
          U"Eine geniale Idee. Idée fixe. ", *french);
    typeKeys(*french, U"Eine geniale ");
    french->reset();
    checkTrue("German adjective cue clears on focus", typeKeys(*french, U"Idee ") == U"Idée ");
    check("French mode resumes French", U"Wenn alle gehen. Il est alle au parc. ",
          U"Wenn alle gehen. Il est allé au parc. ", *french);
    check("auto-fr-en/keeps context across opening guillemet",
          U"Le texte contient « DEPART ». ", U"Le texte contient « DÉPART ». ", *french);
    check("auto-fr-en/ambiguous cross-language spelling",
          U"La reunion es el jueves. ", U"La reunion es el jueves. ", *french);
    check("auto-es-en/ambiguous cross-language spelling",
          U"La reunion a lieu jeudi. ", U"La reunion a lieu jeudi. ", *spanish);
    check("French mode leaves Spanish context alone", U"Una reflexion. Los comites. ",
          U"Una reflexion. Los comites. ", *french);
    check("Spanish mode leaves French context alone", U"Une reflexion. Il sera ici. ",
          U"Une reflexion. Il sera ici. ", *spanish);
    check("Spanish verb outside French and English", U"Trabajan tres personas. Juegan tres partidos. ",
          U"Trabajan tres personas. Juegan tres partidos. ", *french);
    check("French verb outside Spanish and English", U"Ils ecrivent afin de comprendre. ",
          U"Ils ecrivent afin de comprendre. ", *spanish);
    check("Spanish evidence cannot force a spelling", U"Viajan securite. ",
          U"Viajan sécurité. ", *french);
    check("French evidence cannot force a spelling", U"Cherchent cancion. ",
          U"Cherchent canción. ", *spanish);
    check("Spanish verb cue ends at punctuation", U"Trabajan. Tres bien. ",
          U"Trabajan. Très bien. ", *french);
    check("Spanish mode accepts capitalized switch", U"Cherchent Sera posible. ",
          U"Cherchent Será posible. ", *spanish);
    check("French mode after a file", U"Trabajan.csv tres bien. ",
          U"Trabajan.csv très bien. ", *french);
    typeKeys(*french, U"Juegan ");
    french->reset();
    checkTrue("Reset forgets a distinctive verb", typeKeys(*french, U"tres ") == U"très ");
    check("Spanish connector in French mode", U"Pero en general. Mas de tres. ",
          U"Pero en general. Mas de tres. ", *french);
    check("French connector in Spanish mode", U"Et la region. Par la television. ",
          U"Et la region. Par la television. ", *spanish);
    check("Spanish switch with clear evidence", U"Et la seccion. Par la cancion. ",
          U"Et la sección. Par la canción. ", *spanish);
    check("French switch with clear evidence", U"Pero en securite. Mas de sante. ",
          U"Pero en sécurité. Mas de santé. ", *french);
    check("Spanish noun after a shared article", U"Busca un precedente. ",
          U"Busca un precedente. ", *french);
    check("French noun after a shared article", U"Elle cherche un indice. ",
          U"Elle cherche un indice. ", *spanish);
    check("Switch after a shared article", U"Avec un nino. ", U"Avec un niño. ", *spanish);
    check("German adverb in French mode", U"Jetzt sind fast alle da. ",
          U"Jetzt sind fast alle da. ", *french);
    check("German pronoun in Spanish mode", U"Ob es daran liegt. ",
          U"Ob es daran liegt. ", *spanish);
    check("Switch after German adverb", U"Jetzt fast securite. ",
          U"Jetzt fast sécurité. ", *french);
    typeKeys(*french, U"Sind fast ");
    french->reset();
    checkTrue("Reset forgets a German connector", typeKeys(*french, U"alle ") == U"allé ");
    check("Repeated connector cannot extend phrase", U"Pero en la general. ",
          U"Pero en la général. ", *french);
    check("Foreign phrase ends at punctuation", U"Dans la reflexion. Dans la. Reflexion. ",
          U"Dans la reflexion. Dans la. Reflexión. ", *spanish);
    check("Foreign connector expires after one word", U"Dans la zone una region. ",
          U"Dans la zone una región. ", *spanish);
    typeKeys(*spanish, U"Dans la ");
    spanish->reset();
    checkTrue("Reset forgets a disabled phrase", typeKeys(*spanish, U"reflexion ") == U"reflexión ");
    check("French mode resumes after switching", U"Una reflexion. Une reflexion. ",
          U"Una reflexion. Une réflexion. ", *french);
    check("Spanish mode resumes after switching", U"Une reflexion. Una reflexion. ",
          U"Une reflexion. Una reflexión. ", *spanish);
    typeKeys(*french, U"Una ");
    french->reset();
    checkTrue("French focus reset drops foreign evidence", typeKeys(*french, U"reflexion ") == U"réflexion ");
    check("French present and participle", U"Elle recupere tout. Nous avons recupere tout. ",
          U"Elle récupère tout. Nous avons récupéré tout. ", *french);
    check("French reversed frequency order", U"Il prepare le repas. Ils ont prepare le repas. ",
          U"Il prépare le repas. Ils ont préparé le repas. ", *french);
    check("French auxiliary after subject", U"Elle a achete du pain. Elle achete du pain. ",
          U"Elle a acheté du pain. Elle achète du pain. ", *french);
    check("French preserves English article", U"Please send a resume today. ",
          U"Please send a resume today. ", *french);
    check("French punctuation ends grammar", U"Nous avons. prepare ", U"Nous avons. prepare ", *french);
    typeKeys(*french, U"Ils ont ");
    french->reset();
    checkTrue("French focus ends grammar", typeKeys(*french, U"prepare ") == U"prepare ");
    check("Spanish noun and verb", U"El calculo es simple. Yo calculo el total. ",
          U"El cálculo es simple. Yo calculo el total. ", *spanish);
    check("Spanish tense ambiguity", U"El termino es nuevo. Yo termino pronto. ",
          U"El término es nuevo. Yo termino pronto. ", *spanish);
    check("Spanish valid raw noun", U"El estudio sigue abierto. ", U"El estudio sigue abierto. ", *spanish);
    check("French location after a verb", U"Elle est a Brest. Nous sommes a bord. ",
          U"Elle est à Brest. Nous sommes à bord. ", *french);
    check("European French preposition", U"Ils sont a table. Il est a Nice. ",
          U"Ils sont à table. Il est à Nice. ", *western);
    check("French preposition after a passive", U"Le port est situe a Brest. ",
          U"Le port est situé à Brest. ", *french);
    check("European preposition after a participle", U"Il est arrive a Paris. ",
          U"Il est arrivé à Paris. ", *western);
    check("French irregular participle after etre", U"Il est ne a Lyon. Ils sont nes a Lille. ",
          U"Il est né à Lyon. Ils sont nés à Lille. ", *french);
    check("French first person agreement", U"Je suis ne a Metz. Nous sommes nes a Lyon. ",
          U"Je suis né à Metz. Nous sommes nés à Lyon. ", *western);
    check("European birth participle agreement", U"Il est ne a Paris. Elle est nee a Brest. Elles sont nees a Lyon. ",
          U"Il est né à Paris. Elle est née à Brest. Elles sont nées à Lyon. ", *western);
    check("French negation and initials", U"Il ne parle pas. La route est NE. Il est ne.js ",
          U"Il ne parle pas. La route est NE. Il est ne.js ", *western);
    check("French participle requires adjacent auxiliary", U"Il est  ne. Elle est « ne ». Le mot est. ne ",
          U"Il est  ne. Elle est « ne ». Le mot est. ne ", *french);
    check("French participle agrees in number", U"Ils sont ne. Il est nes. ",
          U"Ils sont ne. Il est nes. ", *western);
    check("Spanish copula after a subject", U"Ella esta bien. Usted esta aqui. ",
          U"Ella está bien. Usted está aquí. ", *spanish);
    check("Spanish conditional after a pronoun", U"Ella seria feliz. Usted no seria capaz. ",
          U"Ella sería feliz. Usted no sería capaz. ", *spanish);
    check("European conditional and comparison", U"Ella seria mas feliz. Él no seria mas rico. ",
          U"Ella sería más feliz. Él no sería más rico. ", *western);
    check("Spanish plain adjective and technical tokens", U"Ella es seria. Una novela seria. Ella seria.js ",
          U"Ella es seria. Una novela seria. Ella seria.js ", *western);
    check("Conditional needs an adjacent subject", U"Ella  seria. Ella. seria. Ella Seria. ",
          U"Ella  seria. Ella. seria. Ella Seria. ", *spanish);
    check("Spanish location after estar", U"Estoy aqui. Estamos ahi. Están alli. Está alla. ",
          U"Estoy aquí. Estamos ahí. Están allí. Está allá. ", *western);
    check("Spanish location after punctuation", U"Estoy. aqui. Estamos aqui.org ",
          U"Estoy. aqui. Estamos aqui.org ", *spanish);
    check("European Spanish progressive", U"Lo que se esta haciendo. Donde se esta bien. ",
          U"Lo que se está haciendo. Donde se está bien. ", *western);
    check("European relative after shared article", U"La que se esta formando. ",
          U"La que se está formando. ", *western);
    check("Spanish demonstrative after a relative", U"Que esta casa. Donde esta casa. No se esta palabra. ",
          U"Que esta casa. Donde esta casa. No se esta palabra. ", *spanish);
    check("Spanish copula needs adjacent words", U"Ella  esta. Que se  esta. Que  se esta. ",
          U"Ella  esta. Que se  esta. Que  se esta. ", *western);
    check("Spanish longer words and paths", U"Ella estaba bien. Usted esta.txt ",
          U"Ella estaba bien. Usted esta.txt ", *spanish);
    check("French participle in Spanish mode", U"Il est ne. ", U"Il est ne. ", *spanish);
    check("Spanish copula in French mode", U"Ella esta bien. ", U"Ella esta bien. ", *french);
    western->applyOptions({{"literalWords", "ne,esta,aqui"}});
    check("Personal literals override short verbs", U"Il est ne. Ella esta bien. Estoy aqui. ",
          U"Il est ne. Ella esta bien. Estoy aqui. ", *western);
    western->applyOptions({{"literalWords", ""}});
    typeKeys(*western, U"Que se ");
    western->reset();
    check("Reset drops a relative clause", U"esta casa. ", U"esta casa. ", *western);
    check("French noun before avoir", U"La marche a lieu ici. Le comite a vote. ",
          U"La marche a lieu ici. Le comité a voté. ", *french);
    check("French participle followed by technical text", U"Il est arrive a.txt ",
          U"Il est arrivé a.txt ", *french);
    check("French short participle and direct accents", U"Elle a joue. Le marché a fermé. ",
          U"Elle a joué. Le marché a fermé. ", *western);
    check("English article and short homographs", U"Cast a vote. Pick a rate. Hold a pose. ",
          U"Cast a vote. Pick a rate. Hold a pose. ", *western);
    check("French short participle literal suffix", U"Il a vote.md ",
          U"Il a vote.md ", *french);
    check("French participle cue expires", U"Il est arrive. A vote. ",
          U"Il est arrivé. A vote. ", *french);
    check("French auxiliary and English article", U"Il a fini. Buy a ticket. EST a ",
          U"Il a fini. Buy a ticket. EST a ", *french);
    check("French location technical forms", U"Elle est a.py Il est a@b.fr ",
          U"Elle est a.py Il est a@b.fr ", *french);
    check("French preposition after an infinitive", U"Il faut penser a tout. ",
          U"Il faut penser à tout. ", *french);
    check("European French plural verb", U"Ils arrivent a temps. ",
          U"Ils arrivent à temps. ", *western);
    check("French singular verb before a preposition", U"Il arrive a temps. Elle pense a lui. ",
          U"Il arrive à temps. Elle pense à lui. ", *french);
    check("French present participles", U"En pensant a vous. Un projet visant a aider. ",
          U"En pensant à vous. Un projet visant à aider. ", *french);
    check("European French participle and infinitive", U"Une maison appartenant a Paul. Il faut revenir a pied. ",
          U"Une maison appartenant à Paul. Il faut revenir à pied. ", *western);
    check("French infinitive with restored stem", U"Il faut repondre a la lettre. ",
          U"Il faut répondre à la lettre. ", *french);
    check("French noun and English switch", U"Le participant a fini. The servant a. Le soir a. ",
          U"Le participant a fini. The servant a. Le soir a. ", *western);
    check("French participle boundaries", U"En pensant  a. En pensant a.pdf ",
          U"En pensant  a. En pensant a.pdf ", *french);
    check("French attributive adjective before avoir", U"Ce fauteuil roulant a servi. ",
          U"Ce fauteuil roulant a servi. ", *french);
    check("French derived adverb", U"Il parle directement a Paul. ",
          U"Il parle directement à Paul. ", *french);
    check("European accented adverb", U"Il pense egalement a lui. ",
          U"Il pense également à lui. ", *western);
    check("French noun ending like an adverb", U"Le gouvernement a fini. ",
          U"Le gouvernement a fini. ", *western);
    check("French adverb in disabled mode", U"Il parle directement a Paul. ",
          U"Il parle directement a Paul. ", *spanish);
    (void)typeKeys(*western, U"Il pense directement ");
    western->reset();
    checkTrue("Reset drops a French adverb", typeKeys(*western, U"a ") == U"a ");
    check("European French singular verb", U"Elle commence a lire. ",
          U"Elle commence à lire. ", *western);
    check("French negation after a finite verb", U"Elle arrive pas a temps. Il est pas a Paris. ",
          U"Elle arrive pas à temps. Il est pas à Paris. ", *french);
    check("French third person stem changes", U"Elle revient a pied. Il tient a lire. Il parvient a finir. ",
          U"Elle revient à pied. Il tient à lire. Il parvient à finir. ", *french);
    check("European French second group verbs", U"Le chemin aboutit a la mer. Il finit a midi. ",
          U"Le chemin aboutit à la mer. Il finit à midi. ", *western);
    check("French stem changes across negation", U"Elle ne revient pas a pied. Il ne tient pas a lire. ",
          U"Elle ne revient pas à pied. Il ne tient pas à lire. ", *western);
    check("French noun, boundary and file guards", U"Le produit a disparu. Elle revient  a. Il tient a.txt ",
          U"Le produit a disparu. Elle revient  a. Il tient a.txt ", *french);
    check("Disabled verb families", U"Ella seria feliz. ", U"Ella seria feliz. ", *french);
    check("Disabled French prepositions", U"Il tient a lire. ", U"Il tient a lire. ", *spanish);
    check("French negation with a subject", U"Elle ne pense pas a lui. Il n'arrive pas a lire. ",
          U"Elle ne pense pas à lui. Il n'arrive pas à lire. ", *french);
    check("European contracted negation and a reflexive verb", U"Il n’est pas a Paris. Elle se trouve a Nice. ",
          U"Il n’est pas à Paris. Elle se trouve à Nice. ", *western);
    check("French intervening words stay bounded", U"Elle se se trouve a. Il ne  pense pas a. ",
          U"Elle se se trouve a. Il ne  pense pas a. ", *western);
    check("French noun and nonadjacent subject", U"La marche a lieu. Elle  marche a. Un pas a suffi. ",
          U"La marche a lieu. Elle  marche a. Un pas a suffi. ", *french);
    check("French support verb and noun", U"Il fait appel a nous. Faire face a la mer. Il fait suite a cela. ",
          U"Il fait appel à nous. Faire face à la mer. Il fait suite à cela. ", *french);
    check("European French support verb and noun", U"Faire appel a lui. Cela donne lieu a un vote. ",
          U"Faire appel à lui. Cela donne lieu à un vote. ", *western);
    check("French location after avoir lieu", U"Elle a lieu a midi. La rencontre avait lieu a Lyon. ",
          U"Elle a lieu à midi. La rencontre avait lieu à Lyon. ", *french);
    check("European future location", U"La rencontre aura lieu a Dijon. Cela aurait lieu a Nice. ",
          U"La rencontre aura lieu à Dijon. Cela aurait lieu à Nice. ", *western);
    check("French nominal subject before avoir lieu", U"La rencontre a lieu a Dijon. Cela a lieu a Nice. ",
          U"La rencontre a lieu à Dijon. Cela a lieu à Nice. ", *western);
    check("French location needs an adjacent verb", U"Elle a  lieu a. Elle a lieu  a. Le lieu a change. ",
          U"Elle a  lieu a. Elle a lieu  a. Le lieu a changé. ", *french);
    check("English article does not start a French phrase", U"Try a lieu a. Choose a lieu a. ",
          U"Try a lieu a. Choose a lieu a. ", *western);
    check("French support verb also takes a direct preposition", U"Il faut donner a tous. Il faut donner lieu a un vote. ",
          U"Il faut donner à tous. Il faut donner lieu à un vote. ", *western);
    check("French support verb needs an adjacent noun", U"Il fait  appel a. Faire face  a. ",
          U"Il fait  appel a. Faire face  a. ", *french);
    check("French noun subjects retain avoir", U"La suite a disparu. Un appel a suffi. Ce lieu a du charme. ",
          U"La suite a disparu. Un appel a suffi. Ce lieu a du charme. ", *french);
    check("English technical phrase stays literal", U"Font face a. Set font face a. The suite a. ",
          U"Font face a. Set font face a. The suite a. ", *western);
    check("Spanish duration compares quantities", U"Hace mas de un mes. Durante mas de dos horas. ",
          U"Hace más de un mes. Durante más de dos horas. ", *spanish);
    check("European Spanish duration", U"Desde hace mas de un mes. ",
          U"Desde hace más de un mes. ", *western);
    check("Spanish duration needs adjacency", U"Hace. mas. Durante  mas. Hace mas.csv ",
          U"Hace. mas. Durante  mas. Hace mas.csv ", *spanish);
    check("French singular verb with an English switch", U"Elle made a cake. Elle arrive a.zip ",
          U"Elle made a cake. Elle arrive a.zip ", *western);
    (void)typeKeys(*french, U"Elle pense ");
    french->reset();
    checkTrue("Reset drops French finite verb", typeKeys(*french, U"a ") == U"a ");
    check("French subject and target case", U"ELLE arrive a. Elle arrive A. ",
          U"ELLE arrive a. Elle arrive A. ", *western);
    check("French noun before auxiliary", U"Le dossier a disparu. Le quartier a change. ",
          U"Le dossier a disparu. Le quartier a changé. ", *french);
    check("English nominal after article", U"We need a change. It was a double. ",
          U"We need a change. It was a double. ", *western);
    check("English homograph in a French phrase", U"Le verbe changer a deux sens. ",
          U"Le verbe changer a deux sens. ", *french);
    checkTrue("French ambiguous adjective stays plain",
              typeKeys(*french, U"Un mot a double sens. ").ends_with(U" double sens. "));
    check("English spelling and French technical tokens", U"Order a book. Ils arrivent a.zip ",
          U"Order a book. Ils arrivent a.zip ", *western);
    check("Spanish comparative", U"Es mucho mas barato. El mas grande. ",
          U"Es mucho más barato. El más grande. ", *spanish);
    check("Spanish copula and comparison", U"El viaje es mas largo. Fue mas tarde. ",
          U"El viaje es más largo. Fue más tarde. ", *spanish);
    check("European Spanish quantity", U"No hay nada mas. El libro es mas caro. ",
          U"No hay nada más. El libro es más caro. ", *western);
    check("French possessive and noun", U"Elle aime son mas. ", U"Elle aime son mas. ", *western);
    check("Spanish degree longer word", U"No hay nada masivo. ",
          U"No hay nada masivo. ", *spanish);
    check("Spanish degree in disabled profile", U"No hay nada mas. ",
          U"No hay nada mas. ", *french);
    check("French prepositional phrases", U"Par rapport a lui. Quant a nous. Contrairement a vous. ",
          U"Par rapport à lui. Quant à nous. Contrairement à vous. ", *french);
    check("European French prepositional phrases", U"Grâce a lui. Par rapport a toi. ",
          U"Grâce à lui. Par rapport à toi. ", *western);
    check("French report as subject", U"Le rapport a disparu. Un rapport a suivi. ",
          U"Le rapport a disparu. Un rapport a suivi. ", *french);
    check("French preposition after feminine participle", U"Elle est invitee a venir. ",
          U"Elle est invitée à venir. ", *french);
    check("European preposition after plural participles", U"Ils sont invites a venir. Elles sont liées a nous. ",
          U"Ils sont invités à venir. Elles sont liées à nous. ", *western);
    check("French feminine subject and separator", U"La journée a fini. Elle est invitée  a. ",
          U"La journée a fini. Elle est invitée  a. ", *western);
    check("Spanish singular comparison", U"El camino mas corto. ",
          U"El camino más corto. ", *spanish);
    check("European plural comparison", U"Las calles mas largas. Los libros mas nuevos. ",
          U"Las calles más largas. Los libros más nuevos. ", *western);
    check("Spanish comparison boundary", U"Los libros  mas. El camino mas.txt Los Libros Mas. ",
          U"Los libros  mas. El camino mas.txt Los Libros Mas. ", *spanish);
    check("Spanish comparison after a quantity", U"Una semana mas. Otra semana mas. ",
          U"Una semana más. Otra semana más. ", *spanish);
    check("Spanish article agreement and adjacency", U"Los libro mas. El libros mas. El  camino mas. ",
          U"Los libro mas. El libros mas. El  camino mas. ", *spanish);
    check("Spanish comparison needs a Spanish article", U"Le livre mas. Un livre mas. ",
          U"Le livre mas. Un livre mas. ", *western);
    check("French extended preposition technical suffix", U"Elle est invitée a.txt ",
          U"Elle est invitée a.txt ", *western);
    check("French extended preposition requires agreement", U"Ils sont invitée a. Elle est invités a. ",
          U"Ils sont invitée a. Elle est invités a. ", *french);
    check("French extended preposition requires an attested verb", U"Elle est journée a. ",
          U"Elle est journée a. ", *french);
    check("French extended preposition requires adjacency", U"Elle est  invitée a. ",
          U"Elle est  invitée a. ", *french);
    check("French irregular passive", U"Le pont est construit a Lyon. Le billet est vendu a Paris. ",
          U"Le pont est construit à Lyon. Le billet est vendu à Paris. ", *french);
    check("European irregular predicate", U"La porte est ouverte a tous. Ils sont venus a pied. ",
          U"La porte est ouverte à tous. Ils sont venus à pied. ", *western);
    check("French compound passive", U"Elle a ete invitee a lire. Il a ete vendu a Nice. ",
          U"Elle a été invitée à lire. Il a été vendu à Nice. ", *french);
    check("French irregular agreement and adjacency", U"Ils sont venu a. Il est venus a. Il est  venu a. ",
          U"Ils sont venu a. Il est venus a. Il est  venu a. ", *western);
    check("French irregular predicate matches a personal pronoun", U"Elle est vendu a. Ils sont vendues a. ",
          U"Elle est vendu a. Ils sont vendues a. ", *french);
    check("French feminine predicate agrees with a plural pronoun", U"Elles sont vendues a Paris. ",
          U"Elles sont vendues à Paris. ", *western);
    check("French masculine predicate agrees with a singular pronoun", U"Il est conduit a Lyon. ",
          U"Il est conduit à Lyon. ", *western);
    check("French participles with distinct plural stems", U"Ils sont partis a pied. Le prix est remis a Jean. ",
          U"Ils sont partis à pied. Le prix est remis à Jean. ", *western);
    check("French adjective cannot supply a participle", U"Il est petit a. Elle est jolie a. Il est bourgeois a. ",
          U"Il est petit a. Elle est jolie a. Il est bourgeois a. ", *french);
    check("French irregular subject and path", U"Le parti a vote. Il est venu a.org ",
          U"Le parti a voté. Il est venu a.org ", *french);
    check("French passive in Spanish mode", U"Le pont est construit a Lyon. ",
          U"Le pont est construit a Lyon. ", *spanish);
    check("French compound passive needs specific language evidence", U"Pour etre conduit a. ",
          U"Pour être conduit a. ", *western);
    check("Spanish feminine superlative", U"La novela mas larga. La ciudad mas alta. ",
          U"La novela más larga. La ciudad más alta. ", *spanish);
    check("European feminine superlative", U"La temperatura mas alta. La mujer mas joven. ",
          U"La temperatura más alta. La mujer más joven. ", *western);
    check("Spanish possessive comparison", U"Su libro mas largo. Sus libros mas largos. Mi amiga mas fiel. ",
          U"Su libro más largo. Sus libros más largos. Mi amiga más fiel. ", *spanish);
    check("Spanish possessive agreement", U"Sus libro mas. Su libros mas. La libro mas. La libros mas. ",
          U"Sus libro mas. Su libros mas. La libro mas. La libros mas. ", *western);
    check("Spanish possessive boundaries", U"Su  libro mas. Mi amiga  mas. La ciudad mas.txt ",
          U"Su  libro mas. Mi amiga  mas. La ciudad mas.txt ", *spanish);
    check("Spanish possessive before competing present tense", U"Su entrega mas. Mi visita mas. ",
          U"Su entrega mas. Mi visita mas. ", *spanish);
    check("European French feminine article", U"La maison mas. La porte mas. La ville mas. ",
          U"La maison mas. La porte mas. La ville mas. ", *western);
    check("Spanish article in French mode", U"La novela mas larga. ",
          U"La novela mas larga. ", *french);
    typeKeys(*french, U"Il est venu ");
    french->reset();
    check("French irregular agreement ends on reset", U"a. ", U"a. ", *french);
    typeKeys(*spanish, U"Su libro ");
    spanish->reset();
    check("Spanish possessive ends on reset", U"mas. ", U"mas. ", *spanish);
    western->applyOptions({{"literalWords", "a,mas"}});
    check("Literals override predicate and noun evidence", U"Il est venu a pied. La ciudad mas alta. ",
          U"Il est venu a pied. La ciudad mas alta. ", *western);
    western->applyOptions({{"literalWords", ""}});
    check("Spanish comparison disabled", U"Los libros mas nuevos. ", U"Los libros mas nuevos. ", *french);
    check("French extended preposition disabled", U"Elle est invitée a venir. ", U"Elle est invitée a venir. ", *spanish);
    check("French noun as subject", U"La grâce a disparu. ", U"La grâce a disparu. ", *french);
    checkTrue("A capitalized name cannot turn avoir into a preposition",
              typeKeys(*french, U"Heureusement Grace a dit oui. ").ends_with(U" a dit oui. "));
    check("English question about a quant", U"Is quant a job? ", U"Is quant a job? ", *western);
    check("French interrupted phrases", U"Par  rapport a. Par rapport  a. Quant a.txt ",
          U"Par  rapport a. Par rapport  a. Quant a.txt ", *western);
    check("Spanish repeated quantity", U"Cada vez mas alto. Una vez mas. Cuanto mas leo. ",
          U"Cada vez más alto. Una vez más. Cuanto más leo. ", *spanish);
    check("Spanish quantity with and without vez", U"Una mas. Otra mas. Una vez mas. ",
          U"Una más. Otra más. Una vez más. ", *spanish);
    check("European comparative agreement", U"Muchas mas cosas. Otros muchos mas. Otra vez mas. ",
          U"Muchas más cosas. Otros muchos más. Otra vez más. ", *western);
    check("Spanish interrupted comparative", U"Cada  vez mas. Cada vez mas.csv Otra vez Mas. ",
          U"Cada  vez mas. Cada vez mas.csv Otra vez Mas. ", *spanish);
    check("French and Spanish phrases disabled", U"Par rapport a. Cada vez mas. ",
          U"Par rapport a. Cada vez mas. ", *registry.create("auto-de-en"));
    check("Spanish change of clause", U"Fue, mas no pudo. No hay nada mas.csv ",
          U"Fue, mas no pudo. No hay nada mas.csv ", *spanish);
    check("European Spanish degree", U"Las mas caras. Mucho mas tarde. ",
          U"Las más caras. Mucho más tarde. ", *western);
    check("Spanish superlative after a copula", U"Ella es la mas alta. Fue la mas cara. ",
          U"Ella es la más alta. Fue la más cara. ", *spanish);
    check("European Spanish superlative", U"Ella es la mas alta. ",
          U"Ella es la más alta. ", *western);
    check("Spanish superlative boundaries", U"Ella es  la mas. Fue la  mas. Fue la mas.csv ",
          U"Ella es  la mas. Fue la  mas. Fue la mas.csv ", *spanish);
    check("Spanish comparative after a copula with no article", U"Fue mas lento. Ella es mas alta. ",
          U"Fue más lento. Ella es más alta. ", *western);
    check("Spanish copula does not survive a clause break", U"Ella es. La mas. ",
          U"Ella es. La mas. ", *western);
    check("Spanish counted quantities", U"Dos anos mas. Cinco minutos mas. Tres veces mas. ",
          U"Dos años más. Cinco minutos más. Tres veces más. ", *spanish);
    check("European Spanish quantities", U"Dos anos mas. Tres veces mas. Seis meses mas. ",
          U"Dos años más. Tres veces más. Seis meses más. ", *western);
    check("Spanish counted agreement and gaps", U"Dos minuto mas. Cinco  minutos mas. Dos minutos  mas. ",
          U"Dos minuto mas. Cinco  minutos mas. Dos minutos  mas. ", *spanish);
    check("Spanish short comparison", U"Un poco mas. Por mas tiempo. Puede ser mas. ",
          U"Un poco más. Por más tiempo. Puede ser más. ", *spanish);
    check("Spanish infinitive before degree", U"Quiero trabajar mas. Para aprender mas. ",
          U"Quiero trabajar más. Para aprender más. ", *spanish);
    check("European Spanish gerund", U"Estamos trabajando mas. Sigue haciendo mas. ",
          U"Estamos trabajando más. Sigue haciendo más. ", *western);
    check("Spanish derived adverb", U"Es claramente mas alto. Es realmente mas facil. ",
          U"Es claramente más alto. Es realmente más fácil. ", *spanish);
    check("Spanish adverb gap and protected argument", U"Es claramente  mas. Es claramente mas.csv ",
          U"Es claramente  mas. Es claramente mas.csv ", *western);
    check("Spanish gerund in disabled mode", U"Estamos trabajando mas. ",
          U"Estamos trabajando mas. ", *french);
    western->applyOptions({{"literalWords", "trabajar\npensant"}});
    check("Literal verb cannot introduce a short accent", U"Para trabajar mas. En pensant a vous. ",
          U"Para trabajar mas. En pensant a vous. ", *western);
    western->applyOptions({{"literalWords", ""}});
    check("Spanish nonverbal endings and boundaries", U"El hogar mas. Trabajar  mas. Para aprender mas.txt ",
          U"El hogar mas. Trabajar  mas. Para aprender mas.txt ", *spanish);
    check("Spanish counted quantity preserves technical and literal forms", U"Dos veces mas.xml Un mas. ",
          U"Dos veces mas.xml Un mas. ", *western);
    check("Spanish masculine article requires agreement", U"Un captura mas. Un conserva mas. ",
          U"Un captura mas. Un conserva mas. ", *western);
    (void)typeKeys(*spanish, U"Dos veces ");
    spanish->reset();
    checkTrue("Reset drops Spanish quantity", typeKeys(*spanish, U"mas ") == U"mas ");
    western->applyOptions({{"literalWords", "mas\na"}});
    check("Personal literals override adjacent cues", U"Dos veces mas. Elle pense a lui. ",
          U"Dos veces mas. Elle pense a lui. ", *western);
    western->applyOptions({{"literalWords", ""}});
    check("Spanish conjunction and technical forms", U"Quise ir, mas no pude. El mas.log ",
          U"Quise ir, mas no pude. El mas.log ", *spanish);
    check("European French farmhouse and Spanish name", U"Un mas en Provence. El Mas. ",
          U"Un mas en Provence. El Mas. ", *western);
    check("French summer noun", U"Cet été a été sec. ", U"Cet été a été sec. ", *french);
    check("French quoted label", U"Le code est « a ». ", U"Le code est « a ». ", *french);
    check("Spanish quoted label", U"El « mas » del poema. ", U"El « mas » del poema. ", *spanish);
    check("Spanish quantity after preposition", U"Viene con mas agua. Sale sin mas. ",
          U"Viene con más agua. Sale sin más. ", *spanish);
    check("Spanish coordinated amount", U"Dos o mas libros. Cada vez hay mas y mas. ",
          U"Dos o más libros. Cada vez hay más y más. ", *spanish);
    check("European Spanish degree after coordination", U"Tres o mas. ",
          U"Tres o más. ", *western);
    check("French noun after de", U"Il parle de mas. ", U"Il parle de mas. ", *western);
    check("Spanish alternatives in a path", U"Dos o mas.ini ", U"Dos o mas.ini ", *spanish);
    check("Spanish phrase in French mode", U"Viene con mas agua. ", U"Viene con mas agua. ", *french);
    check("Spanish direct input", U"El más bajo. Mucho más. ", U"El más bajo. Mucho más. ", *spanish);
    check("Spanish abbreviation and extra space", U"EL mas. El  mas. ", U"EL mas. El  mas. ", *spanish);
    check("Longer tokens supersede the short preview", U"Elle est avec lui. El maestro. ",
          U"Elle est avec lui. El maestro. ", *western);
    auto literals = registry.create("auto-european");
    literals->applyOptions({{"literalWords", "a,mas"}});
    check("Short personal literals", U"Elle est a Brest. El mas grande. ",
          U"Elle est a Brest. El mas grande. ", *literals);
    check("Longer phrases preserve personal literals", U"Elle est invitée a venir. El camino mas corto. ",
          U"Elle est invitée a venir. El camino mas corto. ", *literals);
    typeKeys(*spanish, U"Los libros ");
    spanish->reset();
    check("Spanish article comparison ends on reset", U"mas. ", U"mas. ", *spanish);
    st::CompositionSession degree(registry.create("auto-es-en"));
    for (const auto c : std::u32string_view(U"Mucho mas"))
        degree.processKey(c == U' ' ? st::KeyEvent::of(st::KeyKind::Space) : st::KeyEvent::character_(c));
    checkTrue("Spanish degree Escape", degree.processKey(st::KeyEvent::of(st::KeyKind::Escape)).text == U"mas");
    st::CompositionSession comparison(registry.create("auto-european"));
    for (const auto c : std::u32string_view(U"El camino mas"))
        comparison.processKey(c == U' ' ? st::KeyEvent::of(st::KeyKind::Space) : st::KeyEvent::character_(c));
    checkTrue("Spanish comparison Escape", comparison.processKey(st::KeyEvent::of(st::KeyKind::Escape)).text == U"mas");
    typeKeys(*french, U"Elle est ");
    french->reset();
    checkTrue("French location ends on reset", typeKeys(*french, U"a ") == U"a ");
    typeKeys(*spanish, U"Mucho ");
    spanish->reset();
    checkTrue("Spanish degree ends on reset", typeKeys(*spanish, U"mas ") == U"mas ");
    typeKeys(*spanish, U"Cada ");
    spanish->reset();
    check("Spanish count ends on reset", U"vez mas. ", U"vez mas. ", *spanish);
    typeKeys(*french, U"Par ");
    french->reset();
    check("French prepositional phrase ends on reset", U"rapport a. ", U"rapport a. ", *french);
    check("French nominal competing with a present verb", U"Ce procede. Il procede. ",
          U"Ce procédé. Il procède. ", *french);
    check("European contracted French article", U"Du president. Du diocese. ",
          U"Du président. Du diocèse. ", *western);
    check("German pronoun before borrowed word", U"Willst du cafe? ", U"Willst du cafe? ", *western);
    check("English name before literal", U"Ask Al area code. ", U"Ask Al area code. ", *spanish);
    check("French object pronoun before present", U"Il le declare. Elle la cree. ",
          U"Il le déclare. Elle la crée. ", *french);
    check("Spanish contracted articles", U"Del publico. Al limite. Al angulo. ",
          U"Del público. Al límite. Al ángulo. ", *spanish);
    check("European contracted Spanish article", U"Del principe. Del area. ",
          U"Del príncipe. Del área. ", *western);
    check("English and technical tokens near articles", U"Ask Al tomorrow. El valor del area.csv ",
          U"Ask Al tomorrow. El valor del area.csv ", *spanish);
    check("Spanish article ends at punctuation", U"Al. angulo ", U"Al. angulo ", *spanish);
    check("French context alone cannot force a ligature", U"Mon coeur. Les oeuvres. L'oeil. ",
          U"Mon coeur. Les oeuvres. L'oeil. ", *french);
    check("French ligature in English and filenames", U"coeur. Read oeuvre. Le noeud.txt ",
          U"coeur. Read oeuvre. Le noeud.txt ", *french);
    check("French ligature avoids names", U"Mon Coeur. Le Phoenix. ", U"Mon Coeur. Le Phoenix. ", *french);
    check("Spanish regular plural evidence", U"El album. El puno. ",
          U"El álbum. El puño. ", *spanish);
    check("Spanish hiatus after a masculine article", U"El rio. El borde del rio. Vamos al rio. ",
          U"El río. El borde del río. Vamos al río. ", *spanish);
    check("European Spanish hiatus", U"El rio. Agua del rio. ", U"El río. Agua del río. ", *western);
    check("Spanish consonant plural after contraction", U"El titulo del album. ",
          U"El título del álbum. ", *spanish);
    check("Spanish preserves names and files near contractions", U"Ask Al rio. Visit Del Rio. El rio.txt ",
          U"Ask Al rio. Visit Del Rio. El rio.txt ", *spanish);
    check("Spanish hiatus needs a matching article", U"Los rio. Una rio. El  rio. Rio. ",
          U"Los rio. Una rio. El  rio. Rio. ", *spanish);
    check("French demonstrative and adverb", U"Cette meme route. Quand meme. ",
          U"Cette même route. Quand même. ", *french);
    check("European French demonstrative and adverb", U"Cette meme ville. Quand meme. ",
          U"Cette même ville. Quand même. ", *western);
    check("French preserves ambiguous loanword", U"A meme. Un meme. Le meme. Cette Meme. Cette meme.gif ",
          U"A meme. Un meme. Le meme. Cette Meme. Cette meme.gif ", *french);
    check("French demonstrative needs adjacency", U"Cette. meme. Quand  meme. ",
          U"Cette. meme. Quand  meme. ", *french);
    check("French feminine agreement after a preposition", U"Dans la meme salle. Par la meme porte. ",
          U"Dans la même salle. Par la même porte. ", *french);
    check("French concessive phrase", U"Tout de meme. Elle reste tout de meme. ",
          U"Tout de même. Elle reste tout de même. ", *french);
    check("European French concessive phrase", U"Tout de meme. ", U"Tout de même. ", *western);
    check("French preposition after French context", U"Il parle de la meme ville. ",
          U"Il parle de la même ville. ", *french);
    check("European preposition after French context", U"Il parle de la meme ville. ",
          U"Il parle de la même ville. ", *western);
    check("Shared articles leave loanword undecided", U"De la meme. El nombre de la meme. Tout de  meme. ",
          U"De la meme. El nombre de la meme. Tout de  meme. ", *western);
    check("French phrase technical or name", U"Tout de meme.png Tout de Meme. ",
          U"Tout de meme.png Tout de Meme. ", *french);
    check("Spanish singular accented subject", U"La estacion esta. Su cancion esta. ",
          U"La estación está. Su canción está. ", *spanish);
    check("European singular accented subject", U"La estacion esta. Su cancion esta. ",
          U"La estación está. Su canción está. ", *western);
    check("Spanish singular noun with attested plural", U"La ciudad esta lejos. Mi hermana esta bien. ",
          U"La ciudad está lejos. Mi hermana está bien. ", *spanish);
    check("Spanish initial masculine subject", U"El perro esta fuera. El reloj no esta roto. ",
          U"El perro está fuera. El reloj no está roto. ", *spanish);
    check("Spanish embedded and plural subjects", U"Con el perro esta noche. Los perros esta vez. ",
          U"Con el perro esta noche. Los perros esta vez. ", *western);
    check("European noun subject with negation", U"La puerta no esta abierta. Ella no esta aqui. ",
          U"La puerta no está abierta. Ella no está aquí. ", *western);
    check("Spanish demonstrative after a preposition", U"En la ciudad esta noche. Con mi hermana esta tarde. ",
          U"En la ciudad esta noche. Con mi hermana esta tarde. ", *spanish);
    check("Spanish singular subject needs adjacency", U"La ciudad  esta. Ella no  esta. Ella no no esta. ",
          U"La ciudad  esta. Ella no  esta. Ella no no esta. ", *spanish);
    check("Spanish subjects protect technical suffixes", U"La puerta esta.json Ella no esta.txt ",
          U"La puerta esta.json Ella no esta.txt ", *western);
    check("Spanish explicit accent and plural evidence", U"La región esta. La versión mas reciente. ",
          U"La región está. La versión más reciente. ", *spanish);
    check("Spanish needs adjacent singular", U"La región. esta. La región  esta. Las regiones esta. ",
          U"La región. esta. La región  esta. Las regiones esta. ", *spanish);
    check("Spanish subject technical or name", U"La región esta.txt La región Esta. ",
          U"La región esta.txt La región Esta. ", *western);
    check("Spanish noun inside a phrase", U"En la región esta. Con su canción esta. ",
          U"En la región esta. Con su canción esta. ", *spanish);
    check("Spanish shared spelling needs explicit accent", U"La version esta. La versión esta. ",
          U"La versión esta. La versión está. ", *spanish);
    check("European French feminine agreement", U"Sur la meme route. Avec la meme amie. ",
          U"Sur la même route. Avec la même amie. ", *western);
    check("Feminine phrase needs two adjacent cues", U"Dans  la meme. Sur la  meme. La meme. Dans le meme. ",
          U"Dans  la meme. Sur la  meme. La meme. Dans le meme. ", *western);
    check("French feminine technical or named", U"Dans la meme.svg Pour la Meme. LA meme. ",
          U"Dans la meme.svg Pour la Meme. LA meme. ", *french);
    check("Spanish relative superlatives", U"Es lo que mas importa. La que mas sabe. El que mas tiene. ",
          U"Es lo que más importa. La que más sabe. El que más tiene. ", *spanish);
    check("European relative superlatives", U"Lo que mas importa. Los que mas saben. La que mas lee. ",
          U"Lo que más importa. Los que más saben. La que más lee. ", *western);
    check("Spanish relative requires adjacency", U"Lo  que mas. Los que  mas. Que mas. Lo que mas.csv ",
          U"Lo  que mas. Los que  mas. Que mas. Lo que mas.csv ", *western);
    check("Spanish relative still permits a demonstrative", U"Lo que esta mujer dijo. ",
          U"Lo que esta mujer dijo. ", *spanish);
    check("Spanish relative with name or technical token", U"Lo que Mas cree. Los que mas.csv ",
          U"Lo que Mas cree. Los que mas.csv ", *western);
    check("French article link in Spanish mode", U"Dans la meme. ", U"Dans la meme. ", *spanish);
    check("Spanish article link in French mode", U"Lo que mas. ", U"Lo que mas. ", *french);
    western->applyOptions({{"literalWords", "meme,rio,album"}});
    check("European current word literals beat adjacent cues", U"Quand meme. El rio. El final del album. ",
          U"Quand meme. El rio. El final del album. ", *western);
    western->applyOptions({});
    typeKeys(*western, U"Quand ");
    western->reset();
    checkTrue("French expression ends on focus reset", typeKeys(*western, U"meme ") == U"meme ");
    typeKeys(*spanish, U"del ");
    spanish->reset();
    checkTrue("Spanish contraction ends on focus reset", typeKeys(*spanish, U"rio ") == U"rio ");
    check("European Spanish consonant plural", U"El album. ", U"El álbum. ", *western);
    check("Spanish article and English album", U"An album. El album.jpg ",
          U"An album. El album.jpg ", *spanish);
    check("Spanish verb outside noun phrase", U"Yo publico. Yo animo. ", U"Yo publico. Yo animo. ", *spanish);
    typeKeys(*spanish, U"al ");
    spanish->reset();
    checkTrue("Spanish article ends at focus reset", typeKeys(*spanish, U"angulo ") == U"angulo ");
    check("French rare in context", U"Voici un abecedaire. Une eclaircie. ",
          U"Voici un abécédaire. Une éclaircie. ", *french);
    check("Spanish rare in context", U"Necesito una espatula. Otra orquidea. ",
          U"Necesito una espátula. Otra orquídea. ", *spanish);
    check("Rare spelling after English", U"Please save abecedaire. ", U"Please save abecedaire. ", *french);
    check("Spanish rare technical", U"Una espatula.py ", U"Una espatula.py ", *spanish);
    check("French long unopposed word", U"Une flanerie. ", U"Une flânerie. ", *french);
    check("Spanish long unopposed word", U"Una conserjeria. ", U"Una conserjería. ", *spanish);
    check("Spanish specialized terms", U"Un aerografo. Una aliteracion. ",
          U"Un aerógrafo. Una aliteración. ", *spanish);
    check("European specialized terms", U"Una astrofotografia. La astrofotografia. ",
          U"Una astrofotografía. La astrofotografia. ", *western);
    check("Spanish uncommon plain present", U"Yo acondiciono la sala. ", U"Yo acondiciono la sala. ", *spanish);
    check("Spanish specialized terms in paths and names", U"Una aliteracion.csv Un Aerografo ",
          U"Una aliteracion.csv Un Aerografo ", *spanish);
    check("French uncommon name and file", U"Une Flanerie. Une flanerie.pdf ",
          U"Une Flanerie. Une flanerie.pdf ", *french);
    check("Spanish uncommon word after English", U"Save conserjeria here. ",
          U"Save conserjeria here. ", *spanish);
    check("European uncommon words across a switch", U"Une flanerie. Una conserjeria. ",
          U"Une flânerie. Una conserjería. ", *western);
    check("Shared article alone cannot infer a rare language", U"La flanerie. La conserjeria. ",
          U"La flanerie. La conserjeria. ", *western);
    st::CompositionSession uncommon(registry.create("auto-fr-en"));
    for (const auto c : std::u32string_view(U"une flanerie"))
        uncommon.processKey(c == U' ' ? st::KeyEvent::of(st::KeyKind::Space) : st::KeyEvent::character_(c));
    checkTrue("French uncommon word Escape",
              uncommon.processKey(st::KeyEvent::of(st::KeyKind::Escape)).text == U"flanerie");
    check("French explicit accent as evidence", U"Une étude precise ", U"Une étude précise ", *french);
    check("Spanish explicit accent as evidence", U"Compré otra cámara fotografica ",
          U"Compré otra cámara fotográfica ", *spanish);
    check("French accented sentence boundary", U"Une étude. precise ", U"Une étude. precise ", *french);
    check("French unknown accent is neutral", U"Zèxxy precise ", U"Zèxxy precise ", *french);
    check("French plural imperative", U"Deplacez le curseur. Reglez le son. ",
          U"Déplacez le curseur. Réglez le son. ", *french);
    check("French imperative after English", U"Run deplacez now. ", U"Run deplacez now. ", *french);
    check("Spanish vowel hiatus", U"He leido mucho. La peluqueria abre. ",
          U"He leído mucho. La peluquería abre. ", *spanish);
    check("Spanish English name", U"Read about Daria today. ", U"Read about Daria today. ", *spanish);
    check("French regular participle", U"Ils ont gagne. Nous avons visite le port. ",
          U"Ils ont gagné. Nous avons visité le port. ", *french);
    check("French regular present", U"Elle gagne. Il visite le port. ",
          U"Elle gagne. Il visite le port. ", *french);
    check("French past after an explicit subject", U"Il a prepare le repas. Elle a observe le ciel. ",
          U"Il a préparé le repas. Elle a observé le ciel. ", *french);
    check("French imperfect and conditional auxiliaries", U"Ils avaient prepare le repas. Il aurait publie le livre. ",
          U"Ils avaient préparé le repas. Il aurait publié le livre. ", *french);
    check("French infinitive auxiliary", U"Pour avoir visite le port. ",
          U"Pour avoir visité le port. ", *french);
    check("French elided subject before avoir", U"J'ai prepare un dessert. J’avais visite le pays. ",
          U"J'ai préparé un dessert. J’avais visité le pays. ", *french);
    check("European elided French object", U"On l'a presente. Ils m’ont invite. ",
          U"On l'a présenté. Ils m’ont invité. ", *western);
    check("French conjunction before a subject", U"Je sais qu'elle prepare le repas. Lorsqu’il decide. ",
          U"Je sais qu'elle prépare le repas. Lorsqu’il décide. ", *french);
    check("French elided reflexive", U"Il s'est prepare. Le texte n’est publie que lundi. ",
          U"Il s'est préparé. Le texte n’est publié que lundi. ", *western);
    check("French elision technical suffix", U"J'ai prepare.json Ils l'ont invite.csv ",
          U"J'ai prepare.json Ils l'ont invite.csv ", *french);
    check("English contractions and French directions", U"Don't prepare. It'll take time. L'est ferme. ",
          U"Don't prepare. It'll take time. L'est ferme. ", *western);
    check("French elision boundary", U"J'ai. prepare ", U"J'ai. prepare ", *french);
    check("French unrecognized pair", U"D'ai prepare. J'est prepare. ",
          U"D'ai prepare. J'est prepare. ", *french);
    check("Spanish mode ignores French elision", U"J'ai prepare un dessert. ",
          U"J'ai prepare un dessert. ", *spanish);
    typeKeys(*french, U"J'ai ");
    french->reset();
    checkTrue("Reset forgets elided auxiliary", typeKeys(*french, U"prepare ") == U"prepare ");
    check("French subject in a relative clause", U"Un ami qui prepare le repas. Le film qui se revele. ",
          U"Un ami qui prépare le repas. Le film qui se révèle. ", *french);
    check("European relative clause", U"Une lampe qui eclaire. ", U"Une lampe qui éclaire. ", *western);
    check("English article does not imply a French auxiliary",
          U"Select a prepare option. Run a prepare script. ", U"Select a prepare option. Run a prepare script. ", *french);
    check("French subject expires", U"Elle. A prepare file. ", U"Elle. A prepare file. ", *french);
    check("French passive with agreement", U"Le texte est publie. Le port est situe ici. ",
          U"Le texte est publié. Le port est situé ici. ", *french);
    check("French plural passive", U"Les tarifs sont appliques. Ils sont decides. ",
          U"Les tarifs sont appliqués. Ils sont décidés. ", *french);
    check("European plural passive", U"Les prix seront proposes. ",
          U"Les prix seront proposés. ", *western);
    check("French plural adjective and active forms", U"Ils sont fermes. Tu appliques les conseils. ",
          U"Ils sont fermes. Tu appliques les conseils. ", *french);
    check("French plural technical and boundary", U"Ils sont appliques.log SONT proposes. ",
          U"Ils sont appliques.log SONT proposes. ", *french);
    check("French plural quoted English label", U"Ils sont « decides ». ",
          U"Ils sont « decides ». ", *french);
    check("French plural extra separator", U"Ils sont  prepares. ",
          U"Ils sont  prepares. ", *western);
    check("Spanish third person after a pronoun", U"Ella firmo el contrato. Usted llego tarde. ",
          U"Ella firmó el contrato. Usted llegó tarde. ", *spanish);
    check("European personal pronoun", U"Ella anuncio un premio. ",
          U"Ella anunció un premio. ", *western);
    check("Spanish first person and object", U"Yo firmo el contrato. Con ella trabajo. ",
          U"Yo firmo el contrato. Con ella trabajo. ", *spanish);
    check("Spanish indirect object after a shared word", U"A ella regalo flores. Junto a usted trabajo. ",
          U"A ella regalo flores. Junto a usted trabajo. ", *spanish);
    check("Spanish subject requires adjacency", U"Ella  firmo. Ella « firmo ». ",
          U"Ella  firmo. Ella « firmo ». ", *spanish);
    check("Spanish pronoun versus article", U"Él anuncio la fecha. El anuncio fue breve. ",
          U"Él anunció la fecha. El anuncio fue breve. ", *spanish);
    check("English third person remains literal", U"She decides what to do. ",
          U"She decides what to do. ", *western);
    check("Spanish pronoun and English homographs", U"Ella gusto. Usted marco. ",
          U"Ella gusto. Usted marco. ", *western);
    check("Plural passive needs prior French context", U"The label seront proposes. ",
          U"The label seront proposes. ", *western);
    check("Spanish technical and boundary", U"Ella firmo.csv ELLA firmo. ",
          U"Ella firmo.csv ELLA firmo. ", *spanish);
    check("French active present without auxiliary", U"Il publie un article. ", U"Il publie un article. ", *french);
    check("French adjective and technical", U"Il est calme. Le fichier est publie.txt ",
          U"Il est calme. Le fichier est publie.txt ", *french);
    check("Spanish reflexive past", U"Se traslado a Madrid. Se coloco una placa. ",
          U"Se trasladó a Madrid. Se colocó una placa. ", *spanish);
    check("Spanish preterite competition", U"Se publico el informe. Yo publico libros. ",
          U"Se publicó el informe. Yo publico libros. ", *spanish);
    check("Spanish unrelated noun", U"El traslado es gratis. Se llama traslado.csv ",
          U"El traslado es gratis. Se llama traslado.csv ", *spanish);
    check("Spanish verb technical suffix", U"Se traslado.json ", U"Se traslado.json ", *spanish);
    check("Spanish short reflexive past", U"Se caso. Se gano el premio. ",
          U"Se casó. Se ganó el premio. ", *spanish);
    check("European short reflexive past", U"Se creo un grupo. Se tomo el tren. ",
          U"Se creó un grupo. Se tomó el tren. ", *western);
    check("Spanish nouns and present tense", U"El caso. Yo gano. Creo que se llama Ana. ",
          U"El caso. Yo gano. Creo que se llama Ana. ", *spanish);
    check("Spanish short verb boundaries", U"Se  caso. Se. caso. Se caso.txt ",
          U"Se  caso. Se. caso. Se caso.txt ", *spanish);
    check("French participle with competing plural", U"Il est touche. Le projet est accepte. ",
          U"Il est touché. Le projet est accepté. ", *french);
    check("European participle with competing plural", U"Il est trouve. Il est touche. ",
          U"Il est trouvé. Il est touché. ", *western);
    check("French present tense and nouns", U"Il trouve. Il touche. Il est juge. Il est touche.txt ",
          U"Il trouve. Il touche. Il est juge. Il est touche.txt ", *french);
    check("Disabled language verb cues", U"Se caso. Se gano. ", U"Se caso. Se gano. ", *french);
    check("French stronger adjective", U"Le ton est ferme. ", U"Le ton est ferme. ", *french);
    check("French passive with an ordinary present form", U"Le projet est confirme. Le prix est ajoute. ",
          U"Le projet est confirmé. Le prix est ajouté. ", *french);
    check("French participle across a modifier", U"Le village est bien situe. Il a aussi publie un livre. ",
          U"Le village est bien situé. Il a aussi publié un livre. ", *french);
    check("European French adverbial passive", U"Le projet est finalement confirme. ",
          U"Le projet est finalement confirmé. ", *western);
    check("French modifier needs an adjacent auxiliary", U"Il publie. Il se situe. Il a  aussi publie. Il a aussi  publie. ",
          U"Il publie. Il se situe. Il a  aussi publie. Il a aussi  publie. ", *french);
    check("French modifier with English or technical text", U"Il a bien change. Il a aussi publie.md ",
          U"Il a bien change. Il a aussi publie.md ", *western);
    check("French modifier keeps German dictionary spellings", U"Il a bien termine. Il a aussi signale. ",
          U"Il a bien termine. Il a aussi signale. ", *french);
    check("Spanish adjective stem in both genders", U"Es muy frio. Es muy especifica. Es muy valido. ",
          U"Es muy frío. Es muy específica. Es muy válido. ", *spanish);
    check("European Spanish adjective stem", U"Es muy critico. Una idea muy practica. ",
          U"Es muy crítico. Una idea muy práctica. ", *western);
    check("Spanish adjective needs modifier", U"Yo valido. El equipo publica. Muy  valido. Muy valido.csv ",
          U"Yo valido. El equipo publica. Muy  valido. Muy valido.csv ", *spanish);
    check("Spanish adjective after copula or emphasis", U"El plan es valido. Demasiado frio. Muy comodas. ",
          U"El plan es válido. Demasiado frío. Muy cómodas. ", *spanish);
    check("Spanish adjective with competing past verb", U"Se publico. Es muy publico. ",
          U"Se publicó. Es muy público. ", *western);
    check("Spanish plain adjective and first person verb", U"Es muy seria. Yo publico. ",
          U"Es muy seria. Yo publico. ", *spanish);
    western->applyOptions({{"literalWords", "valido,situe"}});
    check("Personal literals beat adjective and participle cues", U"Muy valido. Le village est bien situe. ",
          U"Muy valido. Le village est bien situe. ", *western);
    western->applyOptions({});
    (void)typeKeys(*western, U"Muy ");
    western->reset();
    checkTrue("Spanish adjective after reset", typeKeys(*western, U"valido ") == U"valido ");
    check("French modifier cannot chain", U"Il a aussi bien confirme. Il a aussi « publie ». ",
          U"Il a aussi bien confirme. Il a aussi « publie ». ", *french);
    check("European passive with plural evidence", U"Il est considere. Le plan est confirme. ",
          U"Il est considéré. Le plan est confirmé. ", *western);
    check("French future passive", U"Le texte sera publie. Le film sera diffuse. ",
          U"Le texte sera publié. Le film sera diffusé. ", *french);
    check("French passive evidence expires", U"Il confirme. Il est. confirme.txt ",
          U"Il confirme. Il est. confirme.txt ", *french);
    check("French passive leaves common preposition", U"Le lac est entre deux villes. ",
          U"Le lac est entre deux villes. ", *french);
    check("English after abbreviation and name", U"EST cache. Sera observe. ",
          U"EST cache. Sera observe. ", *french);
    check("European English after abbreviation and name", U"EST cache. Sera observe. ",
          U"EST cache. Sera observe. ", *western);
    check("French passive with accented stem", U"Le plan est realise. Le colis est prepare. ",
          U"Le plan est réalisé. Le colis est préparé. ", *french);
    check("French present with accented stem", U"Elle realise un film. Il prepare un repas. ",
          U"Elle réalise un film. Il prépare un repas. ", *french);
    check("French reflexive present", U"Elle se reveille. Il se prepare. ",
          U"Elle se réveille. Il se prépare. ", *french);
    check("European reflexive subject", U"Elle se prepare. Espero que se prepare. ",
          U"Elle se prépare. Espero que se prepare. ", *western);
    check("French passive technical suffix", U"Le fichier est realise.md ",
          U"Le fichier est realise.md ", *french);
    check("Spanish reflexive with participle evidence", U"Se separo del grupo. ",
          U"Se separó del grupo. ", *spanish);
    check("Spanish first person and file", U"Yo separo las cajas. Se separo.txt ",
          U"Yo separo las cajas. Se separo.txt ", *spanish);
    check("European switch between verb families", U"Il est prepare. Se separo del grupo. ",
          U"Il est préparé. Se separó del grupo. ", *western);
    check("French passive expires", U"Il est. publie ", U"Il est. publie ", *french);
    check("European passive and reflexive past", U"Il est situe ici. Se traslado ayer. ",
          U"Il est situé ici. Se trasladó ayer. ", *western);
    typeKeys(*spanish, U"Se ");
    spanish->reset();
    checkTrue("Spanish reflexive focus reset", typeKeys(*spanish, U"traslado ") == U"traslado ");
    check("French long contextual spelling", U"Pour connaitre son nom. ",
          U"Pour connaître son nom. ", *french);
    check("Spanish long contextual spelling", U"Tengo dolor de estomago. ",
          U"Tengo dolor de estómago. ", *spanish);
    check("French low frequency after determiner", U"Une exoplanete. ", U"Une exoplanète. ", *french);
    check("Spanish low frequency after determiner", U"Una emanacion. ", U"Una emanación. ", *spanish);
    check("European low frequency after language switch", U"Une exoplanete. Una vocalizacion. ",
          U"Une exoplanète. Una vocalización. ", *western);
    check("No low frequency without context", U"exoplanete. emanacion. ",
          U"exoplanete. emanacion. ", *western);
    check("No low frequency across languages", U"Une emanacion. Una exoplanete. ",
          U"Une emanacion. Una exoplanete. ", *western);
    check("Low frequency disabled language", U"Una vocalizacion. ", U"Una vocalizacion. ", *french);
    check("Low frequency names and files", U"Une Exoplanete. Una emanaCion. Una emanacion.py ",
          U"Une Exoplanete. Una emanaCion. Una emanacion.py ", *western);
    typeKeys(*french, U"Une ");
    french->reset();
    checkTrue("Low frequency focus reset", typeKeys(*french, U"exoplanete ") == U"exoplanete ");
    st::CompositionSession literal(registry.create("auto-es-en"));
    for (const auto c : std::u32string_view(U"una emanacion"))
        literal.processKey(c == U' ' ? st::KeyEvent::of(st::KeyKind::Space) : st::KeyEvent::character_(c));
    checkTrue("Low frequency Escape", literal.processKey(st::KeyEvent::of(st::KeyKind::Escape)).text == U"emanacion");
    check("Spanish present verb", U"Ella formula preguntas. Yo publico libros. ",
          U"Ella formula preguntas. Yo publico libros. ", *spanish);
    check("French nominal supported by plural", U"Cette depense augmente. Une depense. ",
          U"Cette dépense augmente. Une dépense. ", *french);
    check("French noun and auxiliary", U"La depense. Nous avons depense. ",
          U"La dépense. Nous avons dépensé. ", *french);
    check("French noun context expires", U"Une. depense ", U"Une. depense ", *french);
    check("Spanish possessive and competing verb", U"Mi fabrica. Ella fabrica muebles. ",
          U"Mi fábrica. Ella fabrica muebles. ", *spanish);
    check("Spanish demonstrative and competing verb", U"Esa critica. Ella critica todo. ",
          U"Esa crítica. Ella critica todo. ", *spanish);
    check("Spanish consonant with plural evidence", U"Compramos pina fresca. ",
          U"Compramos piña fresca. ", *spanish);
    check("Spanish surname and technical spelling", U"Read about Pina. Mi fabrica.cpp ",
          U"Read about Pina. Mi fabrica.cpp ", *spanish);
    auto mixed = registry.create("auto-multilingual");
    checkTrue("combined/explicit experimental activation", mixed && mixed->id() == "auto-multilingual");
    if (!mixed)
        return;
    check("combined/Vietnamese priority", U"teen queen heens Strasse ", U"tên quên hến Straße ", *mixed);
    check("combined/Vietnamese before punctuation", U"teen. heens. ", U"tên. hến. ", *mixed);
    mixed->applyOptions({{"literalWords", "teen"}});
    check("combined/personal literal before punctuation", U"teen. queen ", U"teen. quên ", *mixed);
    mixed->applyOptions({{"method", "vni"}});
    check("combined/VNI selection", U"to6i nuo7c1 ", U"tôi nước ", *mixed);
}

void testComposition()
{
    st::CompositionSession session(std::make_unique<st::AutoRuleEngine>());
    st::CompositionSession::Result result;
    for (const auto c : U"hoom") {
        if (c != 0)
            result = session.processKey(st::KeyEvent::character_(c));
    }
    checkTrue("composition/preedit", result.handled && !result.commit && result.text == U"hôm");
    result = session.processKey(st::KeyEvent::of(st::KeyKind::Space));
    checkTrue("composition/commit-space", result.handled && result.commit && result.text == U"hôm ");
    result = session.finish();
    checkTrue("composition/no-double-commit", result.text.empty());
    result = session.processKey(st::KeyEvent::of(st::KeyKind::Backspace));
    checkTrue("composition/backspace-committed", !result.handled && result.text.empty());

    for (const auto c : U"tooi")
        if (c != 0)
            result = session.processKey(st::KeyEvent::character_(c));
    result = session.processKey(st::KeyEvent::of(st::KeyKind::Enter));
    checkTrue("composition/enter-forwarded", !result.handled && result.commit && result.text == U"tôi");
    for (const auto c : U"abc")
        if (c != 0)
            result = session.processKey(st::KeyEvent::character_(c));
    session.reset();
    checkTrue("composition/cancel", session.finish().text.empty());
    st::CompositionSession disabled(nullptr);
    checkTrue("composition/disabled", !disabled.processKey(st::KeyEvent::character_(U'a')).handled);
}

void testLiveComposition()
{
    st::AutoRuleEngine engine;
    check("auto/live-nos", U"nos", U"nó", engine);
    check("auto/short-after-English", U"This is nos maf af ", U"Thí í nó mà à ", engine);
    check("auto/live-tone-replacement", U"nosf", U"nò", engine);
    check("auto/live-tone-removal", U"nosz", U"no", engine);
    check("auto/live-repeated-tone", U"noss", U"nos", engine);
    engine.applyOptions({{"method", "vni"}});
    check("auto/short-vni", U"no1 ma2 a2 ", U"nó mà à ", engine);

    auto shortcut = [](char32_t c) {
        auto key = st::KeyEvent::character_(c);
        key.ctrl = key.alt = true;
        return key;
    };
    const auto force = shortcut(U'v'), undo = shortcut(U'z');
    const auto make = [] { return st::CompositionSession(std::make_unique<st::AutoRuleEngine>()); };
    auto session = make();
    const auto type = [](st::CompositionSession& target, std::u32string_view keys) {
        st::CompositionSession::Result result;
        for (auto c : keys)
            result = target.processKey(c == U' ' ? st::KeyEvent::of(st::KeyKind::Space) : st::KeyEvent::character_(c));
        return result;
    };
    checkTrue("live/common-English-collision-prioritizes-Vietnamese", type(session, U"as").text == U"á");
    checkTrue("live/explicit-literal-before-override", session.processKey(st::KeyEvent::of(st::KeyKind::Escape)).text == U"as");
    auto result = session.processKey(force);
    checkTrue("live/word-override", result.handled && !result.commit && result.text == U"á" && session.vietnameseOverride());
    result = session.processKey(st::KeyEvent::of(st::KeyKind::Escape));
    checkTrue("live/Escape-cancels-override", result.handled && result.text == U"as" && !session.vietnameseOverride());
    result = session.processKey(undo);
    checkTrue("live/undo-Escape", result.handled && result.text == U"á" && session.vietnameseOverride());
    result = session.processKey(st::KeyEvent::of(st::KeyKind::Space));
    checkTrue("live/override-commits", result.commit && result.text == U"á " && !session.vietnameseOverride());
    checkTrue("live/override-word-only", type(session, U"as").text == U"á" && !session.vietnameseOverride());
    session.reset();
    checkTrue("live/no-undo-across-reset", !session.processKey(undo).handled);
    checkTrue("live/empty-override-passes-through", !session.processKey(force).handled);
    type(session, U"nosf");
    checkTrue("live/undo-tone-replacement", session.processKey(undo).text == U"nó");
    checkTrue("live/undo-tone-keystroke", session.processKey(undo).text == U"no");
    session.reset();
    type(session, U"nos");
    session.processKey(st::KeyEvent::of(st::KeyKind::Backspace));
    result = session.processKey(undo);
    checkTrue("live/undo-visible-deletion", result.text == U"nó" && session.literalWord() == U"nos");

    session.reset();
    type(session, U"hoom");
    result = session.processKey(st::KeyEvent::of(st::KeyKind::Left));
    checkTrue("live/caret-left-keeps-preedit", result.handled && !result.commit && result.text == U"hôm" && result.cursor == 2);
    result = session.processKey(st::KeyEvent::of(st::KeyKind::Backspace));
    checkTrue("live/delete-before-caret", result.text == U"hm" && result.cursor == 1 && session.literalWord().empty());
    result = session.processKey(undo);
    checkTrue("live/undo-caret-edit-restores-raw-and-cursor", result.text == U"hôm" && result.cursor == 2 && session.literalWord() == U"hoom");
    result = session.processKey(st::KeyEvent::of(st::KeyKind::Delete));
    checkTrue("live/delete-at-caret", result.text == U"hô" && result.cursor == 2);
    session.processKey(undo);
    result = session.processKey(st::KeyEvent::character_(U'f'));
    checkTrue("live/mark-inside-word", result.text == U"hồm" && result.cursor == 2);
    session.processKey(st::KeyEvent::of(st::KeyKind::End));
    result = session.processKey(st::KeyEvent::of(st::KeyKind::Space));
    checkTrue("live/edited-word-commits-once", result.commit && result.text == U"hồm " && session.finish().text.empty());

    type(session, U"tooi");
    result = session.processKey(st::KeyEvent::of(st::KeyKind::Home));
    checkTrue("live/Home-cursor", result.cursor == 0 && !result.commit);
    result = session.processKey(st::KeyEvent::of(st::KeyKind::Backspace));
    checkTrue("live/Backspace-at-start-does-not-edit-client", result.handled && !result.commit && result.text == U"tôi");
    result = session.processKey(st::KeyEvent::of(st::KeyKind::Delete));
    checkTrue("live/Delete-at-start", result.text == U"ôi" && result.cursor == 0);
    result = session.processKey(st::KeyEvent::character_(U'b'));
    checkTrue("live/insert-at-start", result.text == U"bôi" && result.cursor == 1);
    auto copy = st::KeyEvent::character_(U'c'); copy.ctrl = true;
    result = session.processKey(copy);
    checkTrue("live/application-shortcut-commits-once", !result.handled && result.commit && result.text == U"bôi");
    checkTrue("live/no-undo-after-commit", !session.processKey(undo).handled);

    type(session, U"as");
    auto altGr = force; altGr.altGr = true;
    result = session.processKey(altGr);
    checkTrue("live/AltGr-does-not-force-mode", !result.handled && result.commit && result.text == U"á" && !session.vietnameseOverride());

    // The hook's existing end-of-word edit contract uses the same commands.
    engine.applyOptions({{"method", "telex"}, {"literalWords", "nos"}});
    auto text = typeKeys(engine, U"nos");
    const auto apply = [&](const st::KeyEvent& key) {
        const auto edit = engine.processKey(key);
        if (edit.handled) { text.resize(text.size() - static_cast<std::size_t>(edit.backspaces)); text += edit.text; }
        return edit;
    };
    apply(force);
    checkTrue("live/hook-word-override-ignores-literal-list", text == U"nó");
    apply(undo);
    checkTrue("live/hook-undo-override", text == U"nos");

    engine.reset();
    engine.applyOptions({{"method", "telex"}});
    text = typeKeys(engine, U"as");
    apply(st::KeyEvent::of(st::KeyKind::Escape));
    auto ctrlDown = st::KeyEvent::of(st::KeyKind::Modifier);
    ctrlDown.ctrl = true;
    auto ctrlAltDown = st::KeyEvent::of(st::KeyKind::Modifier);
    ctrlAltDown.ctrl = ctrlAltDown.alt = true;
    auto edit = apply(ctrlDown);
    checkTrue("live/hook-Ctrl-down-keeps-word", !edit.handled && text == U"as" && engine.currentText() == U"as");
    edit = apply(ctrlAltDown);
    checkTrue("live/hook-Alt-down-keeps-word", !edit.handled && text == U"as" && engine.currentText() == U"as");
    edit = apply(force);
    checkTrue("live/hook-force-after-modifiers", edit.handled && text == U"á");
    apply(ctrlAltDown);
    apply(undo);
    checkTrue("live/hook-undo-after-modifiers", text == U"as");

    engine.reset();
    text = typeKeys(engine, U"nos");
    apply(ctrlDown);
    apply(ctrlAltDown);
    apply(undo);
    checkTrue("live/hook-undo-after-modifier-downs", text == U"no");

    engine.reset();
    text = typeKeys(engine, U"as");
    auto ctrlC = st::KeyEvent::character_(U'c');
    ctrlC.ctrl = true;
    edit = apply(ctrlC);
    checkTrue("live/hook-Ctrl-C-passes-through-and-resets", !edit.handled && engine.currentText().empty());
    edit = apply(force);
    checkTrue("live/hook-empty-word-does-not-force", !edit.handled && !engine.vietnameseOverride());

    engine.reset();
    text = typeKeys(engine, U"as");
    auto altGrForce = force;
    altGrForce.altGr = true;
    edit = apply(altGrForce);
    checkTrue("live/hook-AltGr-does-not-force", !edit.handled && !engine.vietnameseOverride());

    session.reset();
    result = type(session, U"tooi,");
    checkTrue("live/punctuation-commits-owned-word", result.commit && result.text == U"tôi,");
    checkTrue("live/no-undo-across-punctuation", !session.processKey(undo).handled);
    type(session, U"as");
    result = session.processKey(force);
    checkTrue("live/override-after-punctuation", result.text == U"á" && result.cursor == 1);
    session.reset();
    type(session, U"test@example.com");
    checkTrue("live/address-suffix-not-learnable", session.literalWord().empty());
    session.processKey(st::KeyEvent::of(st::KeyKind::Space));
    type(session, U"hoom");
    checkTrue("live/learning-after-token-boundary", session.literalWord() == U"hoom");

    auto vni = std::make_unique<st::AutoRuleEngine>();
    vni->applyOptions({{"method", "vni"}, {"literalWords", "no1"}});
    st::CompositionSession vniSession(std::move(vni));
    type(vniSession, U"no1");
    checkTrue("live/forced-VNI-keeps-method", vniSession.processKey(force).text == U"nó");

    std::minstd_rand random(73);
    std::vector<st::KeyEvent> events;
    for (int i = 0; i < 2000; ++i) {
        constexpr std::u32string_view letters = U"nosmafzwhoộạ\U0001f680";
        constexpr st::KeyKind controls[] = {st::KeyKind::Space, st::KeyKind::Backspace,
            st::KeyKind::Left, st::KeyKind::Right, st::KeyKind::Home, st::KeyKind::End,
            st::KeyKind::Delete, st::KeyKind::UndoComposition, st::KeyKind::ForceVietnamese,
            st::KeyKind::Escape, st::KeyKind::Enter};
        const auto index = random() % (letters.size() + std::size(controls));
        events.push_back(index < letters.size() ? st::KeyEvent::character_(letters[index])
            : st::KeyEvent::of(controls[index - letters.size()]));
    }
    auto first = make(), second = make();
    bool deterministic = true, bounded = true;
    for (const auto& event : events) {
        const auto a = first.processKey(event), b = second.processKey(event);
        deterministic &= a.handled == b.handled && a.commit == b.commit && a.text == b.text && a.cursor == b.cursor;
        bounded &= a.text.size() <= 256 && a.cursor <= a.text.size();
    }
    checkTrue("live/edit-sequence-is-deterministic", deterministic);
    checkTrue("live/edit-sequence-keeps-text-and-cursor-bounded", bounded);
}

} // namespace

int main()
{
    testGerman();
    testVietnameseTelex();
    testVietnameseVni();
    testRuleSet();
    testRegistry();
    testAutomatic();
    testAutomaticProfiles();
    testGermanEnglish();
    testCombinedProfiles();
    testComposition();
    testLiveComposition();

    std::printf("\n%d checks, %d failure(s)\n", gChecks, gFailures);
    return gFailures == 0 ? 0 : 1;
}
