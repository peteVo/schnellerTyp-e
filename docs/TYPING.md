# French and Spanish typing

## Desktop practice

In the Windows settings window, open **Typing** to replay raw keys locally.
**Follow active mode** uses your current typing profile. Choosing another
preview mode changes only the laboratory. You can also search **Languages**
by name or code, then choose **Try in Typing** or **Use for typing**.

**Load sample** uses the mode's practice text and asks before replacing an
edited draft. **Clear** empties the editor and **Copy result** copies the
composed result on request. The app does not save practice history.
In Automatic profiles and standalone French or Spanish, **Keep literal**
and **Undo edit** send the engine's Escape and Ctrl+Alt+Z commands to the
end of the practice result. The raw editor stays unchanged. For example,
in Automatic with Telex, type `hoom` without a trailing space. The result
is `hôm`. Keep literal restores `hoom`, then Undo edit restores `hôm`.
In standalone French and Spanish, both commands restore the original keys.
Editing the draft starts a fresh replay. Commands are unavailable when the
preview is truncated. The raw draft remains intact.

In the native Linux settings window, **Load example** asks before replacing
edited text. Use Tab to move between the editor and result. In a supported
external text field, use the keyboard shortcuts directly.

Choose the active language in **Languages** or the tray menu. In Fcitx, select
**schnellerTyp-e**, open its configuration and choose the language under
**Typing mode**. Each language has independent compose and restoration
settings.

Each standalone mode restores accents from its own offline word list. Press
Escape before ending the current word to keep the original keys. Ctrl+Alt+Z
recovers a word that the engine changed. You can turn off **Restore accents**
and keep explicit compose available.

The default compose prefix is the backtick key (``` ` ```). Type the prefix,
then the mnemonic, then the letter. Use a capital letter for a capital
result. Press the prefix twice for one literal prefix. Invalid and
unfinished sequences stay visible as typed.

The alternate prefix is tilde (`~`). Choose the prefix that works with your
keyboard layout. Existing apostrophes, punctuation and layout shortcuts
remain available.

## French

Select **French** (`fr`, badge **FR**).

| Mnemonic after the prefix | Letters | Results |
| --- | --- | --- |
| `'` | e | é |
| `g` | e, a, u | è, à, ù |
| `^` | a, e, i, o, u | â, ê, î, ô, û |
| `:` | a, e, i, o, u, y | ä, ë, ï, ö, ü, ÿ |
| `,` | c | ç |
| `&` | o, a | œ, æ |

Try `Bonjour, comment ca va?`, `Je suis etudiant` and
`C'est tres interessant!`. For **où**, type `o`, the prefix, `g`, and `u`.
French retains ordinary apostrophes and can restore the word after a
recognized elision, as in `l'etudiant` → `l'étudiant`. Forms such as **ou**,
**a**, **du**, and **sur** stay as typed. The frequency differences for
**coeur/cœur** and **oeuf/œuf** are small enough to leave the raw forms.
Use the ligature mnemonic to enter **œ** or **æ** directly.

## Spanish

Select **Spanish** (`es`, badge **ES**).

| Mnemonic after the prefix | Letters | Results |
| --- | --- | --- |
| `'` | a, e, i, o, u | á, é, í, ó, ú |
| `:` | u | ü |
| `~` | n | ñ |
| `?` or `!` | none | ¿ or ¡ |

With the alternate tilde prefix, type `~nn` or `~nN` for **ñ** or **Ñ**.
Try `Buenos dias`, `Manana tambien hablo espanol`, `corazon`, and
`pinguino`. The mode leaves **si**, **el**, **tu**, **te**, **mas**, and
**solo** as typed. Use explicit compose for accents that distinguish
meanings. Inverted punctuation appears only when you enter it explicitly.

Addresses, paths, and identifiers stay literal when their identifying
punctuation or digits are typed within the current token. Use Escape or
disable restoration for code and uncommon plain spellings. Existing accented
Unicode text stays intact. Compose uses your current keyboard layout.

## Automatic English + German

Choose **Automatic (English + German)** (`auto-de-en`, badge **DE+EN**).
Try `Ich moechte coffee` or `Die Strasse ist fuer heute offen.` German
spelling and recent word context help preserve English spellings, such as
`gross` and `fuss` in English prose. Use Escape to keep the current word
literal or Ctrl+Alt+Z to undo its latest edit.

## Automatic English + French

Choose **Automatic (English + French)** (`auto-fr-en`, badge **FR+EN**).
Try `Bonjour, comment ca va? I met l'etudiant yesterday.` The mode supports
accents after French elisions with either a straight or curly apostrophe.
It uses recent word context for cognates and retains ambiguous spellings such
as `meme` when the intended word could be `même` or `mème`. The standalone
French mode provides explicit compose. Escape keeps the current Automatic
word literal.

The stable French, Spanish and European Automatic profiles retain `reunion`
as typed because French, Spanish and English spell it differently. For an
immediate command-line argument after a flag such as `-n` or `--pattern`,
the stable European-token profiles preserve the typed spelling.

## Automatic English + Spanish

Choose **Automatic (English + Spanish)** (`auto-es-en`, badge **ES+EN**).
Try `Buenos dias! I will send the report manana. ¿Todo bien?` The profile
restores accents in widely used Spanish words and preserves existing accents
and punctuation. The lexical policy leaves forms such as `si`, `tu` and
`solo` as typed. Forms and vocabulary vary across Spanish-speaking regions.
Use standalone Spanish compose for a specific regional spelling or accent.

## Automatic European

Choose **Automatic (European)** (`auto-european`, badge **EU**) for English,
German, French and Spanish. Try `Ich moechte coffee. Voici l'ecole. Manana we
meet.` The engine considers the enabled spellings together. With weak
context it keeps ambiguous forms such as `resume`, `cafe` and `solo` literal.
Escape restores the original keys and Ctrl+Alt+Z undoes the latest edit.

## Five-language evaluation

The experimental `auto-multilingual` ID can be specified explicitly in an
Fcitx per-application override. The normal picker and tray cycle offer the
stable modes. The experiment uses Vietnamese-first selection and European
fallback. In the fixed evaluation it altered ordinary English words and
missed French restorations. The development log records the results.
