// SPDX-License-Identifier: MIT
#include "core/CompositionSession.hpp"
#include "core/RuleEngineRegistry.hpp"
#include "core/accent/AccentRuleEngine.hpp"

#include <iostream>

namespace {

using st::KeyEvent;
using st::KeyKind;
using st::accent::Language;

int checks = 0;
int failures = 0;

void check(std::string_view name, bool passed)
{
    ++checks;
    if (!passed) {
        ++failures;
        std::cerr << "FAIL: " << name << '\n';
    }
}

class HookReplay {
public:
    explicit HookReplay(Language language) : engine(language) {}

    void press(const KeyEvent& key)
    {
        const auto edit = engine.processKey(key);
        if (edit.handled) {
            const auto deleted = static_cast<std::size_t>(edit.backspaces);
            if (deleted > text.size()) {
                check("engine only edits existing characters", false);
                return;
            }
            text.resize(text.size() - deleted);
            text += edit.text;
        } else if (key.kind == KeyKind::Character) {
            text += key.character;
        } else if (key.kind == KeyKind::Space) {
            text += U' ';
        } else if (key.kind == KeyKind::Backspace && !text.empty()) {
            text.pop_back();
        }
    }

    void type(std::u32string_view keys)
    {
        for (const auto character : keys)
            press(character == U' ' ? KeyEvent::of(KeyKind::Space) : KeyEvent::character_(character));
    }

    st::AccentRuleEngine engine;
    std::u32string text;
};

void primitiveCases()
{
    using st::accent::compose;
    using st::accent::lookup;
    using st::accent::matchCase;
    check("unfinished compose is literal", compose(Language::French, U"`g").keys == 0);
    check("invalid compose is literal", compose(Language::French, U"`gn").keys == 0);
    check("grave is distinct from literal prefix",
          compose(Language::French, U"`gE").character == U'È'
          && compose(Language::French, U"`GE").character == U'È'
          && compose(Language::French, U"``").character == U'`');
    check("alternate prefix has both tilde-letter compose and literal escape",
          compose(Language::Spanish, U"~NN", U'~').character == U'Ñ'
          && compose(Language::Spanish, U"~~", U'~').character == U'~');
    check("candidate case maps across a French ligature",
          matchCase(U"COEUR", "cœur") == U"CŒUR" && matchCase(U"Oeuf", "œuf") == U"Œuf"
          && matchCase(U"coEur", "cœur").empty());
    check("mixed case retains per-letter case", matchCase(U"TRes", "très") == U"TRès");
    check("existing non-ASCII spelling stays outside lexical lookup",
          !lookup(Language::French, U"é").confident() && !lookup(Language::French, U"e\u0301").confident());
    check("frequent attested candidates", lookup(Language::French, U"Ca").confident()
          && lookup(Language::Spanish, U"pinguino").confident());
    check("ambiguous words remain literal",
          !lookup(Language::French, U"ou").confident() && !lookup(Language::Spanish, U"mas").confident());
}

void editingCases()
{
    HookReplay replay(Language::French);
    replay.type(U"l'apostrophe `gn `` `'e");
    check("ordinary punctuation and invalid compose stay visible", replay.text == U"l'apostrophe `gn ` é");
    replay.press(KeyEvent::of(KeyKind::Backspace));
    check("backspace deletes one composed character", replay.text == U"l'apostrophe `gn ` ");
    replay.type(U"`'E");
    replay.press(KeyEvent::of(KeyKind::UndoComposition));
    replay.type(U" ");
    check("undo restores raw keys through boundary", replay.text == U"l'apostrophe `gn ` `'E ");
    replay.type(U"`g");
    replay.press(KeyEvent::of(KeyKind::Escape));
    replay.type(U"e ");
    check("Escape cancels a pending sequence losslessly", replay.text.ends_with(U"`ge "));
    replay.type(U"`x`'e ");
    check("valid compose after invalid sequence", replay.text.ends_with(U"`xé "));

    replay.type(U"ca");
    auto shiftEscape = KeyEvent::of(KeyKind::Escape);
    shiftEscape.shift = true;
    check("Shift+Escape remains a system chord", !replay.engine.processKey(shiftEscape).handled);
    replay.type(U" ca");
    replay.press(KeyEvent::of(KeyKind::Escape));
    check("a second Escape is forwarded", !replay.engine.processKey(KeyEvent::of(KeyKind::Escape)).handled);
    replay.type(U" ");

    replay.type(U"`g");
    replay.engine.reset();
    const auto previousField = replay.text;
    replay.text.clear();
    replay.type(U"e ");
    check("focus resets pending compose without changing prior field",
          previousField.ends_with(U"`g") && replay.text == U"e ");
    replay.engine.applyOptions({{"composePrefix", "~"}, {"restoreAccents", "false"}});
    replay.type(U"ca ~'e ~~ `'e");
    check("configurable prefix and compose-only setting", replay.text == U"e ca é ~ `'e");
}

void boundaryCases()
{
    HookReplay replay(Language::French);
    const std::u32string literal = U"ca@example.org https://etudiant.test/tres /tmp/etudiant.txt "
        U"etudiant_count etudiant42 12:30 tres-interesting etudiant.cpp etudiant() tres[0] "
        U"e\u0301tudiant étudiante ";
    replay.type(literal);
    check("technical tokens and existing Unicode are preserved", replay.text == literal);
    replay.type(std::u32string(270, U'x') + U"etudiant etudiant. ");
    check("long tokens suppress conversion until the next boundary",
          replay.text.ends_with(std::u32string(270, U'x') + U"etudiant étudiant. "));
    replay.type(U"`'");
    auto altGr = KeyEvent::character_(U'e');
    altGr.altGr = true;
    replay.press(altGr);
    check("AltGr never completes a compose sequence", replay.text.ends_with(U"`'e"));

    HookReplay grapheme(Language::French);
    grapheme.type(U"prefix ca\u0301");
    check("an external combining mark restores raw spelling", grapheme.text == U"prefix ca\u0301");
    check("a grapheme backspace is forwarded directly",
          !grapheme.engine.processKey(KeyEvent::of(KeyKind::Backspace)).handled);
    const auto afterGrapheme = grapheme.engine.processKey(KeyEvent::character_(U'e'));
    check("an opaque token stays literal after backspace", !afterGrapheme.handled);

    st::CompositionSession session(std::make_unique<st::AccentRuleEngine>(Language::French));
    (void)session.processKey(KeyEvent::character_(U'`'));
    (void)session.processKey(KeyEvent::character_(U'\''));
    const auto preedit = session.processKey(KeyEvent::character_(U'e'));
    check("native composition cursor uses codepoints", preedit.handled && !preedit.commit
          && preedit.cursor == 1 && preedit.text == U"é");
    const auto committed = session.processKey(KeyEvent::of(KeyKind::Enter));
    check("native Enter commits once",
          committed.commit && !committed.handled && committed.text == U"é" && session.finish().text.empty());

    (void)session.processKey(KeyEvent::character_(U'`'));
    session.reset();
    check("native reset clears pending prefix",
          session.processKey(KeyEvent::character_(U'e')).text == U"e" && session.finish().text == U"e");

    (void)session.processKey(KeyEvent::character_(U'`'));
    altGr.character = U'€';
    const auto forwarded = session.processKey(altGr);
    check("native AltGr forwards the actual key after committing prior text",
          forwarded.commit && !forwarded.handled && forwarded.text == U"`");

    for (int count = 0; count < 65; ++count)
        (void)session.processKey(KeyEvent::character_(U'x'));
    const auto forwardedBackspace = session.processKey(KeyEvent::of(KeyKind::Backspace));
    check("native Backspace leaves committed long-token deletion to the client",
          !forwardedBackspace.commit && !forwardedBackspace.handled);
    std::u32string suffix;
    for (const auto character : std::u32string_view(U"etudiant")) {
        const auto typed = session.processKey(KeyEvent::character_(character));
        if (typed.commit)
            suffix += typed.text;
    }
    suffix += session.finish().text;
    check("native long-token suffix stays literal after Backspace", suffix == U"etudiant");
}

void frenchCases()
{
    auto& registry = st::RuleEngineRegistry::instance();
    registry.registerBuiltins();
    auto engine = registry.create("fr");
    check("French is a selectable standalone engine", engine && engine->id() == "fr"
          && engine->displayName() == "French" && engine->badge() == "FR");
    st::CompositionSession session(std::move(engine));
    for (const auto character : std::u32string_view(U"l’etudiant"))
        (void)session.processKey(KeyEvent::character_(character));
    const auto committed = session.processKey(KeyEvent::of(KeyKind::Space));
    check("French elision commits with its original apostrophe",
          committed.handled && committed.commit && committed.text == U"l’étudiant ");

    HookReplay inventory(Language::French);
    inventory.type(U"`'e`ge`^e`:e`ga`^a`:a`^i`:i`^o`:o`gu`^u`:u`:y`,c`&o`&a");
    check("full French compose inventory", inventory.text == U"éèêëàâäîïôöùûüÿçœæ");
    inventory.type(U" `'E`gE`^E`:E`gA`^A`:A`^I`:I`^O`:O`gU`^U`:U`:Y`,C`&O`&A");
    check("full uppercase French compose inventory", inventory.text == U"éèêëàâäîïôöùûüÿçœæ ÉÈÊËÀÂÄÎÏÔÖÙÛÜŸÇŒÆ");

    HookReplay prose(Language::French);
    prose.type(U"Bonjour, comment ca va? Je suis etudiant. C'est tres interessant! ");
    check("French lexical restoration in sentences",
          prose.text == U"Bonjour, comment ça va? Je suis étudiant. C'est très intéressant! ");
    prose.type(U"(Ca) TRES InTeReSsAnT l'etudiant ");
    check("French lexical case, parentheses and ASCII elision",
          prose.text.ends_with(U"(Ça) TRÈS InTéReSsAnT l'étudiant "));
    prose.type(U"ou a du sur coeur oeuf deja-vu manana tambien moechte heens ");
    check("French abstains on ambiguity and unrelated languages",
          prose.text.ends_with(U"ou a du sur coeur oeuf deja-vu manana tambien moechte heens "));
    prose.type(U"o`gu `ga d`^u s`^ur ");
    check("explicit accents resolve French homographs", prose.text.ends_with(U"où à dû sûr "));
    prose.type(U"ÉTUdiant ou\u0300 ");
    check("precomposed and decomposed spellings stay literal", prose.text.ends_with(U"ÉTUdiant ou\u0300 "));
    prose.type(U"etudiant");
    prose.press(KeyEvent::of(KeyKind::Escape));
    prose.type(U" ");
    check("French lexical Escape preserves raw through commit", prose.text.ends_with(U"etudiant "));
}

void spanishCases()
{
    auto& registry = st::RuleEngineRegistry::instance();
    registry.registerBuiltins();
    auto engine = registry.create("es");
    check("Spanish is a selectable standalone engine", engine && engine->id() == "es"
          && engine->displayName() == "Spanish" && engine->badge() == "ES");
    st::CompositionSession session(std::move(engine));
    for (const auto character : std::u32string_view(U"manana"))
        (void)session.processKey(KeyEvent::character_(character));
    const auto committed = session.processKey(KeyEvent::of(KeyKind::Space));
    check("Spanish words commit once with the separator",
          committed.commit && committed.text == U"mañana " && session.finish().text.empty());

    HookReplay inventory(Language::Spanish);
    inventory.type(U"`'a`'e`'i`'o`'u`:u`~n`?`!");
    check("full Spanish compose inventory", inventory.text == U"áéíóúüñ¿¡");
    inventory.type(U" `'A`'E`'I`'O`'U`:U`~N");
    check("full uppercase Spanish compose inventory", inventory.text == U"áéíóúüñ¿¡ ÁÉÍÓÚÜÑ");

    HookReplay prose(Language::Spanish);
    prose.type(U"Buenos dias! Manana tambien hablo espanol. Corazon, PINGUINO. ");
    check("Spanish lexical restoration in sentences with case and punctuation",
          prose.text == U"Buenos días! Mañana también hablo español. Corazón, PINGÜINO. ");
    prose.type(U"`?Manana? `!Buenos dias! Hola? ¿Tambien? ");
    check("Spanish inverted marks require explicit compose",
          prose.text.ends_with(U"¿Mañana? ¡Buenos días! Hola? ¿También? "));
    prose.type(U"si el tu te mas solo etudiant tres moechte heens ");
    check("Spanish abstains on ambiguous forms and unrelated languages",
          prose.text.ends_with(U"si el tu te mas solo etudiant tres moechte heens "));
    prose.type(U"manana@example.org /tmp/espanol.md pinguino_2 manana42 MAÑANA man\u0303ana ");
    check("Spanish technical tokens and existing accents stay literal",
          prose.text.ends_with(U"manana@example.org /tmp/espanol.md pinguino_2 manana42 MAÑANA man\u0303ana "));

    prose.type(U"manana");
    auto undo = KeyEvent::character_(U'z');
    undo.ctrl = undo.alt = true;
    prose.press(undo);
    prose.type(U" ");
    check("Spanish Ctrl+Alt+Z preserves the raw word", prose.text.ends_with(U"manana "));
    prose.type(U"`~n");
    prose.press(KeyEvent::of(KeyKind::Backspace));
    prose.type(U"n ");
    check("Spanish Backspace removes a composed key without restarting it",
          prose.text.ends_with(U"manana n "));
    prose.type(U"`~");
    prose.engine.reset();
    prose.type(U"n ");
    check("Spanish focus reset isolates pending keys", prose.text.ends_with(U"`~n "));
}

} // namespace

int main()
{
    primitiveCases();
    editingCases();
    boundaryCases();
    frenchCases();
    spanishCases();
    std::cout << checks << " accent checks, " << failures << " failure(s)\n";
    return failures == 0 ? 0 : 1;
}
