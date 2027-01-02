// SPDX-License-Identifier: MIT
#include "core/auto/AutoRuleEngine.hpp"

#include "core/accent/AccentLexicon.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <string_view>
#include <vector>

namespace st {
namespace {

constexpr auto frenchOrSpanish = AutoLanguage::French | AutoLanguage::Spanish;

struct LexiconEntry {
    std::string_view word;
    int frequency;
};

// The frequency tables have their own CC BY-SA 4.0 attribution. The engine
// code is MIT; see data/NOTICE-wordfreq.md and tools/generate-frequency-data.py.
#include "core/auto/FrequencyData.inc"
#include "core/auto/data/GermanContext.inc"
#include "core/auto/data/GermanSharpS.inc"
#include "core/auto/data/GermanAdjectives.inc"
#include "core/auto/data/GermanNouns.inc"

char32_t lowerLatin(char32_t c)
{
    if (c < 0x80)
        return unicode::toLowerAscii(c);
    if (const auto letter = vn::decompose(c))
        return vn::compose(letter->letter.base, letter->letter.mark, letter->tone, false);
    if (c == U'ẞ')
        return U'ß';
    if (c >= U'À' && c <= U'Þ' && c != U'×')
        return c + 32;
    return c;
}

std::u32string lower(std::u32string_view word)
{
    std::u32string result(word);
    std::transform(result.begin(), result.end(), result.begin(), lowerLatin);
    return result;
}

// wordfreq case-folds sharp S to "ss". Keep that normalization in lookup
// keys only: the candidate shown to the user must retain its German spelling.
std::u32string frequencyKey(std::u32string_view word)
{
    std::u32string result;
    result.reserve(word.size());
    for (const auto character : word) {
        const auto c = lowerLatin(character);
        if (c == U'ß')
            result += U"ss";
        else
            result.push_back(c);
    }
    return result;
}

template<std::size_t N>
int frequencyByKey(const std::array<LexiconEntry, N>& dictionary, std::string_view key)
{
    const auto it = std::lower_bound(dictionary.begin(), dictionary.end(), key,
                                   [](const LexiconEntry& entry, std::string_view value) {
                                       return entry.word < value;
                                   });
    return it != dictionary.end() && it->word == key ? it->frequency : 0;
}

template<std::size_t N>
int frequency(const std::array<LexiconEntry, N>& dictionary, std::u32string_view word)
{
    // Most input prefixes already fit the UTF-8 key buffer as ASCII.
    // Fall back to the full Unicode fold for sharp S and marked letters.
    std::array<char, accent::MaxWordLength> key;
    if (word.size() <= key.size()) {
        std::size_t n = 0;
        for (const auto c : word) {
            if (c >= 0x80)
                break;
            key[n++] = static_cast<char>(unicode::toLowerAscii(c));
        }
        if (n == word.size())
            return frequencyByKey(dictionary, std::string_view(key.data(), n));
    }
    return frequencyByKey(dictionary, unicode::toUtf8(frequencyKey(word)));
}

int foldedScore(accent::Language language, std::u32string_view word)
{
    const auto forms = accent::lookup(language, word);
    return std::max(forms.rawScore, forms.accentScore);
}

int germanFrequency(std::u32string_view word, bool linkingS)
{
    if (const int direct = frequency(kGermanWords, word))
        return direct;
    // German compounds need not occur in a capped whole-word table. Recognize
    // two attested parts, including verb stems such as füll(en) + Menge.
    int compound = 0;
    for (std::size_t split = 3; split + 3 <= word.size(); ++split) {
        const auto head = word.substr(0, split);
        const auto tail = word.substr(split);
        const int right = frequency(kGermanWords, tail);
        if (right < 350)
            continue;
        int left = std::max(frequency(kGermanWords, head),
                            frequency(kGermanWords, std::u32string(head) + U"en"));
        // A linking s need not belong to either noun (Frühling + s + Rolle).
        if (linkingS && head.size() >= 5 && head.ends_with(U's'))
            left = std::max(left, frequency(kGermanWords, head.substr(0, head.size() - 1)));
        if (left >= 350)
            compound = std::max(compound, std::min(left, right) - 40);
    }
    return compound;
}

bool germanParts(std::u32string_view word)
{
    // Both components must stand on their own. Never infer a missing
    // ending or linking letter when accepting weaker evidence.
    for (std::size_t split = 4; split + 4 <= word.size(); ++split)
        if (frequency(kGermanWords, word.substr(0, split)) >= 320
            && frequency(kGermanWords, word.substr(split)) >= 320)
            return true;
    return false;
}

// Compare the typed word with a German lookup key even when German is
// disabled. This evidence may only protect the next literal spelling.
int germanCueScore(std::u32string_view word)
{
    const int plain = frequency(kGermanWords, word);
    if (word.size() < 3 || word.size() > accent::MaxWordLength)
        return plain;
    std::array<char32_t, accent::MaxWordLength> key;
    std::size_t n = 0;
    for (const auto c : word) {
        const auto letter = unicode::toLowerAscii(c);
        if (n && letter == U'e') {
            auto& previous = key[n - 1];
            if (previous == U'a' || previous == U'o' || previous == U'u') {
                previous = previous == U'a' ? U'ä' : previous == U'o' ? U'ö' : U'ü';
                continue;
            }
        }
        key[n++] = letter;
    }
    return n == word.size() ? plain
        : std::max(plain, frequency(kGermanWords, std::u32string_view(key.data(), n)));
}

bool longUmlaut(std::u32string_view word, std::u32string_view rendered)
{
    return word.size() >= 7 && rendered != word && rendered.find_first_of(U"äöüÄÖÜ") != std::u32string::npos
        && std::none_of(word.begin() + 1, word.end(), unicode::isAsciiUpper);
}

bool germanNounFamily(std::u32string_view rendered)
{
    const auto spelling = unicode::toUtf8(rendered);
    const auto listed = [&](const auto& nouns, std::string_view suffix) {
        return spelling.ends_with(suffix)
            && std::binary_search(nouns.begin(), nouns.end(),
                                  std::string_view(spelling).substr(0, spelling.size() - suffix.size()));
    };
    // Each table verifies the base, genitive in -s and all accepted
    // plural forms independently. Never transfer an ending across tables.
    return listed(kGermanNounsN, "") || listed(kGermanNounsN, "s") || listed(kGermanNounsN, "n")
        || listed(kGermanNounsEn, "") || listed(kGermanNounsEn, "s")
        || listed(kGermanNounsEn, "e") || listed(kGermanNounsEn, "en");
}

bool germanAdjectiveFamily(std::u32string_view rendered)
{
    const auto spelling = unicode::toUtf8(rendered);
    const auto listed = [](std::string_view stem) {
        return std::binary_search(kGermanAdjectiveStems.begin(), kGermanAdjectiveStems.end(), stem);
    };
    if (listed(spelling))
        return true;
    for (const std::string_view ending : {"e", "em", "en", "er", "es"}) {
        if (spelling.ends_with(ending))
            return listed(std::string_view(spelling).substr(0, spelling.size() - ending.size()));
    }
    return false;
}

bool resolveAdjective(std::u32string& rendered)
{
    if (germanAdjectiveFamily(rendered))
        return true;
    // Two pairs can have different roles (bäuerlich). Restore one
    // literal digraph only if the resulting full form is attested.
    const auto first = rendered.find_first_of(U"äöü");
    const auto last = rendered.find_last_of(U"äöü");
    if (first == last || rendered.find_first_of(U"äöü", first + 1) != last)
        return false;
    for (const auto i : {first, last}) {
        auto variant = rendered;
        variant.replace(i, 1, rendered[i] == U'ä' ? U"ae" : rendered[i] == U'ö' ? U"oe" : U"ue");
        if (germanAdjectiveFamily(variant)) {
            rendered = std::move(variant);
            return true;
        }
    }
    return false;
}

bool listedSharpS(std::u32string_view word)
{
    const auto spelling = unicode::toUtf8(lower(word));
    return std::binary_search(kGermanSharpSWords.begin(), kGermanSharpSWords.end(), spelling);
}

bool sharpSNounFamily(std::u32string_view rendered)
{
    const auto spelling = unicode::toUtf8(lower(rendered));
    const auto it = std::lower_bound(kGermanSharpSNouns.begin(), kGermanSharpSNouns.end(), spelling,
        [](auto index, std::string_view key) { return kGermanSharpSWords[index] < key; });
    return it != kGermanSharpSNouns.end() && kGermanSharpSWords[*it] == spelling;
}

bool resolveMixedSharpS(std::u32string& rendered)
{
    // Two digraphs can play different roles in a compound. Try only
    // undoing one actual conversion, keeping all umlaut decisions.
    const auto first = rendered.find(U'ß');
    const auto second = rendered.rfind(U'ß');
    if (first == second || first == 0 || rendered.find(U'ß', first + 1) != second)
        return false;
    auto left = rendered;
    auto right = rendered;
    left.replace(first, 1, U"ss");
    right.replace(second, 1, U"ss");
    const bool leftKnown = listedSharpS(left);
    if (leftKnown == listedSharpS(right))
        return false;
    rendered = leftKnown ? std::move(left) : std::move(right);
    return true;
}

int germanContextScore(std::u32string_view word, std::u32string_view rendered)
{
    if (const int score = frequency(kGermanContextWords, rendered))
        return score;
    // The supplemental table rules out competing spellings for a whole
    // word only. Recheck the new surface before using a shorter stem.
    if (rendered.size() < 8 || lower(word).find(U"ss") != std::u32string::npos
        || frequency(kEnglishWords, word) || germanParts(word))
        return 0;
    if (!unicode::isAsciiUpper(word.front())) {
        for (const std::u32string_view suffix : {U"e", U"em", U"en", U"er", U"es"}) {
            if (!rendered.ends_with(suffix))
                continue;
            const auto stem = rendered.substr(0, rendered.size() - suffix.size());
            if (stem.ends_with(U"ig") || stem.ends_with(U"lich") || stem.ends_with(U"isch")
                || stem.ends_with(U"bar"))
                return frequency(kGermanContextWords, stem);
        }
        return 0;
    }
    // Accept a single rare noun component next to an independently
    // attested common word. Never chain weak parts or invent a join.
    int score = 0;
    for (std::size_t split = 4; split + 4 <= rendered.size(); ++split) {
        const auto left = rendered.substr(0, split);
        const auto right = rendered.substr(split);
        if (frequency(kGermanWords, left) >= 350)
            score = std::max(score, frequency(kGermanContextWords, right));
        if (frequency(kGermanWords, right) >= 350)
            score = std::max(score, frequency(kGermanContextWords, left));
    }
    return score;
}

int germanInflection(std::u32string_view word)
{
    // At most one adjective ending or genitive s. An inflected compound
    // must pay both the compound and inflection penalties.
    for (const std::u32string_view suffix : {U"e", U"em", U"en", U"er", U"es", U"s"}) {
        if (word.ends_with(suffix)) {
            const int stem = germanFrequency(word.substr(0, word.size() - suffix.size()), true);
            if (stem >= 350)
                return stem - 40;
        }
    }
    return 0;
}

bool wordCharacter(char32_t c)
{
    return unicode::isAsciiAlpha(c) || vn::decompose(c).has_value()
           || c == U'ä' || c == U'Ä' || c == U'ö' || c == U'Ö'
           || c == U'ü' || c == U'Ü' || c == U'ß' || c == U'ẞ';
}

bool europeanWordCharacter(char32_t c)
{
    return wordCharacter(c) || accent::isAccentLetter(c);
}

bool commandOption(std::u32string_view word)
{
    if (!word.starts_with(U'-'))
        return false;
    word.remove_prefix(word.starts_with(U"--") ? 2 : 1);
    return !word.empty() && unicode::isAsciiAlpha(word.front())
        && std::all_of(word.begin(), word.end(), [](char32_t c) {
            return unicode::isAsciiAlpha(c) || unicode::isAsciiDigit(c) || c == U'-';
        });
}

char32_t codeDelimiter(char32_t key)
{
    switch (key) {
    case U'[': return U']';
    case U'{': return U'}';
    case U'`': return U'`';
    default: return 0;
    }
}

bool frenchUnaccentedEnding(const accent::Candidates& accents)
{
    if (accents.runnerUp == 0 || accents.accentScore - accents.runnerUp < 45
        || accents.accentScore - accents.rawScore < 85)
        return false;
    const auto ending = [](std::string_view word) {
        if (word.ends_with('s'))
            word.remove_suffix(1);
        return word;
    };
    return ending(accents.accented).ends_with('e') && ending(accents.runnerUpSpelling).ends_with("é");
}

// Only choose between two attested inflections. Plain verbs such as
// "parle" remain subject to the normal raw-spelling veto.
bool frenchVerb(accent::Candidates& forms, bool participle)
{
    if (forms.runnerUp < 325 || forms.runnerUp < forms.rawScore + 85)
        return false;
    const auto present = [](std::string_view word) { return word.ends_with('e'); };
    const auto past = [](std::string_view word) { return word.ends_with("é"); };
    if (!(present(forms.accented) && past(forms.runnerUpSpelling))
        && !(past(forms.accented) && present(forms.runnerUpSpelling)))
        return false;
    if (past(forms.accented) != participle) {
        std::swap(forms.accented, forms.runnerUpSpelling);
        std::swap(forms.accentScore, forms.runnerUp);
    }
    return true;
}

bool frenchAuxiliary(std::u32string_view word)
{
    return word == U"avons" || word == U"avez" || word == U"ont" || word == U"avait"
        || word == U"avoir" || word == U"avais" || word == U"avaient" || word == U"aurait"
        || word == U"aurais" || word == U"auront" || word == U"auriez";
}

bool frenchVerbStem(std::u32string_view base)
{
    // Check three forms independently to exclude nouns like dossier.
    if (base.size() < 3 || base != lower(base))
        return false;
    const auto stem = std::u32string(base);
    constexpr auto language = accent::Language::French;
    return accent::lookup(language, stem + U"er").rawScore >= 350
        && accent::lookup(language, stem + U"ent").rawScore >= 300
        && accent::spellingScore(language, stem + U'é') >= 325;
}

bool regularFrenchVerb(std::u32string_view word)
{
    const auto suffix = word.ends_with(U"er") ? 2u : word.ends_with(U"ent") ? 3u : 0u;
    return suffix && word.size() <= 15 && !frequency(kEnglishWords, word)
        && frenchVerbStem(word.substr(0, word.size() - suffix));
}

int exactFormScore(accent::Language language, std::u32string_view form)
{
    if (std::all_of(form.begin(), form.end(), unicode::isAsciiAlpha))
        return accent::lookup(language, form).rawScore;
    return accent::spellingScore(language, form);
}

bool frenchThirdPerson(std::u32string_view word)
{
    // Verify both the infinitive and the third-person plural. A final
    // -it alone would also match nouns such as produit and récit.
    const bool alternating = word.ends_with(U"vient") || word.ends_with(U"tient");
    if (!alternating && !word.ends_with(U"it"))
        return false;
    const std::u32string stem(word.substr(0, word.size() - (alternating ? 4 : 2)));
    constexpr auto french = accent::Language::French;
    return exactFormScore(french, stem + (alternating ? U"enir" : U"ir")) >= 350
        && exactFormScore(french, stem + (alternating ? U"iennent" : U"issent")) >= 300;
}

bool spanishConditional(std::u32string_view word, const accent::Candidates& forms)
{
    // The regular conditional retains the infinitive, including its r.
    if (word.size() < 5 || !word.ends_with(U"ria") || forms.runnerUp
        || forms.accentScore < 350 || !forms.accented.ends_with("ría"))
        return false;
    const std::u32string verb(word.substr(0, word.size() - 2));
    constexpr auto spanish = accent::Language::Spanish;
    return (verb.ends_with(U"ar") || verb.ends_with(U"er") || verb.ends_with(U"ir"))
        && accent::lookup(spanish, verb).rawScore >= 350
        && accent::spellingScore(spanish, verb + U"ían") >= 300;
}

bool derivedAdverb(accent::Language language, std::u32string_view word)
{
    // Require the same stem and accents in both numbers of the
    // adjective. Simply ending in -ment would also admit gouvernement.
    const bool french = language == accent::Language::French;
    const std::u32string_view suffix = french ? U"ment" : U"mente";
    if (!word.ends_with(suffix) || word.size() < suffix.size() + 4 || word != lower(word))
        return false;
    word.remove_suffix(suffix.size());
    const bool consonant = !french && word.ends_with(U'l');
    if (!consonant && !word.ends_with(U'e') && (french || !word.ends_with(U'a')))
        return false;
    return exactFormScore(language, word) >= 350
        && exactFormScore(language, std::u32string(word) + (consonant ? U"es" : U"s")) >= 300;
}

// A nonfinite verb can introduce à or más. Match the stem in both
// directions without inventing a spelling for the verb itself.
bool nonfiniteVerb(accent::Language language, std::u32string_view word)
{
    if (word.size() < 5 || word.size() > 16)
        return false;
    const auto pair = [&](std::u32string_view infinitive, std::u32string_view participle) {
        auto from = infinitive;
        auto to = participle;
        if (word.ends_with(participle))
            std::swap(from, to);
        if (word.size() < from.size() + 3 || !word.ends_with(from) || word != lower(word))
            return false;
        auto stem = std::u32string(word.substr(0, word.size() - from.size()));
        return exactFormScore(language, stem.append(to)) >= 325;
    };
    if (language == accent::Language::French) {
        // A present participle is invariable. A plural or feminine
        // variant is evidence for a competing noun or adjective.
        if (word.ends_with(U"ant") && (exactFormScore(language, std::u32string(word) + U's')
                                      || exactFormScore(language, std::u32string(word) + U'e')))
            return false;
        return pair(U"ir", U"ant") || pair(U"ir", U"issant") || pair(U"re", U"ant")
            || (word.ends_with(U"ant") && pair(U"er", U"ant"));
    }
    return pair(U"ar", U"ando") || pair(U"er", U"iendo") || pair(U"ir", U"iendo");
}

bool frenchParticipleAgreement(std::u32string_view word, const accent::Candidates& forms)
{
    constexpr auto language = accent::Language::French;
    const auto stem = std::u32string(word);
    const auto past = std::string(forms.accented);
    const auto feminine = accent::lookup(language, stem + U'e');
    const auto plural = accent::lookup(language, stem + U's');
    return feminine.accentScore >= 325 && feminine.accented == past + "e"
        && plural.accentScore >= 300 && plural.accented == past + "s";
}

bool shortFrenchParticiple(std::u32string_view word, const accent::Candidates& forms)
{
    // Four-letter words compete with common English words. Only give
    // agreement evidence to regular verbs with the same stem throughout.
    return word.size() == 4 && word.ends_with(U'e') && !forms.runnerUp && forms.accentScore >= 350
        && forms.accented == unicode::toUtf8(word.substr(0, 3)) + "é"
        && accent::lookup(accent::Language::French, std::u32string(word) + U'r').rawScore >= 350
        && frenchParticipleAgreement(word, forms);
}

bool frenchPassive(std::u32string_view word, accent::Candidates& forms, bool allowTie)
{
    // Être also takes adjectives. Require independent feminine and plural
    // forms of a regular participle before using agreement as evidence.
    constexpr auto language = accent::Language::French;
    if (!word.ends_with(U'e'))
        return false;
    auto past = forms;
    if (past.runnerUp && !frenchVerb(past, true))
        return false;
    const int margin = allowTie ? 55 : 0;
    if (past.accentScore < std::max(350, past.rawScore - margin) || !past.accented.ends_with("é"))
        return false;
    // A stem can carry its own accent. Verify the exact infinitive and
    // both agreement forms before changing the winning spelling.
    const auto infinitive = accent::lookup(language, std::u32string(word) + U'r');
    auto stem = past.accented;
    stem.remove_suffix(std::string_view("é").size());
    if (stem == unicode::toUtf8(word.substr(0, word.size() - 1))) {
        if (infinitive.rawScore < 350)
            return false;
    } else if (infinitive.accentScore < 350 || !infinitive.accented.ends_with("er")
               || infinitive.accented.substr(0, infinitive.accented.size() - 2) != stem) {
        return false;
    }
    for (const char suffix : {'e', 's'}) {
        const auto other = accent::lookup(language, std::u32string(word) + static_cast<char32_t>(suffix));
        if (other.accentScore < 325 || !other.accented.ends_with(suffix)
            || other.accented.substr(0, other.accented.size() - 1) != past.accented)
            return false;
        // A common present tense can outrank the participle. Prefer
        // both agreement forms to win independently by 0.20 Zipf.
        if (past.accentScore < past.rawScore
            && other.accentScore < std::max(other.rawScore, other.runnerUp) + 20) {
            // The plural also competes with the second person present.
            // Corroborate a regular stem with -ant and -ées instead.
            if (suffix != 's' || frequency(kEnglishWords, word) || frequency(kGermanWords, word)
                || stem != unicode::toUtf8(word.substr(0, word.size() - 1))
                || accent::lookup(language, std::u32string(word.substr(0, word.size() - 1)) + U"ant").rawScore < 350)
                return false;
            const auto femininePlural = accent::lookup(language, std::u32string(word) + U"es");
            if (femininePlural.accentScore < 325 || femininePlural.accented != std::string(past.accented) + "es")
                return false;
        }
    }
    forms = past;
    return true;
}

bool frenchPluralPassive(std::u32string_view word, const accent::Candidates& forms)
{
    // The plural may also be a plain adjective. Require the plural to
    // lead on its own and the singular to pass the entire family check.
    if (!word.ends_with(U"es") || !forms.accented.ends_with("és")
        || forms.accentScore < 325 || forms.accentScore <= forms.rawScore
        || forms.accentScore <= forms.runnerUp)
        return false;
    word.remove_suffix(1);
    auto singular = accent::lookup(accent::Language::French, word);
    return frenchPassive(word, singular, true)
        && singular.accented == forms.accented.substr(0, forms.accented.size() - 1);
}

bool spanishPreterite(std::u32string_view word, accent::Candidates& forms)
{
    // After a third-person cue, prefer the preterite over a first person or
    // competing noun only for a regular -ar verb with independent evidence.
    constexpr auto language = accent::Language::Spanish;
    if (!word.ends_with(U'o') || (!forms.accented.ends_with("ó") && !forms.runnerUpSpelling.ends_with("ó")))
        return false;
    const auto stem = std::u32string(word.substr(0, word.size() - 1));
    const int infinitive = accent::lookup(language, stem + U"ar").rawScore;
    if (infinitive < 350)
        return false;
    const auto past = unicode::toUtf8(stem) + "ó";
    if (word.size() == 4)
        return forms.accented == past && !forms.runnerUp && forms.accentScore >= 350
            && accent::lookup(language, stem + U"aron").rawScore >= 325
            && accent::lookup(language, stem + U"ado").rawScore >= 350;
    // Without a strong preterite plural, require both a common infinitive
    // and participle. Never displace a stronger literal with this evidence.
    if (forms.accentScore < 350 || accent::lookup(language, stem + U"aron").rawScore < 325)
        return forms.accented == past && forms.accentScore >= 325 && forms.accentScore > forms.rawScore
            && infinitive >= 400 && accent::lookup(language, stem + U"ado").rawScore >= 400;
    if (forms.accented == past)
        return true;
    if (forms.runnerUpSpelling != past || forms.runnerUp < 350)
        return false;
    std::swap(forms.accented, forms.runnerUpSpelling);
    std::swap(forms.accentScore, forms.runnerUp);
    return true;
}

bool spanishDeterminer(std::u32string_view word)
{
    return word == U"el" || word == U"una" || word == U"los" || word == U"las"
        || word == U"unos" || word == U"unas";
}

bool frenchParticipleEnding(std::u32string_view word, bool plural)
{
    // Naître has no regular -er infinitive. Its four participles can
    // introduce a location after the matching form of être.
    if (plural ? (word == U"nés" || word == U"nées") : (word == U"né" || word == U"née"))
        return true;
    if (word.size() < 5 || word.ends_with(U's') != plural || word != lower(word))
        return false;
    if (plural)
        word.remove_suffix(1);
    if (word.ends_with(U"ée"))
        word.remove_suffix(1);
    else if (!plural || !word.ends_with(U'é'))
        return false;
    const auto infinitive = std::u32string(word.substr(0, word.size() - 1)) + U"er";
    constexpr auto language = accent::Language::French;
    return exactFormScore(language, infinitive) >= 325;
}

bool frenchIrregularAgreement(std::u32string_view word, bool plural)
{
    if (word.size() < 4 || word != lower(word) || (plural && !word.ends_with(U's')))
        return false;
    // Test the infinitive as well as both agreement forms. An adjective
    // such as petit also has a feminine and a plural.
    constexpr auto language = accent::Language::French;
    const auto family = [](std::u32string_view form) {
        if (form.ends_with(U'e'))
            form.remove_suffix(1);
        const auto matches = [form](std::u32string_view ending, std::u32string_view replacement) {
            if (!form.ends_with(ending))
                return false;
            auto infinitive = std::u32string(form.substr(0, form.size() - ending.size()));
            return exactFormScore(language, infinitive.append(replacement)) >= 350;
        };
        if (!matches(U"i", U"ir") && !matches(U"u", U"ir") && !matches(U"u", U"re")
            && !matches(U"it", U"ire") && !matches(U"ert", U"rir")
            && !matches(U"is", U"ettre") && !matches(U"is", U"endre"))
            return false;
        const auto stem = std::u32string(form);
        return exactFormScore(language, stem) >= 350
            && exactFormScore(language, stem + U'e') >= 325
            && exactFormScore(language, stem + (form.ends_with(U's') ? U"es" : U"s")) >= 300;
    };
    // Partis loses its plural s, but remis keeps it in the singular.
    return family(plural ? word.substr(0, word.size() - 1) : word)
        || (plural && word.ends_with(U"is") && family(word));
}

bool spanishNumberPair(std::u32string_view word, bool plural)
{
    // Only regular vowel + s pairs, with the same stress in both forms.
    if (word.ends_with(U's') != plural)
        return false;
    if (plural)
        word.remove_suffix(1);
    if (word.size() < 4 || word != lower(word)
        || std::u32string_view(U"aeo").find(word.back()) == std::u32string_view::npos)
        return false;
    std::u32string other(word);
    if (!plural)
        other.push_back(U's');
    constexpr auto language = accent::Language::Spanish;
    return exactFormScore(language, other) >= 300;
}

bool spanishCountedPlural(std::u32string_view word)
{
    if (word.size() < 4 || !word.ends_with(U's') || word != lower(word))
        return false;
    // In addition to vowel + s, check the consonant + es and z -> ces
    // plurals. The singular must be common with the same written accents.
    constexpr auto language = accent::Language::Spanish;
    const auto attested = [](std::u32string_view singular) {
        return exactFormScore(language, singular) >= 400;
    };
    if (std::u32string_view(U"aeiouáéíóú").find(word[word.size() - 2]) != std::u32string_view::npos
        && attested(word.substr(0, word.size() - 1)))
        return true;
    if (!word.ends_with(U"es") || word.size() < 5)
        return false;
    word.remove_suffix(2);
    if (word.ends_with(U'c'))
        return attested(std::u32string(word.substr(0, word.size() - 1)) + U'z');
    return std::u32string_view(U"dlmnrs").find(word.back()) != std::u32string_view::npos && attested(word);
}

bool spanishSingularNoun(std::u32string_view word, bool feminine)
{
    if (word.size() < 4 || word != lower(word) || (feminine && word.ends_with(U'o')))
        return false;
    constexpr auto language = accent::Language::Spanish;
    const auto stem = std::u32string(word);
    // Do not infer the role from number alone for a regular present
    // tense with the same spelling as the noun.
    if (word.ends_with(U'a') && exactFormScore(language, stem + U'r') >= 325
        && exactFormScore(language, stem + U'n') >= 300)
        return false;
    return spanishNumberPair(word, false)
        || (std::u32string_view(U"djlmnr").find(word.back()) != std::u32string_view::npos
            && exactFormScore(language, stem + U"es") >= 325);
}

bool spanishAdjective(std::u32string_view word, const accent::Candidates& forms)
{
    // A verb can share one surface form with an adjective. Require the
    // same accented stem in both genders and both numbers independently.
    if (word.size() < 4 || forms.accentScore < 300
        || (forms.runnerUp && !forms.runnerUpSpelling.ends_with("ó")))
        return false;
    const auto size = word.size() - (word.ends_with(U's') ? 2 : 1);
    if (size < 3 || (word[size] != U'a' && word[size] != U'o'))
        return false;
    const auto stem = std::u32string(word.substr(0, size));
    const auto accented = unicode::fromUtf8(forms.accented).substr(0, size);
    if (accented == stem)
        return false;
    int total = 0;
    for (const auto suffix : {U"o", U"a", U"os", U"as"}) {
        const auto form = word.substr(size) == suffix ? forms
            : accent::lookup(accent::Language::Spanish, stem + suffix);
        if (form.accentScore < 300 || form.accentScore < std::max(form.rawScore, form.runnerUp) + 20
            || form.accented != unicode::toUtf8(accented + suffix))
            return false;
        total += form.accentScore;
    }
    // A rarer plural needs support from the rest of the paradigm.
    return total >= 4 * 350;
}

bool spanishNominal(const accent::Candidates& forms)
{
    // A determiner favours initial or internal stress over a competing
    // preterite in -ó. Require a clear lead over the literal spelling.
    if (forms.accentScore < 315 || forms.accentScore < forms.rawScore + 55
        || forms.accented.ends_with("ó")
        || (forms.runnerUp != 0 && !forms.runnerUpSpelling.ends_with("ó")))
        return false;
    // Alternative stress on a falling diphthong can be regional.
    for (const auto vowel : {"á", "é", "ó"}) {
        const auto pos = forms.accented.find(vowel);
        if (pos != std::string_view::npos
            && forms.accented.find_first_of("iu", pos) == pos + std::string_view(vowel).size())
            return false;
    }
    return true;
}

// Look for independent evidence of the same stem in a regular plural.
// The plural must win on its own, including against alternative accents.
bool matchingPlural(accent::Language dialect, std::u32string_view word, std::string_view accented,
                    bool consonant)
{
    const auto plural = accent::lookup(dialect, std::u32string(word) + (consonant ? U"es" : U"s"));
    const std::string_view suffix = consonant ? "es" : "s";
    return plural.confident() && plural.accented.ends_with(suffix)
        && plural.accented.substr(0, plural.accented.size() - suffix.size()) == accented;
}

bool hasRegularPlural(accent::Language dialect, std::u32string_view word, const accent::Candidates& forms)
{
    if (word.size() < 4 || forms.accentScore < 325 || forms.accentScore < forms.rawScore + 55)
        return false;
    if (dialect == accent::Language::Spanish && std::u32string_view(U"aeo").find(word.back()) == std::u32string_view::npos)
        return false;
    if (dialect == accent::Language::French && std::u32string_view(U"sxz").find(word.back()) != std::u32string_view::npos)
        return false;
    return matchingPlural(dialect, word, forms.accented, false);
}

bool frenchPluralNoun(std::u32string_view word, const accent::Candidates& forms)
{
    if (word.size() < 6 || !forms.confident() || !forms.accented.ends_with('s')
        || !(word.ends_with(U"tions") || word.ends_with(U"sions") || word.ends_with(U"ments")
             || word.ends_with(U"ances") || word.ends_with(U"ences"))
        || accent::lookup(accent::Language::Spanish, word).rawScore)
        return false;
    // Des can also be a name before an English third-person verb.
    // Reject a stem with an attested regular English past tense.
    word.remove_suffix(1);
    if (frequency(kEnglishWords, std::u32string(word) + (word.ends_with(U'e') ? U"d" : U"ed")))
        return false;
    const auto singular = accent::lookup(accent::Language::French, word);
    return (singular.confident() || (singular.accentScore >= 275 && !singular.rawScore && !singular.runnerUp))
        && forms.accented.substr(0, forms.accented.size() - 1) == singular.accented;
}

bool spanishNounFamily(std::u32string_view word, const accent::Candidates& forms)
{
    // Both numbers must favour the accent. Exclude competing inflections,
    // stress shifts and verb endings that can also take a second-person s.
    if (word.size() < 4 || forms.runnerUp || forms.accentScore < 350
        || forms.accentScore < forms.rawScore + 30 || forms.accented.ends_with("ía"))
        return false;
    const bool consonant = std::u32string_view(U"lmnr").find(word.back()) != std::u32string_view::npos;
    if (!consonant && !forms.accented.ends_with('a') && !forms.accented.ends_with('o'))
        return false;
    return matchingPlural(accent::Language::Spanish, word, forms.accented, consonant);
}

bool spanishHiatusNoun(std::u32string_view word, const accent::Candidates& forms)
{
    // A masculine noun in -ío can compete with a preterite in -ió.
    // Require both the singular and the plural to favor the hiatus.
    return forms.accented.ends_with("ío") && forms.runnerUpSpelling.ends_with("ió")
        && forms.accentScore >= 400 && forms.accentScore >= forms.runnerUp + 100
        && forms.accentScore >= forms.rawScore + 55
        && matchingPlural(accent::Language::Spanish, word, forms.accented, false);
}

bool spanishIonNoun(std::u32string_view word, const accent::Candidates& forms)
{
    // The stress stays on the same vowel, but only the singular takes
    // an accent. The unaccented plural must stand on its own.
    if (word.size() < 5 || !forms.confident() || forms.runnerUp || forms.accentScore < 400
        || !forms.accented.ends_with("ión"))
        return false;
    const auto plural = accent::lookup(accent::Language::Spanish, std::u32string(word) + U"es");
    return plural.rawScore >= 350 && !plural.accentScore;
}

bool contextualSpelling(accent::Language dialect, std::u32string_view word,
                        const accent::Candidates& forms)
{
    if (word.size() < 6 || forms.runnerUp || forms.accentScore < 350)
        return false;
    if (dialect == accent::Language::French)
        return forms.accentScore >= forms.rawScore + 70
            && !forms.accented.ends_with("é") && !forms.accented.ends_with("és");
    // Restrict the extra Spanish evidence to stress before the penultimate
    // syllable. Count adjacent vowel clusters conservatively as one nucleus.
    if (forms.accentScore < forms.rawScore + 60)
        return false;
    const auto text = unicode::fromUtf8(forms.accented);
    const auto stress = text.find_first_of(U"áéíóú");
    if (stress == std::u32string::npos)
        return false;
    unsigned following = 0;
    bool vowel = true;
    for (auto c : std::u32string_view(text).substr(stress + 1)) {
        const bool next = std::u32string_view(U"aeiou").find(c) != std::u32string_view::npos;
        if (next && !vowel)
            ++following;
        vowel = next;
    }
    if (following < 2)
        return false;
    // Spanish -a, -e and -o forms can be present-tense verbs. Avoid inferring
    // noun stress if an ordinary infinitive supports the typed form.
    if (word.ends_with(U'a') || word.ends_with(U'e') || word.ends_with(U'o')) {
        std::u32string stem(word.substr(0, word.size() - 1));
        for (const auto ending : {U"ar", U"er", U"ir"})
            if (accent::lookup(dialect, stem + ending).rawScore >= 325)
                return false;
    }
    return true;
}

bool spanishVowels(const accent::Candidates& forms)
{
    if (forms.accentScore < 350 || forms.runnerUp || forms.accentScore < forms.rawScore + 75)
        return false;
    // A stressed weak vowel next to an open vowel marks a hiatus.
    // Diaeresis signals a pronounced u before e or i.
    const auto text = forms.accented;
    constexpr std::array sequences{"aí", "eí", "oí", "aú", "eú", "oú", "ía", "íe",
                                   "ío", "úa", "úe", "úo", "güe", "güi"};
    return std::any_of(sequences.begin(), sequences.end(),
                       [text](auto pair) { return text.find(pair) != std::string_view::npos; });
}

bool validVietnamese(std::u32string_view word)
{
    std::vector<vn::Letter> letters;
    vn::Tone tone = vn::Tone::None;
    for (const char32_t c : word) {
        const auto letter = vn::decompose(c);
        if (!letter)
            return false;
        letters.push_back(letter->letter);
        if (letter->tone != vn::Tone::None)
            tone = letter->tone;
    }
    return vn::isValidSyllable(letters, tone, false);
}

void apply(std::u32string& screen, const KeyEvent& key, const EngineResult& result)
{
    if (result.handled) {
        const auto remove = std::min(screen.size(), static_cast<std::size_t>(result.backspaces));
        screen.resize(screen.size() - remove);
        screen += result.text;
    } else if (key.character != 0) {
        screen.push_back(key.character);
    }
}

void finishRendering(LanguageRuleEngine& engine, std::u32string& result)
{
    // The separator itself is handled by AutoRuleEngine. An empty space
    // event asks the Vietnamese engine to validate/restore its word.
    const auto key = KeyEvent::of(KeyKind::Space);
    auto edit = engine.processKey(key);
    if (edit.handled && !edit.text.empty() && edit.text.back() == U' ')
        edit.text.pop_back();
    apply(result, key, edit);
}

std::u32string render(LanguageRuleEngine& engine, std::u32string_view raw, bool final)
{
    engine.reset();
    std::u32string result;
    for (const char32_t c : raw) {
        const auto key = KeyEvent::character_(c, unicode::isAsciiUpper(c));
        apply(result, key, engine.processKey(key));
    }
    if (final)
        finishRendering(engine, result);
    return result;
}

} // namespace

AutoRuleEngine::AutoRuleEngine(Languages languages)
    : AutoRuleEngine(languages == Languages::VietnameseEnglishGerman
                         ? VietnameseEnglishGerman : VietnameseEnglish)
{
}

AutoRuleEngine::AutoRuleEngine(const AutomaticProfile& profile)
    : profile_(profile)
{
    applyOptions({});
}

void AutoRuleEngine::clearWord() noexcept
{
    functionCue_ = FunctionCue::None;
    frenchSubject_ = Gender::Unknown;
    supportVerb_ = SupportVerb::None;
    raw_.clear();
    emitted_.clear();
    literal_ = false;
    overflow_ = false;
    forcedVietnamese_ = false;
    vietnameseActive_ = false;
    learnable_ = true;
    history_.clear();
}

void AutoRuleEngine::reset() noexcept
{
    clearWord();
    context_ = AutoLanguage::Literal;
    cue_ = Cue::SentenceStart;
    literalArgument_ = false;
    literalClosing_ = 0;
    literalDepth_ = 0;
    vietnamese_.reset();
    german_.reset();
}

void AutoRuleEngine::setGermanExceptions(GermanRuleEngine::ExceptionTable exceptions)
{
    german_.setExceptions(std::move(exceptions));
    reset();
}

void AutoRuleEngine::applyOptions(const EngineOptions& options)
{
    options_ = options;
    vietnamese_.applyOptions(options);
    auto germanOptions = options;
    // Escape is Automatic's literal recovery. A third s is part of compounds
    // such as Grossstadt, not the manual German mode's double-key undo.
    germanOptions["doubleKeyRevert"] = "false";
    german_.applyOptions(germanOptions);
    literalWords_.clear();
    if (const auto it = options.find("literalWords"); it != options.end()) {
        const auto words = unicode::fromUtf8(it->second);
        std::u32string word;
        for (const char32_t c : words + U"\n") {
            if (c == U'\n' || c == U'\r' || c == U' ' || c == U'\t' || c == U',') {
                if (!word.empty())
                    literalWords_.insert(lower(word));
                word.clear();
            } else {
                word.push_back(c);
            }
        }
    }
    reset();
}

AutoRuleEngine::Candidate AutoRuleEngine::germanCandidate(std::u32string_view word, bool final)
{
    if (!profile_.includes(AutoLanguage::German))
        return {std::u32string(word), AutoLanguage::German, 0};
    // Keep the digraph positions available until both spellings are checked.
    auto de = render(german_, word, false);
    if (word.size() > 1 && std::all_of(word.begin(), word.end(), [](char32_t c) {
            return lowerLatin(c) != c;
        })) {
        // Default German uppercase spelling uses SS. The explicit capitalSharpS
        // option already renders ẞ, which is preserved here.
        std::u32string uppercase;
        for (const char32_t c : de) {
            if (c == U'ß')
                uppercase += U"SS";
            else
                uppercase.push_back(c);
        }
        de = std::move(uppercase);
    }
    // Case-folded frequencies cannot tell Borussia from the invalid Borußia.
    // Accept a sharp-S candidate only when an independent spelling list attests
    // that exact spelling. Absence favours preserving the user's original keys.
    if ((de.find(U'ß') != std::u32string::npos || de.find(U'ẞ') != std::u32string::npos)) {
        bool known = listedSharpS(de);
        if (!known && profile_.policy == AutoPolicy::European
            && std::none_of(word.begin() + 1, word.end(), unicode::isAsciiUpper))
            known = resolveMixedSharpS(de);
        // "Floß" is a noun, but "floss" is already a correctly spelled verb.
        // Only veto a conversion if the matching ss alternative is attested.
        bool conflict = false;
        if (profile_.policy == AutoPolicy::European) {
            const auto cased = unicode::toUtf8(de);
            conflict = std::binary_search(kGermanCaseConflicts.begin(), kGermanCaseConflicts.end(), cased)
                || std::binary_search(kGermanNounConflicts.begin(), kGermanNounConflicts.end(), cased);
        }
        if (conflict || !known) {
            if (profile_.policy == AutoPolicy::European && de.find_first_of(U"äöüÄÖÜ") != std::u32string::npos)
                de = german_.withLiteralSs();
            else
                de = word;
        }
    }
    if (final)
        german_.reset();
    const bool derived = profile_.policy == AutoPolicy::European
        && (context_ == AutoLanguage::German || cue_ == Cue::GermanConnector)
        && longUmlaut(word, de)
        && !frequency(kEnglishWords, word) && !frequency(kGermanWords, word);
    int score = germanFrequency(de, derived);
    // Like a supported compound, a listed noun with a second inflection
    // may reach the floor in German context. Only change ss here.
    if (score < 300 && profile_.policy == AutoPolicy::European && context_ == AutoLanguage::German
        && de.size() >= 10 && de.find(U'ß') != std::u32string::npos
        && unicode::isAsciiUpper(word.front()) && std::none_of(word.begin() + 1, word.end(), unicode::isAsciiUpper)
        && frequencyKey(de) == frequencyKey(word) && !frequency(kEnglishWords, word)
        && sharpSNounFamily(de))
        score = 300;
    if (!score && derived)
        score = germanInflection(de);
    // The full family establishes spelling, not frequency. Require
    // established German context even when a connector is present.
    if (score < 300 && derived && context_ == AutoLanguage::German && !germanParts(word)) {
        if (functionCue_ == FunctionCue::GermanNounContext && unicode::isAsciiUpper(word.front())
            && germanNounFamily(de))
            score = 300;
        else if (std::all_of(word.begin(), word.end(), [](char32_t c) { return c >= U'a' && c <= U'z'; })
                 && resolveAdjective(de))
            score = 300;
    }
    // Only reach the conversion floor for an otherwise unknown compound
    // with an unopposed split. An ambiguous ss can give a partial edit.
    if (!score && derived && de.size() >= 9 && lower(word).find(U"ss") == std::u32string::npos
        && germanParts(de) && !germanParts(word))
        score = 300;
    return {std::move(de), AutoLanguage::German, score};
}

AutoRuleEngine::Candidate AutoRuleEngine::choose(bool final)
{
    if (profile_.includes(AutoLanguage::Vietnamese) && forcedVietnamese_ && !raw_.empty()) {
        // An explicit word override composes keys, without a dictionary or
        // spelling veto and without restoring the raw word at its boundary.
        auto options = vietnamese_.vnOptions();
        options.spellCheck = false;
        options.autoRestore = false;
        VietnameseRuleEngine forced(options);
        return {render(forced, raw_, final), AutoLanguage::Vietnamese, 0};
    }
    if (literal_ || raw_.empty() || literalWords_.contains(lower(raw_)))
        return {raw_, AutoLanguage::Literal, 0};

    if (profile_.policy == AutoPolicy::VietnameseFirst && profile_.includes(AutoLanguage::Vietnamese))
        return chooseVietnameseFirst(raw_, final);
    if (profile_.policy == AutoPolicy::VietnameseFirstWithEuropeanFallback) {
        const std::u32string_view token(raw_);
        const auto last = token.find_last_not_of(U".:");
        const auto word = token.substr(0, last == std::u32string_view::npos ? 0 : last + 1);
        if (word.size() != token.size() && literalWords_.contains(lower(word)))
            return {raw_, AutoLanguage::Literal, 0};
        const bool vni = vietnamese_.vnOptions().method == VnInputMethod::Vni;
        if (!word.empty() && std::all_of(word.begin(), word.end(), [vni](char32_t c) {
                return wordCharacter(c) || (vni && unicode::isAsciiDigit(c));
            })) {
            auto priority = chooseVietnameseFirst(word, final);
            const bool establishedGerman = context_ == AutoLanguage::German
                && priority.language == AutoLanguage::German;
            if (priority.text != word || priority.language == AutoLanguage::Vietnamese || establishedGerman) {
                priority.text += token.substr(word.size());
                return priority;
            }
        }
    }
    if (profile_.usesEuropeanTokens())
        return chooseEuropean(final);
    return {raw_, AutoLanguage::Literal, 0};
}

AutoRuleEngine::Cue AutoRuleEngine::nextCue(const Candidate& candidate) const
{
    if (profile_.policy != AutoPolicy::European || literal_)
        return Cue::None;
    // A disabled language can veto a change, never propose a spelling.
    // For an unchanged ASCII word candidate.score already includes English
    // and the enabled language's literal score. Compare accented forms too.
    const bool french = profile_.includes(AutoLanguage::French);
    const bool spanish = profile_.includes(AutoLanguage::Spanish);
    if (!(french && spanish) && candidate.text == raw_) {
        const int fr = foldedScore(accent::Language::French, raw_);
        const int es = foldedScore(accent::Language::Spanish, raw_);
        const int enabled = std::max({candidate.score, french ? fr : 0, spanish ? es : 0});
        const int threshold = std::max(450, enabled + 100);
        if (fr >= threshold && es >= threshold)
            return Cue::DisabledFrenchOrSpanish;
        if (fr >= threshold)
            return Cue::DisabledFrench;
        if (es >= threshold)
            return Cue::DisabledSpanish;
        // A short shared word can interrupt a phrase in a disabled language.
        // Carry only a category for one more word. Never chain weak evidence.
        if (!raw_.empty() && raw_.size() <= 3 && std::min(fr, es) >= 500 && std::abs(fr - es) < 55
            && !unicode::isAsciiUpper(raw_.front())) {
            if (spanish && cue_ == Cue::DisabledFrench)
                return Cue::FrenchPhrase;
            if (french && cue_ == Cue::DisabledSpanish)
                return Cue::SpanishPhrase;
        }
        if (!profile_.includes(AutoLanguage::German)) {
            const int german = germanCueScore(raw_);
            if (german >= threshold)
                return Cue::DisabledGerman;
            // A less frequent word can still be distinctive if it appears
            // in only one dictionary. Only protect common unchanged
            // words after this cue and do not extend it again.
            if (!enabled && !german && raw_.size() >= 4
                && std::none_of(raw_.begin() + 1, raw_.end(), unicode::isAsciiUpper)) {
                if (spanish && fr >= 375)
                    return Cue::DistinctiveFrench;
                if (french && es >= 375)
                    return Cue::DistinctiveSpanish;
            }
            // A German adjective may have the same fold as an accented
            // French word. Protect only a following capitalized noun.
            if (cue_ == Cue::DisabledGerman && german >= 300 && raw_.size() >= 4
                && !unicode::isAsciiUpper(raw_.front())
                && (raw_.ends_with(U'e') || raw_.ends_with(U"en") || raw_.ends_with(U"em")
                    || raw_.ends_with(U"er") || raw_.ends_with(U"es")))
                return Cue::GermanAdjective;
            if (cue_ == Cue::DisabledGerman && !raw_.empty() && raw_.size() <= 4 && german >= 500
                && german + 55 >= enabled && !unicode::isAsciiUpper(raw_.front()))
                return Cue::GermanPhrase;
        }
    }
    // A common connector such as "in" or "des" can tie another language.
    // Preserve only a single hint, never a new German context of its own.
    if (context_ == AutoLanguage::German && candidate.language == AutoLanguage::Literal
        && candidate.text == raw_ && raw_.size() >= 2 && raw_.size() <= 3
        && std::all_of(raw_.begin(), raw_.end(), [](char32_t c) { return c >= U'a' && c <= U'z'; })) {
        const int german = frequency(kGermanWords, raw_);
        if (german >= 600 && german + 55 > candidate.score)
            return Cue::GermanConnector;
    }
    if (candidate.text.size() > 12)
        return Cue::None;
    const auto word = lower(candidate.text);
    if (cue_ == Cue::FrenchSubject && (word == U"le" || word == U"la" || word == U"se"))
        return Cue::FrenchObject;
    if ((word == U"la" || word == U"un")
        && (profile_.includes(AutoLanguage::French) || profile_.includes(AutoLanguage::Spanish)))
        return Cue::SharedArticle;
    if (profile_.includes(AutoLanguage::French)) {
        // Carry an auxiliary across exactly one adverb. Keep the
        // separate function cue available for a following preposition.
        if ((functionCue_ == FunctionCue::FrenchHave
             || (functionCue_ == FunctionCue::FrenchCopula && cue_ == Cue::FrenchContextPassive))
            && candidate.language == AutoLanguage::French && candidate.text == word
            && (word == U"bien" || word == U"aussi" || word == U"déjà" || word == U"encore"
                || derivedAdverb(accent::Language::French, word)))
            return Cue::FrenchModifiedParticiple;
        // An elided subject, object or negation can share the same token
        // as the verb. Interpret only compatible pairs, never an arbitrary
        // apostrophe suffix (English contractions and names included).
        if (const auto start = accent::frenchElisionLength(word)) {
            const auto part = std::u32string_view(word);
            const auto prefix = part.substr(0, start - 1);
            const auto tail = part.substr(start);
            if ((prefix == U"s" && tail == U"il")
                || ((prefix == U"qu" || prefix == U"lorsqu" || prefix == U"puisqu")
                    && (tail == U"il" || tail == U"elle")))
                return Cue::FrenchSubject;
            if (prefix == U"j" && (tail == U"ai" || tail == U"avais" || tail == U"aurai" || tail == U"aurais"))
                return Cue::FrenchAuxiliary;
            if ((prefix == U"m" || prefix == U"t" || prefix == U"l" || prefix == U"n")
                && (frenchAuxiliary(tail) || tail == U"a" || tail == U"ai" || tail == U"as"))
                return Cue::FrenchAuxiliary;
            if ((prefix == U"s" || prefix == U"n" || prefix == U"m" || prefix == U"t")
                && (tail == U"est" || tail == U"était"))
                return Cue::FrenchContextPassive;
        }
        // A relative subject can also precede a verb. In particular avoid
        // "on", which is also an English preposition.
        if (word == U"il" || word == U"elle" || word == U"qui")
            return Cue::FrenchSubject;
        // A bare abbreviation or name like EST or Sera should not
        // displace an English spelling. Only extend the rule inside
        // a French phrase, and only for lowercase auxiliaries.
        const bool passive = word == U"est" || word == U"était" || word == U"été" || word == U"fut";
        if ((passive || word == U"sera") && candidate.text == word && context_ == AutoLanguage::French)
            return Cue::FrenchContextPassive;
        if (passive)
            return Cue::FrenchPassive;
        if (candidate.text == word && candidate.language == AutoLanguage::French && context_ == AutoLanguage::French
            && (word == U"sont" || word == U"étaient" || word == U"seront"
                || word == U"furent" || word == U"sommes" || word == U"êtes"))
            return Cue::FrenchPluralPassive;
        if (frenchAuxiliary(word)
            || (context_ == AutoLanguage::French && (word == U"a" || word == U"ai" || word == U"as")))
            return Cue::FrenchAuxiliary;
        if (word == U"le")
            return Cue::FrenchArticle;
        if (word == U"une" || word == U"ce" || word == U"cette")
            return Cue::FrenchDeterminer;
        if ((word == U"du" && context_ != AutoLanguage::German) || word == U"au")
            return Cue::FrenchContraction;
    }
    if (profile_.includes(AutoLanguage::Spanish)) {
        if (word == U"se")
            return Cue::SpanishReflexive;
        if ((word == U"del" || word == U"al")
            && !(context_ == AutoLanguage::English && unicode::isAsciiUpper(candidate.text.front())))
            return Cue::SpanishContraction;
        if (spanishDeterminer(word))
            return Cue::SpanishDeterminer;
        if (word == U"mi" || word == U"tu" || word == U"su" || word == U"este"
            || word == U"esta" || word == U"ese" || word == U"esa")
            return Cue::SpanishModifier;
    }
    // In European mode require the same strong lead over German and
    // English as the disabled-language check in German/English.
    if (french && spanish && candidate.text == raw_ && candidate.score >= 450
        && (candidate.language == AutoLanguage::French || candidate.language == AutoLanguage::Spanish
            || candidate.language == frenchOrSpanish)
        && candidate.score >= std::max(frequency(kGermanWords, word), frequency(kEnglishWords, word)) + 100)
        return Cue::FrenchOrSpanishContext;
    return Cue::None;
}

AutoRuleEngine::FunctionCue AutoRuleEngine::nextFunctionCue(const Candidate& candidate) const
{
    if (profile_.policy != AutoPolicy::European || literal_)
        return FunctionCue::None;
    const auto& word = candidate.text;
    // German genitive des ties the French plural article. Keep the
    // ambiguity for one word, without establishing a language.
    if (candidate.language == AutoLanguage::Literal && candidate.score > 0
        && profile_.includes(AutoLanguage::French) && profile_.includes(AutoLanguage::German)
        && (word == U"des" || (word == U"Des" && cue_ == Cue::SentenceStart))
        && (context_ == AutoLanguage::Literal || context_ == frenchOrSpanish))
        return FunctionCue::FrenchPluralArticle;
    // In a pairwise profile two common words can hide the last strong
    // language cue. Allow exactly one preposition and one shared article.
    if (word == raw_) {
        if (functionCue_ == FunctionCue::DisabledWord && (word == U"de" || word == U"en" || word == U"a")) {
            if (profile_.includes(AutoLanguage::French)
                && (cue_ == Cue::DisabledSpanish || cue_ == Cue::DistinctiveSpanish))
                return FunctionCue::DisabledSpanishLink;
            if (profile_.includes(AutoLanguage::Spanish)
                && (cue_ == Cue::DisabledFrench || cue_ == Cue::DistinctiveFrench))
                return FunctionCue::DisabledFrenchLink;
        }
        if (word == U"la" || word == U"un") {
            if (functionCue_ == FunctionCue::DisabledFrenchLink)
                return FunctionCue::DisabledFrenchArticle;
            if (functionCue_ == FunctionCue::DisabledSpanishLink)
                return FunctionCue::DisabledSpanishArticle;
        }
    }
    const bool french = candidate.language == AutoLanguage::French;
    // The verb may be a bare "a" whose language was ambiguous.
    if (supportVerb_ == SupportVerb::Lieu && french && word == U"lieu" && word == raw_)
        return FunctionCue::FrenchExpression;
    // The English and French scores of "face" almost tie. The preceding
    // verb can resolve the phrase without resolving that noun in isolation.
    if (context_ == AutoLanguage::French && word == raw_ && supportVerb_ == SupportVerb::Faire
        && ((french && (word == U"appel" || word == U"suite"))
            || (word == U"face" && candidate.language == AutoLanguage::Literal)))
        return FunctionCue::FrenchExpression;
    const auto dialect = french ? accent::Language::French : accent::Language::Spanish;
    if ((french || candidate.language == AutoLanguage::Spanish)
        && (context_ == candidate.language || context_ == frenchOrSpanish)
        && candidate.score >= 350 && cue_ != Cue::SharedArticle && cue_ != Cue::FrenchDeterminer
        && cue_ != Cue::FrenchArticle && cue_ != Cue::FrenchContraction
        && cue_ != Cue::SpanishDeterminer && cue_ != Cue::SpanishContraction
        && (nonfiniteVerb(dialect, word) || derivedAdverb(dialect, word))
        && !frequency(kEnglishWords, raw_) && !frequency(kGermanWords, raw_)
        && !foldedScore(french ? accent::Language::Spanish : accent::Language::French, raw_))
        return french ? FunctionCue::FrenchPreposition : FunctionCue::SpanishDegree;
    if (french)
        return frenchFunctionCue(candidate);
    if (candidate.language == AutoLanguage::Spanish || candidate.language == frenchOrSpanish)
        return spanishFunctionCue(candidate);
    // Two capitalized words can be a personal name. Only let a common
    // lowercase word or an article introduce a rare noun family.
    if (candidate.language == AutoLanguage::German && !word.empty()
        && ((word.front() >= U'a' && word.front() <= U'z' && candidate.score >= 350)
            || word == U"Der" || word == U"Die" || word == U"Das" || word == U"Den"
            || word == U"Dem" || word == U"Des" || word == U"Ein" || word == U"Eine"))
        return FunctionCue::GermanNounContext;
    return FunctionCue::None;
}

AutoRuleEngine::SupportVerb AutoRuleEngine::frenchSupportVerb(const Candidate& candidate) const
{
    // Independent of the direct preposition cue (donner à, donner lieu à).
    const auto& word = candidate.text;
    // The bare article can tie avoir. Require an established French
    // context and consume the hint only on an adjacent French noun.
    if (word == U"a" && context_ == AutoLanguage::French)
        return SupportVerb::Lieu;
    if (candidate.language != AutoLanguage::French || word.size() < 2 || word.size() > 8
        || std::any_of(word.begin() + 1, word.end(), unicode::isAsciiUpper))
        return SupportVerb::None;
    const auto verb = lower(word);
    // Keep English typeface terminology ("font face") literal.
    if (verb == U"faire" || verb == U"fait" || verb == U"fais"
        || verb == U"faisant" || (word == U"font" && context_ == AutoLanguage::French))
        return SupportVerb::Faire;
    if (verb == U"donner" || verb == U"donne" || verb == U"donné" || verb == U"donnant"
        || verb == U"avoir" || verb == U"ont" || verb == U"eu" || verb == U"avait"
        || verb == U"avaient" || verb == U"aurait" || verb == U"auraient" || verb == U"auront"
        || verb == U"eut" || verb == U"ait" || verb == U"aient"
        || (verb == U"aura" && context_ == AutoLanguage::French))
        return SupportVerb::Lieu;
    return SupportVerb::None;
}

AutoRuleEngine::Gender AutoRuleEngine::nextFrenchSubject(const Candidate& candidate, FunctionCue next) const
{
    // Keep only agreement, and only through one adjacent finite copula.
    if (next == FunctionCue::FrenchCopula && functionCue_ != FunctionCue::FrenchCopula)
        return frenchSubject_;
    const auto& word = candidate.text;
    if (candidate.language != AutoLanguage::French || word.size() < 2 || word.size() > 5
        || std::any_of(word.begin() + 1, word.end(), unicode::isAsciiUpper))
        return Gender::Unknown;
    const auto pronoun = lower(word);
    if (pronoun == U"il" || pronoun == U"ils")
        return Gender::Masculine;
    if (pronoun == U"elle" || pronoun == U"elles")
        return Gender::Feminine;
    return Gender::Unknown;
}

AutoRuleEngine::FunctionCue AutoRuleEngine::frenchFunctionCue(const Candidate& candidate) const
{
    const auto& word = candidate.text;
    // An isolated noun may be the subject of avoir. Remember the
    // preposition for one space only, so "le rapport a" stays plain.
    if (!word.empty()
        && std::none_of(word.begin() + 1, word.end(), unicode::isAsciiUpper)) {
        const auto normalized = lower(word);
        if (context_ != AutoLanguage::English && (normalized == U"il" || normalized == U"elle" || normalized == U"qui"))
            return FunctionCue::FrenchSubject;
        // Permit one intervening clitic, including an elided form.
        const bool subject = functionCue_ == FunctionCue::FrenchSubject;
        if (subject && (word == U"ne" || word == U"se"))
            return FunctionCue::FrenchClitic;
        if (context_ == AutoLanguage::French && word == normalized && candidate.score >= 350
            && cue_ != Cue::FrenchDeterminer && cue_ != Cue::FrenchArticle && cue_ != Cue::SharedArticle
            && functionCue_ != FunctionCue::FrenchArticleLink && frenchThirdPerson(word)
            && !frequency(kEnglishWords, raw_) && !frequency(kGermanWords, raw_)
            && !foldedScore(accent::Language::Spanish, raw_))
            return FunctionCue::FrenchFinite;
        if ((subject || functionCue_ == FunctionCue::FrenchClitic) && word == raw_) {
            std::u32string_view verb(word);
            if (subject && (word.starts_with(U"n'") || word.starts_with(U"n’")
                            || word.starts_with(U"s'") || word.starts_with(U"s’"))) {
                verb.remove_prefix(2);
                if (verb == U"est")
                    return FunctionCue::FrenchFinite;
            }
            if (verb.size() <= 15 && verb.ends_with(U'e') && candidate.score >= frequency(kEnglishWords, verb) + 85
                && frenchVerbStem(verb.substr(0, verb.size() - 1)))
                return FunctionCue::FrenchFinite;
        }
        if ((functionCue_ == FunctionCue::FrenchFinite || functionCue_ == FunctionCue::FrenchCopula)
            && word == U"pas")
            return FunctionCue::FrenchPreposition;
        if (normalized == U"par")
            return FunctionCue::FrenchPar;
        if (normalized == U"tout" && context_ != AutoLanguage::English)
            return FunctionCue::FrenchTout;
        if (word == U"de" && context_ == AutoLanguage::French) {
            if (functionCue_ == FunctionCue::FrenchTout)
                return FunctionCue::FrenchAdverb;
            return FunctionCue::FrenchArticleLink;
        }
        if (normalized == U"dans" || normalized == U"sur" || normalized == U"avec"
            || normalized == U"pour" || normalized == U"sous" || normalized == U"vers"
            || normalized == U"selon" || normalized == U"depuis")
            return FunctionCue::FrenchArticleLink;
        const bool afterPreposition = functionCue_ == FunctionCue::FrenchArticleLink
            || functionCue_ == FunctionCue::FrenchPar;
        if (normalized == U"cette" || (word == U"la" && afterPreposition))
            return FunctionCue::FrenchFeminine;
        if (normalized == U"quand")
            return FunctionCue::FrenchAdverb;
        // An ASCII title can be a person's name, and after an article
        // grâce can itself be the subject of the verb.
        const bool preposition = normalized == U"grâce" && (word == raw_ || word == normalized)
            && cue_ != Cue::SharedArticle && cue_ != Cue::FrenchDeterminer;
        if ((functionCue_ == FunctionCue::FrenchPar && word == U"rapport")
            || (normalized == U"quant" && context_ != AutoLanguage::English) || preposition
            || normalized == U"contrairement" || normalized == U"conformément")
            return FunctionCue::FrenchPreposition;
    }
    if (context_ == AutoLanguage::French
        && cue_ != Cue::FrenchDeterminer && cue_ != Cue::FrenchArticle
        && cue_ != Cue::FrenchContraction && cue_ != Cue::SharedArticle
        && word == raw_ && regularFrenchVerb(word))
        return FunctionCue::FrenchPreposition;
    if (word.size() >= 4
        && (cue_ == Cue::FrenchAuxiliary || cue_ == Cue::FrenchContextPassive)
        && word.ends_with(U'é') && word == lower(word))
        return FunctionCue::FrenchPreposition;
    // A form of être followed by an inflected participle can introduce
    // a preposition. Without finite number agreement require the word
    // to be absent from all three competing dictionaries.
    if ((functionCue_ == FunctionCue::FrenchCopula || functionCue_ == FunctionCue::FrenchPassiveLink)
        && candidate.score >= frequency(kEnglishWords, raw_) + 55) {
        const bool unmarked = functionCue_ == FunctionCue::FrenchPassiveLink;
        const bool plural = cue_ == Cue::FrenchPluralPassive || (unmarked && word.ends_with(U's'));
        const auto regular = frenchParticipleEnding(word, plural);
        if (regular && !unmarked)
            return FunctionCue::FrenchPreposition;
        const bool feminine = word.ends_with(plural ? U"es" : U"e");
        if (frenchSubject_ != Gender::Unknown && (frenchSubject_ == Gender::Feminine) != feminine)
            return FunctionCue::None;
        if (regular || (candidate.score >= 350 && frenchIrregularAgreement(word, plural))) {
            const auto competition = std::max({frequency(kEnglishWords, raw_), frequency(kGermanWords, raw_),
                                                foldedScore(accent::Language::Spanish, raw_)});
            if (unmarked ? competition == 0 : candidate.score >= competition + 55)
                return FunctionCue::FrenchPreposition;
        }
    }
    // A nonfinite auxiliary does not itself specify the subject's
    // number. Require the previous auxiliary for été (also summer).
    if ((word == U"été" && cue_ == Cue::FrenchAuxiliary) || word == U"être")
        return FunctionCue::FrenchPassiveLink;
    // Only finite forms in an established French phrase. The participle
    // été also means summer and can itself be the subject of avoir.
    if (context_ == AutoLanguage::French
        && (word == U"est" || word == U"était" || word == U"sera" || word == U"suis"
            || word == U"sommes" || word == U"êtes" || word == U"sont" || word == U"étaient"
            || word == U"seront"))
        return FunctionCue::FrenchCopula;
    return FunctionCue::None;
}

bool AutoRuleEngine::spanishMasculineArticle() const
{
    return functionCue_ == FunctionCue::SpanishSingularArticle
        || functionCue_ == FunctionCue::SpanishInitialMasculine;
}

bool AutoRuleEngine::spanishSubject() const
{
    return functionCue_ == FunctionCue::SpanishSubject || functionCue_ == FunctionCue::SpanishNounSubject
        || functionCue_ == FunctionCue::SpanishConsonantSubject;
}

AutoRuleEngine::FunctionCue AutoRuleEngine::spanishFunctionCue(const Candidate& candidate) const
{
    const auto& word = candidate.text;
    // The shared article alone cannot authorize más. A matching
    // singular noun or a counted plural supplies the missing evidence.
    if (profile_.includes(AutoLanguage::Spanish) && (word == U"un" || word == U"Un")
        && candidate.score > 0)
        return FunctionCue::SpanishSharedArticle;
    // A relative alone allows a demonstrative. Require an intervening
    // clitic for the progressive, and leave isolated se / sé ambiguous.
    if ((functionCue_ == FunctionCue::SpanishRelative || functionCue_ == FunctionCue::SpanishArticleRelative)
        && word == U"se")
        return FunctionCue::SpanishRelativeClitic;
    const bool feminineArticle = functionCue_ == FunctionCue::SpanishFeminineArticle
        || functionCue_ == FunctionCue::SpanishInitialFeminine;
    const bool article = functionCue_ == FunctionCue::SpanishNeuter
        || spanishMasculineArticle()
        || functionCue_ == FunctionCue::SpanishPluralArticle
        || feminineArticle;
    if (article && word == U"que")
        return FunctionCue::SpanishArticleRelative;
    if (word == U"que" || word == U"Que" || word == U"donde" || word == U"Donde")
        return FunctionCue::SpanishRelative;
    if (candidate.language == frenchOrSpanish) {
        if (word == U"en" || (word == U"En" && cue_ == Cue::SentenceStart))
            return FunctionCue::SharedEn;
        if (word == U"la" && functionCue_ == FunctionCue::SharedEn)
            return FunctionCue::SpanishLocativeArticle;
    }
    if ((word == U"la" || word == U"La") && functionCue_ != FunctionCue::SpanishCopula)
        return cue_ == Cue::SentenceStart ? FunctionCue::SpanishInitialFeminine : FunctionCue::SpanishFeminineArticle;
    if (candidate.language != AutoLanguage::Spanish)
        return FunctionCue::None;
    if (word == U"no" && spanishSubject())
        return FunctionCue::SpanishNegatedSubject;
    if (word == U"del" || word == U"al")
        return FunctionCue::SpanishContraction;
    const bool feminine = feminineArticle || functionCue_ == FunctionCue::SpanishLocativeArticle;
    const bool possessive = functionCue_ == FunctionCue::SpanishSingularPossessive
        || functionCue_ == FunctionCue::SpanishInitialPossessive;
    const bool possessivePlural = functionCue_ == FunctionCue::SpanishPluralPossessive;
    const bool initial = functionCue_ == FunctionCue::SpanishInitialFeminine
        || functionCue_ == FunctionCue::SpanishInitialMasculine
        || functionCue_ == FunctionCue::SpanishInitialPossessive;
    const auto nounCue = initial ? FunctionCue::SpanishNounSubject : FunctionCue::SpanishDegree;
    // Singular -ión loses its accent in the plural. Only infer a subject
    // at sentence start. Elsewhere allow just the comparative más.
    if ((feminineArticle || possessive)
        && word.size() >= 6 && word.ends_with(U"ión") && word == lower(word)
        && candidate.score >= 375
        && (word == raw_ || (!frequency(kEnglishWords, raw_) && !frequency(kGermanWords, raw_)
                             && !foldedScore(accent::Language::French, raw_)))
        && exactFormScore(accent::Language::Spanish, word.substr(0, word.size() - 2) + U"ones") >= 325) {
        return nounCue;
    }
    const bool masculine = functionCue_ == FunctionCue::SpanishInitialMasculine && !word.ends_with(U'a');
    if ((feminine || possessivePlural || possessive || masculine)
        && candidate.score >= 375 && !frequency(kEnglishWords, raw_) && !frequency(kGermanWords, raw_)
        && !foldedScore(accent::Language::French, raw_)) {
        // A shared article needs a Spanish noun. Only use the singular
        // when its plural is also attested, including ciudad / ciudades.
        if (possessivePlural ? spanishCountedPlural(word) : spanishSingularNoun(word, feminine)) {
            // After el, a consonant + es pair supports the copula only.
            // Keep the existing vowel + s requirement for comparative más.
            if (masculine && !word.ends_with(U'o') && !word.ends_with(U'e'))
                return FunctionCue::SpanishConsonantSubject;
            return nounCue;
        }
    }
    const bool cardinal = functionCue_ == FunctionCue::SpanishCardinal;
    const bool plural = functionCue_ == FunctionCue::SpanishPluralArticle;
    const bool singular = spanishMasculineArticle()
        || (functionCue_ == FunctionCue::SpanishSharedArticle && word.ends_with(U'o'))
        || functionCue_ == FunctionCue::SpanishCountOrDegree;
    if ((cardinal || plural || singular)
        && candidate.score >= (cardinal ? 400 : 350)
        && (cardinal ? spanishCountedPlural(word) : spanishNumberPair(word, plural))
        && !frequency(kEnglishWords, raw_) && !frequency(kGermanWords, raw_)
        && !foldedScore(accent::Language::French, raw_))
        return FunctionCue::SpanishDegree;
    if (word.size() > 9)
        return FunctionCue::None;
    if (!word.empty()
        && std::none_of(word.begin() + 1, word.end(), unicode::isAsciiUpper)) {
        const auto normalized = lower(word);
        // A tied preposition ("a ella") also has literal context. Require
        // an actual sentence start and immediate adjacency to the verb.
        if (cue_ == Cue::SentenceStart && (normalized == U"ella" || normalized == U"usted" || normalized == U"él"))
            return FunctionCue::SpanishSubject;
        if (normalized == U"estoy" || normalized == U"estás" || normalized == U"está"
            || normalized == U"estamos" || normalized == U"estáis" || normalized == U"están")
            return FunctionCue::SpanishLocation;
        if (normalized == U"mi" || normalized == U"tu" || normalized == U"su")
            return cue_ == Cue::SentenceStart ? FunctionCue::SpanishInitialPossessive
                                              : FunctionCue::SpanishSingularPossessive;
        if (normalized == U"mis" || normalized == U"tus" || normalized == U"sus")
            return FunctionCue::SpanishPluralPossessive;
        if (functionCue_ == FunctionCue::SpanishCopula && word == U"la")
            return FunctionCue::SpanishDegree;
        if (normalized == U"hace" || normalized == U"durante")
            return FunctionCue::SpanishDegree;
        if (normalized == U"cada")
            return FunctionCue::SpanishCount;
        if (normalized == U"lo")
            return FunctionCue::SpanishNeuter;
        if (normalized == U"muy" || normalized == U"más" || normalized == U"menos" || normalized == U"demasiado"
            || (word == U"es" && context_ == AutoLanguage::Literal && cue_ != Cue::DisabledGerman)
            || (normalized == U"tan" && context_ == AutoLanguage::Spanish))
            return FunctionCue::SpanishAdjective;
        if (normalized == U"dos" || normalized == U"tres" || normalized == U"cuatro" || normalized == U"cinco"
            || normalized == U"seis" || normalized == U"siete" || normalized == U"ocho"
            || normalized == U"nueve" || normalized == U"diez")
            return FunctionCue::SpanishCardinal;
        // Both "una más" and "una vez más" are valid.
        if (normalized == U"otra" || normalized == U"una")
            return FunctionCue::SpanishCountOrDegree;
        if (normalized == U"el" && cue_ == Cue::SentenceStart)
            return FunctionCue::SpanishInitialMasculine;
        if (spanishDeterminer(normalized))
            return normalized.ends_with(U's') ? FunctionCue::SpanishPluralArticle
                                              : FunctionCue::SpanishSingularArticle;
        const bool count = functionCue_ == FunctionCue::SpanishCount
            || functionCue_ == FunctionCue::SpanishCountOrDegree;
        if ((count && word == U"vez")
            || normalized == U"mucho" || normalized == U"mucha" || normalized == U"muchos" || normalized == U"muchas"
            || normalized == U"cuanto" || normalized == U"cuanta" || normalized == U"cuantos" || normalized == U"cuantas"
            || normalized == U"bastante" || normalized == U"algo"
            || normalized == U"con" || normalized == U"sin" || normalized == U"por"
            || (context_ == AutoLanguage::Spanish && word == U"ser")
            || normalized == U"nada" || normalized == U"nadie" || normalized == U"nunca"
            || normalized == U"hay"
            || (context_ == AutoLanguage::Spanish && (word == U"o" || word == U"y" || word == U"de")))
            return FunctionCue::SpanishDegree;
        if (normalized == U"fue" || normalized == U"eran" || normalized == U"somos" || normalized == U"sería"
            || (context_ == AutoLanguage::Spanish && (word == U"es" || word == U"son" || word == U"era")))
            return FunctionCue::SpanishCopula;
    }
    return FunctionCue::None;
}

bool AutoRuleEngine::keepDisabledSpelling(std::u32string_view word, const Candidate& proposed) const
{
    const int score = proposed.score;
    // Across two connectors require competing accent placements, not
    // just an ordinary word with the same letters in another language.
    if ((functionCue_ == FunctionCue::DisabledFrenchArticle || functionCue_ == FunctionCue::DisabledSpanishArticle)
        && word == lower(word)) {
        const auto language = functionCue_ == FunctionCue::DisabledFrenchArticle
            ? accent::Language::French : accent::Language::Spanish;
        const auto other = accent::lookup(language, word);
        if (other.confident() && other.accentScore >= std::max(450, score - 55)
            && other.accented != unicode::toUtf8(proposed.text))
            return true;
    }
    // After a shared word, a dictionary entry for the exact plain form
    // needs less support than a match that itself requires adding accents.
    const auto phrase = [&](accent::Language language) {
        const auto forms = accent::lookup(language, word);
        return forms.rawScore >= std::max(375, score - 55)
            || forms.accentScore >= std::max(450, score - 55);
    };
    switch (cue_) {
    case Cue::DistinctiveFrench:
    case Cue::DistinctiveSpanish: {
        const auto language = cue_ == Cue::DistinctiveFrench
            ? accent::Language::French : accent::Language::Spanish;
        return std::none_of(word.begin(), word.end(), unicode::isAsciiUpper)
            && accent::lookup(language, word).rawScore >= std::max(500, score - 55);
    }
    // A phrase is weaker evidence than the immediately preceding word.
    // A clear lead for the enabled spelling still permits a language switch.
    case Cue::FrenchPhrase:
        return phrase(accent::Language::French);
    case Cue::SpanishPhrase:
        return phrase(accent::Language::Spanish);
    case Cue::GermanPhrase:
        return frequency(kGermanWords, word) >= std::max(450, score - 55);
    case Cue::DisabledFrench:
        return foldedScore(accent::Language::French, word) >= 300;
    case Cue::DisabledSpanish:
        return foldedScore(accent::Language::Spanish, word) >= 300;
    case Cue::DisabledFrenchOrSpanish:
        return foldedScore(accent::Language::French, word) >= 300
            || foldedScore(accent::Language::Spanish, word) >= 300;
    case Cue::DisabledGerman:
        return frequency(kGermanWords, word) >= 300;
    case Cue::GermanAdjective:
        return unicode::isAsciiUpper(word.front()) && frequency(kGermanWords, word) >= 300;
    default:
        return false;
    }
}

AutoRuleEngine::Candidate AutoRuleEngine::chooseEuropean(bool final)
{
    const std::u32string_view token(raw_);
    const auto last = token.find_last_not_of(U".:");
    if (last == std::u32string_view::npos)
        return {raw_, AutoLanguage::Literal, 0};
    const auto prefix = profile_.includes(AutoLanguage::French) ? accent::frenchElisionLength(token) : 0;
    const auto word = token.substr(prefix, last + 1 - prefix);
    if (word.empty() || word.size() > accent::MaxWordLength)
        return {raw_, AutoLanguage::Literal, 0};
    const auto spelling = lower(word);
    if (literalWords_.contains(spelling))
        return {raw_, AutoLanguage::Literal, 0};
    if (!std::all_of(word.begin(), word.end(), unicode::isAsciiAlpha)) {
        if (final && profile_.policy == AutoPolicy::European) {
            const int fr = profile_.includes(AutoLanguage::French)
                ? accent::spellingScore(accent::Language::French, spelling) : 0;
            const int es = profile_.includes(AutoLanguage::Spanish) && !prefix
                ? accent::spellingScore(accent::Language::Spanish, spelling) : 0;
            if (std::max(fr, es) >= 330 && (fr > es + 55 || es > fr + 55))
                return {raw_, fr > es ? AutoLanguage::French : AutoLanguage::Spanish, std::max(fr, es)};
        }
        return {raw_, AutoLanguage::Literal, 0};
    }

    struct Evidence {
        AutoLanguage language;
        int literal = 0;
        Candidate conversion{};
        bool foldedGerman = false;
        bool germanSupplement = false;
        bool grammatical = false;
        bool imperative = false;
        bool verifiedVerb = false;
        bool agreement = false;
        bool contractedNoun = false;
        bool unopposed = false;
    };
    std::array evidence{Evidence{AutoLanguage::English}, Evidence{AutoLanguage::German},
                        Evidence{AutoLanguage::French}, Evidence{AutoLanguage::Spanish}};
    const auto& [en, de, fr, es] = evidence;
    const bool expression = !prefix && functionCue_ == FunctionCue::FrenchExpression && word == U"a";
    const auto hasContext = [&](AutoLanguage language) {
        return context_ == language || ((prefix || expression) && language == AutoLanguage::French)
            || (context_ == frenchOrSpanish
                && (language == AutoLanguage::French || language == AutoLanguage::Spanish));
    };
    for (auto& entry : evidence) {
        if (!profile_.includes(entry.language))
            continue;
        if (prefix > 0 && entry.language != AutoLanguage::French && entry.language != AutoLanguage::English)
            continue;
        switch (entry.language) {
        case AutoLanguage::English:
            entry.literal = frequency(kEnglishWords, word);
            break;
        case AutoLanguage::German:
            entry.literal = frequency(kGermanWords, word);
            entry.conversion = germanCandidate(word, final);
            entry.foldedGerman = entry.conversion.text != word
                && frequencyKey(entry.conversion.text) == frequencyKey(word);
            // Only corroborate an umlaut the configured German engine
            // already rendered. A rare word cannot start German context.
            if (profile_.policy == AutoPolicy::European
                && (context_ == AutoLanguage::German || cue_ == Cue::GermanConnector)
                && entry.conversion.score < 300 && !entry.literal && !entry.foldedGerman
                && longUmlaut(word, entry.conversion.text)) {
                if (const int score = germanContextScore(word, entry.conversion.text)) {
                    entry.conversion.score = score;
                    entry.germanSupplement = true;
                } else if (context_ == AutoLanguage::German && word.size() >= 10
                           && unicode::isAsciiUpper(word.front()) && !en.literal && !germanParts(word)) {
                    // Only a complete, capitalized noun can use the rarer
                    // table. A shared connector alone is insufficient.
                    if (const int noun = frequency(kGermanContextNouns, entry.conversion.text)) {
                        entry.conversion.score = noun;
                        entry.germanSupplement = true;
                        entry.unopposed = true;
                    }
                }
            }
            break;
        case AutoLanguage::French:
        case AutoLanguage::Spanish: {
            const auto dialect = entry.language == AutoLanguage::French
                ? accent::Language::French : accent::Language::Spanish;
            const bool languageContext = hasContext(entry.language);
            const bool includeContext = languageContext && profile_.policy == AutoPolicy::European
                && word.size() >= 6 && word == spelling;
            auto accents = accent::lookup(dialect, word, includeContext);
            entry.literal = accents.rawScore;
            // The context table excludes all competing spellings in all
            // five lists. For its rarest words require a specific language,
            // not just an article shared by French and Spanish.
            entry.unopposed = accents.contextOnly && (context_ == entry.language || prefix != 0);
            // The French loanword mème can coexist with même and the literal
            // English meme. Require an adverbial expression or a feminine
            // phrase with independent plural evidence.
            if (dialect == accent::Language::French && spelling == U"meme") {
                const bool agreement = functionCue_ == FunctionCue::FrenchFeminine
                    && hasRegularPlural(dialect, word, accents);
                if (context_ != AutoLanguage::French || word != spelling || prefix
                    || (!agreement && functionCue_ != FunctionCue::FrenchAdverb))
                    break;
            }
            const bool extended = profile_.policy == AutoPolicy::European && word.size() >= 7;
            const bool rare = languageContext && accents.runnerUp == 0
                && ((accents.accentScore >= 275 && accents.rawScore == 0)
                    || (extended && accents.accentScore >= 250
                        && accents.accentScore >= accents.rawScore + 85));
            const bool inflection = languageContext && dialect == accent::Language::French
                && accents.accentScore >= 325 && frenchUnaccentedEnding(accents);
            const bool verb = dialect == accent::Language::French && prefix == 0
                && (cue_ == Cue::FrenchSubject || cue_ == Cue::FrenchObject || cue_ == Cue::FrenchAuxiliary)
                && frenchVerb(accents, cue_ == Cue::FrenchAuxiliary);
            // After avoir a regular -er verb takes the past participle.
            // Verify the infinitive independently of the surface form.
            entry.verifiedVerb = dialect == accent::Language::French && cue_ == Cue::FrenchAuxiliary
                && prefix == 0 && word.size() >= 5 && spelling.ends_with(U'e')
                && accents.accented.ends_with("é") && !accents.runnerUp && accents.accentScore >= 350
                && accent::lookup(dialect, spelling + U'r').rawScore >= 350;
            // A strong plain adjective can also follow a missing accent
            // on the preposition (à double sens). Only break close ties.
            if (entry.verifiedVerb && word == spelling && evidence.front().literal >= 400
                && accents.accentScore + 55 >= accents.rawScore)
                entry.agreement = frenchParticipleAgreement(word, accents);
            if (dialect == accent::Language::French && cue_ == Cue::FrenchAuxiliary
                && !prefix && word == spelling && shortFrenchParticiple(word, accents)) {
                entry.verifiedVerb = true;
                entry.agreement = true;
            }
            if (!prefix && languageContext && profile_.policy == AutoPolicy::European) {
                // French ne normally introduces negation before the verb.
                // Only override that spelling after an adjacent auxiliary.
                if (dialect == accent::Language::French && functionCue_ == FunctionCue::FrenchCopula
                    && ((cue_ != Cue::FrenchPluralPassive && word == U"ne" && accents.accented == "né")
                        || (cue_ == Cue::FrenchPluralPassive && word == U"nes" && accents.accented == "nés"))) {
                    entry.verifiedVerb = true;
                    entry.agreement = true;
                }
                if (dialect == accent::Language::Spanish && word == U"esta" && accents.accented == "está"
                    && (spanishSubject()
                        || functionCue_ == FunctionCue::SpanishNegatedSubject
                        || functionCue_ == FunctionCue::SpanishRelativeClitic))
                    entry.verifiedVerb = true;
                // A plain adjective can follow a noun ("una novela seria").
                // Require a pronoun or a negated subject before a conditional.
                if (dialect == accent::Language::Spanish && word == spelling
                    && (functionCue_ == FunctionCue::SpanishSubject || functionCue_ == FunctionCue::SpanishNegatedSubject)
                    && spanishConditional(word, accents))
                    entry.verifiedVerb = true;
            }
            if (languageContext && !prefix && word.size() >= 5 && word == spelling) {
                if ((cue_ == Cue::FrenchPassive || cue_ == Cue::FrenchContextPassive)
                    && dialect == accent::Language::French)
                    entry.verifiedVerb = frenchPassive(word, accents, cue_ == Cue::FrenchContextPassive);
                if (cue_ == Cue::FrenchPluralPassive && dialect == accent::Language::French)
                    entry.agreement = frenchPluralPassive(word, accents);
                if (cue_ == Cue::FrenchModifiedParticiple && dialect == accent::Language::French
                    && !en.literal && !frequency(kGermanWords, word))
                    entry.verifiedVerb = frenchPassive(word, accents, true);
            }
            if (dialect == accent::Language::Spanish && languageContext && !prefix && word == spelling
                && word.ends_with(U'o')) {
                const bool reflexive = cue_ == Cue::SpanishReflexive;
                const bool subject = functionCue_ == FunctionCue::SpanishSubject && !en.literal;
                if ((word.size() >= 5 && (reflexive || subject))
                    || (word.size() == 4 && reflexive && !en.literal && !frequency(kGermanWords, word)))
                    entry.verifiedVerb = spanishPreterite(word, accents);
            }
            bool nominal = dialect == accent::Language::Spanish && word.size() >= 4
                && (cue_ == Cue::SpanishDeterminer || cue_ == Cue::SharedArticle)
                && languageContext && spanishNominal(accents);
            if (!prefix && word == spelling) {
                if (dialect == accent::Language::Spanish && context_ == AutoLanguage::Spanish) {
                    // Only lowercase contractions supply additional evidence.
                    // Al and Del can introduce names and English phrases.
                    const bool contracted = functionCue_ == FunctionCue::SpanishContraction;
                    const bool masculine = contracted || spanishMasculineArticle();
                    const bool adjective = functionCue_ == FunctionCue::SpanishAdjective
                        || functionCue_ == FunctionCue::SpanishCopula || functionCue_ == FunctionCue::SpanishLocation;
                    entry.agreement = (adjective && !en.literal && !de.literal && spanishAdjective(word, accents))
                        || ((cue_ == Cue::SpanishDeterminer || contracted) && spanishNounFamily(word, accents))
                        || (masculine && spanishHiatusNoun(word, accents));
                } else if (dialect == accent::Language::Spanish && functionCue_ == FunctionCue::SpanishLocativeArticle) {
                    entry.agreement = spanishIonNoun(word, accents);
                }
                // Contracted articles provide noun evidence only if the
                // accented stem is independently supported by its plural.
                if (languageContext && dialect == accent::Language::Spanish && cue_ == Cue::SpanishContraction
                    && spanishNominal(accents))
                    nominal = hasRegularPlural(dialect, word, accents);
                if (languageContext && dialect == accent::Language::French && cue_ == Cue::FrenchDeterminer
                    && accents.accented.ends_with("é") && accents.runnerUpSpelling.ends_with('e'))
                    nominal = hasRegularPlural(dialect, word, accents);
                if (dialect == accent::Language::French && functionCue_ == FunctionCue::FrenchPluralArticle
                    && !de.literal && frenchPluralNoun(word, accents)) {
                    entry.contractedNoun = true;
                    nominal = true;
                }
                // French du can also be the German pronoun. Only let the
                // next noun resolve a tie if it clearly outranks German.
                if (dialect == accent::Language::French && cue_ == Cue::FrenchContraction
                    && (languageContext || (context_ == AutoLanguage::Literal
                        && accents.accentScore >= de.literal + 100))
                    && !accents.runnerUp && hasRegularPlural(dialect, word, accents)) {
                    entry.contractedNoun = true;
                    nominal = true;
                }
            }
            if (languageContext && profile_.policy == AutoPolicy::European && !prefix
                && !unicode::isAsciiUpper(word.front()) && !accents.confident()) {
                if (dialect == accent::Language::French
                    && (cue_ == Cue::FrenchDeterminer || cue_ == Cue::FrenchArticle || cue_ == Cue::SharedArticle)
                    && accents.accented.ends_with('e') && accents.runnerUpSpelling.ends_with("é"))
                    nominal = hasRegularPlural(dialect, spelling, accents);
                if (dialect == accent::Language::Spanish && !nominal
                    && (cue_ == Cue::SpanishModifier || accents.accented.find("ñ") != std::string_view::npos)
                    && spanishNominal(accents))
                    nominal = hasRegularPlural(dialect, spelling, accents);
            }
            const bool contextual = languageContext && profile_.policy == AutoPolicy::European
                && !unicode::isAsciiUpper(word.front()) && contextualSpelling(dialect, spelling, accents);
            const bool vowels = dialect == accent::Language::Spanish && profile_.policy == AutoPolicy::European
                && word.size() >= 5 && !unicode::isAsciiUpper(word.front())
                && evidence.front().literal == 0 && spanishVowels(accents);
            // A French plural command may be the first word of the sentence.
            entry.imperative = dialect == accent::Language::French && profile_.policy == AutoPolicy::European
                && (languageContext || context_ == AutoLanguage::Literal) && word.size() >= 6
                && spelling.ends_with(U"ez") && accents.accented.ends_with("ez")
                && accents.accentScore >= 280 && accents.accentScore >= accents.rawScore + 120
                && accents.runnerUp == 0 && evidence.front().literal == 0;
            // In an established phrase, distinguish the preposition from
            // avoir and the comparative from the conjunction. A shared
            // article alone cannot rule out a French noun or a switch.
            const bool degree = functionCue_ == FunctionCue::SpanishDegree
                || functionCue_ == FunctionCue::SpanishNounSubject
                || functionCue_ == FunctionCue::SpanishNeuter
                || functionCue_ == FunctionCue::SpanishArticleRelative
                || functionCue_ == FunctionCue::SpanishCopula
                || functionCue_ == FunctionCue::SpanishCountOrDegree
                || functionCue_ == FunctionCue::SpanishPluralArticle
                || spanishMasculineArticle();
            const bool preposition = functionCue_ == FunctionCue::FrenchPreposition
                || functionCue_ == FunctionCue::FrenchFinite
                || functionCue_ == FunctionCue::FrenchCopula;
            const bool location = functionCue_ == FunctionCue::SpanishLocation
                && (word == U"aqui" || word == U"ahi" || word == U"alli" || word == U"alla");
            const bool frenchPhrase = expression && dialect == accent::Language::French;
            const bool relative = dialect == accent::Language::Spanish && context_ == frenchOrSpanish
                && functionCue_ == FunctionCue::SpanishArticleRelative;
            const bool functionWord = !prefix && (context_ == entry.language || frenchPhrase || relative)
                && accents.accentScore > accents.rawScore && accents.accentScore >= accents.runnerUp + 85
                && ((preposition && word == U"a") || (degree && word == U"mas") || location || frenchPhrase);
            entry.grammatical = verb || nominal || entry.verifiedVerb || entry.agreement || functionWord;
            if (accents.confident() || accents.contextOnly || rare || inflection
                || entry.grammatical || entry.imperative || vowels || contextual)
                entry.conversion = {accent::matchCase(word, accents.accented), entry.language, accents.accentScore};
            break;
        }
        default:
            break;
        }
    }

    const Evidence* strongestRaw = &evidence.front();
    int runnerUpRaw = 0;
    for (const auto& entry : evidence) {
        if (entry.literal > strongestRaw->literal) {
            runnerUpRaw = strongestRaw->literal;
            strongestRaw = &entry;
        } else if (&entry != strongestRaw) {
            runnerUpRaw = std::max(runnerUpRaw, entry.literal);
        }
    }
    const bool agreesWithContext = strongestRaw->language == context_ && strongestRaw->literal >= 450;
    auto literalLanguage = strongestRaw->literal >= 330
        && (strongestRaw->literal >= runnerUpRaw + 55 || agreesWithContext)
        ? strongestRaw->language : AutoLanguage::Literal;
    // A common cognate such as "plan" can preserve existing context even
    // when it is also common in English. Without context let both languages
    // compete only if they clearly outrank English and German.
    const int shared = std::min(fr.literal, es.literal);
    if (profile_.policy == AutoPolicy::European && literalLanguage == AutoLanguage::Literal && shared >= 450) {
        const bool established = context_ == AutoLanguage::French || context_ == AutoLanguage::Spanish;
        if (shared >= std::max(en.literal, de.literal) + 55)
            literalLanguage = established ? context_ : frenchOrSpanish;
        else if (established && shared + 55 > strongestRaw->literal)
            literalLanguage = context_;
    }
    Candidate best;
    int bestConversion = 0;
    int runnerUpConversion = 0;
    const int english = evidence.front().literal;
    const bool englishNameOrAbbreviation = english >= 300 && unicode::isAsciiUpper(word.front());
    const bool titleCase = unicode::isAsciiUpper(word.front())
        && std::none_of(word.begin() + 1, word.end(), unicode::isAsciiUpper);
    // A verified Spanish noun after "en la" resolves the shared
    // article. Keep the competing French word's own frequency.
    const bool spanishPhrase = functionCue_ == FunctionCue::SpanishLocativeArticle && es.agreement;
    for (auto& entry : evidence) {
        auto& candidate = entry.conversion;
        if (candidate.text.empty() || candidate.text == word
            || (entry.language == AutoLanguage::German && candidate.score < 300 && !entry.germanSupplement))
            continue;
        const bool accentLanguage = entry.language == AutoLanguage::French || entry.language == AutoLanguage::Spanish;
        // In French/English the auxiliary "a" can tie the English article.
        // Carry the grammatical cue through that tie for verified verbs
        // only. Other words still have to establish their own language.
        const bool auxiliary = context_ == AutoLanguage::Literal && cue_ == Cue::FrenchAuxiliary
            && entry.language == AutoLanguage::French && entry.grammatical;
        // A shared connector must not turn English "gross" into "groß"
        // or change an attested name. Require an unopposed long umlaut.
        const bool connector = cue_ == Cue::GermanConnector && entry.language == AutoLanguage::German
            && !strongestRaw->literal && !entry.foldedGerman && longUmlaut(word, candidate.text);
        const bool languageContext = (hasContext(entry.language)
            && !(spanishPhrase && entry.language == AutoLanguage::French))
            || entry.contractedNoun || auxiliary || connector;
        // After a shared article, break a near tie (0.1 Zipf) in favor
        // of a common literal spelling in the competing language.
        if (profile_.policy == AutoPolicy::European && !prefix && accentLanguage && !spanishPhrase
            && cue_ == Cue::SharedArticle) {
            const auto& other = entry.language == AutoLanguage::French ? es : fr;
            if (hasContext(other.language) && other.conversion.text.empty()
                && other.literal >= 500 && other.literal + 10 >= candidate.score)
                continue;
        }
        if (!languageContext && context_ == AutoLanguage::English && titleCase)
            continue;
        // A title after a German cue may be a name. Do not veto loanwords
        // unless German usage strongly favors the plain spelling too.
        if (profile_.policy == AutoPolicy::European && !languageContext && titleCase) {
            if (accentLanguage && (context_ == AutoLanguage::German || cue_ == Cue::DisabledGerman)
                && std::binary_search(kGermanPlainKeys.begin(), kGermanPlainKeys.end(), unicode::toUtf8(spelling)))
                continue;
            // German case folding equates ss and sharp S. Keep ordinary
            // sharp-S decisions unless the spelling also changes a vowel.
            if (entry.language == AutoLanguage::German && !entry.foldedGerman
                && (cue_ == Cue::FrenchOrSpanishContext || cue_ == Cue::DisabledFrench
                    || cue_ == Cue::DisabledSpanish || cue_ == Cue::DisabledFrenchOrSpanish))
                continue;
        }
        // Frequency alone cannot distinguish these valid plain spellings
        // from the unrelated word or orthographic variant with accents.
        if ((entry.language == AutoLanguage::German && spelling == U"busse")
            || (entry.language == AutoLanguage::French && spelling == U"aout")
            // English reunion, French réunion and Spanish reunión are all
            // plausible after the same typed prefix. Keep explicit accents.
            || (accentLanguage && profile_.policy == AutoPolicy::European && spelling == U"reunion")
            || (entry.language == AutoLanguage::Spanish && (spelling == U"campana" || spelling == U"deposito")))
            continue;
        if (entry.language == AutoLanguage::French && context_ == AutoLanguage::English
            && ((english >= 325 && candidate.score < english + 200) || spelling == U"genial"))
            continue;
        if (entry.language == AutoLanguage::German && englishNameOrAbbreviation && titleCase
            && !languageContext && candidate.score < english + 200)
            continue;
        if (accentLanguage && englishNameOrAbbreviation && !languageContext
            && (word.size() <= 3 || candidate.score < english + 200))
            continue;
        // A case-folded German score only attests the corrected spelling.
        // English homographs stay protected in English or fresh context.
        if (entry.foldedGerman && ((english >= 400 && context_ != AutoLanguage::German)
                                   || (english >= 275 && context_ == AutoLanguage::English)))
            continue;
        // Use the ordinary unknown-word floor unless the full lists
        // have already ruled out a competing spelling in this context.
        int rawScore = entry.unopposed ? 0 : 260;
        for (const auto& other : evidence)
            if (&other != &entry || !(entry.foldedGerman || entry.verifiedVerb))
                rawScore = std::max(rawScore, other.literal + (context_ == other.language ? 45 : 0));
        // A verified verb form can outrank its corresponding present tense.
        // Other languages still compete even when that spelling is ruled out.
        const bool strongAccent = accentLanguage && profile_.policy == AutoPolicy::European
            && word.size() >= 6 && candidate.score >= entry.literal + 120;
        const bool germanNoun = entry.language == AutoLanguage::German && titleCase
            && !entry.foldedGerman && english == 0 && profile_.policy == AutoPolicy::European;
        const int contextBonus = strongAccent ? 100 : (accentLanguage || germanNoun || entry.germanSupplement ? 80 : 45);
        const int bonus = languageContext ? (entry.grammatical ? 120 : contextBonus)
                                          : (entry.imperative ? 45 : 0);
        // Two independently attested numbers supply up to another factor
        // of two in favour of an inflection over a foreign homograph.
        const int score = candidate.score + bonus + (entry.agreement ? 30 : 0);
        const int margin = accentLanguage && !languageContext && english >= 330 ? 80 : 65;
        if (score < rawScore + margin)
            continue;
        if (candidate.text == best.text) {
            if (score > bestConversion) {
                best = std::move(candidate);
                bestConversion = score;
            }
        } else if (score > bestConversion) {
            runnerUpConversion = bestConversion;
            best = std::move(candidate);
            bestConversion = score;
        } else {
            runnerUpConversion = std::max(runnerUpConversion, score);
        }
    }
    if (bestConversion >= runnerUpConversion + 55) {
        // Only abstain if the current word is also attested in that language.
        if (!prefix && keepDisabledSpelling(word, best))
            return {raw_, literalLanguage, strongestRaw->literal};
        best.text.insert(0, token.substr(0, prefix));
        best.text += token.substr(last + 1);
        return best;
    }
    return {raw_, literalLanguage, strongestRaw->literal};
}

AutoRuleEngine::Candidate AutoRuleEngine::chooseVietnameseFirst(std::u32string_view word, bool final)
{
    const bool germanEnabled = profile_.includes(AutoLanguage::German);
    const auto key = unicode::toUtf8(frequencyKey(word));
    const int english = frequencyByKey(kEnglishWords, key);
    const int german = germanEnabled ? frequencyByKey(kGermanWords, key) : 0;
    const int vietnamese = frequencyByKey(kVietnameseWords, key);
    AutoLanguage language = AutoLanguage::English;
    if (german > english + 60 && german > vietnamese)
        language = AutoLanguage::German;
    else if (vietnamese > english + 60 && vietnamese > german)
        language = AutoLanguage::Vietnamese;

    auto vi = render(vietnamese_, word, false);
    const bool viableVietnamese = vietnamese_.validWord(!final);
    const bool literalUndo = vietnamese_.hasLiteralUndo();
    if (final)
        finishRendering(vietnamese_, vi);

    // Prefer a complete Vietnamese candidate even when its raw keys are an
    // attested English word. Established German context still protects German.
    // The disabled German dictionary has no influence in bilingual Automatic.
    // Escape, personal literals and repeated-modifier undo remain explicit.
    const bool germanContext = germanEnabled && context_ == AutoLanguage::German
                               && german >= 300 && german > english + 60;
    if (germanContext || (germanEnabled && context_ == AutoLanguage::German && german >= 300 && vi == word))
        language = AutoLanguage::German;
    if (!germanContext && !literalUndo && vi != word && validVietnamese(vi)
        && (frequency(kVietnameseWords, vi) > 0 || (english == 0 && german == 0)))
        return {std::move(vi), AutoLanguage::Vietnamese, 0};

    auto germanResult = germanCandidate(word, final);
    auto& de = germanResult.text;
    const int deScore = germanResult.score;
    int literalGerman = german;
    // A folded dictionary entry is evidence for Straße, not evidence that
    // the ASCII spelling Strasse should win over it. Common English words
    // (gross) and English-context homographs (fuss) still favour literal input.
    const bool sharpS = de.find(U'ß') != std::u32string::npos
                        || de.find(U'ẞ') != std::u32string::npos;
    // Once complete Vietnamese candidates have been considered, English
    // evidence protects remaining ambiguous or incomplete candidates. Weak
    // short matches (nos, af) are often abbreviations.
    // At a fresh start only a strongly German sharp-S spelling (Fuss/Weiss) can
    // override it; after English prose even those homographs stay literal.
    const bool weakShortEnglish = english > 0 && english < 400 && word.size() <= 3;
    if (english > 0 && !weakShortEnglish
        && (context_ == AutoLanguage::English
            || (context_ == AutoLanguage::Literal
                && (english >= 400 || word.size() >= 3)
                && !(sharpS && deScore > english + 100))))
        return {std::u32string(word), AutoLanguage::English, english};
    if (sharpS && de != word && frequencyKey(de) == frequencyKey(word)
        && deScore >= 300 && german > vietnamese + 60
        && (english < 400 || context_ == AutoLanguage::German)
        && !(context_ == AutoLanguage::English && english >= 300))
        literalGerman = 0;

    Candidate best{std::u32string(word), language, std::max({english, literalGerman, vietnamese, 280}) + 45};
    auto consider = [&](std::u32string text, AutoLanguage candidateLanguage, int score) {
        if (text == word)
            return;
        if (candidateLanguage == context_)
            score += 55;
        // A clear margin favours keeping a word over a speculative conversion.
        if (score > best.score + 25)
            best = {std::move(text), candidateLanguage, score};
    };

    // Repeated modifiers explicitly request literal keys (uww -> uw). That
    // result need not be a Vietnamese dictionary word. Known English words
    // retain their protection above; personal literals were checked first.
    // The two-key standalone-w undo is literal even though "ww" also occurs
    // as an abbreviation in the tables; it must not establish Vietnamese context.
    if (literalUndo && (word.size() == 2 || (english == 0 && german == 0))
        && !(de != word && deScore >= 300))
        return {std::move(vi), AutoLanguage::Literal, 0};
    const int viScore = vi == word ? vietnamese : frequency(kVietnameseWords, vi);
    // Once a word has visibly become Vietnamese, keep valid tone/mark edits
    // usable even for uncommon spellings absent from the frequency table.
    if (!germanContext && vietnameseActive_ && english < 400 && viableVietnamese && vi != word)
        return {std::move(vi), AutoLanguage::Vietnamese, viScore};
    if (!germanContext && viScore >= 300) {
        // A valid, attested conversion can beat the literal fallback even
        // for a less frequent word when no enabled dictionary attests the raw keys.
        const int spellingBonus = viableVietnamese && english == 0 && german == 0 && vietnamese == 0 ? 30 : 0;
        consider(std::move(vi), AutoLanguage::Vietnamese, viScore + spellingBonus);
    }

    if (deScore >= 300)
        consider(std::move(de), AutoLanguage::German, deScore);
    return best;
}

void AutoRuleEngine::remember(std::size_t cursor)
{
    if (history_.size() == 128)
        history_.erase(history_.begin());
    history_.push_back({raw_, emitted_, cursor, literal_, forcedVietnamese_, vietnameseActive_, learnable_});
}

std::u32string AutoRuleEngine::literalWord() const
{
    return learnable_ && !raw_.empty()
        && std::all_of(raw_.begin(), raw_.end(),
                       profile_.usesEuropeanTokens() ? europeanWordCharacter : wordCharacter)
        ? raw_ : std::u32string();
}

EngineResult AutoRuleEngine::editWord(std::u32string text, std::size_t cursor, std::size_t previousCursor)
{
    remember(previousCursor);
    const auto rawSize = text.size();
    raw_ = std::move(text);
    learnable_ = false;
    const bool letters = std::all_of(raw_.begin(), raw_.end(), wordCharacter);
    forcedVietnamese_ = letters && (forcedVietnamese_ || vietnameseActive_);
    literal_ = !forcedVietnamese_;
    auto candidate = choose(false);
    vietnameseActive_ = candidate.language == AutoLanguage::Vietnamese;
    // A modifier can replace a preceding character without advancing the caret.
    const auto adjustment = static_cast<int>(candidate.text.size()) - static_cast<int>(rawSize);
    const auto position = std::clamp(static_cast<int>(cursor) + adjustment, 0, static_cast<int>(candidate.text.size()));
    auto result = replace(std::move(candidate.text));
    result.cursor = position;
    return result;
}

EngineResult AutoRuleEngine::replace(std::u32string text, char32_t natural)
{
    const auto common = unicode::commonPrefix(emitted_, text);
    const int erase = static_cast<int>(emitted_.size() - common);
    auto insert = text.substr(common);
    emitted_ = std::move(text);
    if (erase == 0 && insert.size() == 1 && insert.front() == natural)
        return EngineResult::passthrough();
    return EngineResult::edit(erase, std::move(insert));
}

EngineResult AutoRuleEngine::finishWord(const KeyEvent& event)
{
    auto candidate = choose(true);
    const bool space = event.kind == KeyKind::Space;
    const bool empty = raw_.empty();
    const bool stableEuropean = profile_.policy == AutoPolicy::European;
    // Whitespace after an option may be repeated before its argument starts.
    if (!space || !empty)
        literalArgument_ = stableEuropean && space && commandOption(raw_);
    const bool openingQuote = stableEuropean && empty && event.kind == KeyKind::Character
        && std::u32string_view(U"«“„").find(event.character) != std::u32string_view::npos;
    const bool sentenceBoundary = event.character == U'.' || event.character == U'!'
        || event.character == U'?' || (profile_.usesEuropeanTokens() && raw_.ends_with(U'.'));
    // Short function words need direct adjacency. Do not carry their
    // grammatical hint across a quote or a second separator.
    auto adjacent = space && !sentenceBoundary ? nextFunctionCue(candidate) : FunctionCue::None;
    const bool adjacentWord = stableEuropean && space && !sentenceBoundary && !literal_;
    const auto subject = adjacentWord ? nextFrenchSubject(candidate, adjacent) : Gender::Unknown;
    const auto support = adjacentWord ? frenchSupportVerb(candidate) : SupportVerb::None;
    if (sentenceBoundary || !profile_.usesEuropeanTokens() || !empty || (!space && !openingQuote)) {
        if (sentenceBoundary)
            cue_ = Cue::SentenceStart;
        else
            cue_ = space ? nextCue(candidate) : Cue::None;
        if (cue_ == Cue::FrenchAuxiliary && adjacent == FunctionCue::None)
            adjacent = FunctionCue::FrenchHave;
        // A short connector or abbreviation is too weak to anchor a
        // longer phrase. Keep this extra hint for exactly one space.
        if (adjacent == FunctionCue::None && raw_.size() >= 5
            && (cue_ == Cue::DisabledFrench || cue_ == Cue::DisabledSpanish
                || cue_ == Cue::DistinctiveFrench || cue_ == Cue::DistinctiveSpanish)
            && std::none_of(raw_.begin() + 1, raw_.end(), unicode::isAsciiUpper))
            adjacent = FunctionCue::DisabledWord;
        context_ = sentenceBoundary ? AutoLanguage::Literal : candidate.language;
    } else if (cue_ == Cue::FrenchPluralPassive || cue_ == Cue::FrenchModifiedParticiple
               || cue_ == Cue::SpanishReflexive) {
        // A separate label may be an English verb. Do not carry the
        // agreement cue beyond the adjacent word.
        cue_ = Cue::None;
    }
    if (space || event.kind == KeyKind::Character) {
        const auto delimiter = space ? U' ' : event.character;
        candidate.text.push_back(delimiter);
        auto result = replace(std::move(candidate.text), delimiter);
        clearWord();
        functionCue_ = adjacent;
        frenchSubject_ = subject;
        supportVerb_ = support;
        return result;
    }
    clearWord();
    context_ = AutoLanguage::Literal;
    cue_ = Cue::None;
    return EngineResult::passthrough();
}

EngineResult AutoRuleEngine::processEuropeanCharacter(const KeyEvent& event)
{
    const auto c = event.character;
    if (const auto closing = codeDelimiter(c)) {
        raw_.push_back(c);
        auto result = replace(raw_, c);
        clearWord();
        literalArgument_ = false;
        literalClosing_ = closing;
        literalDepth_ = 1;
        context_ = AutoLanguage::Literal;
        cue_ = Cue::None;
        result.preedit = PreeditAction::Commit;
        return result;
    }
    const bool letter = europeanWordCharacter(c);
    const bool apostrophe = c == U'\'' || c == U'’';
    const bool elision = apostrophe && profile_.includes(AutoLanguage::French)
        && accent::isFrenchElisionPrefix(raw_);
    const bool pendingPunctuation = c == U'.' || c == U':';
    const bool attachedDelimiter = !raw_.empty() && europeanWordCharacter(raw_.back())
        && std::u32string_view(U"(<").find(c) != std::u32string_view::npos;
    const bool digit = unicode::isAsciiDigit(c);
    const bool vniDigit = digit && !raw_.empty() && profile_.includes(AutoLanguage::Vietnamese)
        && vietnamese_.vnOptions().method == VnInputMethod::Vni;
    const bool technical = literalArgument_ || attachedDelimiter || (apostrophe && !elision) || (digit && !vniDigit)
        || std::u32string_view(U"@/\\_=#$%&+-`|").find(c) != std::u32string_view::npos;
    const bool opaque = c > 127 && !letter && !apostrophe
        && std::u32string_view(U"–—«»“”„¿¡\u00a0\u202f").find(c) == std::u32string_view::npos;
    if (!letter && !elision && !vniDigit && !pendingPunctuation && !technical && !opaque && !literal_)
        return finishWord(event);

    if (overflow_) {
        auto result = EngineResult::passthrough();
        result.preedit = PreeditAction::Commit;
        return result;
    }
    remember(emitted_.size());
    raw_.push_back(c);
    if (opaque || raw_.size() > 128) {
        // An unknown codepoint may belong to a client-owned grapheme. Retire
        // the pending token before a subsequent Backspace can edit it twice.
        auto result = replace(raw_, c);
        clearWord();
        literalArgument_ = false;
        overflow_ = true;
        context_ = AutoLanguage::Literal;
        cue_ = Cue::None;
        result.preedit = PreeditAction::Commit;
        return result;
    }
    literal_ = literal_ || technical;
    learnable_ = learnable_ && letter && !literal_;
    auto candidate = choose(false);
    vietnameseActive_ = candidate.language == AutoLanguage::Vietnamese && candidate.text != raw_;
    return replace(std::move(candidate.text), c);
}

EngineResult AutoRuleEngine::processKey(const KeyEvent& event)
{
    // Physical modifier presses precede the composition shortcut itself.
    if (event.kind == KeyKind::Modifier)
        return EngineResult::passthrough();
    const bool european = profile_.usesEuropeanTokens();
    if (european && literalClosing_ && (!event.isChord() || event.altGr)
        && (event.kind == KeyKind::Character || event.kind == KeyKind::Space)) {
        if (event.character == literalClosing_) {
            if (--literalDepth_ == 0) {
                literalClosing_ = 0;
                overflow_ = false;
            }
        } else if (codeDelimiter(event.character) == literalClosing_) {
            ++literalDepth_;
        }
        auto result = EngineResult::passthrough();
        result.preedit = event.altGr ? PreeditAction::FinishAndForward : PreeditAction::Commit;
        return result;
    }
    if (european && event.altGr) {
        const bool technical = event.kind == KeyKind::Character && accent::isTechnicalAltGr(event.character);
        const auto closing = event.kind == KeyKind::Character ? codeDelimiter(event.character) : 0;
        auto result = technical && !raw_.empty() ? replace(raw_) : EngineResult::passthrough();
        reset();
        overflow_ = technical;
        literalClosing_ = closing;
        literalDepth_ = closing ? 1 : 0;
        result.preedit = PreeditAction::FinishAndForward;
        result.handled = false;
        return result;
    }
    const auto command = compositionKey(event);
    if (command.kind == KeyKind::UndoComposition && !history_.empty()) {
        auto previous = std::move(history_.back());
        history_.pop_back();
        raw_ = std::move(previous.raw);
        literal_ = previous.literal;
        forcedVietnamese_ = previous.forcedVietnamese;
        vietnameseActive_ = previous.vietnameseActive;
        learnable_ = previous.learnable;
        auto result = replace(std::move(previous.emitted));
        result.cursor = static_cast<int>(previous.cursor);
        return result;
    }
    if (command.kind == KeyKind::ForceVietnamese && profile_.includes(AutoLanguage::Vietnamese)
        && !raw_.empty() && !overflow_
        && std::all_of(raw_.begin(), raw_.end(), [this](char32_t c) {
            return wordCharacter(c) || (vietnamese_.vnOptions().method == VnInputMethod::Vni && unicode::isAsciiDigit(c));
        })) {
        remember(emitted_.size());
        forcedVietnamese_ = true;
        literal_ = false;
        vietnameseActive_ = true;
        return replace(choose(false).text);
    }
    if (event.isChord()) {
        reset();
        return EngineResult::passthrough();
    }
    if (event.kind == KeyKind::Escape) {
        if ((!european || !event.shift) && !raw_.empty() && (raw_ != emitted_ || forcedVietnamese_)) {
            remember(emitted_.size());
            literal_ = true;
            forcedVietnamese_ = false;
            vietnameseActive_ = false;
            return replace(raw_);
        }
        reset();
        return EngineResult::passthrough();
    }
    if (event.kind == KeyKind::Backspace) {
        if (european && (overflow_ || literalClosing_))
            return EngineResult::passthrough();
        if (emitted_.empty() || overflow_) {
            reset();
            return EngineResult::passthrough();
        }
        // Backspace removes one visible character, even when several physical
        // keys produced it. Keep remaining accents as directly typed Unicode.
        remember(emitted_.size());
        learnable_ = false;
        forcedVietnamese_ = forcedVietnamese_ || vietnameseActive_;
        raw_ = emitted_;
        raw_.pop_back();
        emitted_ = raw_;
        return EngineResult::passthrough();
    }

    if (european && event.kind == KeyKind::Character)
        return processEuropeanCharacter(event);

    const char32_t c = event.character;
    const bool vniDigit = profile_.includes(AutoLanguage::Vietnamese)
                          && vietnamese_.vnOptions().method == VnInputMethod::Vni
                          && unicode::isAsciiDigit(c) && !raw_.empty();
    if (event.kind == KeyKind::Character && (wordCharacter(c) || vniDigit || literal_)) {
        if (overflow_)
            return EngineResult::passthrough();
        remember(emitted_.size());
        raw_.push_back(c);
        if (raw_.size() > 128) {
            auto edit = replace(raw_, c);
            raw_.clear();
            emitted_.clear();
            overflow_ = true;
            history_.clear();
            return edit;
        }
        auto candidate = choose(false);
        vietnameseActive_ = candidate.language == AutoLanguage::Vietnamese && candidate.text != raw_;
        return replace(std::move(candidate.text), c);
    }

    // Keep email addresses, paths, identifiers, numbers and contractions literal.
    // This also restores a partially composed username before its '@' arrives.
    if (event.kind == KeyKind::Character
        && (c == U'@' || c == U'/' || c == U'\\' || c == U'_' || c == U':'
            || c == U'=' || c == U'#' || c == U'\'' || unicode::isAsciiDigit(c))) {
        remember(emitted_.size());
        literal_ = true;
        forcedVietnamese_ = false;
        vietnameseActive_ = false;
        learnable_ = false;
        raw_.push_back(c);
        return replace(raw_, c);
    }

    if (event.kind == KeyKind::Space || event.kind == KeyKind::Enter
        || event.kind == KeyKind::Tab || event.kind == KeyKind::Character)
        return finishWord(event);
    reset();
    return EngineResult::passthrough();
}

} // namespace st
