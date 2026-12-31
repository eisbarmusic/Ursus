# Engraving milestone review

31 December 2026 · [Preview PR #13](https://github.com/eisbarmusic/Ursus/pull/13)

**Recommendation** — use the preview for a 0.3 alpha trial. Keep R0.2.1 as the public release until testers have checked upgrades, real display scaling and older Windows targets. The new engine boundary covers horizontal layout calculations and several commands. The complete editor still requires Win32.

## What changed for engravers

- [Spacing ruler and keyboard reference](COMMAND_INDEX.md#spacing-ruler). The horizontal ruler shows the common rhythmic positions. Lettered tabs expose just the selected time's voice events, including incoming voices. A manual override can deliberately place two objects on top of one another.
- The command palette uses indented text, collapsible groups and highlighted active rows. The original controls still provide keyboard, focus and accessibility names. The header buttons remain.
- Setup accepts `BRK`, `BRC`, `BRC1` through `BRC4` and `SBK` as group types. The brace-size command accepts the same numbered codes. Existing scripts using older spellings or numeric sizes still work.

## Findings and regression coverage

| Priority | Finding | Change and verification |
| --- | --- | --- |
| High | A saved positions pointer could survive clearing a project. An unrelated SVG export then occasionally crashed. | Each render now takes an explicit borrowed snapshot. Standalone export uses no previous snapshot. Exercise layout, clear, new staff groups, staff label and SVG/PDF export in sequence. |
| High | Two heads routed via different members of a staff pair could occupy the same printed staff without stacking a second. Their accidentals could also share a column incorrectly. | Use the physical destination for head, tie, accidental and width decisions. Test the same pitches on coincident and distinct destination staves. |
| Medium | Undoing a position change could refit unrelated offsets. | A position-only history entry preserves frozen clearance. Check both voices, the barline, the adjacent onset and undo/redo. |
| Medium | [Issue #11](https://github.com/eisbarmusic/Ursus/issues/11) reports text moving with zoom. | Measure Unicode runs at a fixed logical resolution and round accumulated advances. Test measurements and right/center anchors from 40% through 320%. Leave the issue open for a Windows 10 comparison with the original fonts. Actual hinting and fallback still depend on the machine. |

## Score and workflow checks

The Windows suite drives the command field, note-duration handler, mouse messages, painting, property edits, undo, file I/O and output. It runs on the build and again on the unpacked ZIP. The unattended suite bypasses human-operated dialogs and physical modifier keys.

- Bach, *Well-Tempered Clavier I*, Prelude in C, BWV 846, bars 1–4. The source is the [1866 Bach-Gesellschaft edition, edited by Franz Kroll](https://ks15.imslp.org/files/imglnks/usimg/9/96/IMSLP02206-BWV0846.pdf#page=3), [IMSLP 02206](https://imslp.org/wiki/Prelude_and_Fugue_in_C_major%2C_BWV_846_%28Bach%2C_Johann_Sebastian%29). Enter two treble voices and one bass voice, group the upper sixteenths in twos and fours, and tie the sustained inner notes. This is a two-system workflow study with different line breaks from the source.
- Four-system keyboard study. Grace groups, triplets, dotted rhythms, sharps, rests inside beams, a routed chord, dynamics, slurs and hairpins. Change pitch and staff gap, switch workspaces mid-edit, reorder and restore slices, reopen the book and export PDF, SVG and EPS. Check shared attacks and retained offsets across nine staff-size combinations and five widths per system.
- Monochrome GDI proofs of the two studies were inspected for overlapping symbols, gaps at barlines, stem attachment, alignment of sustained and moving voices and tie placement. The collision tests also exercise two native voices with an incoming third voice. Only selected cases received visual review.
- Other checks include all 16 rest patterns in four-event groups, five simultaneous voices with 32 stem patterns and five source rotations, nested subdivisions, courtesy signatures, individual signs and dots, tremolos, ottavas, tapes, visibility, overflow and project versions. The capacity test round-trips 52 sources × 6 bars × 16 attacks × 8 heads. It tests storage, not a legible page at that density.

### Selected print proofs

[Open the full proof sheet](ENGRAVING_PROOF.svg). These are actual monochrome samples of the Windows print path, converted to SVG runs for review. The excerpt, keyboard study and dense voice exercises were captured in preview runs [103](https://github.com/eisbarmusic/Ursus/actions/runs/52925762496), [100](https://github.com/eisbarmusic/Ursus/actions/runs/52925031509) and [107](https://github.com/eisbarmusic/Ursus/actions/runs/52926777385), respectively. Use native exports to evaluate the final outlines.

![Four engraved systems with progressively denser voice interactions](ENGRAVING_PROOF.svg)

## Where the engine boundary is now

| Code | Responsibility | Remaining coupling |
| --- | --- | --- |
| [spacing.h](../prototype/spacing.h) | Rhythmic weights, span minima, short runs and spring justification | The host can supply its rounded multiply/divide. Standard C99 is the default. |
| [engraving_core.h](../prototype/engraving_core.h) | Voice constraints, accidental columns, command and offset decoding | The caller supplies physical staff IDs, glyph measurements, normalized commands and work buffers. No Windows SDK, window messages or global score required. |
| [layout.h](../prototype/layout.h), [model.h](../prototype/model.h), [marks.h](../prototype/marks.h) | Build the constraints from the current score, store edits and fit the slice | Global score and preview state, Win32 types, host font metrics and history. |
| [project.h](../prototype/project.h), [assembly.h](../prototype/assembly.h), [output.h](../prototype/output.h) | Packed slices, page placement, print and vector export | Keep the existing reader and version negotiation. Frozen positions belong to their slice. |
| [ursus.c](../prototype/ursus.c), [workspace.h](../prototype/workspace.h), [inspector.h](../prototype/inspector.h), [column_edit.h](../prototype/column_edit.h) | Windows host, UI events, panels and hit testing | Several engraving operations still mutate the global score directly. |

From the repository root, a non-Windows host can run the deterministic checks with a C99 compiler.

```sh
cc -std=c99 -Wall -Wextra -Werror -pedantic tests/engraving_core.c -o engraving-core-test
./engraving-core-test
```

The test covers 10,000 column configurations and 20,000 spring configurations. It checks repeatability, pairwise minimum distance, protected widths, total width and command decoding. This catches numerical regressions. It cannot decide whether the result looks good.

### Next engineering steps

1. Move the remaining score-to-constraint calculations behind a read-only slice description, with host-supplied glyph bounds. Compare automatic positions against the Windows application before switching callers.
2. Make edit operations return changes using stable staff, tick and member identifiers. Route command entry, palette actions and Properties through those same operations. Keep the file codec separate from in-memory structs.
3. Introduce a backend-independent list of glyphs, paths, labels and hit regions. Compare one such list in screen, PDF and a second host before changing print behavior.
4. Keep an older-version corpus, reopen edited files and check both the visible music and minimum version written. A column override uses slice 25 only when present. It shares the existing limit of 512 staff and column overrides per slice.

## Pull requests and remaining checks

The heads of [#9](https://github.com/eisbarmusic/Ursus/pull/9) and [#10](https://github.com/eisbarmusic/Ursus/pull/10) are ancestors of this preview. Review [#13](https://github.com/eisbarmusic/Ursus/pull/13) as the combined change. Its original description refers to build 61. The staff list is now in Setup. At review time, the changes exclusive to main were the homepage and preview-link workflow. Retain those when integrating. Check the active preview link after integration.

Before beta, check mouse capture and keyboard focus on real hardware, narrow displays and high DPI, the reporter's fonts for #11, printer output and NT4 in the target VM. Verify dense manual overrides after changes to rhythmic content at the same tick. Review marks and accidental stacks across three or more incoming voices by eye.

## Design references

- Steinberg's documentation distinguishes the [rhythmic position](https://www.steinberg.help/r/dorico-pro/6.2/en/dorico/topics/engrave_mode/engrave_mode_note_spacing_individual_rhythmic_positions_t.html) from [individual events](https://www.steinberg.help/r/dorico-pro/6.2/en/dorico/topics/engrave_mode/engrave_mode_note_spacing_individual_notes_independent_of_rhythmic_position_t.html). Ursus exposes these through a ruler, source letters, numeric properties and ordinary mouse drags.
- [Kai Renz, Algorithms and Data Structures for a Music Notation System Based on GUIDO Music Notation](https://guido.grame.fr/papers/kai_renz_diss.pdf#page=107) discusses unequal spacing in simultaneous voices. Preserve independent regular subdivisions between shared attacks and avoid imposing one voice's shortest durations on all others.
- [LilyPond's horizontal spacing reference](https://lilypond.org/doc/v2.25/Documentation/notation.pdf#page=708) and [Steinberg's voice column index](https://www.steinberg.help/r/dorico-se/6.2/en/dorico/topics/notation_reference/notation_reference_voices/notation_reference_voices_voice_column_index_r.html) informed the review of collision clearance, voice ordering and manual control.
