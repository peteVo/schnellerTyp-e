# Automatic typing corpora

These UTF-8 TSV files contain original synthetic typing exercises. Each row
gives the category, typed text and expected result. The runner sends real
core key events through the native composition session and commits using Space.
For recovery cases it presses Escape before Space.

Positive rows require an exact conversion in context. Literal, ambiguous,
disabled and recovery rows require the original text. Stable pairwise modes
must reach 95% positive exact match, 99% literal preservation and complete
preservation in the other three categories.

Development rows are for iterating on language policy. The French evaluation
file was authored independently, then retained verbatim after it exposed
problems. The development log records its first result and the subsequent
rerun.
