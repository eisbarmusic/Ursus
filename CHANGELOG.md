# Ursus build history

[Windows setup](https://github.com/eisbarmusic/Ursus/releases/download/R0.3.0-beta.1/Ursus-R0.3.0-beta.1-Setup.exe) · [Portable ZIP](https://github.com/eisbarmusic/Ursus/releases/download/R0.3.0-beta.1/Ursus-R0.3.0-beta.1-Windows.zip) · [All downloads](https://github.com/eisbarmusic/Ursus/releases/tag/R0.3.0-beta.1)

Each entry describes changes since the preceding successful Windows build on the same branch. Add the newest entry first. Include changes to commands, file compatibility and any testing limitations. Use the build number from Help > About when reporting a problem.

Each Windows archive includes this file and BUILD.txt. The latter identifies the exact revision, links to the previous successful build's source comparison and lists intervening commits, including fixes from failed attempts. A new build number does not designate a public release.

## Tuplet commands and the command index

- Input and Engrave now both accept `TUN` and `TUB`, including `IN` for nested tuplets. The two workspaces share the adjustments. The command index also lists the system continuations and the commands for clearing groups and voice pairs. `SYM` appears in Engrave, where the curve handles are available.

## Voice indications and longer systems

- In Input or Engrave, use `HPT` (Hauptstimme) or `NBN` (Nebenstimme) on one onset or a selected range. A range adds a matching closing bracket. `STE` places a closing bracket alone. Find all three under **Voice indications**.
- Setup accepts more than six bars. The duration budget per staff is 16 whole notes for 1–26 staves and 8 for 27–52. The actual bar count depends on the meters. Plate width still determines what fits legibly.
- Keep a backup for Beta 1. Voice indications, more than six bars or more than eight whole notes require slice format 27. Earlier projects still open. The preview keeps the older format when the contents allow it.

## Preview after 0.3.0 Beta 1

[Spacing comparison](examples/Ursus-Spacing-Comparison.pdf) pairs eight synthetic studies exported by Beta 1 and the pre-Beta 2 preview.

- Setup gains **Staff lines** (0–5) without changing pitch positions (#15). Automatic braces keep one profile across heights (#23). Manual brace variants remain available.
- Free automatic stems extend to the middle line when needed (#26). Beams can pass through thin barlines without forcing longer stems (#22).
- Change clefs gain 0.25 sp before the next note. The pre-barline gap remains 1 sp. Inline clefs use existing rhythmic space when they fit. Accidental stacks get more clearance after barlines under compression (#20).
- Hairpins rotate with their handles, including vertical hairpins (#24). Glissandi and arpeggios repeat the matching SMuFL glyphs. Use **LIN tr** for a trill with an extension. [View the exported examples](examples/Ursus-Wavy-Lines.pdf). The **Trill** pattern also works without a label (#21).
- The text editor has larger accent controls, multiline entry and alignment. Screen and vector output share positions and use kerning pairs supplied by Windows (#11, #16–18). Check your own fonts and zoom levels.
- Projects retain applied House Style changes and a fallback for an unavailable custom style (#19).
- Test on copies. Reduced staves and the new line pattern require slice 26. Explicitly applied styles use book 6 or 7. Earlier builds cannot read these new formats. The context toolbar (#25) remains planned.

## 0.3.0 Beta 1

- Added the Ctrl+J spacing ruler, independent column and voice offsets, and grid-aware edits for notes, text, tape and other graphics.
- Added split chords, multi-voice collision handling, beams across rests and system boundaries, individual dot edits, tape, Hide and Neglect, and property panels.
- Updated the command palette and brace codes. Existing long command spellings remain available.
- Corrected paired-staff stacking, retained graphical adjustments during undo, stabilized label measurements across zoom levels and fixed an export crash after replacing a project.
- Test with copies. Column offsets require slice format 25. The portable C99 components cover spacing and selected commands. The editor still requires Windows. NT4 and physical printer output remain unverified.

## R0.2.1 | Windows update after build 42

- OTT adds lettered and numeric octave lines. Labels are 50% larger than the preview and their baseline sits on the line by default. In Engrave, single-click to move a group and double-click to edit an individual part of an ottava or tuplet.
- Dashed lines fit their gaps to the hooks by default. Alt+Enter offers dashed hooks and an option to keep the exact nominal gap.
- Systemic barlines match single barlines. Accidentals clear displaced chord heads at barlines. House Style > Ties controls stem clearance, initially 0.5 sp.
- Save copies for earlier builds. Ottavas, dashed hooks and opting out of gap fitting need slice format 20. Build 42 cannot open these slices.

## R0.2.1 | Alpha 0.2.1

Press **F1** to search the command index. Replace names in angle brackets with your values. [Command guide](docs/COMMAND_INDEX.md)

Use ordinary note commands to beam, slur and edit grace and cue notes. House Style controls small beam thickness and ledger line dimensions.

**Save a copy first.** Grace beams, grace anchors and extended grace edits can require slice format 19. R0.2.0 cannot open those slices.

- Fixed #7. Slashed grace notes use a fixed 0.12 sp stroke on screen, in print and in vector exports.
- House Style > Staff and plate now offers Ledger protrusion (0.3 sp per side by default) and Ledger thickness (120% of staff-line thickness). Protrusion scales for cue and grace notes and shortens near accidentals. To restore the previous full-size dimensions use 0.4 sp and 100%.
- Existing style files inherit defaults for missing keys. At low zoom, pixel rounding can hide small differences in line weight.

## R0.2.0 | Alpha 0.2.0

Open examples/Spacing-Studies.urs and press F5 to compare eight systems on two pages. Slice 5 tests the four inner triplets and the even sixteenths beneath them. Use RSP after an edit to refit the music. Crowded means clearances have been compressed. Overfull means the protected distances exceed the available width.

House Style > Spacing controls short-note balance, the offset for crossed voices and accidental column sharing. Individual accidental and key-signature edits remain available. Two-note tremolos follow stem tips. Secondary beam ends close against the stems in both beaming styles.

Select a tuplet bracket and press X to flip it and its number. Inner and outer brackets flip independently. Save a copy first. Flipped brackets require slice format 18 and cannot be opened by 0.1.x.

## R0 Update 2 | Alpha 0.1.26

- TR2 reserves 2 sp at each stem. Drag either end in Engrave or use arrows. Shift mirrors X and links Y. Tab switches ends and Home resets one end. Run RSP to refit existing music. Edited endpoints require slice format 17.

### Local update after 95421ee

- Drag tuplet numbers and brackets independently in Engrave, including nested tuplets. Home resets the selected offset. Delete hides it. TUN IN and TUB IN target nested groups.
- BSB breaks shared secondary strokes before the caret. BSB n breaks the innermost n. BSB 0 reconnects.
- TRM and TR2 draw single-note and alternating tremolos with beam thickness and gap. Use adjacent equal unbeamed eighths through halves for TR2.
- Global sp follows the largest active staff. HST adds bracket spacing controls. Layout replaces Assembly, retains ASM and adds LAY, UNT and YOF. Page movement defaults to millimetres.
- Extended notation edits may write slice format 16. Physical placements may write book format 4 or 5. Keep copies for earlier builds. Windows self-tests cover mouse and keyboard edits, persistence, units and vector export. NT4 and UTM remain unverified.

### Local update after 1b880ae

- TUP 5 3 2 and TUP 5 3:2 reserve replaceable rests. Mixed durations, one nested level, and TUP DEL are supported. The older ratio-only workflow is still available.
- Setup includes LBL for staff and group names. Engrave retains offsets when the default center moves. BRK defaults to bracket, BRC chooses brace, and SBK hooks a subgroup to an enclosing bracket.
- Updated the splash artwork, aligned the monospaced build label beside the copyright and raised the startup sound by 4 dB.
- Subbrackets require slice format 14. Duration-first tuplets require format 15. Files without these features retain earlier formats. Tests cover bracket syntax, label offsets, mixed and nested timing, undo, save and reopen, PDF and SVG. Check playback and legacy font substitution on NT 4.0.

### Local changes since Windows build 33

- The optional Startup.wav plays independently from the splash. Set StartupSound=0 under [Audio] in Ursus.ini to disable it.
- Removing an event also removes attached point marks and endpoint curves. Time-based dynamics, score text, hairpins and lines survive. PST B transfers copied marks to staff B at the original ticks.
- MRK previews standalone glyphs by category. UBW and DBW add up and down bows. Palette headings collapse and related menu actions are grouped together.
- The slice format is unchanged. Earlier builds may omit marks between onsets. Tests cover mark deletion and undo, mixed rhythms, saving, SVG output, Assembly coordinates and the picker. Audible playback and NT 4.0 require manual checks.

### Cross-staff prototype since build 31

- Engrave adds XST UP/DOWN/HOME on adjacent equal-size unpaired staves and independent TUN/TUB visibility and nudging. Edited slices use format 13. Earlier formats remain readable. Check complex collisions and beam placement visually.

### Toolbar and palettes since build 29

- Add universal zoom buttons, percentage presets and Fit Page. Assembly has a left slice list and a right command palette. Expose clipboard, labels, spacers and style controls in the editing palettes.
- Add 13 accent buttons for precomposed Latin characters in all rich text editors. Apply the House Style font (Times New Roman by default) to the Rich Edit document and caret, preserving existing formatted text. No format change.

### Build 29

- Add Ctrl+C / Ctrl+V (CPY / PST) for written passages and selected marks, including attached text. Shift-click toggles independent mark selections. Validate paste before changing the draft and undo as a transaction. Omit incomplete spanning marks when copying a passage.
- Add House Style text defaults, direct font/style/size and relative-scale controls, tempo/expression templates and LBL staff or group labels.
- Add undoable SLD, SLU, SLN and SLM slice operations in Assembly. Page breaks and offsets follow slices.
- Introduce page-attached single-line rich text with PTX, PTD and PXC, including whole-page centering and page export. Book format 3 is used only when page objects exist.
- Align staff heads in shared columns, allow individual initial keys/meters, increase to 52 rows (A–AZ) and C0–B9 pitch, and remove the former 12 sp inset cap. New structural features use slice format 12; earlier formats are read with their original fixed array layout.
- Add KBD to diagnose Ctrl shortcuts. UTM's native Mac keyboard and NT4 still need real-machine verification. Multi-staff clipboard ranges, an OS-wide score clipboard, timed staff edges, lyric entry and automatic page headers/footers remain future work.

## R0 alpha 0.1.25 | Incremental test build

- Check flag clearance against following accidentals and retain the engraved horizontal positions when moving to Assembly. Esc stays in Engrave.
- Add SPR for nonprinting spacers and BRC for per-brace glyph selection. Only slices using these features require format 11.
- Sample slurs and ties adaptively and keep fractional path coordinates for curves and braces in PDF, SVG and EPS. Check the visual result on printed proofs.

## R0 alpha 0.1.24 | Assembly hotfix candidate

- Appending a slice keeps manually moved systems at the same page height. Unmoved systems still distribute automatically.
- Opening Assembly resets fully off-page systems to their nominal positions. Ctrl+Z undoes this recovery. Save As keeps the original file intact.
- Added a Windows rendering check for all three systems after a large upward move and an append. Existing project format and shortcuts are unchanged.

## R0 alpha 0.1.23 | Public prerelease

Since [Windows build #12](https://github.com/eisbarmusic/Ursus/actions/runs/50008909819) at 7c2ddd6.

- Moving text left or right no longer changes note or barline positions on RSP.
- Horizontal scrolling accepts both Shift+wheel and native horizontal wheel messages, including small trackpad increments. A horizontal scrollbar appears when the score exceeds the viewport width.
- No project format change since build #12.

## R0 alpha 0.1.23 | Windows build #12 | Release candidate

Since [Windows build #11](https://github.com/eisbarmusic/Ursus/actions/runs/50006534561) at 2b72c48.

- F5 opens Assembly. F11 remains available. Shift+F5 handles system and layout edits. The File menu keeps the Mary sample without an F10 shortcut.
- Ordinary Assembly dimensions share the pale blue of staff extension guides. Selected gaps retain their highlight and overlaps stay red.
- In Engrave, Ctrl+Up/Down nudges a free stem tip, Ctrl+Home resets it and Alt+Enter accepts a numeric Y offset. Flags follow stem tips. Beamed notes follow their beam.
- Slices with stem adjustments use format 10. Earlier files remain readable. Use Save As for a separate copy.
- The Windows distribution is tested again after ZIP extraction. NT 4.0 and VM-specific keyboard handling remain unverified.

## R0 alpha 0.1.23 | Windows build #11 | Assembly dimensions and project saving

Since [Windows build #10](https://github.com/eisbarmusic/Ursus/actions/runs/50005205760) at dfb75e9.

- Assembly displays live dimension lines in sp between systems. They are screen guides only.
- Shift-click or Shift+Left/Right selects a range on one page. D, DST or Distribute spaces the systems inside the range evenly while keeping the endpoints fixed. Placement changes have their own undo history during Assembly.
- Ctrl+S updates the current project. Ctrl+Shift+S opens Save As. The title bar identifies the active file. New drafts prompt on first save.
- No project format change.

## R0 alpha 0.1.23 | Windows build #10 | System-edge selections and curve editing

Since [Windows build #9](https://github.com/eisbarmusic/Ursus/actions/runs/50002070961) at f42bd31.

- Shift+T creates ties. Select a staff edge with Shift-click, Shift+Home or Shift+End, or extend a range past the outer onset with Shift+Left or Shift+Right. Apply Shift+S, Shift+T or FSL. Each slice keeps its own half.
- Added PREV as an alias for 0 and a System continuations submenu under Marks.
- SYM centers both shoulders horizontally. Horizontal and diagonal endpoint edits maintain the shoulders' relative horizontal positions.
- Inline clefs can use up to 0.5 sp of existing space on the left. Tight intervals retain their minimum clearance. Clef-to-note and barline spacing rules are unchanged.
- No file format change.

## R0 alpha 0.1.23 | Windows build #9 | Ledger lines and chord previews

Since [Windows build #8](https://github.com/eisbarmusic/Ursus/actions/runs/50000762049) at 53e9e49.

- Draw each ledger line once. A displaced second nearer the staff no longer widens a line it does not need.
- Shorten the left overhang on the accidental's level to allow 0.1 sp of clearance where possible. The other levels and right edge stay unchanged. Moving the accidental away restores the overhang.
- In Input, keep showing the shadow note and its ledger lines when adding further pitches in chord mode. Committed music stays in front.

## R0 alpha 0.1.23 | Windows build #8 | Nearest onset when switching staves

Since [Windows build #7](https://github.com/eisbarmusic/Ursus/actions/runs/49999598809) at 7d9a7de.

- In Input, Shift+Up and Shift+Down land on the closest note, chord or rest onset in rhythmic time. If two onsets are equally close, the earlier one wins. Empty staves still start at the beginning.
- Beyond the last onset, the caret lands on the last event. Press Right to append after it.

## R0 alpha 0.1.23 | Windows build #7 | Staff symbols

Previous build [49998461388](https://github.com/eisbarmusic/Ursus/actions/runs/49998461388), revision ef6da88.

- In Engrave, select, offset or hide initial, changed and courtesy clefs and signatures. Adjust a key accidental or a time signature row independently.
- Drag using the active grid or use arrows. Alt+Enter opens Properties. Home clears the selected offset. Delete hides the symbol and H toggles visibility. The underlying clef, key and meter remain in effect.
- RSP includes additional horizontal clearance for moved symbols. Undo and redo cover offsets and visibility.
- Slices with these edits use format 9. Keep a separate copy for older builds. Older projects remain readable. Edits belong to the staff and position, with up to 512 edited groups or parts per slice.

## Development build [49998461388](https://github.com/eisbarmusic/Ursus/actions/runs/49998461388) | ef6da88

Since [49994926088](https://github.com/eisbarmusic/Ursus/actions/runs/49994926088) at 07abae2.

- Beam across barlines and clef, key and meter changes. Beam geometry follows staff positions as clefs change.
- In Input, use CLF NEXT BA for a courtesy bass clef or CLF NEXT NONE to clear it. At the end of a complete system, CLF BA also works.
- Shift+Up and Shift+Down retain the rhythmic position when the target staff has an onset there. Otherwise the caret goes to the end of entered music.

## Earlier development history | through 07abae2

These builds still displayed 0.1.22c. This section groups the work since the 0.1.22c baseline at a448773.

- 616ba72 corrected spacing affected by spanning marks and overlapping glyph outlines in vector output.
- fcd8f7b added boundary anchors, courtesy changes, key cancellation and additional clefs, and adjusted time signature digits.
- 0fa8044 through 07abae2 established Windows build and test packaging.

