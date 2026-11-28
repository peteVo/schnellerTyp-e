// SPDX-License-Identifier: MIT
#include "core/CompositionSession.hpp"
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

} // namespace

int main()
{
    primitiveCases();
    editingCases();
    boundaryCases();
    std::cout << checks << " accent checks, " << failures << " failure(s)\n";
    return failures == 0 ? 0 : 1;
}
