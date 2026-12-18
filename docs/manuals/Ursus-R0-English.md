# Ursus R0 reference manual

R0.2.0  /  Alpha 0.2.0  /  See BUILD.txt for the exact build

## R0.2.0 testing notes

Open examples/Spacing-Studies.urs and press F5 to compare eight systems on two pages. Slice 5 tests the four inner triplets and the even sixteenths beneath them. Use RSP after an edit to refit the music. Crowded means clearances have been compressed. Overfull means the protected distances exceed the available width.

House Style > Spacing controls short-note balance, the offset for crossed voices and accidental column sharing. Individual accidental and key-signature edits remain available. Two-note tremolos follow stem tips. Secondary beam ends close against the stems in both beaming styles.

Select a tuplet bracket and press X to flip it and its number. Inner and outer brackets flip independently. Save a copy first. Flipped brackets require slice format 18 and cannot be opened by 0.1.x.

## Task index

- [2 Projects and workspaces](#2-projects-and-workspaces) — Open, save or switch slices. Use the command strip and history.

- [3 Page and staff layout](#3-page-and-staff-layout) — Set page and staff sizes, choose a brace glyph and connect barlines.

- [4 Clefs, keys and meters](#4-clefs-keys-and-meters) — Change a signature, hide it or add a courtesy change.

- [5 Notes, chords and rests](#5-notes-chords-and-rests) — Choose pitch and duration, add dots, repeat chords or repair gaps.

- [6 Voices, tuplets and small notes](#6-voices-tuplets-and-small-notes) — Pair two voices, enter tuplets, add grace notes or resize cues.

- [7 Selections, beams and stems](#7-selections-beams-and-stems) — Select or repeat a passage, remove a beam, flip or adjust a stem.

- [8 Spacing and graphical offsets](#8-spacing-and-graphical-offsets) — Add a spacer, respace music, move accidentals or signatures and set the grid.

- [9 Slurs, ties and system edges](#9-slurs-ties-and-system-edges) — Create a curve, continue it on another slice or center its shoulders.

- [10 Marks, dynamics and text](#10-marks-dynamics-and-text) — Apply articulations, draw hairpins and lines, format or align labels.

- [11 Layout and page breaks](#11-layout-and-page-breaks) — Measure gaps, distribute systems, recover off-page slices and set page breaks.

- [12 House style, output and troubleshooting](#12-house-style-output-and-troubleshooting) — Manage fonts and styles, print a slice, export a page or diagnose a problem.

- [13 Command index](#13-command-index) — Find the reference page for a command code.

## 2 Projects and workspaces

A slice is one system of music. Setup defines the staves and bars, Input records the music, Engrave adjusts its appearance, and Layout places slices on pages. One staff space (sp) is the distance between adjacent staff lines.
Global sp follows the largest staff space in the slice. Each staff retains its own space for notation. `RAS A DEFAULT` restores the style default. In HST, Brackets controls overlap, outward clearance, layer spacing, subbracket gap and brace gap.

### Beam breaks, tremolos and tuplet editing

- In Input or Engrave, put the caret on the first note of a new subgroup. `BSB` breaks every shared secondary stroke immediately before that note. `BSB 1` breaks only the innermost shared stroke. `BSB 0` reconnects. The primary beam stays intact.
- `TRM 3` adds three tremolo strokes to a note or chord. `TR2 3` uses the caret note and its next neighbour, or select both. Use equal adjacent unbeamed eighths, quarters or halves. Each displays their combined value. Metrical time is unchanged. Both commands accept 1–4 strokes, default 3, or 0 to remove. Thickness and gap follow the beam settings.
- Run RSP after adding TR2 in Engrave. Spacing reserves room for 2 sp of clearance from each stem. Click either end of the stroke group to reveal handles. Drag or nudge with arrows. Shift mirrors horizontal changes and moves both ends together vertically. Tab switches ends, Home resets the selected end, Delete removes the tremolo. In severely crowded systems or after manual note shifts, widen the pair and respace if necessary. Edited ends use slice format 17.
- In Engrave, click a tuplet number or bracket and drag or use arrows. Tab switches parts. Home resets placement, H toggles visibility, Delete hides and Esc deselects. Select a nested member and use `TUN IN SHOW` or `TUB IN SHOW` to restore its number or bracket. Omit IN for the outer group.
- F5 opens Layout. `UNT mm` chooses millimetres (default). Other units are cm, in, pt and pc. Explicit suffixes override the current unit. `YOF -2mm` places the selected slice 2 mm above its nominal position.

### Switch workspaces

Use the right end of the toolbar in any workspace to zoom with − or +. Click the percentage to choose a preset or Fit Page. In Layout the slice list is on the left. The right palette groups sequence, placement, page text and output commands. F8 toggles the palette.

- `F2 · SET` — Setup defines the system, signatures and page.

- `F3 · INP` — Input edits the rhythmic draft, with paired voices on separate rows.

- `Esc` — In Engrave, cancel the current drag or selection and stay in Engrave. Press `F3` or enter `INP` to return to Input.

- `F4 · ENG` — Engrave aligns the music, merges paired rows and enables graphical adjustments.

- `F5 · LAY / ASM` — Layout places slices on pages. F11 also works.

- `F1` / `F8` / `F12` — Open help, toggle the palette or show command history. HIS also opens history.

### Run commands

Press / from the score. Type a command in the upper row and press Enter. Read the status below it. Use Up or Down to recall previous commands. Esc cancels a prompt or returns focus to the score.

Enter one command per line. In Setup, supply arguments together or enter a command such as SYS alone and answer the prompts. Finish any active prompt before changing workspace.

### Manage .urs files

- `Ctrl+N` / `Ctrl+O` — Start a new project or open a file. Finish Setup before saving.

- `Ctrl+S` — Save to the current file. An untitled project prompts for a name. Check the title bar.

- `Ctrl+Shift+S` — Save As. Subsequent saves update the new copy. R0 has no autosave.

- `Ctrl+Z` / `Ctrl+Shift+Z` — Undo or redo. Save before switching slices because the undo history is cleared.

### Manage slices

- `NXT` — Append a slice based on the preceding system. Check the inherited settings and confirm with INP.

- `SLC` / `SLC 2` — Open the slice list or go directly to slice 2.

- `PRE` / `NXS` — Previous or next slice. Ctrl+PgUp and Ctrl+PgDn are equivalent.

[Task index](#task-index)

## 3 Page and staff layout

Use Setup (F2). Page dimensions and margins use millimetres. System offsets use sp. Page margins and system insets are cumulative.

### Define the page

- `PAG A4` / `PAG 210 297` — Paper preset or width and height in mm. PAG opens the dialog.

- `MGN 18 20 18 20` — Page margins in mm, left, top, right, bottom.

- `PLT 82.5` / `TOP 8` — Plate width and first staff inset in sp. TOP AUTO resets.

### Define the system

- `SYS 2 10 0` — Two staves, 10 sp of left indent and no extra right indent. The order is staff count, left, right. A system supports 1–52 rows. After Z use AA, AB, through AZ. SYS and EDGE have no former 12 sp cap; the remaining staff span must be positive.

- `BAR 2` — Set the number of bars in this slice, from 1 to 6. Staff letters run from A at the top. Bar numbers restart at 1 in every slice.

- `GAP 12` / `GAP A 8` — All staff gaps or only the gap below A. GAP A AUTO resets.

- `EDGE ALL 2 0` / `EDGE B 3 4` — Left/right system insets or extra insets on B.

- `RAS ALL 3` / `RAS B 1.375mm` — Rastral number or physical size of one staff space.

Rastral sizes 0 through 8 correspond to 2.300, 1.975, 1.850, 1.750, 1.625, 1.500, 1.375, 1.200 and 0.925 mm per sp. For a custom size, include mm with no intervening space.

### Group staves and join barlines

- `BRK A B` — Regular bracket. Use `BRK A B BRC` for a brace. To add a subgroup to an existing bracket from A to D, enter `BRK B C SBK`. The hooks connect to the most recently added enclosing regular bracket. In prompted entry, press Enter for the regular type. The older BRACE and BRACKET names still work. Repeat to layer groups. BRK POP removes the last group. BRK NONE clears them.

- `BRK A B BRACE2` — Create a brace using the regular glyph. Choose `BRACE1` for small, `BRACE2` for regular, `BRACE3` for large or `BRACE4` for largest. Plain `BRACE` chooses by span.

- `BRC A B 3` — Change the most recently added brace spanning A through B to the large glyph. In Setup or Engrave layout (Shift+F5), use 1–4 or `BRC A B AUTO` to restore automatic sizing. Confirm layout edits with `DONE`. Fonts without the four alternatives use their standard brace.

- `SBL` / `BLC A B` — SBL toggles the initial system barline. BLC connects ordinary barlines across A and B. BLC ALL joins all rows. BLC NONE separates them.

- `BLN *2 DOUBLE` — Double barline after bar 2 on every staff. Use A2 for A only, 0 for the start, LAST for the end. Types are SINGLE, DOUBLE, FINAL, START, END and BOTH.

[Task index](#task-index)

## 4 Clefs, keys and meters

### Initial signatures in Setup

- `CLF TR BA` — Supply one clef per staff, top to bottom. TR treble, BA bass, AL alto, TE tenor, PE percussion. The percussion middle line uses C4 for pitch entry.

- `KSG -2` — Two flats. Use positive values for sharps, negative for flats and 0 for no accidentals. Range is −7 to 7.

- `TSG 4/4` / `TSG COMMON` — Use a numeric meter or the common-time symbol. Beat addresses count the denominator unit, including in compound meters.

### Change a signature within the slice

`KSC A1 -1` and `TSC AA1 3/4` set a staff-specific initial key or meter. KSG and TSG reset those overrides for the corresponding signature type. Staff-head clefs and first key accidentals share left-aligned columns, with centered meters across rastral sizes.

- `KSC A2 -2` — In Setup, change the key at the start of bar 2 on A. Use \*2 for all staves. KSC \*2 0 cancels the preceding key. KSC \*2 NONE removes the change.

- `TSC *2 3/4` — Change bar 2 onward to 3/4 on every staff. TSC \*2 NONE removes the change.

- `VIS *1 TIME HIDE` — Choose TIME or KEY. SHOW displays the signature. HIDE hides it and releases its space. KEEP hides it but retains the space.

- `CLF BA` / `CLF NONE` — In Input, place a small clef at the caret or remove it. At a bar boundary the clef appears before the barline, with a 1 sp gap.

### Show the next system’s signatures

- `CLF NEXT BA` — In Input, add a courtesy clef from any position. CLF BA also works at the end of a full system. CLF NEXT NONE clears it.

- `CLC ANEXT TE` — In Setup, put a tenor clef on staff A before the final barline. Use \*NEXT to address all staves.

- `KSC *NEXT 0` / `TSC *NEXT 3/4` — Courtesy key and time signatures occupy a separate strip after the final barline. NEXT means bar n+1 and adds no time. Check the next slice separately if it already exists.

[Task index](#task-index)

## 5 Notes, chords and rests

In Input (F3), give the score keyboard focus. A plus sign joins simultaneous keys. Spaces between keystrokes indicate successive presses.

### Move the caret and set pitch

Pitch entry allows C0 through B9.

A–G selects the nearest occurrence of that letter. Up and Down move by one staff step. Use [ and ] for octaves. A number commits the pitch and advances the caret unless chord mode is active. Each higher number doubles the duration.

In Input, Shift+Up or Shift+Down moves to the nearest note, chord or rest onset on the adjacent staff. If two onsets are equally close, the caret moves to the earlier one. On an empty staff the caret starts at beat 1.

- `1 · 2 · 3 · 4` — 1/128, 1/64, 1/32 and 1/16 notes, respectively.

- `5 · 6 · 7 · 8` — Eighth, quarter, half and whole notes, respectively.

Press = for sharp, - for flat or 0 for natural before the duration. Repeat = or - quickly for a double accidental. Type dots immediately after entry. For example, = C 6 . . makes a double-dotted C-sharp quarter note.

Up to four dots are available. For multiple dots, repeat the period within the system double-click interval.

### Enter several notes at one onset

- `Tab` / `CHD` — Hold the caret at this onset. Enter pitches with duration keys. Enter reuses the chord duration. All chord members share the most recent duration. Tab again exits and advances. The preview shows ledger lines for additional pitches.

- `Shift+R` — Repeat the previous event at the caret and advance.

### Rests and gaps

- `R 6` / `HR` — Press R then a duration for a rest. R 6 is a quarter rest. Run HR before a duration for a hidden rest. H toggles visibility on a selected rest.

- `MBR` — In an empty bar, insert a centered whole-bar rest for the full meter, even outside 4/4.

Left and Right move between onsets and gaps. Delete clears the current event. Backspace normally removes the preceding event. At a signature change, it first removes a small clef, removes the key change or hides the meter while keeping its timing.

A red gap retains its duration. Two eighth notes can fill a missing quarter. Longer values cannot overwrite the next event. Shift+Delete removes the pointed chord member if another remains. Ctrl+Z undoes an edit and Ctrl+Shift+Z restores it.

- `Ctrl+Backspace` — Also removes just the indicated chord member when another note remains. Ctrl+Up/Down changes the chosen pitch in Input.

[Task index](#task-index)

## 6 Voices, tuplets and small notes

### Put two voices on one staff

In Setup, VOI A B pairs adjacent rows. Enter both parts separately, switching with Shift+Up or Shift+Down. F4 merges them with opposite stem directions. F3 separates them for editing. HR followed by a duration enters a hidden rest.

- `VOI A OFF` / `VOI NONE` — Unpair the rows starting at A, or clear all pairs. Pairing changes the display in Engrave and Layout. Each row keeps its own events.

In Engrave, the upper or lower half of the blue highlight identifies the active voice. Select a rest and press Up or Down to move it by half a staff space. H hides or shows it. A hidden rest still occupies time.

### Fit equal notes into a different duration

-  `TUP 5 3 2` or `TUP 5 3:2` — Create three eighth rests in one quarter. The first number uses the regular duration keys 1–8. The ratio uses single digits. The group must fit in the current bar. The caret stays at the start.
- Enter pitches and durations normally. A quarter (6) followed by an eighth (5) fills this triplet. Shorter durations leave rests. Right skips a rest. R and a duration commits a rest. Delete restores a replaceable rest.
- At a remaining eighth rest enter `TUP 4 3 2` for a nested sixteenth triplet. One nested level is supported. TUN and TUB adjust the outer group. `TUP DEL` removes the innermost unused group at the caret. Use Ctrl+Z to undo.
- `TUP 3:2` — Legacy equal durations. Run before the first note. Enter three equal written durations in the time normally taken by two. For an eighth-note triplet, use 5 for each note. Finish the group before moving away.

- `TUP 5:4` / `TUP OFF` — The first number is the count to enter. The second is the normal count. Use OFF to end tuplet entry. It does not erase notes.

### Choose grace or cue notation

GRA and GRS enter grace notes before the current onset. Esc ends entry. Grace notes take horizontal space without consuming time. Cue notes are smaller but retain their rhythmic value.

- `GRA` / `GRS` / `GRA DEL` — Grace, slashed grace or remove last grace. GRA OFF ends entry.

- `CUE ON` / `CUE OFF` / `CUE` — Cue entry on or off. CUE toggles the selection.

Use GRA OFF or Esc before entering the main note. A grace group can contain up to eight pitches. The last grace-to-main gap is independent of the grace duration. HST controls the grace and cue scales. A cue-sized grace note uses both scale factors.

[Task index](#task-index)

## 7 Selections, beams and stems

### Select and edit a passage

- `Ctrl+C` / `CPY` — Copy a written event or single-staff span and its fully enclosed attached marks. Incomplete spanning marks and system-edge continuations are omitted. Select the entire tuplet; a partial beam is not copied.

- `Ctrl+V` / `PST` — In Input, paste into empty rhythmic space on a compatible staff or slice. In Input or Engrave, mark-only selections paste relative to the destination. Use PST B to retain the original times on staff B, even between onsets. Note attachments still require compatible events. Pasting cannot overwrite existing music or split an event across a barline. Ctrl+Z undoes it. Relative ticks, written pitches and explicit accidentals are retained; no automatic transposition. The clipboard works across projects in the same running instance.

- Shift-click individual marks to toggle them independently of the horizontal range. Ctrl+C copies the group with relative staff and tick positions. Delete removes and X flips the marked group. Select one object for handle edits.


- `Shift+Left` / `Shift+Right` — Extend a range. Drag across notes or Shift-click an endpoint.

Either endpoint may come first. Keep both on the same staff. Esc cancels a pending selection. If a mark is still selected, deselect it before editing the notes underneath.

- `RPT 2` — In Input, copy the selected passage twice into empty time immediately after it. Include complete beams and tuplets. The copy count can be 1–99.

- `DEV` / `DEL` — DEV removes the selected events in Input. DEL removes a selected mark or marks enclosed in the range. The Delete key acts on music in Input and on marks in an Engrave range.

### Create and remove beams

- `Shift+B` / `BEM` — Select consecutive short notes and apply the beam. Alternatively, start on one endpoint, press Shift+B and confirm the other with Enter. A beam may cross a barline, clef, key or meter change.

- `UNB` / `GRP 3` — UNB removes a beam at the caret or over a range. GRP 3 beams complete groups of three in a selection. Group sizes run from 2 to 99.

- `SU` / `SD` / `SO` — Force stems up, down or restore automatic direction.

- `FLP` / `FST` / `FLM` — Flip all, stems and beams only, or marks only. X also flips.

### Move the tip or the beam in Engrave

- `Ctrl+Up` / `Ctrl+Down` — On an unbeamed note or chord, nudge its free stem tip. The flag follows. Ctrl+Home resets the tip. Alt+Enter sets Stem tip Y in sp, positive downward. Whole notes have no stem.

- `F6` / `Tab` — Click the beam or switch to beam navigation with F6 and use Left/Right. Tab chooses the whole beam or either end. Up/Down nudges it. Home resets the active part. Release the mouse to commit a drag.

[Task index](#task-index)

## 8 Spacing and graphical offsets

### Line up and justify

- `Space` / `SPC` — In Input the rows may be spaced independently. Space lines up simultaneous onsets and justifies them within the system. Entering Engrave also runs spacing.

- `RSP` — In Engrave, run after moving an onset, accidental or signature. The spacing pass accounts for the offsets. Text, slurs, ties, hairpins and horizontal lines do not push notes apart. Arpeggios reserve local space.

Spacing checks whether an accidental overlaps the flag of the preceding unbeamed note on the same staff. If they overlap vertically, Ursus allows extra horizontal room. Run `RSP` after a manual adjustment to recalculate clearances.

### Reserve space without adding time

- `SPR 1.5` — In Input or Engrave, choose an entered note, chord or rest. Reserve 1.5 staff spaces before that onset. Enter a rest explicitly if Engrave supplied it automatically.
- `SPR` — Use the default width of 1 sp. Widths range from 0.1 to 50 sp in 0.1 sp steps. When aligned staves request space at the same onset, the widest request wins.
- `SPR 2` — Select the spacer or return to its onset and specify a new width. This replaces the previous width.
- `SPR 0` — Remove the spacer. You can also select its blue label and press Delete.

The label is an editing guide. It disappears in Layout, print and export. The spacer still reserves room when you use Space or RSP. It consumes no beats.

- `Shift+F5` / `DONE` — Edit the current system or layout. In Engrave adjust GAP, EDGE or TOP. Apply with DONE or cancel with Esc. Use F2 for structural changes.

### Choose a target in Engrave

- `Ctrl+Left` / `Ctrl+Right` — Move selected onset horizontally. Home resets its offset.

- `F9` — Select an onset and press F9, or click an accidental. Tab and Shift+Tab cycle the chord’s signs. Drag sideways or use Left/Right. Home clears its horizontal offset.

- `Ctrl+F7` — Cycle through marks and staff symbols at the onset. Add Shift for reverse order. For courtesy symbols, start at the last onset. F7 cycles through marks more broadly.

Click a clef, key or meter to move it as a unit. Double-click a key accidental or one row of a meter for individual control. Tab cycles parts. Home resets the selected offset. Delete hides a staff symbol without changing its musical meaning. Use Ctrl+F7 and H to show it again.

### Set precision

Use the Grid menu to choose a step from 1 to 0.125 sp or turn snapping off. Drag and release to commit, or nudge with the arrows. Esc cancels a drag. Alt+Enter opens Properties. Numeric Y offsets increase downward.

- `PRP` / `EXT` — PRP opens Properties for the selection. EXT toggles five nonprinting guide lines above and below each staff.

[Task index](#task-index)

## 9 Slurs, ties and system edges

### Join notes on one staff

- `Shift+S` / `SLR` — Draw a regular slur over a selected range. Without a range, start on one note, invoke the command, then double-click the other note or move to it and press Enter.

- `FSL` — Create a flat slur with a straight middle segment. Both selection directions work.

- `Shift+T` / `TIE` — Tie matching pitches at the two endpoints. In chords, each shared pitch gets its own editable tie. If no tie appears, check the pitches, octaves and accidentals at both ends.

### Continue across a system break

- `Shift+Home` / `Shift+End` — Select the real note, then extend to the previous or next system edge. Alternatively Shift-click the edge, or continue Shift+Left or Shift+Right past the outermost onset. Apply SLR, FSL or TIE.

- `TIE NEXT` / `TIE PREV` — Create the outgoing half on the first slice and the incoming half on the next. Each slice owns its own curve. PREV and 0 mean the same thing. SLR and FSL accept the same suffixes.

Marks > System continuations provides the same choices. If you started a curve before choosing its endpoint, press Home for the previous edge or End for the next. HST controls the default boundary insets.

### Reshape a selected curve in Engrave

- `Tab` / `Shift+Tab` — Cycle handles. The center moves both shoulders together. The outer double square moves the whole curve. Hold Shift when moving one shoulder to mirror the other.

- `SYM` — Center the two shoulders horizontally between the endpoints without changing their heights. Dragging an endpoint horizontally or diagonally preserves their horizontal proportions.

- `X` / `Delete` — Flip the selected curve or remove it. Home resets the selected handle. On the whole-curve handle it clears all offsets.

[Task index](#task-index)

## 10 Marks, dynamics and text

### Point marks and rhythmic anchors

- Select a note or range and choose Marks > Add point mark (MRK). Pick a category, preview a glyph, then double-click it or choose Add. The list filters a catalog of standalone marks by the active music font. Articulations and ornaments have separate lists. DBW adds a down bow and UBW an up bow.
- Delete or Backspace removes attached point marks and slurs and ties ending or starting on the deleted event. Removing a chord member removes its ties. Ctrl+Z restores the edit together.
- Dynamics, score text, hairpins, generic lines, glissandi and portamenti retain their rhythmic anchors and manual offsets after note deletion. To remove these marks explicitly, select them and press Delete.
- Shift-click marks, press Ctrl+C, then enter PST B to copy to staff B at the original times. Ctrl+V instead places the earliest mark at the destination. In Engrave, use Space to align staves. Mark offsets are preserved. Different staff sizes or spacing can change physical distances.
- Click a palette heading to collapse or expand the group. Settings last for the session.
- Startup.wav next to Ursus.exe plays once at launch. To disable playback set StartupSound=0 in the [Audio] section of Ursus.ini. The splash closes independently.


### Attach a mark

Select a note or a range on one staff. Enter the command with /. Use F7 to select an existing mark, X to flip it and Delete to remove it. H or HID toggles visibility. Ctrl+F7 can reach hidden marks at an onset.

- `ACC` / `TEN` / `STA` / `STI` — Accent, tenuto, staccato, staccatissimo.

- `MAR` / `FER` — Marcato or fermata.

- `TR` / `TURN` / `MOR` / `INV` — Trill, turn, mordent or inverted mordent.

- `DYN mf` — Create a dynamic. Use letters p, m, f, s, z, r or n. Select an existing dynamic and open Properties to edit it.

### Span a passage

- `CRE` / `DIM` — Crescendo or diminuendo. Select both ends first, or invoke the command on one event and confirm the other. Adjust the opening in Properties.

- `ARP` / `GLI` / `POR` — Arpeggio on a chord, glissando or portamento between notes.

- `LIN 8va` / `GLI -` — Labeled line or glissando without text. Edit hooks in Properties.

Use Alt+Enter to edit the line pattern, dash length, gap and hooks. For a continuation across a system edge, add PREV or NEXT to CRE, DIM, GLI, POR or LIN. Add the matching half on the adjacent slice.

### Edit and align text

House Style > Text defaults to Times New Roman. Select one Latin letter or place the caret just after it, then click an accent button. For example, the ä button changes U to Ü. Unsupported combinations leave the text unchanged. This also works in staff labels and page text.

- Select text, choose a font, style or point size and click the corresponding Set button. Scale (%) multiplies each selected run’s size while preserving relative sizes, fonts, bold/italic state and music symbols. Choose a Tempo, cresc., dim. or poco template, then edit it. House Style > Text sets the default font and sizes.

- `LBL A` / `LBL A B` — In Setup, choose Staff heads > Staff label, type the first and last staff letters separated by a space and press Enter. Type the name and click Apply, then enter INP. Reuse LBL with the same letters to edit. In Engrave the arrow keys or dragging adjust X and Y relative to the automatic position. Home resets both offsets. The label is vertically centered on one staff or between the outer staff lines of a group. It follows staff layout. Double-click to edit and nudge or drag in Engrave; leave sufficient left indent.


- `TXT` / `TXT Allegro` — Select an anchor note. TXT opens the text editor. Add a label directly with TXT followed by plain text. Double-click existing text to edit it.

- `Font and size…` — Highlight part of the text before choosing its font and size. Paste accented characters or Chinese using a font that contains them. The editor includes Flat, Natural, Sharp, Quarter and Eighth buttons. Choose Apply to finish.

- `ALN` — In Engrave, select a range of labels on one staff and align them to the first. Use Properties on the range to move them together. Text can overlap music after respacing. Move it manually as needed.

[Task index](#task-index)

## 11 Layout and page breaks

Open Layout with F5, F11 or ASM. The slice list shows page assignments. Each page starts with equal clear gaps between systems. The page layout accounts for paired voices and differing staff sizes.

### Keep spacing and recover missing slices

Go directly from Engrave to Layout to preserve the current horizontal placement. If you want manual offsets to affect surrounding music, run `RSP` first. A slice without a saved layout for this session, a changed page width or reference staff size, or a reopened project can require fresh spacing.

Appending a slice keeps manually positioned systems at their page heights. Other systems redistribute automatically. On entering Layout, Ursus resets fully off-page systems to their nominal positions. Press `Ctrl+Z` immediately to undo that recovery. For a partially visible or overlapping system, select it in the list and press `Home` or enter `RST`.

### Navigate the page

- `Left` / `Right` / `Enter` — Select adjacent slice or open the current slice in Engrave.

- `PgUp` / `PgDn` / `Ctrl+0` — Previous page, next page or fit the page in the window.

- `Ctrl+wheel` / `Shift+wheel` — Zoom or pan horizontally. Horizontal movement is available when the page is wider than the view. A native horizontal wheel also works.

### Read the dimensions

The left dimension lines run from the bottom staff line of the upper system to the top staff line of the lower one. Values use the active Layout unit. These are staff-line distances. A slur, lyric or dynamic can still extend into a gap. A negative value indicates overlap.

Blue brackets identify the selected endpoints. Selected gaps are highlighted. Check any red overlap or page-fit warning before export. Dimensions and selection guides do not print.

### Move and distribute systems

Select a slice. `SLD` removes it; `SLM 3` moves it to position 3; `SLU` and `SLN` move it earlier or later. File offers removal and relative moves. At least one slice remains. Breaks and Y offsets travel with the moved slice; page assignments are recalculated. Undo and redo include sequence edits.

### Attach text to a page

`PTX` opens the page text editor. Click an object to select, double-click to edit. `PTX CENTER 6mm` creates a title centered across the full paper at 6 mm from the top edge. `PTX 5mm 6mm` starts at 5 mm from the left edge and 6 mm from the top, with left-aligned text. Coordinates are relative to the page, not the margins. Drag or use arrows to move; horizontal movement releases auto-centering. `PXC` centers it again; `PTD` or Delete removes it. Page texts remain on numbered pages as slices move, and PgUp/PgDn can reach pages containing only text. Page printing and exports include text, standalone slice exports do not. Undo and redo include page text.

### System placement shortcuts


- `Up` / `Down` / `Home` — Nudge vertically. Hold Shift for a larger step. Home resets the offset.

- `Shift+click` — Select one system and Shift-click the other on the same page. Either order works. Shift+Left/Right extends the selection from the keyboard. Esc clears the range.

- `D` / `DST` — Click Distribute or use D or DST. The endpoints stay fixed. At least one system must lie between them. All intervening gaps become equal to within 0.01 mm. If there is too little room, move the endpoints apart first.

- `B` / `PBK` / `RST` — Toggle a page break before the slice. RST clears its offset.

- `Ctrl+Z` / `Ctrl+Shift+Z` — Undo or redo placements and page breaks. Leaving Layout or changing paper settings clears this history.

[Task index](#task-index)

## 12 House style, output and troubleshooting

Use `Ctrl+Shift+S` to save a copy before adding spacers or choosing a specific brace glyph. Slices using either feature require file format 11. Earlier builds cannot open projects containing these slices. Automatic braces alone do not require format 11. Extended staff rows, pitches, initial signatures and staff labels require slice format 12. Page text requires book format 3. Older builds cannot open new-format projects; keep original copies.

### Prepare a Windows installation

Extract the entire ZIP and open Ursus.exe. Keep Fonts beside the program. On modern Windows, Ursus loads EB-Vivace privately. No font installation is necessary.

- `HST` — Open House Style. Load an INI file or adjust values, apply the settings and save the style under the desired name. Save the project to retain the link. Keep a copy of the INI beside the .urs file when moving a project.

Use Save As before editing an older score. A slice with staff-symbol edits uses format 9. A saved stem-tip adjustment requires format 10. Older builds may be unable to open these files.

### Print and export from File

- `Export current page` — In Layout, choose the desired page and export it. Repeat for other pages. Use a .pdf, .svg or .eps filename extension.

- `Export selected slice` — Finish Setup, select the slice and export one system. The file includes a small border for braces and marks.

- `Ctrl+P` — In Layout, print the current page. In Input or Engrave, print the selected slice. File also offers Print selected slice. Match the printer paper and orientation to the project.

### Resolve common problems

Commands appear as notes. Press / on the canvas before typing a command. If a shortcut seems unresponsive, press Esc to leave the command field or finish the active prompt. Use ASM if the computer intercepts a function key. KBD toggles a shortcut monitor reporting the received virtual key, Ctrl state and focus. Compare the same shortcut in Notepad with both keyboards.

Unexpected rests appear in Engrave. F4 temporarily fills unoccupied time, including empty bars. Return to F3 to correct the draft. Insert MBR if the whole-bar rest should be explicit.

For a reproducible fault, include the build number from Help > About, Windows version, slice, staff, bar and command sequence. Attach a small .urs example if possible.

[Task index](#task-index)

## 13 Command index

- [ACC — 10 Marks, dynamics and text](#10-marks-dynamics-and-text)

- [ALN — 10 Marks, dynamics and text](#10-marks-dynamics-and-text)

- [ARP — 10 Marks, dynamics and text](#10-marks-dynamics-and-text)

- [ASM — 2 Projects and workspaces](#2-projects-and-workspaces)

- [BAR — 3 Page and staff layout](#3-page-and-staff-layout)

- [BEM — 7 Selections, beams and stems](#7-selections-beams-and-stems)

- [BLC — 3 Page and staff layout](#3-page-and-staff-layout)

- [BLN — 3 Page and staff layout](#3-page-and-staff-layout)

- [BRC — 3 Page and staff layout](#3-page-and-staff-layout)

- [BRK — 3 Page and staff layout](#3-page-and-staff-layout)

- [CHD — 5 Notes, chords and rests](#5-notes-chords-and-rests)

- [CLC — 4 Clefs, keys and meters](#4-clefs-keys-and-meters)

- [CLF — 4 Clefs, keys and meters](#4-clefs-keys-and-meters)

- [CPY — 7 Selections, beams and stems](#7-selections-beams-and-stems)

- [CRE — 10 Marks, dynamics and text](#10-marks-dynamics-and-text)

- [CUE — 6 Voices, tuplets and small notes](#6-voices-tuplets-and-small-notes)

- [DEL — 7 Selections, beams and stems](#7-selections-beams-and-stems)

- [DEV — 7 Selections, beams and stems](#7-selections-beams-and-stems)

- [DIM — 10 Marks, dynamics and text](#10-marks-dynamics-and-text)

- [DONE — 8 Spacing and graphical offsets](#8-spacing-and-graphical-offsets)

- [DST — 11 Layout and page breaks](#11-layout-and-page-breaks)

- [DYN — 10 Marks, dynamics and text](#10-marks-dynamics-and-text)

- [EDGE — 3 Page and staff layout](#3-page-and-staff-layout)

- [ENG — 2 Projects and workspaces](#2-projects-and-workspaces)

- [EXT — 8 Spacing and graphical offsets](#8-spacing-and-graphical-offsets)

- [FER — 10 Marks, dynamics and text](#10-marks-dynamics-and-text)

- [FLM — 7 Selections, beams and stems](#7-selections-beams-and-stems)

- [FLP — 7 Selections, beams and stems](#7-selections-beams-and-stems)

- [FSL — 9 Slurs, ties and system edges](#9-slurs-ties-and-system-edges)

- [FST — 7 Selections, beams and stems](#7-selections-beams-and-stems)

- [GAP — 3 Page and staff layout](#3-page-and-staff-layout)

- [GLI — 10 Marks, dynamics and text](#10-marks-dynamics-and-text)

- [GRA — 6 Voices, tuplets and small notes](#6-voices-tuplets-and-small-notes)

- [GRP — 7 Selections, beams and stems](#7-selections-beams-and-stems)

- [GRS — 6 Voices, tuplets and small notes](#6-voices-tuplets-and-small-notes)

- [HID — 10 Marks, dynamics and text](#10-marks-dynamics-and-text)

- [HIS — 2 Projects and workspaces](#2-projects-and-workspaces)

- [HR — 5 Notes, chords and rests](#5-notes-chords-and-rests)

- [HST — 12 House style, output and troubleshooting](#12-house-style-output-and-troubleshooting)

- [INP — 2 Projects and workspaces](#2-projects-and-workspaces)

- [INV — 10 Marks, dynamics and text](#10-marks-dynamics-and-text)

- [KBD — 12 House style, output and troubleshooting](#12-house-style-output-and-troubleshooting)

- [KSC — 4 Clefs, keys and meters](#4-clefs-keys-and-meters)

- [KSG — 4 Clefs, keys and meters](#4-clefs-keys-and-meters)

- [LBL — 10 Marks, dynamics and text](#10-marks-dynamics-and-text)

- [LIN — 10 Marks, dynamics and text](#10-marks-dynamics-and-text)

- [MAR — 10 Marks, dynamics and text](#10-marks-dynamics-and-text)

- [MBR — 5 Notes, chords and rests](#5-notes-chords-and-rests)

- [MGN — 3 Page and staff layout](#3-page-and-staff-layout)

- [MOR — 10 Marks, dynamics and text](#10-marks-dynamics-and-text)

- [NXS — 2 Projects and workspaces](#2-projects-and-workspaces)

- [NXT — 2 Projects and workspaces](#2-projects-and-workspaces)

- [PAG — 3 Page and staff layout](#3-page-and-staff-layout)

- [PBK — 11 Layout and page breaks](#11-layout-and-page-breaks)

- [PLT — 3 Page and staff layout](#3-page-and-staff-layout)

- [POR — 10 Marks, dynamics and text](#10-marks-dynamics-and-text)

- [PRE — 2 Projects and workspaces](#2-projects-and-workspaces)

- [PRP — 8 Spacing and graphical offsets](#8-spacing-and-graphical-offsets)

- [PST — 7 Selections, beams and stems](#7-selections-beams-and-stems)

- [PTD — 11 Layout and page breaks](#11-layout-and-page-breaks)

- [PTX — 11 Layout and page breaks](#11-layout-and-page-breaks)

- [PXC — 11 Layout and page breaks](#11-layout-and-page-breaks)

- [RAS — 3 Page and staff layout](#3-page-and-staff-layout)

- [RPT — 7 Selections, beams and stems](#7-selections-beams-and-stems)

- [RSP — 8 Spacing and graphical offsets](#8-spacing-and-graphical-offsets)

- [RST — 11 Layout and page breaks](#11-layout-and-page-breaks)

- [SBL — 3 Page and staff layout](#3-page-and-staff-layout)

- [SD — 7 Selections, beams and stems](#7-selections-beams-and-stems)

- [SET — 2 Projects and workspaces](#2-projects-and-workspaces)

- [SLC — 2 Projects and workspaces](#2-projects-and-workspaces)

- [SLD — 11 Layout and page breaks](#11-layout-and-page-breaks)

- [SLM — 11 Layout and page breaks](#11-layout-and-page-breaks)

- [SLN — 11 Layout and page breaks](#11-layout-and-page-breaks)

- [SLR — 9 Slurs, ties and system edges](#9-slurs-ties-and-system-edges)

- [SLU — 11 Layout and page breaks](#11-layout-and-page-breaks)

- [SO — 7 Selections, beams and stems](#7-selections-beams-and-stems)

- [SPC — 8 Spacing and graphical offsets](#8-spacing-and-graphical-offsets)

- [SPR — 8 Spacing and graphical offsets](#8-spacing-and-graphical-offsets)

- [STA — 10 Marks, dynamics and text](#10-marks-dynamics-and-text)

- [STI — 10 Marks, dynamics and text](#10-marks-dynamics-and-text)

- [SU — 7 Selections, beams and stems](#7-selections-beams-and-stems)

- [SYM — 9 Slurs, ties and system edges](#9-slurs-ties-and-system-edges)

- [SYS — 3 Page and staff layout](#3-page-and-staff-layout)

- [TEN — 10 Marks, dynamics and text](#10-marks-dynamics-and-text)

- [TIE — 9 Slurs, ties and system edges](#9-slurs-ties-and-system-edges)

- [TOP — 3 Page and staff layout](#3-page-and-staff-layout)

- [TR — 10 Marks, dynamics and text](#10-marks-dynamics-and-text)

- [TSC — 4 Clefs, keys and meters](#4-clefs-keys-and-meters)

- [TSG — 4 Clefs, keys and meters](#4-clefs-keys-and-meters)

- [TUP — 6 Voices, tuplets and small notes](#6-voices-tuplets-and-small-notes)

- [TURN — 10 Marks, dynamics and text](#10-marks-dynamics-and-text)

- [TXT — 10 Marks, dynamics and text](#10-marks-dynamics-and-text)

- [UNB — 7 Selections, beams and stems](#7-selections-beams-and-stems)

- [VIS — 4 Clefs, keys and meters](#4-clefs-keys-and-meters)

- [VOI — 6 Voices, tuplets and small notes](#6-voices-tuplets-and-small-notes)

[Task index](#task-index)


## Cross-staff beams and tuplets in Engrave

Select a note or range in one beam on its original staff. XST DOWN or XST UP displays those onsets on the adjacent unpaired staff of equal size. XST HOME returns them. Input, rhythmic spacing, selection and attached marks stay on the original staff. This experimental flat beam may need manual adjustment. Only simple simultaneous unisons and seconds receive collision offsets.

Select any tuplet member. Use TUN for the number or TUB for the bracket, followed by SHOW, HIDE, LEFT, RIGHT, UP, DOWN or RESET. Each move is half a staff space. TUB SHOW forces a bracket even over beams. RESET restores automatic placement and visibility for that component. Edited slices require a reader supporting slice format 13.
