// SPDX-License-Identifier: MIT
// Shared inputs for the interactive Windows probe and no-hook delivery replay.
#pragma once

#include <array>
#include <span>
#include <string>
#include <string_view>
#include <utility>

namespace probe {

inline constexpr wchar_t kEndKey = L'\x02';

struct ProbeMode {
    std::string_view flag;
    std::string_view engineId;
    bool vni = false;
};

inline constexpr ProbeMode kModes[] = {
    {"", "auto"},
    {"--vni", "auto", true},
    {"--vi", "vi"},
    {"--vi-en", "auto-vi-en"},
    {"--vi-en-vni", "auto-vi-en", true},
    {"--fr", "fr"},
    {"--es", "es"},
    {"--auto-de-en", "auto-de-en"},
    {"--auto-fr-en", "auto-fr-en"},
    {"--auto-es-en", "auto-es-en"},
    {"--auto-european", "auto-european"},
    {"--auto-multilingual", "auto-multilingual"},
};

struct Sample {
    const wchar_t* name;
    std::wstring_view raw;
    std::wstring_view expected;
    unsigned delayMs;
};

inline std::span<const Sample> samplesFor(const ProbeMode& mode)
{
    static constexpr std::array<Sample, 58> telexSamples{{
        {L"Short Vietnamese after English", L"This is nos maf af ", L"Thí í nó mà à ", 5},
        {L"Short Vietnamese live", L"nos", L"nó", 5},
        {L"Ctrl+Alt+V forces Vietnamese", L"as\x1b\x16", L"\u00e1", 5},
        {L"Ctrl+Alt+V then Ctrl+Alt+Z restores raw", L"as\x1b\x16\x1a", L"as", 5},
        {L"Ctrl+Alt+Z undoes tone to raw", L"nos\x1a", L"no", 5},
        {L"Ctrl+Alt+V forces heens", L"heens\x16", L"h\u1ebfn", 5},
        {L"Replace tone before Space", L"nosf", L"nò", 5},
        {L"Remove tone before Space", L"nosz", L"no", 5},
        {L"Vietnamese", L"hoom nay tooi ddeens New York ", L"hôm nay tôi đến New York ", 20},
        {L"German", L"Ich moechte schoene Aepfel und Wasser. ",
         L"Ich möchte schöne Äpfel und Wasser. ", 5},
        {L"Strasse -> Straße, burst", L"Strasse ", L"Straße ", 0},
        {L"Strassen -> Straßen", L"Strassen ", L"Straßen ", 1},
        {L"Gruesse -> Grüße", L"Gruesse ", L"Grüße ", 5},
        {L"Groesse -> Größe", L"Groesse ", L"Größe ", 1},
        {L"Fuss -> Fuß, burst", L"Fuss ", L"Fuß ", 0},
        {L"Grossstadt triple-s", L"Grossstadt ", L"Großstadt ", 5},
        {L"German ss exception: Wasser", L"Wasser ", L"Wasser ", 1},
        {L"German ss exception: Masse", L"Masse ", L"Masse ", 5},
        {L"German ss exception: Kuss, burst", L"Kuss ", L"Kuss ", 0},
        {L"German ss exception: muessen", L"muessen ", L"müssen ", 1},
        {L"German ss exception: aussehen", L"aussehen ", L"aussehen ", 5},
        {L"Vietnamese priority in English sentence", L"The queen will address the blue guide. ",
         L"The quên will address the blue guide. ", 20},
        {L"Vietnamese priority: axis, burst", L"axis ", L"ái ", 0},
        {L"Vietnamese priority: beef", L"beef ", L"bề ", 1},
        {L"Vietnamese priority: cars", L"cars ", L"cá ", 5},
        {L"Vietnamese priority: cheers", L"cheers ", L"chế ", 1},
        {L"Vietnamese priority: hats, burst", L"hats ", L"hát ", 0},
        {L"Vietnamese priority: hurts", L"hurts ", L"hút ", 5},
        {L"Vietnamese priority: moon", L"moon ", L"môn ", 1},
        {L"Vietnamese priority: teen, burst", L"teen ", L"tên ", 0},
        {L"Vietnamese, German and English",
         L"hoom tooi ddeens Berlin; Ich moechte coffee ",
         L"hôm tôi đến Berlin; Ich möchte coffee ", 1},
        {L"Email stays literal", L"hoom@tooi.com ", L"hoom@tooi.com ", 1},
        {L"URL stays literal, burst", L"https://example.com/hoom ",
         L"https://example.com/hoom ", 0},
        {L"Windows path stays literal", L"C:\\users\\tooi\\hoom ",
         L"C:\\users\\tooi\\hoom ", 5},
        {L"Visible Backspace", L"tooi\b ", L"tô ", 1},
        {L"Escape restores original keys", L"tooi\x1b ", L"tooi ", 5},
        {L"Enter preserves order", L"tooi\nNew York ", L"tôi\r\nNew York ", 20},
        {L"Vietnamese: ww -> w", L"ww ", L"w ", 0},
        {L"Vietnamese: ww commits as w", L"ww ", L"w ", 5},
        {L"Vietnamese priority after w", L"ww cars hats moon ", L"w cá hát môn ", 1},
        {L"Vietnamese: hến live", L"heens", L"hến", 0},
        {L"Vietnamese: hến at separator", L"heens ", L"hến ", 5},
        {L"Vietnamese: hến after English", L"New York heens ", L"New York hến ", 5},
        {L"Vietnamese: Escape restores heens", L"heens\x1b ", L"heens ", 1},
        {L"English: Escape restores teen", L"teen\x1b ", L"teen ", 1},
        {L"Vietnamese: thuở", L"thuowr ", L"thuở ", 1},
        {L"Vietnamese: huơ and hươu", L"huow huowu ", L"huơ hươu ", 1},
        {L"Vietnamese: nữa live", L"nuawx", L"nữa", 0},
        {L"Vietnamese: nữa at separator", L"nuawx ", L"nữa ", 5},
        {L"Vietnamese: doubled modifier undo tww", L"tww ", L"tw ", 1},
        {L"Vietnamese: doubled modifier undo uww", L"uww ", L"uw ", 1},
        {L"Vietnamese: delayed mưa", L"muaw ", L"mưa ", 20},
        {L"Vietnamese: delayed dưa", L"duaw ", L"dưa ", 20},
        {L"Vietnamese: cứu", L"cuuws ", L"cứu ", 1},
        {L"Vietnamese: hữu", L"huuwx ", L"hữu ", 1},
        {L"English context then nữa", L"New York nuawx ", L"New York nữa ", 5},
        {L"Vietnamese: Backspace from nữa", L"nuawx\b ", L"nữ ", 1},
        {L"Vietnamese: Escape restores raw nuawx", L"nuawx\x1b ", L"nuawx ", 5},
    }};
    static constexpr std::array<Sample, 18> vniSamples{{
        {L"Short Vietnamese VNI", L"no1 ma2 a2 ", L"nó mà à ", 5},
        {L"VNI Ctrl+Alt+Z undoes no1 to raw", L"no1\x1a", L"no", 5},
        {L"VNI: hôm nay tôi đến New York, burst", L"ho6m nay to6i d9e6n1 New York ",
         L"hôm nay tôi đến New York ", 0},
        {L"VNI: tiếng Việt", L"tie6ng1 Vie6t5 ", L"tiếng Việt ", 1},
        {L"VNI: người", L"ngu7o7i2 ", L"người ", 5},
        {L"VNI: giữa", L"giu7a4 ", L"giữa ", 20},
        {L"VNI: English stays literal", L"The queen will address the blue guide. ",
         L"The queen will address the blue guide. ", 1},
        {L"VNI: German still converts", L"Strasse und Gruesse ", L"Straße und Grüße ", 5},
        {L"VNI: digits compose Vietnamese", L"tie6ng1 Vie6t5 ", L"tiếng Việt ", 0},
        {L"VNI: visible Backspace", L"to6i\b ", L"tô ", 1},
        {L"VNI: Escape restores original keys", L"to6i\x1b ", L"to6i ", 5},
        {L"VNI: Enter preserves order", L"to6i\nNew York ", L"tôi\r\nNew York ", 20},
        {L"VNI: nữa", L"nua74 ", L"nữa ", 1},
        {L"VNI: cứu", L"cuu71 ", L"cứu ", 0},
        {L"VNI: quăng", L"qua8ng ", L"quăng ", 5},
        {L"VNI: hến", L"he6n1 ", L"hến ", 1},
        {L"VNI: thuở", L"thuo73 ", L"thuở ", 1},
        {L"VNI: huơ and hươu", L"huo7 huo7u ", L"huơ hươu ", 1},
    }};
    static constexpr std::array<Sample, 15> viSamples{{
        {L"Manual Telex: ww -> w live", L"ww", L"w", 0},
        {L"Manual Telex: ww commits as w", L"ww ", L"w ", 5},
        {L"Manual Telex: uww -> uw", L"uww ", L"uw ", 1},
        {L"Manual Telex: tww -> tw", L"tww ", L"tw ", 1},
        {L"Manual Telex: nữa live", L"nuawx", L"nữa", 0},
        {L"Manual Telex: nữa at separator", L"nuawx ", L"nữa ", 5},
        {L"Manual Telex: hến live", L"heens", L"hến", 0},
        {L"Manual Telex: hến at separator", L"heens ", L"hến ", 5},
        {L"Manual Telex: thuở", L"thuowr ", L"thuở ", 1},
        {L"Manual Telex: huơ and hươu", L"huow huowu ", L"huơ hươu ", 1},
        {L"Manual Telex: open horn undo", L"thuoww ", L"thuow ", 1},
        {L"Manual Telex: uppercase NỮA", L"NUAWX ", L"NỮA ", 1},
        {L"Manual Telex: mưa dưa cứu hữu", L"muaw duaw cuuws huuwx ",
         L"mưa dưa cứu hữu ", 20},
        {L"Manual Telex: Backspace from nữa", L"nuawx\b ", L"nữ ", 1},
        {L"Manual Telex: Enter preserves order", L"nuawx\nNew York ",
         L"nữa\r\nNew York ", 5},
    }};
    static constexpr std::array<Sample, 8> bilingualTelexSamples{{
        {L"VI+EN mixed sample", L"heens nuawx ww New York Strasse ", L"hến nữa w New York Strasse ", 5},
        {L"VI+EN priority", L"teen queen ", L"tên quên ", 1},
        {L"VI+EN German disabled", L"Ich moechte Gruesse ", L"Ich moechte Gruesse ", 1},
        {L"VI+EN Escape literal", L"teen\x1b ", L"teen ", 1},
        {L"VI+EN force override", L"as\x1b\x16", L"á", 5},
        {L"VI+EN undo override", L"as\x1b\x16\x1a", L"as", 5},
        {L"VI+EN live tone undo", L"nosf\x1a", L"nó", 5},
        {L"VI+EN email literal", L"hoom@tooi.com ", L"hoom@tooi.com ", 1},
    }};
    static constexpr std::array<Sample, 4> bilingualVniSamples{{
        {L"VI+EN VNI mixed sample", L"he6n1 nu7a4 New York Strasse ", L"hến nữa New York Strasse ", 5},
        {L"VI+EN VNI German disabled", L"Strasse und Gruesse ", L"Strasse und Gruesse ", 5},
        {L"VI+EN VNI English literal", L"The queen will address the blue guide. ", L"The queen will address the blue guide. ", 1},
        {L"VI+EN VNI undo", L"no1\x1a", L"no", 5},
    }};
    static constexpr std::array<Sample, 11> frenchSamples{{
        {L"French lexical restoration", L"Bonjour, comment ca va? Je suis etudiant. C'est tres interessant!",
         L"Bonjour, comment ça va? Je suis étudiant. C'est très intéressant!", 5},
        {L"French case and elision", L"TRES l'etudiant ", L"TRÈS l'étudiant ", 5},
        {L"French explicit accents, lowercase",
         L"`'e`ge`^e`:e`ga`^a`:a`^i`:i`^o`:o`gu`^u`:u`:y`,c`&o`&a",
         L"éèêëàâäîïôöùûüÿçœæ", 20},
        {L"French explicit accents, uppercase",
         L"`'E`gE`^E`:E`gA`^A`:A`^I`:I`^O`:O`gU`^U`:U`:Y`,C`&O`&A",
         L"ÉÈÊËÀÂÄÎÏÔÖÙÛÜŸÇŒÆ", 20},
        {L"French ambiguous words stay literal", L"ou a du sur ", L"ou a du sur ", 5},
        {L"French Escape restores the raw word", L"etudiant\x1b ", L"etudiant ", 5},
        {L"French Ctrl+Alt+Z restores compose keystrokes", L"`'E\x1a ", L"`'E ", 5},
        {L"French Backspace deletes a composed character", L"x`'e\b ", L"x ", 20},
        {L"French navigation cancels pending compose", L"`g\x02" L"e", L"`ge", 20},
        {L"French Enter keeps edit order", L"etudiant\nTRES ", L"étudiant\r\nTRÈS ", 20},
        {L"French technical tokens stay literal",
         L"etudiant@example.org https://example.org/etudiant C:\\etudiant.txt etudiant() ",
         L"etudiant@example.org https://example.org/etudiant C:\\etudiant.txt etudiant() ", 5},
    }};
    static constexpr std::array<Sample, 11> spanishSamples{{
        {L"Spanish lexical restoration", L"Buenos dias! Manana tambien hablo espanol. Corazon, PINGUINO. ",
         L"Buenos días! Mañana también hablo español. Corazón, PINGÜINO. ", 5},
        {L"Spanish explicit accents, lowercase", L"`'a`'e`'i`'o`'u`:u`~n", L"áéíóúüñ", 20},
        {L"Spanish explicit accents, uppercase", L"`'A`'E`'I`'O`'U`:U`~N", L"ÁÉÍÓÚÜÑ", 20},
        {L"Spanish explicit inverted punctuation", L"`?Manana? `!Buenos dias! Hola? ",
         L"¿Mañana? ¡Buenos días! Hola? ", 20},
        {L"Spanish ambiguous words stay literal", L"si el tu te mas solo ", L"si el tu te mas solo ", 5},
        {L"Spanish Escape restores the raw word", L"manana\x1b ", L"manana ", 5},
        {L"Spanish Ctrl+Alt+Z restores compose keystrokes", L"`~N\x1a ", L"`~N ", 5},
        {L"Spanish Backspace deletes a composed character", L"x`~n\b ", L"x ", 20},
        {L"Spanish navigation cancels pending compose", L"`~\x02n", L"`~n", 20},
        {L"Spanish Enter keeps edit order", L"espanol\nMANANA ", L"español\r\nMAÑANA ", 20},
        {L"Spanish technical tokens stay literal",
         L"manana@example.org https://example.org/espanol C:\\pinguino.txt manana[0] ",
         L"manana@example.org https://example.org/espanol C:\\pinguino.txt manana[0] ", 5},
    }};
    static constexpr std::array<Sample, 5> germanEnglishSamples{{
        {L"DE+EN mixed typing", L"Ich moechte coffee. Die Strasse ist fuer today. ",
         L"Ich möchte coffee. Die Straße ist für today. ", 5},
        {L"DE+EN literal words", L"The gross total caused a fuss. Mein Wasser Kuss Masse. ",
         L"The gross total caused a fuss. Mein Wasser Kuss Masse. ", 5},
        {L"DE+EN Escape and undo", L"Strasse\x1b Strasse\x1b\x1a ", L"Strasse Straße ", 20},
        {L"DE+EN technical tokens", L"moechte() strasse[0] fuer@example.org C:\\strasse.txt ",
         L"moechte() strasse[0] fuer@example.org C:\\strasse.txt ", 5},
        {L"DE+EN Vietnamese remains disabled", L"heens nuawx ww as\x16 ", L"heens nuawx ww as ", 20},
    }};
    static constexpr std::array<Sample, 5> frenchEnglishSamples{{
        {L"FR+EN mixed typing", L"L'etudiant est tres interessant. Hello coffee. ",
         L"L'étudiant est très intéressant. Hello coffee. ", 5},
        {L"FR+EN case and ambiguity", L"TRES InterEssant. Alice will resume coffee at the cafe. ",
         L"TRÈS IntérEssant. Alice will resume coffee at the cafe. ", 5},
        {L"FR+EN Escape and undo", L"etudiant\x1b etudiant\x1b\x1a ", L"etudiant étudiant ", 20},
        {L"FR+EN technical tokens", L"etudiant@example.org https://etudiant.test C:\\etudiant.txt ",
         L"etudiant@example.org https://etudiant.test C:\\etudiant.txt ", 5},
        {L"FR+EN Vietnamese remains disabled", L"heens nuawx ww as\x16 ", L"heens nuawx ww as ", 20},
    }};
    static constexpr std::array<Sample, 5> spanishEnglishSamples{{
        {L"ES+EN mixed typing", L"Manana? We will resume coffee at this address. ",
         L"Mañana? We will resume coffee at this address. ", 5},
        {L"ES+EN case and ambiguity", L"MANANA tambien! si el tu te mas solo ",
         L"MAÑANA también! si el tu te mas solo ", 5},
        {L"ES+EN Escape and undo", L"manana\x1b manana\x1b\x1a ", L"manana mañana ", 20},
        {L"ES+EN technical tokens", L"manana@example.org https://espanol.test C:\\pinguino.txt ",
         L"manana@example.org https://espanol.test C:\\pinguino.txt ", 5},
        {L"ES+EN Vietnamese remains disabled", L"heens nuawx ww as\x16 ", L"heens nuawx ww as ", 20},
    }};
    static constexpr std::array<Sample, 5> europeanSamples{{
        {L"European mixed typing", L"Ich moechte coffee. Bonjour etudiant. Hola manana. ",
         L"Ich möchte coffee. Bonjour étudiant. Hola mañana. ", 5},
        {L"European ambiguous words stay literal", L"We will resume solo work at the cafe. The gross total. ",
         L"We will resume solo work at the cafe. The gross total. ", 5},
        {L"European Escape and undo", L"manana\x1b etudiant\x1b\x1a ", L"manana étudiant ", 20},
        {L"European technical tokens", L"moechte() etudiant@example.org C:\\manana.txt ",
         L"moechte() etudiant@example.org C:\\manana.txt ", 5},
        {L"European Vietnamese remains disabled", L"heens nuawx ww as\x16 ", L"heens nuawx ww as ", 20},
    }};
    static constexpr std::array<Sample, 5> multilingualSamples{{
        {L"Experimental Vietnamese priority", L"teen queen heens nuawx ", L"tên quên hến nữa ", 5},
        {L"Experimental European fallback", L"moechte etudiant manana ", L"möchte étudiant mañana ", 5},
        {L"Experimental Escape and undo", L"heens\x1b heens\x1b\x1a ", L"heens hến ", 20},
        {L"Experimental technical tokens", L"heens@example.org https://etudiant.test C:\\manana.txt ",
         L"heens@example.org https://etudiant.test C:\\manana.txt ", 5},
        {L"Experimental force Vietnamese", L"as\x1b\x16 ", L"á ", 20},
    }};
    std::span<const Sample> samples = telexSamples;
    if (mode.engineId == "auto-vi-en")
        samples = mode.vni ? std::span<const Sample>(bilingualVniSamples)
                           : std::span<const Sample>(bilingualTelexSamples);
    else if (mode.engineId == "vi")
        samples = viSamples;
    else if (mode.engineId == "fr")
        samples = frenchSamples;
    else if (mode.engineId == "es")
        samples = spanishSamples;
    else if (mode.engineId == "auto-de-en")
        samples = germanEnglishSamples;
    else if (mode.engineId == "auto-fr-en")
        samples = frenchEnglishSamples;
    else if (mode.engineId == "auto-es-en")
        samples = spanishEnglishSamples;
    else if (mode.engineId == "auto-european")
        samples = europeanSamples;
    else if (mode.engineId == "auto-multilingual")
        samples = multilingualSamples;
    else if (mode.vni)
        samples = vniSamples;
    return samples;
}

inline std::pair<std::wstring, std::wstring> stressLine()
{
    constexpr std::wstring_view stressRawPhrase =
        L"hoom tooi ddeens Berlin und moechte coffee; ";
    constexpr std::wstring_view stressExpectedPhrase =
        L"hôm tôi đến Berlin und möchte coffee; ";
    std::wstring stressRaw;
    std::wstring stressExpected;
    for (int i = 0; i < 20; ++i) {
        stressRaw += stressRawPhrase;
        stressExpected += stressExpectedPhrase;
    }
    return {std::move(stressRaw), std::move(stressExpected)};
}

} // namespace probe
