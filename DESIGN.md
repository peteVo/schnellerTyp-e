---
name: schnellerTyp-e Retro Workstation
description: A restrained late-1990s desktop publishing and workstation utility; tactile, readable and practical.
version: 0.7-proposal
theme: system-light-dark
---

# Creative direction — Retro Workstation

A multilingual writing instrument, not a futuristic AI dashboard. Inspired by classic desktop publishing, dictionary/reference utilities, workstation control panels and physical stationery. The character is warm paper, deep ink-blue, muted sage, brass state indicators and crisp beveled controls. The dark variant evokes a well-lit late-night editorial workstation, not a black terminal. Retain native window chrome, real keyboard navigation, genuine editing, offline privacy and compact utility focus. No imitation of a specific proprietary OS, no copied logos, no CRT scanlines, neon glow, glass cards, gradients everywhere, oversized hero titles, decorative graphs, fake terminal prompts or fake menus. Retro is deliberate structure and tactile hierarchy, not low-resolution text.

Historical monochrome terminal design: docs/history/DESIGN-terminal-0.3.1.md. This file supersedes it for new work. Update .impeccable/design.json if present to align with actual design after implementation; do not use a conflicting old design brief. All values below are proposed targets; verify contrast in actual render and adjust semantic pairs if needed.

## Semantic palette

| Token | Retro Light | Retro Dark | Purpose |
| --- | --- | --- | --- |
| canvas | #E5DECA | #242923 | window/workbench background |
| panel | #F7F1DF | #30362E | primary panel |
| field | #FFFAF0 | #1C251F | inset editable input |
| output | #E4E9D8 | #26392F | composed result |
| raised | #D6CEBA | #3C463B | toolbar/button |
| ink | #34382F | #F0EAD7 | primary text |
| secondary | #57584B | #D0CCB8 | supporting text |
| muted | #5C5647 | #B9B7A7 | secondary metadata |
| select | #233E52 | #A8C6D5 | selection/action |
| onSelect | #FFF5DF | #182A32 | text on selection |
| border | #79715D | #909580 | control outline |
| bevelHighlight | #FFF8E8 | #697363 | raised upper/left edge |
| bevelShadow | #8D8571 | #111710 | lower/right edge |
| success | #365B3A | #B0D5A1 | active, verified |
| warning | #785019 | #E7BD72 | warning, paused, pending |
| error | #952F29 | #F1AAA2 | actual failure |
| focus | #245D91 | #C6E2F0 | 2px focus ring |

Do not communicate mode/status only by color: use text and icon with accessible name. Status color reserved for state; ordinary buttons use raised/ink selection. Measure contrast normal >=4.5:1, large >=3:1, control outlines/focus >=3:1. Bevel decorative edges may be lower contrast only if real border remains discernible. High contrast/system accessibility overrides respected. No bitmap texture behind text; optional subtle 1px separator patterns only if they do not impair readability. Theme choice System / Retro Light / Retro Dark, existing settings untouched except a new optional presentation preference; System default follows effective palette. Store stable semantic keys, avoid raw colors spread across QML/Widgets. Update theme on runtime appearance change if supported.

## Typography and icons
Body: platform native readable sans (Windows Segoe UI or installed equivalent; Linux system sans). Titles: compact semibold system sans or optional locally installed retro-friendly family with fallback, no required font download. Monospace only for raw/composed preview, version, keyboard chords, technical diagnostics (Consolas on Windows, system fixed font on Linux/macOS); choose fallback that supports Unicode Vietnamese tone/diacritics, French ligatures and Spanish marks. Do not bundle proprietary fonts. Use full glyph rendering and native shaping; don't fake pixel text. 22–24 logical px product title, 17–19 page title, 14–15 main labels/body, 12–13 metadata, 15–16 preview; scale with platform font/DPI and avoid tiny all-caps paragraphs. Sentence case for actions, short uppercase section labels only where readable. Use original small line icons with stable semantics, clean pixel alignment at 16/20/24/32 px, accessible names. No decorative icon soup, no gratuitous flags as language identifiers; language codes plus names.

## Window structure
Native titlebar and system resize/min/max/close; avoid custom titlebar. Default 920×720 logical px (validate 820×740 legacy size), minimum 640×560, support 100/125/150/200% scaling. At wide widths use 156–180 logical px navigation rail and flexible content; at minimum switch to compact accessible tabs or single-column section picker. No clipped controls or horizontal scroll for ordinary text. Layout is dense but calm: 4/8/12/16/24 px spacing, 12–16 panel padding, 28–36 normal control height scaling with font, no tiny hit targets. Square or 2px corners, 1px border + restrained 1px top/left highlight and bottom/right shadow; inset fields reverse bevel, focus ring independently visible. Use shallow geometry rather than blurred drop shadows. Keep consistent status footer and page title; content scrolls with focused control into view.

Example (concept only, implement real functional controls):
```text
+--------------------------------------------------------------+
| [native title bar] schnellerTyp-e — Workstation              |
| [Active / Pause] [Actual profile: VI + EN v] [Help]           |
+----------------+---------------------------------------------+
| Typing         | TYPING LABORATORY                           |
| Languages      | Raw keys             Composed text          |
| Preferences    | +------------------+ +--------------------+ |
| Applications   | | hoom nay ...     | | hôm nay ...        | |
| Diagnostics    | +------------------+ +--------------------+ |
| About          | [Load sample] [Clear] [Copy result]         |
|                | [Mode help / key reference]                 |
+----------------+---------------------------------------------+
| Ready · Offline engine · Windows hook               v0.7.x  |
+--------------------------------------------------------------+
```
Only implement toolbar/menu commands that work. If an actual menu bar is useful, use native/menu semantics and real commands (e.g. Quit, Help) rather than decorative File/Edit labels. On Fcitx, reflect actual input source and service rather than Windows hook. Maintain platform capabilities separately.

## Page specifications
**Typing**: primary task is select profile and test raw keys/result. Active state distinct from preview; two panes wide, stacked narrow; preview result read-only with selection. Raw input real Qt text editor and engine replay, clearly labeled as local. Buttons for actual sample/reset/copy, literal/undo guidance; show empty/error states. No sample auto-overwrites unsaved text without confirmation. Don't double-transform practice by live capture. Small status rail explains current policy and adapter. Use same preview behavior for QML and Widgets.

**Languages**: searchable grouped list (Individual, Automatic, experimental explicit opt-in/custom as supported); language name, codes, concise capability, examples, selected/active markers. Details show relevant Telex/VNI/German/French/Spanish compose and ambiguity behavior, links to preference controls. Preserve stable IDs and default. Selection visible via text/icon and color; keyboard selection and activation tested. No giant cards or many flag emoji.

**Preferences**: compact property sheets with section heading, descriptive label, value control and help. Scoped options, restore accents, compose prefix, personal literal editor, shortcuts, appearance. Use checkable switches/checkboxes with actual boolean, apply/cancel for multi-row edits, error/dirty indicator, reset scoped and confirmed. Keyboard/chord text styled as simple keycaps. Disabled state explains why. Keep setting controls accessible, do not fake a remapping feature.

**Applications**: native exact-client rules on Linux, only reliable supported per-app behavior on Windows; use real table/list with name, policy, effective state, add/edit/remove and apply/revert. Empty state explains how to add. If unsupported, explain without fake enabled controls. No app usage history, titles, file names or background surveillance. Confirm invalid/conflicting rows and show verified write result.

**Diagnostics / Setup**: actual adapter readiness, source/service, dependencies and build, actionable next steps, privacy-safe report export. Separate status from actions; warning panels only meaningful. Fcitx repair is explicit with backup and restore, Windows no auto elevation/install. Show error messages plainly, don't bury failure in colors. Diagnostics never expose raw text or personal words. **About**: concise version, build/source, licenses, privacy, shortcuts/docs and release link. Native window title/launcher/tray identity consistent.

## Component and state contract
Buttons have default, hover, pressed, disabled, keyboard focus, checked/selected, busy/error where applicable. Pressed bevel flips; selected uses ink-blue, not success color. Text input inset background, selection contrast, actual cursor and focus ring, disabled/readonly distinguishable. Tabs and rail keep arrow/Tab behavior appropriate to standard controls; status icons have labels. Language badges short stable codes with enough room (VI+EN etc.), no glyph clipping at tray sizes. Dialogs keep native modality/focus; Escape cancels dialog unless current composition needs literal action; confirm destructive changes. Standard native scrollbars/menus where possible. Avoid custom widgets without accessibility. Tooltips supplement, not replace visible labels. Reduced motion default; transitions optional 80–120ms only when helpful, no looping animations.

## Implementation and visual review
Map Theme.qml and Widgets SetupWindow to semantic tokens; share manifest/helper/test rather than independent inconsistent hex palettes. Refactor large Main.qml into pages and small controls with accessible names/object names; keep data/state in C++ controllers and actual source-of-truth Fcitx D-Bus. Maintain feature capability differences explicitly. No new UI framework. Use real app screenshots via capture-disabled isolated tests and visual inspection per docs/RETRO-ACCEPTANCE.md. Verify light/dark, DPI, min size, Unicode, focus, error and empty states, tray. No mockups as evidence, no private data screenshots. Keep docs current with implementation.

## R02 runtime baseline and implementation map (2026-12-11)

The actual Windows Qt 6.11.2/MinGW app was rendered with `--no-hook --no-tray --smoke-test` in a private INI profile and software-backed offscreen window, light/dark at 820×740 and 640×560. Local window-only screenshots: `build-retro-mingw/smoke-{light,dark}/{typing,preferences,setup}-{normal,minimum}.png`. Both reports passed 58/58 synthetic checks. These are runtime renderings, not native-GPU/physical-DPI/assistive-tech evidence. Viewed screenshots show genuine raw→composed engine text, but the current Consolas monochrome terminal style obscures hierarchy; three equal tabs, double frame and a 640px maximum content column waste space at wide sizes, raw/result always stack, and at minimum Preferences requires scrolling to find the other language settings. The footer wrongly promises a tray under `--no-tray`. `.impeccable/design.json` still describes a terminal and must be updated. System-installed Windows fonts in offscreen Qt covered the tested Vietnamese/European glyphs; test real application fonts and scaling separately.

| Existing behavior | New location | Truth boundary |
| --- | --- | --- |
| Mode ComboBox, `App.languages`, cycle, native saved mode | Header active profile + Languages grouped list; preview selection distinct | Actual hook/Fcitx status is separate from saved mode |
| Raw TextArea, `App.previewTyping`, sample, output TextArea | Typing laboratory raw/result panes, sample, clear/copy, recovery help | Practice is local; capture must not transform the practice field |
| Telex/VNI, German options, standalone FR/ES restore/compose | Preferences language cards, linked from Languages | Keep all engine group IDs, defaults and native config names |
| Modifier cycle and staged personal literal words | Preferences Shortcuts and Personal literals | No fake remapping, save feedback must reflect persistence |
| Windows permission/setup, folder/reload, Quit; Linux source, settings, backup repair | Diagnostics, About; Linux native Setup retains source and repair | No fake Windows app override or Linux controls in Qt hook app |
| Fcitx Applications table, `SettingsClient` | Linux Applications; Windows only if safe foreground identity implemented | No titles or background app history |

```
>=820 logical px: native chrome
  [ST · Workstation] [actual service] [selected mode ▼] [Pause/Resume]
  ┌─────────────────┬───────────────────────────────────────────────┐
  │ Typing          │ page title + context                          │
  │ Languages       │ workbench (Typing: raw/result side by side)   │
  │ Preferences     │ scrollable detail                              │
  │ Applications    │                                               │
  │ Diagnostics     │                                               │
  │ About           │                                               │
  └─────────────────┴───────────────────────────────────────────────┘
  [actual service · saved mode/override · offline · platform · version]
<820 logical px: compact accessible section picker, stacked Typing panes,
single-column scrolling; footer wraps or ellipsizes only real status.
```

Use system UI sans (Segoe UI on Windows where installed), native font fallback for Vietnamese/European glyphs, fixed-width only for raw/result and keyboard chords. No new bundled font. Palette: System follows OS, Retro Light and Retro Dark are optional independent presentation settings; warning/success/error are service states, not selected profile colors. Maintain native chrome, 4/8/12/16/24 spacing, restrained 1px bevel and visible keyboard focus. Test system appearance and high-contrast separately; no motion required. Widgets and QML should share one semantic color contract while retaining their platform-specific controls and sources of truth.

The System colors option follows the current Qt application palette for high contrast and custom accessibility colors. On the Widgets surface it also restores the platform style. This preference is independent of Apply preferences and does not change the Fcitx configuration.

The Workbench page buttons expose a named tab list. Arrow keys move among the tabs using the current rail or grid layout. Home and End focus and select the first or last page. Overflowing pages show a scrollbar before scrolling starts. The Qt scrollbar retains its normal pointer interaction and the page continues to reveal focused controls during keyboard navigation.

| Surface inventory | Placement and implementation |
| --- | --- |
| Qt Quick mode, practice example and raw/result editors | Typing keeps the real C++ replay. Languages will provide discovery and use the same validated profile IDs. |
| Qt Quick Vietnamese method, Modern tone, Spelling check and Restore invalid words | Preferences / Vietnamese, including the scope used by Automatic modes. |
| Qt Quick German umlauts, sharp S, capital sharp S, exceptions, repeated-key undo | Preferences / German. Keep the existing behavior and defaults. |
| Qt Quick French and Spanish restoration and compose prefix | Preferences / French and Spanish. Native Widgets keeps both standalone panels. |
| Qt Quick literal draft, cycle chord and appearance | Preferences. Preserve staged literal editing and expose only supported cycle chords. Apply appearance immediately. |
| Qt Quick permission status/retry/settings, config folder and rule reload | Diagnostics. Use actual adapter state and keep OS settings links conditional. |
| Tray opening, enablement, mode change, config folder, rule reload and quit | Keep the native tray actions and their C++ ownership. The footer describes what closing does. |
| Widgets enablement, Add source and Switch source | Keep in the shell where the effective Fcitx source and switch/add context are visible. |
| Widgets mode, raw/result, sample and existing shortcuts | Typing. Retain the native preferences source and shared C++ preview. |
| Widgets preferences Apply and Reset draft, per-app table and last app action | Keep native preferences and application routes, including dirty and write-readback behavior. |
| Widgets setup status, checks, local report and backup repair | Keep in Status & Setup. Preserve native service checks and explicit repair. |

Qt Quick now uses actual Qt Controls for the beveled actions, text editors, switches and combos. The legacy component module also contained unused mouse-driven button, toggle, choice, status, badge and card templates. The workbench controls use the new semantic palette on the actual settings pages. Native Engine and Fcitx SettingsClient continue to own typing and confirmed settings operations respectively.
