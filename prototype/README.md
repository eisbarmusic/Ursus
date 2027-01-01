# Ursus 0.3.0 Beta 1 | Windows public test build

Work on copies. Choose Grid → Off for fine manual placement. Report the build number, Windows version and steps to reproduce at https://github.com/eisbarmusic/Ursus/issues.

Press **F1** to search the command index. Replace names in angle brackets with your values. [Command guide](COMMAND_INDEX.md)

In Engrave, press **Ctrl+J** or use **Spacing → Columns**. Drag a ruler tick to adjust the whole position or its lettered tab to move one voice. Tab cycles targets. Shift+Left/Right changes position. Left/Right nudge, Home resets and Esc exits. For numeric control use **Column X** and **X offset**, or `COL <spaces>` and `XOF <spaces>`. Nonzero column adjustments require slice format 25. Save a copy for older builds.

Use ordinary note commands to beam, slur and edit grace and cue notes. House Style controls small beam thickness and ledger line dimensions.

**Save a copy first.** Grace beams, grace anchors and extended grace edits can require slice format 19. R0.2.0 cannot open those slices.

The first note receives up to 0.4 sp more room after the staff signature. A leading accidental can use 0.1 sp of that allowance per column. The extra room contracts automatically on tight systems.

With even tuplets enabled, regular simultaneous subdivisions such as three against two and five against four share the next beat. Each voice spaces its own notes within that beat. Regular nested tuplets and their accompanying straight notes are balanced independently where clearance permits. Explicit spacers and changes of clef retain the ordinary spacing rules.

Under House Style > Spacing, clear “Let accidentals share clear columns” to restore the octave-only rule. Moving an individual accidental remains a separate edit. Use RSP to refit around edited signs.

In Engrave, select a tuplet bracket and press X to move it and its number to the other side. Press X again to restore the original side. Inner and outer brackets flip independently. Save a copy first. A flipped bracket requires slice format 18.

House Style > Spacing controls the offset for crossed voices at thirds and wider intervals (default 0.6 sp). Unisons and seconds retain full head clearance. Short-note balance limits the percentage of spare space spent evening out short runs. Use RSP to refit the system.

Two-note tremolos follow the individual stem tips. Existing endpoint adjustments still apply. French beaming extends the stems at both ends of each secondary segment to the primary beam.

Report the number in Help > About. See BUILD.txt and CHANGELOG.md in the Windows ZIP.

## Earlier changes in 0.1.26

Use the top-right zoom controls in every workspace. Click the percentage for presets and Fit Page. Assembly has a left slice list and a right command palette. In the text editor select one Latin letter or place the caret after it, then choose an accent. House Style > Text defaults to Times New Roman.

- Select a written passage on one staff, or Shift-click individual marks. Use Ctrl+C / CPY and Ctrl+V / PST. A passage includes fully enclosed attached marks and complete beams and tuplets. Incomplete spanning marks and system-edge continuations are omitted. Paste music into empty time in Input; paste marks onto corresponding written onsets in Input or Engrave. The clipboard is internal to this running instance and preserves written spellings, explicit accidentals and rich formatting. It does not transpose for a different key. Undo reverses the whole paste. Delete and X operate on the marked group.
- In Assembly, select a slice and use SLD to remove it, SLM 3 to move it to position 3, SLU to move earlier or SLN to move later. The File menu offers removal and relative moves. Ctrl+Z / Ctrl+Shift+Z undo/redo sequence and placement edits. Each slice carries its existing page break and offset; reflow can change the page assignment. At least one slice must remain.
- TXT has separate font, style and size controls and a percentage Scale control for mixed runs. House Style > Text sets the default font and text, tempo and expression sizes. Use the template selector for tempo and expressive text. LBL A creates a staff label; LBL A B creates a vertically centered group label. Double-click to edit. Adjust in Engrave; indent the system to leave room for its label.
- In Assembly, PTX opens a page text editor (or edits the selected text). PTX CENTER 6 creates a title 6 reference sp below the page origin, centered on the whole page; PTX 5 6 creates left-aligned text. Double-click to edit; drag or nudge to move, PXC re-centers, PTD or Delete removes. The text is attached to the numbered page, not a slice. The page can remain after all its slices reflow. Page text prints and exports with the page but not a standalone slice.
- SYS allows 1–52 rows, labeled A–Z, AA–AZ. KSC AA1 -4 and TSC AA1 4/4 set per-staff starting signatures. Staff-head columns align visible clef and key edges, with centered meter columns. SYS and EDGE accept larger nonnegative insets provided the staff span stays positive. Inset staves are excluded from systemic barline endpoints. Pitch range is C0–B9.
- Staff labels, per-staff initial signatures, extra staff rows or pitches above old limits use slice format 12. Page text uses book format 3. Save copies of old projects; those features cannot be opened in older builds.
- KBD toggles a key-event monitor in the status strip. Test Ctrl combinations in the score and command field using both keyboards in UTM. The monitor reports the received virtual key, modifiers and focus; host mapping requires a test on the actual VM.

## R0 incremental update 0.1.25

- In Input or Engrave, choose a written note or rest and type `SPR 1.5` to reserve 1.5 local sp immediately before it. `SPR` defaults to 1 sp. Repeat with a new width to resize, or use `SPR 0` to remove. The range is 0 to 50 in tenths of an sp. Simultaneous requests use the widest space in an aligned group. The blue width label is for editing only. No beats are added.
- In Setup or Engrave layout, use `BRK A B BRC` for automatic sizing or `BRK A B BRC2` for a regular brace. Change an existing brace with `BRC A B 1` (small), `2` (regular), `3` (large), `4` (largest) or `AUTO`. This changes the last brace on the specified span. Fonts without alternate braces use their standard glyph.
- Esc cancels or deselects in Engrave. F3 returns to Input. RSP explicitly incorporates manual offsets. Assembly reuses the engraved positions during the session. Reopening a project or changing page width can require a fresh layout.
- Save a copy before using a spacer or a manual brace glyph. These features require slice format 11 and earlier builds cannot read those slices.

## R0 shortcuts

F2 opens Setup, F3 Input, F4 Engrave and F5 Assembly. F11 remains an alias for Assembly. Shift+F5 edits the system or layout. The Mary example is available in File.

In Engrave select an unbeamed note or chord and use Ctrl+Up or Ctrl+Down to nudge the stem tip by one grid step. With snapping off the step is 0.1 sp. Ctrl+Home restores the default. Alt+Enter offers a numeric Stem tip Y in sp, positive downward. The flag follows the tip. The notehead stays fixed. For beamed groups use the beam controls.

Slices containing stem-tip offsets require format 10. Save a copy with Ctrl+Shift+S before sharing with earlier builds.

Text labels follow their anchors. Moving text does not reserve horizontal room or move notes and barlines when you run RSP.

## Saving projects

Ctrl+S or the S button updates the current project. An untitled draft prompts for a file on first save. Ctrl+Shift+S opens Save As and switches to the new file after a successful save. Check the filename in the title bar. Finish Setup before saving.

## Assembly | System gaps

The left dimension lines show the gap in reference sp from the last staff line of each system to the first staff line below. A negative value indicates overlap. Dimensions stay off printed pages and exported files.

Click one system and Shift-click another on the same page, in either order. You can also extend the selection with Shift+Left or Shift+Right. Press D, click Distribute, or enter DST. The end systems stay fixed and intervening systems move to equalize the gaps to within 0.1 sp. Esc clears the range. Ctrl+Z and Ctrl+Shift+Z undo and redo placement changes during this Assembly session. Leaving Assembly or changing the paper settings clears that history.

## Engrave | Clefs and signatures

Click a symbol or press Ctrl+F7 at its onset. Add Shift to cycle backwards. Use the last onset for a courtesy symbol. Double-click a key accidental or a time signature row to select it individually. Tab and Shift+Tab cycle through the group and its parts.

Drag or nudge with arrows. Alt+Enter opens Properties in sp. Home resets the selected offset. Delete hides the symbol without changing the music. Use Ctrl+F7 and H to restore it. Esc clears selection. Run RSP after horizontal adjustments. Save a separate copy when sharing with older builds, which cannot read slices containing these format 9 edits.

## Slurs and ties across systems

In Input or Engrave, select a note or chord. Hold Shift and click the left or right edge of the staff, or use Shift+Home or Shift+End. Shift+Left past the first onset and Shift+Right past the last also select the edge. The blue highlight and status line show the direction. Apply Shift+S for a slur, Shift+T for ties or FSL for a flat slur. A selection between two real notes still creates an ordinary curve.

You can also start the curve first and press Home or End to finish at the edge. Marks > System continuations offers both directions. Each slice owns its half. For example, apply TIE NEXT on the outgoing chord, then TIE PREV on the incoming chord. Each chord pitch gets a tie. PREV and 0 are equivalent.

In Engrave select the curve and use SYM or Marks > Center shoulders horizontally. The shoulders move together until their midpoint lies halfway between the endpoints. Their heights stay unchanged. Moving either endpoint horizontally scales the shoulders' horizontal positions with the span, including during a diagonal drag. Shift while moving a shoulder still mirrors the edit.

## Development branch | System boundaries

Use `CLF` with one code per staff in Setup or at the caret in Input.
Codes are `TR` treble, `BA` bass, `AL` alto, `TE` tenor and `PE` percussion.
Percussion uses the middle line as the C4 entry reference. `CLF NONE` removes a change. At the end of a full system, `CLF BA` sets a courtesy bass clef before the final barline. From anywhere in Input, use `CLF NEXT BA` or `CLF NEXT NONE`. `NXT` inherits the new clef.

| Command | Result |
| --- | --- |
| `CLC ANEXT BA` | Put a small bass clef on A, 1 sp before the final barline |
| `KSC *NEXT 0` | Cancel the previous key with naturals after the final barline |
| `TSC *NEXT 3/4` | Add a courtesy meter after the key in the same staff extension |
| `TIE NEXT` | Continue each pitch of the current chord to the right |
| `TIE 0` | Tie into the current chord from the previous system |
| `FSL 0`, `CRE NEXT` | Draw a flat slur from the left or a crescendo toward the right |

Set courtesy changes in Setup. On a six-bar system, `A7` and `ANEXT` are equivalent.
Use `NONE` to remove a courtesy change. Ordinary and courtesy key changes cancel
removed signs before drawing the new key. Switching from sharps to flats or vice
versa cancels all old signs. `NXT` inherits the indicated clef on each staff
and the top staff's key and meter. Existing adjacent slices remain independent.

In Input or Engrave, select the real endpoint and append `0` or `NEXT` to
`TIE`, `SLR`, `FSL`, `CRE`, `DIM`, `LIN`, `GLI` or `POR`. Create each half on
its own slice. Neither virtual bar adds time. Use HST > Spacing to change
the default 0.50 sp after staff-head ink and 0.75 sp before the closing
barline or courtesy clef. Drag individual handles in Engrave to override these.
The marks do not reserve horizontal space on RSP.

Save a separate copy for older testers. New clefs, courtesy changes and
continuations require version 8 slice records. Other slices still save as v7.

## Tester build 22c

Open Ursus.exe (local build Ursus-22c.exe). Press F1 for the command index or use the native menus. Save the draft with Ctrl+S before closing.
The program opens in Setup. Click a workspace button or use the function keys.

| Key | Workspace or action |
| --- | --- |
| F2 | Setup, including system structure, staff heads and changes |
| F3 | Input, including duration, pitch, chord, rest, clef changes and beams |
| F4 | Engrave, including curves, text, dynamic marks, grid and the fixed plate |
| F8 | Show or hide the side palette |
| F9 | Select an accidental at the current onset in Engrave |
| File > Mary Had a Little Lamb | Load the two-bar Mary Had a Little Lamb sample |
| F5 or F11 | Assembly, including page layout, slice list and nudging |
| F12 | Show or hide command history |
| Ctrl+N | New draft |

The bottom strip has a command row and a status row. Press / from the canvas or click the field. Enter submits one line. Esc clears a draft or cancels a prompt. Up and Down recall submitted lines and restore unfinished text. F12 or HIS opens the last 100 lines of this session. Double-click a line to edit it before submitting. Setup prompts are combined into a single history entry. ENG opens Engrave and SPC runs Lineup and Justify from the score.

When the score exceeds the viewport, native scroll bars appear along the score edges. Use their arrows for 1 sp steps, click the track for a page, or drag the thumb. Page Up and Page Down and their Shift variants remain available. Shift+wheel and native horizontal wheel events pan the score when it is wider than the viewport. Zoom in with Ctrl+wheel if the entire width fits.

## Build 22b | Accidentals and change clefs

Accidental clearance uses the staff size and font widths. A clef change on the first beat of an interior bar prints before the barline with a gap of 1 local sp. Its musical effect still begins at the new bar.

## Build 22 | Beam and stem precision

Each continuous beam level is drawn from end to end. Vector exports join stems to notehead contours and use a single fill for each beam group and for the staff frame. Build 21 was alpha 0.1.21.

## Build 21 | Pages and output

PAG opens project paper settings. Choose ISO A or B, US or music formats or enter custom dimensions. PAG A4, PAG CONCERT and PAG 210 297 are examples. MGN 18 20 18 20 sets left, top, right and bottom in mm. All editing views show the page. Slice commands are available throughout. Their palette buttons are in Setup. SLC opens the list.

F5, F11 or ASM opens Assembly. The layout uses the outer staff lines after merging voices and leaves at least 10 sp between systems before distributing spare space equally. A single system starts at the top margin. Marks can extend beyond these bounds. Check collisions manually.

Select a slice from the list or with Left and Right. Drag vertically or use Up and Down. Shift nudges by 1 sp. Home or RST clears the current offset. B or PBK toggles a break before the selected slice. Page Up and Page Down switch pages. Enter opens Engrave. Ctrl+0 fits the page.

File exports the displayed Assembly page or an individual slice as PDF, EPS or SVG with glyph outlines. Include the matching filename extension. Export one page at a time. Slice output has a fixed border. Check distant markings for clipping. For printing, select matching paper in the driver. Save to a new name to retain older files.

## Build 20 | Spacing, rests and lines

Open Lines.urs and press F4 for the 3/4 example. The upper staff has an explicit centered rest in bar 2. The empty third bar of the lower staff gets a temporary centered rest. Open Voices.urs to compare upper and lower selections on the merged staff.

| Action | How |
| --- | --- |
| Centered measure rest | In Input, use MBR at the beginning of an empty bar. HR then MBR hides it. Shift+R repeats it using the next bar's meter. |
| Move an onset | In Engrave select a note, chord or entered rest. Ctrl+Left/Right moves it horizontally on the grid. Home resets X. Alt+Enter accepts a numeric X offset in sp. |
| Recalculate spacing | RSP or Space in Engrave recomputes clearance with current offsets. Offsets stay relative to the newly calculated positions. |
| Arpeggio | Select a chord and enter ARP. Tab cycles through the whole line and both endpoints. |
| Glissando or portamento | Select two pitched onsets in either order, then GLI or POR. GLI slide supplies a custom label. GLI - suppresses the label. |
| Generic line | Select a range of onsets, then LIN or LIN 8va. Alternatively start the command at one endpoint and confirm the other with Enter or a double-click. |
| Trill | Select a range and use LIN tr. To extend a separate trill, use LIN and choose Trill in Pattern. GLI and ARP use their respective SMuFL segments automatically. |
| Line appearance | Alt+Enter opens Properties. Choose solid, dashed, dotted, wavy or trill. Edit the label, dash length, gap and either hook. Hook values are in sp. Positive values point down on a left-to-right horizontal line, negative values point up. Zero omits that hook. |
| Edit a line | Drag the midpoint or an endpoint in Engrave, or Tab to a handle and use the arrows. Home resets the selected offset. H hides the mark. Delete removes it. |

On each merged staff, blue selection appears behind the upper or lower half according to voice. For rapid runs, the spacing pass tightens individual accidental gaps first and shares spare room across equal short durations. Respace uses onset shifts, accidental columns and displaced mark anchors. It does not measure every label or curve outline. Check dense passages manually. Line labels use a single native text style.

Build 20 reads older files. Its v7 slice records require this build or later. Save a separate copy to preserve backward compatibility.

## Build 19 | Paired voices and projects

Open Voices.urs and press F4 to merge A and B. F3 restores the two input rows. Ctrl+Page Down opens the second slice. Ctrl+Page Up returns to the example.

| In Setup | Result |
| --- | --- |
| SYS 3 0 0 | Create three input rows |
| CLF TR TR BA | Set the two upper rows to treble and the third to bass |
| VOI A B | Pair adjacent rows. Repeat with other disjoint pairs as needed |
| VOI A OFF | Separate the pair permanently, preserving both rows |
| VOI NONE | Clear all pair definitions |
| PAG 210 297 | Define a 210 by 297 mm project page |
| TOP 8 | Place the first staff's top line 8 sp below the page edge |
| GAP A 10 | Leave 10 sp below the merged staff in Engrave |
| INP | Accept and enter music |

Use matching clefs and the same key and meter changes in each pair. The upper row supplies the merged staff head, small clefs, scale, edges and barlines. Use *2 for a signature change on all rows at bar 2. The upper row defaults to stems up, the lower to stems down. Explicit directions and flips override these defaults. Close simultaneous pitches reserve extra horizontal room. Check dense chords, accidentals and crossings manually.

In Input, Shift+Up/Down moves to the nearest note, chord or rest onset by rhythmic time. An exact match wins. Equal distances favor the earlier onset. An empty staff starts at beat 1. HR followed by a duration enters a hidden rest. Hidden rests appear pale in Input. In Engrave click a rest, then use Up/Down for half-space moves, or Alt+Enter for a numeric Y offset from its default. H or HID toggles a selected rest or mark. Editing a temporary rest commits that rest to Input. To recover a hidden rest, select its onset with the keyboard or return to Input. F7 cycles marks, including hidden ones.

EXT toggles five blue guide lines on either side of each staff. The guides are view settings. They are excluded from project data. Shift+F5 in Engrave opens layout editing. Use GAP, EDGE, PAG or TOP and finish with DONE. TOP AUTO restores the default top inset. Use Assembly to assess final vertical spacing after voice merging.

NXT starts a new slice from the current layout. INP or DONE appends it. Esc cancels. SLC 2 jumps to slice 2. Ctrl+Page Up/Down moves between slices while retaining the workspace. Switching slices clears undo history and selection. Ctrl+N starts a replacement project. Save before replacing it. Project limits are 256 slices and 128 MiB. Earlier single-slice files open as one slice. Use a new name when saving because earlier builds cannot read the new container.

## Changes in Ursus 17

### Barline geometry and signatures

Use System > Barline type or type BLN, a boundary and a type. Bare numbers and *2 apply across the system. A2 means after staff A's second local bar. LAST is the right edge. At 0, START inserts an opening repeat after the staff head and SINGLE removes it. At other boundaries choose SINGLE, DOUBLE, FINAL, START, END or BOTH. BLC connects matching strokes. Dots stay on their respective staves.

- BLN LAST FINAL gives a thin and a thick stroke.
- BLN *2 BOTH closes and opens repeats after bar 2.
- BLN LAST END places end-repeat dots before the strokes.
- BLN LAST SINGLE restores an ordinary thin line.

Space fits music up to the leftmost ink of the ending, including dots. At every barline, including the system end, the target distance is the normal rhythmic interval less half a local staff space. A change clef uses the available gap and widens it only as needed for clearance. If staves share an alignment grid, the earliest left edge constrains them together.

VIS *1 TIME HIDE suppresses the opening meter and releases its room. KEEP hides it and keeps its room. SHOW restores it. KEY works the same way. A bar location here refers to the beginning of that bar. Use DONE to finish layout. Barline overrides, extra visibility options, hidden marks and custom hairpin apertures use project format v5. Save under a new name to keep a copy for older versions.

### Selection and Properties

Click a stroke to select the whole mark. Ctrl-click cycles overlapping marks. Ctrl+F7 and Ctrl+Shift+F7 step through marks covering the onset. F7 also reaches hidden marks. Tab and Shift+Tab cycle handles. In Engrave, arrows nudge the selected part. A held arrow, flip or released drag takes one Undo. Esc during a drag cancels it. After a move Esc leaves the active part or clears the selection. Home resets a part or the whole object. Use Ctrl+Z and Ctrl+Shift+Z for Undo and Redo.

Alt+Enter, PRP or right-click > Properties opens the same panel. Positive Y goes down. Offsets use local staff spaces. Select a specific handle before opening the panel. The paired shoulder control uses relative moves. In Input the note panel edits the pointed pitch, duration key and dots. Beam and tuplet durations are locked. In Engrave the note panel retains stem and cue controls. Beam heights use 0.05 sp steps and accidentals move horizontally. Mark controls include placement, cue size and visibility. Use F7 to select a hidden mark and clear Hidden. Choose Edit text for font and symbol changes.

### Repeated music and labels

Select a continuous passage in Input with Shift+arrows or a drag. RPT 2 copies it twice into empty space immediately following it. Copies include rhythmic events, pitches, grace notes and beams. Separate marks are excluded. GRP 3 groups a selected run of short notes in threes. Groups must be complete but can cross barlines and changes of clef, key or meter. ALN in Engrave aligns the text labels in the range to the first label. Use Properties on that range to move them together. The status row shows how many events, marks and labels the range contains.

NXT inherits the staff layout, ending clefs and top staff's closing key and meter. It clears the system indent and hides the repeated meter.

The right palette lists actions and their commands or keys. Each workspace remembers its own scroll position. Use the scrollbar or wheel over the palette, or press F8 to hide it. The four square buttons are O (Open), S (Save as), U (Undo) and R (Redo). Hover for details. The command line stays available with /. Shift+F5 opens the layout editor from Engrave. Finish with DONE or cancel with Esc. Finish an active Setup prompt or cancel it with Esc before switching. Switching from Engrave to Input restores the draft without the temporary rests.

In Engrave, drag an accidental horizontally and release to commit. Left and Right nudge the selected sign. Tab and Shift+Tab cycle through signs in the chord. Home resets one sign to its automatic column. Esc cancels a drag or leaves selection. Manual offsets survive Space and save in format v3, which requires Ursus 12 or later. Keep a separate copy if you still work with older builds.

Help > About Ursus reopens the startup splash. Click or press Esc to close it. The version comes from URSUS_VERSION in splash.h. The build embeds the supplied 320 x 360 splash and application sizes from Artwork, plus Icons/Document.ico as icon group 2. The renderer draws a live version label over the supplied alpha artwork. Button icon templates remain available for later use. No file associations are installed.
Use the Setup menu or type a command and press Enter. Enter a complete command such as SYS 2 10 0, or supply any
prefix and answer the remaining prompts. Up recalls the last command.
Esc cancels a prompt, then cancels Setup and restores the previous draft.
INP or Enter at a blank command starts Input. Replacing entered music requires confirmation.

## Slur geometry in 09a

Ties, regular slurs and flat slurs use a mirrored S-curve taper measured along the arc. The current HouseStyle.ini sets SlurEndThickness to 0.03 sp and SlurCenterThickness to 0.30 sp. Thickness is measured perpendicular to the curve. On a flat slur, both ends approach the straight middle along its tangent, including after a shoulder is moved vertically.

## Ranges and editing in 09

Drag from one note to another on the same staff, Shift-click the second note or extend with Shift+Left/Right. Both directions work. From the insertion point after the last note, Shift+Left includes that last onset. Esc clears a range. Use the Range menu or press / and enter a command.

| Range action | Command |
| --- | --- |
| Flip stems, beam groups and enclosed marks | X or FLP |
| Flip stems and beam groups only | FST |
| Flip enclosed marks only | FLM |
| Force up, down, or automatic | SU, SD, SO |
| Unbeam each touched group | UNB |
| Remove enclosed marks | DEL or Delete in Engrave |
| Remove musical events and marks anchored to deleted events | DEV or Delete in Input |
| Apply marks to each onset | ACC, TEN, STA, MAR and other single-event commands |
| Span first to last | BEM, SLR, FSL, TIE, CRE, DIM |

A touched beam is processed once as a unit. A spanning mark is enclosed when both anchors fall in the range. Deleting events in Input also removes marks with a deleted endpoint. Ctrl+Z and Ctrl+Shift+Z undo and redo a range operation as one change. To delete an individual mark, click its stroke or cycle with F7 and press Delete or Backspace. The Marks menu has a dedicated delete command.

## Grace notes and cues

In Input use Edit > Grace notes and cues or type / and a command. GRA starts unslashed grace entry. GRS starts slashed entry. Use pitches, accidentals and duration keys as usual. Each value adds a grace before the current onset without advancing time. Esc ends grace and cue entry. GRA OFF ends grace entry only. Backspace in grace mode or GRA DEL removes the last grace here. A group holds up to eight single pitches, each drawn separately with its own flag when applicable. A slashed grace needs a stem.

For example, type /GRS and Enter, D5, Esc, E6. This produces a slashed grace eighth on D leading to a measured quarter on E. For an existing note, move to it and enter the grace the same way. The last grace keeps the same distance to the principal note for every written value (1 sp between nominal head edges by default, configurable under Grace and cue). Inside a group, an eighth requests 1.6 times the horizontal space of a sixteenth before rounding. Aligned staves share the largest reservation at an onset.

CUE ON and CUE OFF control new entry. CUE toggles a selected mark, an onset or a range of measured events. A beam uses its first note's size. Spanning marks keep their anchor positions. In House Style > Grace and cue the default percentages are 65 and 75. A cue grace uses their product (48.75%). Ordinary cue notes retain their full duration. Staff heads keep their normal size.

Projects with grace or cue data require at least .urs version 4. Earlier versions still open. Use separate names for scores intended for older builds.

## House Style

Use File > House Style or enter HST in the command strip. Choose a section to edit its defaults. The reference rastral list also shows the physical size of one space.

- Open loads a named INI into the dialog. Missing settings inherit built-in values.
- Save As writes all settings under the name you choose. It does not apply the draft. Use a dedicated style file because saving replaces the whole file.
- Apply redraws the score and leaves the dialog open. OK applies and closes it. Cancel discards changes since the last Apply.
- Defaults returns the draft to the built-in values. Apply or OK confirms them.
- Explicit per-staff rastral sizes and plate widths in Setup override the corresponding house defaults.

Apply or OK attaches the current House Style. Save the project to keep these changes. An unmodified linked INI stays live. Ursus looks for it on a local fixed drive and then beside the project. If it is missing, a saved copy preserves the engraving settings and the link is retained. Changes applied without saving the INI take priority over the file. View zoom stays in Ursus.ini.

## Engrave grid and guides

Graphical movement is confined to Engrave (F4). Input supports musical selection and entry, with gray ledger lines on the shadow note. In Engrave the Grid menu chooses 1, 0.5, 0.25 (default), 0.125 sp or Off. Each staff has a local grid starting at the left end of its middle line. Mark anchors, curve controls and hairpin endpoints start on quarter spaces. Dragging snaps their positions to the selected grid. The center of a curve is derived from its controls. Whole-curve movement uses the first endpoint as its reference. Fine edits survive a change of grid until you move the mark again. Red crosshairs follow the active handle and can be switched off independently. Middle-drag pans freely. Ctrl+wheel zooms, Shift+wheel scrolls horizontally. The beam engine rounds offsets to 0.05 sp. With the movement grid off, BeamSnap in HouseStyle.ini still controls staff-line snapping.

## Voice indications

In Input or Engrave, select one onset for a standalone sign or Shift-select
a range for a paired indication. Use `HPT` for Hauptstimme or `NBN` for
Nebenstimme. `STE` inserts the closing corner alone, useful when a phrase
continues on the next system. Each pair stays together as one mark.
In Engrave, click either sign to select the pair. Press Tab to cycle
through the handles and use the arrows to move them. X flips placement.

## Marks and text

Use the Marks menu for articulations, ornaments, dynamics and hairpins. CRE and DIM use the same endpoints as a slur and can span rests. Tab selects the body or either end. Use DYN mf, DYN sfz or DYN pp for a dynamic. Default placement is a starting point, so check collisions.

Select an onset, type TXT and press Enter. Select part of the line and choose Font and size. Use the symbol buttons to insert music glyphs or paste Unicode text. Double-click the label to edit it. Press Enter for a line break or Ctrl+Enter to apply. Select Auto, Left, Center or Right for line alignment. Auto right-aligns staff labels. The editor uses Windows Rich Edit and supports 255 UTF-16 units and 24 formatting runs. Font names, point sizes, bold and italic are saved. Font files must be installed locally. TXT followed by a string remains a quick plain-text shortcut.

Project format v2 reads v1 files. Keep a separate copy if you need to reopen a project in 08d. Use Ctrl+Shift+S to choose another destination.

## Spacing

Internal barlines have no fixed allowance on the left. The final note still contributes its rhythmic interval. At a barline the incoming accidental stack receives at least 0.8 local sp of automatic clearance before manual edits. EvenTuplets=1 in HouseStyle.ini lets Space and Engrave position only the first and last onsets of complete equal-value tuplets, then distribute the inner onsets evenly. Other staves retain their own rhythmic positions. Use 0 to restore shared spacing at all onsets. Use Open and Apply to reload an edited style.

## Ties

Select two chords in either order and type /TIE followed by Enter. Each common pitch gets a separate tie. One Undo removes the entire new set. Repeating TIE preserves existing curves. Click a stroke or cycle with F7 to select one tie. X flips it, Tab switches handles, Home clears adjustments and Delete removes just that tie.

The lower half curves down and the upper half curves up. The middle tie curves down if both stems point up and up otherwise. Ursus makes a first pass at keeping tips and crowns clear of staff lines. Review close intervals manually. Directions are chosen when you create the ties.

## Curves, stems and files

Press / to focus the command strip. In Input, use the caret or click a note. In Engrave, click a note or press F6 to switch between notes and beams. Left and Right navigate onsets in note focus. Up and Down point at a chord member.

| Action | Command or key |
| --- | --- |
| Regular slur | Shift+S or SLR |
| Flat slur with a straight middle | FSL |
| Tie all matching pitches between endpoints | TIE |
| Force stems up, down or restore automatic direction | SU, SD, SO |
| Flip the selected mark, note or beam group | X or FLP |
| Select next or previous mark | F7 or Shift+F7 |
| Save / Save As / Open | Ctrl+S / Ctrl+Shift+S / Ctrl+O |

For a curve, select the first note, invoke the command, then double-click the other endpoint or navigate there and press Enter. Either direction works on one staff. Alternatively, extend the selection with Shift+click or Shift+Left/Right before issuing the command. A tie requires the same staff pitch at both ends. Check accidentals manually. To try a tie, open Mary Had a Little Lamb from File, click the lower C of the first chord in bar two, issue TIE and double-click the next C.

Click a curve or use F7. Tab cycles through paired shoulders (center), start, individual shoulders, end and the whole curve (outer double square). Shift+Tab reverses direction. In Engrave, drag a handle or use the arrows at the selected grid interval. Shift mirrors a shoulder edit. Home resets the active handle or all offsets on Whole. Release or nudge to commit. Esc during a drag cancels that drag. Otherwise Esc leaves a handle and then clears the selection. Delete removes the mark. Placement considers the endpoints. Adjust manually for intervening notes, beams and other marks. HouseStyle.ini controls SlurEndThickness, SlurCenterThickness, SlurLift, TieInset, TieOffset and TieLift in sp.

The Input menu has stem commands and the Marks menu has curves and flip. A stem command on any beamed note applies to its group. X on a selected articulation flips its placement. Try ACC, STA or TEN for accent, staccato or tenuto.

Finish Setup before saving. Ctrl+S updates the current project and saves all slices, input events, explicit rests, marks, committed beam edits and the style reference. Opening returns to Input on the last active slice. Temporary rests, selections, undo history and fonts are excluded.

## Setup reference

Setup accepts the commands below. Press Enter after each command.

| Command | Result |
| --- | --- |
| RAS ALL 3 | Set every staff to a five-line height of 7 mm |
| RAS B 6 | Staff B has a height of 5.5 mm |
| RAS B 1.375mm | Same size, specifying a single space |
| KSC A2 -2 | Two flats starting at staff A, bar 2 |
| TSC *2 3/4 | Change all staves at bar 2 to 3/4 |
| TSC B2 6/8 | Count bar 2 and later bars on B in eighths |
| KSC A2 NONE | Remove that change. TSC also accepts NONE |

Set BAR first. Use KSG and TSG for bar 1. Changes persist until replaced.
Meter edits retain elapsed time and reject a change that splits an event
or cuts off existing music. Only coincident barlines can connect.
For complex key changes the cancellation spelling remains preliminary.

### Staff size and settings

Numbered sizes use the [Donemus table based on Gould, p. 483](https://donemus.nl/wp-content/uploads/2023/04/Recommended-staff-heights-Finale.pdf).
Five-line heights for 0 through 8 are 9.2, 7.9, 7.4, 7, 6.5, 6, 5.5, 4.8 and
3.7 mm. Divide by four for one sp. Use an explicit mm suffix for custom
values from 0.5 to 3.5 mm, up to three decimal places.

HouseStyle.ini sets the reference staff and selected engraving defaults.
Reference sp determines the plate width, margins and clear gaps. Staff-local
sp determines the glyphs and stem lengths. At reference 3 a 90 sp plate
measures 157.5 mm. Screen zoom is independent of those intended physical
dimensions. Ursus.ini controls initial zoom. Keep both beside the executable
and restart after editing zoom. The style file currently exposes a subset of
engraving parameters. The display is not calibrated for physical size.

### Manual spans and note editing in Input

Use / to focus the command field before typing BEM or CLF so the
first letter does not change pitch. The Input menu provides mouse actions.

1. Move to a short note with Left/Right or click its onset.
2. Press Shift+B, choose Beam or enter BEM. Move to the other end and press Enter,
   or double-click the other note. Esc cancels.
3. Alternatively Shift-click or Shift-arrow to select the range first,
   then run BEM. Either endpoint may come first.
4. A beam can cross barlines, clefs, key signatures and meters on the same staff. Each note must still fit in its own bar. Rests may participate, including at either end. Empty positions break the group. Thin barlines alone do not force a higher beam.
5. UNB removes a beam from a member note. UNB then BEM changes a range.

Use SU, SD or SO for stems up, down or default. At a note this changes
the note or its beam group. At an empty caret it sets the policy for
subsequent entries. CLF TR and CLF BA place a small clef at the caret
during Input. CLF NONE removes it. In Setup CLF still assigns initial clefs.

See [beam placement](../docs/BEAM_PLACEMENT.md) for limits and sources.
Other spanning marks are planned to share the endpoint gesture.

## Command bar and plate

The command bar stays visible. Type SET and press Enter from Input to
reopen Setup. INP returns to Input. The old IN still works in Setup.
From the score use / or click the field to type any other command.
Esc in the field returns focus to the score. Shift+F5 edits the current layout.

| Command | Effect |
| --- | --- |
| PLT 82.5 | Set the Engrave plate width to 82.5 sp |
| BLC A B | Connect regular barlines between A and B |
| BLC C E | Add another connected range, C through E |
| BLC ALL | Connect regular barlines across the system |
| BLC NONE | Clear all regular connections |
| SBL | Separately toggle the initial systemic barline |

Connected staves share spacing so their barlines line up. Final barlines
connect when the two staff ends coincide. Independent groups still fit
their own widths until Space runs Lineup and Justify across all staves.

Distances are in staff spaces (sp), with one decimal place. Input fits
the window. F4 previews a plate with a fixed width of 90 sp by default.
PLT accepts 30 to 500 sp. Margins come out of that width. Thin vertical
guides show the edges. Ctrl+wheel zooms and Shift+wheel pans. Resizing
does not respace the plate. The Overfull indicator means the material
needs more room. Paper height is project-wide.

## Rhythm dots

Enter a duration, then press period up to four times. C 6.. is a double-dotted
quarter. R 5. is a dotted eighth rest. Successive periods use the Windows
double-click interval. The caret follows the new duration. An extension
that would overwrite another event or cross a barline is rejected.

## Tuplets and chords

Press /, type TUP 3:2 and press Enter. Enter C 5 D 5 E 5 for three eighths
in the time of two. TUP 5:4 works the same way. Enter the complete group
before moving away. Each duration in the group must match. TUP OFF cancels
a pending ratio. Ratios use single digits (2-9 written values in the time
of 1-9). The engine rounds cumulative positions to ticks, keeping the entire
group exact. Nested, dotted and mixed-value tuplets are outside this build.
Deleting a tuplet member leaves a rest in its slot. Input fills unfinished
groups with rests in preview. Beaming remains manual.

Tab or CHD toggles chord mode. Try Tab C 6 E Enter G Enter Tab.
The first duration sets the chord value. Enter adds a pitch at that value.
Seconds alternate sides of the stem. Click a note or point at its pitch
and use Ctrl+Up/Down to move just that head. Shift+Delete removes a member.

## Beam edits in Engrave

Press F4. Click a beam or cycle with Left and Right. Drag the beam or one
of its end handles. Tab cycles whole beam, left end and right end.
Up/Down follows the grid. Hold Shift for 0.5 sp. Home resets the offsets.
Release the mouse to apply. Esc during a drag cancels it. Arrow nudges apply immediately. Ctrl+Z undoes the adjustment.
Commit before switching beams. Offsets move with the calculated geometry
and survive respacing. Undo a committed edit in Input with Ctrl+Z.

Enable French beaming in the House Style dialog to terminate interior
stems at the innermost beam. Outer stems reach the
primary beam. The strip thickness is measured perpendicular to its slope,
rounded to the drawing grid.

## Change the current system

Use Shift+F5 from Input to edit Setup. Use Shift+F5 from Engrave preview to edit
layout while viewing the music. DONE or Shift+F5 on an empty command line applies
the changes. Esc cancels. In preview, applying the layout runs Lineup and
Justify. Space can repeat it. The layout survives the return to Input.

| Command | Result |
| --- | --- |
| SYS 6 10 0 | Six staves, 10 sp left and 0 sp right margins |
| GAP 12 | Set every clear gap to 12 sp and clear individual overrides |
| GAP B 8 | Set only the gap from B down to C to 8 sp |
| GAP B AUTO | Use the system gap below B again |
| EDGE ALL 2 0 | Set the system margins to 2 sp left and zero right |
| EDGE C 3 4 | Add 3 sp left and 4 sp right on staff C |
| EDGE C 0 0 | Restore C to the system edges |
| BRK B C BRC | Add a brace from B through C |
| BRK A D BRK | Add a bracket outside overlapping groups |
| BRK POP | Remove the most recently added group |
| BRK NONE | Clear all groups |

Enter overlapping groups from inside to outside in either order. Up to 52
groups fit the model. The brackets use the font's top and bottom hooks.
Independent spacing follows each staff's edges. Lineup uses the shared
horizontal area so simultaneous events stay aligned.

PgUp/PgDn or the wheel scroll vertically. Hold Shift to scroll horizontally.
Shift+Up/Down follows the active staff. Ctrl+N starts fresh. Structural edits
preserve absolute onset times and are refused if music would be lost or
an event would cross a new barline. Changes to meter, bar count or staff
count clear note undo history.

## Set up the piano example

| Command | Answers in order | Effect |
| --- | --- | --- |
| SYS | 2, 10, 0 | Two staves, 10 sp left indent, no right indent |
| SBL | | Toggle the systemic barline |
| CLF | TR, BA | Treble above bass |
| TSG | 4/4 | Use COMMON for the common-time symbol |
| BRK | A, B, BRC | Group the two staves |
| BAR | 2 | Set the bar count |
| INP | | Start entering music |

Defaults are one treble staff, zero margins, one bar of 4/4 and no key signature.
KSG accepts -7 through 7, with negative numbers for flats. BRK also accepts
BRC1 through BRC4 for specific brace glyphs and SBK for a sub-bracket. BRACKET, BRACE and BRACE1 through BRACE4 still work. Use NONE at the top-staff prompt to remove the groups.
Setup supports 1–52 staves and margins of 0–12 sp. Set the meter with
`TSG` before setting the number of bars with `BAR`. Each staff can span
16 whole notes on systems of up to 26 staves, or 8 whole notes on larger
systems. For example, one staff can hold 16 bars of 4/4 or 32 bars of
2/4. In mixed meters, each staff must fit the duration budget. Coordinates
count denominator units. Use `ANEXT` for courtesy changes on staff A
regardless of how many bars are present.

## Brace sizes

GAP takes 1-28 sp of clear space between adjacent five-line staves, or AUTO.
Large systems scroll. Setup reports the drawn span from the first
top line to the last bottom line. For two staves this is the gap plus 8 sp.
Try GAP values 7, 8, 16 and 24 to see spans 15, 16, 24 and 32 sp in a tall
enough window. Very small gaps can cause collisions.

The prototype selects small below 8 sp, regular below 16, large below 24
and largest from 24 onward, then scales to fit. Small is reserved for future
shorter spans. EB-Vivace U+F400 through U+F403 are provisionally assigned
in that order based on outline area. Other faces use U+E000.

## Accidentals

Use 0 for natural, - for flat and = for sharp. Enter the sign before or
after the pitch, then the duration. For example, = C 6 enters a C-sharp
quarter note. Press - or = twice within the system double-click interval
for double flat or double sharp. Esc cancels a pending sign. Each chord
member retains its own explicit accidental. The prototype does not infer
carried accidentals or suppress signs according to the key signature.

## Try Lineup and Justify

1. Choose File > Mary Had a Little Lamb. The caret lands at the end of B.
2. Press Left, Delete, R 6, R 6. Two quarter rests replace the final half rest.
   Look at the barlines. The extra onset in the bass changes the first bar's
   share of the available width on that staff alone.
3. Press Space. Check that both barlines and the simultaneous events now align.
4. Press F4 for Engrave. F3 restores the draft. Ctrl+N starts over.

## Enter the passage yourself

After INP on the two-bar piano setup, press each key separately except combinations marked with +.

- A1 uses E [ 6 D 6 C 6 D 6. The first E is E5. The bracket lowers it to E4.
- A2 uses Tab C 6 E 6 Tab Shift+R Shift+R R 6.
- To correct the middle chord, press Left three times, Delete, Tab E 6 G 6 Tab.
- Shift+Down switches to B. Use C 7 G 7 C 7 R 7.
- Shift+Up returns to the quarter rest on A. Press Right to go past it.

Letters choose the nearest pitch. Up and Down move one staff step.
The two brackets move by octaves. Keys 1 through 8 double the duration from
a 128th to a whole. R arms a single rest. Tab toggles chord mode. The last
duration applies to the whole chord. Shift+R copies the preceding event.
Left and Right visit onsets and gaps. Delete clears an event. Shift+Delete
removes a pointed chord member while at least one other note remains.
At a change, Backspace removes a small clef first, then a key signature, then hides the time signature. The meter stays in force. Undo restores the change. Otherwise Backspace removes the previous event in the active staff and returns to its
onset. It leaves later events in place. Ctrl+Z undoes a music edit and
Ctrl+Shift+Z redoes it. The history holds up to 64 edits. A new music edit
discards the redo branch.

Try deleting the middle chord and pressing 5. A red outline remains for
the second eighth. Pressing 7 exceeds the gap and leaves it unchanged.
F4 supplies rests for missing time in the preview only.

## Music typeface

Ursus privately loads Fonts/EB-Vivace.ttf on supported Windows versions. Keep the Fonts folder beside Ursus.exe. Systems without private font support require an installed EB-Vivace, Finale Maestro, Bravura or Leland. See Fonts/NOTICE.txt and Fonts/OFL.txt.

GDI draws the brace, clefs, digits, heads, rests and flags without smoothing.
The nominal em is 4 sp. Braces meet the outer staff lines. Brackets have separate hooks.
Spacing reserves room before accidentals throughout each bar. The gap from
an accidental to its head normally measures 0.4 sp and can tighten locally to 0.3 sp. Stems use head advances for placement.
Font-specific engraving anchors and optical spacing are still pending.

## Scope and build

This is a temporary GDI drawing study. The duration weights approximate a
1.6 ratio per doubling. Dense passages can overlap. No optical collision
handling, nested tuplets or cross-staff beams yet. Limit eight pitches per chord
and twelve steps either side of the center line. Legacy Windows untested.

Run .\build-local.ps1 in this folder to rebuild and check the walkthrough
using the existing experiment's cached x86 import libraries and bundled Zig.
The alternative .\build.ps1 -Test uses the regular Zig driver where its cache
renames work. Both use the experiment's CRT-free startup.
















## Reproduce the spacing comparison

The portable preview includes `examples/Ursus-Spacing-Comparison.pdf`. The two rows of each study come from Ursus's PDF exporter. Distances use the edges of the exported paths. The samples use the same fonts and House Style.

For the individual exports, build normally in a Windows checkout with the Beta 1 commit available. From `prototype`, run `..\tools\spacing-proof.ps1` in PowerShell. It compiles the same test fixture against Beta 1 and HEAD. Look in `cache-local\proof-before` and `cache-local\proof-after` for the eight spacing studies and a ninth example of repeated music glyphs. The regular build does not run this optional step.
