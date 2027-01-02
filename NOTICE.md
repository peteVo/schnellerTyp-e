# Notices

## schnellerTyp-e

Copyright the schnellerTyp-e authors. Released under the MIT licence
(SPDX-License-Identifier: MIT), as recorded in the header of every source file.

## Relationship to UniKey

UniKey (<http://unikey.org>), copyright 1998–2005 Phạm Kim Long, is licensed
under the GNU General Public License version 2.

UniKey 3.62's source was consulted as a **behavioural specification** while
writing this program: what a Vietnamese typist expects a given Telex or VNI
keystroke sequence to produce. No source code, no data tables and no derived
work from UniKey are present in this repository.

Specifically:

- the Unicode composition tables in `src/core/vietnamese/VnTables.cpp` were
  generated from Unicode NFC normalisation of base letters plus combining
  marks, not copied from UniKey's `vnconv` tables;
- the syllable model (onset / nucleus / coda), the tone-placement rules and the
  spelling check were written from Vietnamese orthography;
- the engine's design — keep the raw keystrokes, re-derive the syllable after
  every key, emit the difference — is unrelated to UniKey's packed bit-field
  state machine in `keyhook/vietkey.cpp`.

schnellerTyp-e is therefore not a derivative work of UniKey and is not subject
to the GPL. It also shares no code with UniKey's Win32 hook or its RtfIO
component.

## Third-party dependencies

Frequency tables in `src/core/auto/FrequencyData.inc` and
`src/core/accent/FrequencyData.inc` are modified, filtered subsets of wordfreq
3.1.1 data by Robyn Speer, licensed under CC BY-SA 4.0. The legacy subsets
contain 30,000 English, 40,000 German and 10,403 Vietnamese entries. The accent
tables contain 34,750 French and 33,612 Spanish rows grouped by ASCII spelling.
The upstream attribution, source-specific conditions and accent table
generation details are in [NOTICE-wordfreq.md](src/core/auto/data/NOTICE-wordfreq.md).
The full CC BY-SA 4.0 license is beside it. The license of independently written
application code is MIT.

Automatic-mode German sharp-S candidate validation uses a filtered word list
from [enz/german-wordlist](https://github.com/enz/german-wordlist), licensed
under CC0 1.0. The source commit, hash, scope and limitations are documented in
src/core/auto/data/NOTICE-german-spelling.md. It is used for presence checks and
does not change the MIT license of independently written application code.

The optional Linux addon dynamically uses Fcitx 5 (LGPL-2.1-or-later). The
optional macOS input source uses Apple's InputMethodKit/AppKit frameworks.

The opt-in Linux desktop test keyboard uses the MIT-licensed
`virtual-keyboard-unstable-v1.xml` protocol from swaywm/wlroots. Its original
copyright and license notice are retained in `tests/virtual-keyboard-unstable-v1.xml`.
The protocol and scratch test programs are not installed by the Fcitx package.

| Component | Licence | Linked how |
|---|---|---|
| Qt 6 (Core, Gui, Qml, Quick, QuickControls2, Widgets) | LGPL-3.0 or commercial | dynamically |
| libuiohook | LGPL-3.0 | dynamically |
| libX11, libXtst (Linux only) | MIT | dynamically |

The MinGW Windows archive also carries the GCC runtime and winpthreads DLLs
from the selected kit. Their notices and source links are included with the
DLLs. [GCC runtime license](https://gcc.gnu.org/onlinedocs/gcc-13.3.0/libstdc%2B%2B/manual/manual/license.html)
[MinGW-w64 source](https://www.mingw-w64.org/source/)

Both Qt and libuiohook are LGPL. Link them dynamically — which is what the
CMake configuration does — and ship the means to relink, or hold a commercial
Qt licence. A statically linked build has obligations you should read up on
before distributing it.
