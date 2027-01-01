# Ursus 0.3.0

User manual and command reference

Windows preview  ·  January 2027

[Chapter index](#chapter-index)  ·  [Reference directory](#reference-directory)  ·  [Alphabetical index](#d1-index-from-symbols-to-diminuendo)

## Chapter index

Choose a chapter to read by task. For a command by name, use the [alphabetical index](#d1-index-from-symbols-to-diminuendo). For syntax, open the [command matrix](#a1-workspaces-and-projects).

| Chapter | Subject |
| --- | --- |
| 01 | [Finding your way](#01-finding-your-way) |
| 02 | [Staves and system dimensions](#02-staves-and-system-dimensions) |
| 03 | [Bars and signatures](#03-bars-and-signatures) |
| 04 | [Clefs and staff groups](#04-clefs-and-staff-groups) |
| 05 | [Pitch and duration](#05-pitch-and-duration) |
| 06 | [Chords and rests](#06-chords-and-rests) |
| 07 | [Select, copy and repeat](#07-select-copy-and-repeat) |
| 08 | [Voices and display staves](#08-voices-and-display-staves) |
| 09 | [Grace notes, cues and tuplets](#09-grace-notes-cues-and-tuplets) |
| 10 | [Beams, stems and tremolos](#10-beams-stems-and-tremolos) |
| 11 | [Spacing and staff details](#11-spacing-and-staff-details) |
| 12 | [Curves, ties and hairpins](#12-curves-ties-and-hairpins) |
| 13 | [Point marks and voice indications](#13-point-marks-and-voice-indications) |
| 14 | [Lines, trills and ottavas](#14-lines-trills-and-ottavas) |
| 15 | [Text, labels and page titles](#15-text-labels-and-page-titles) |
| 16 | [Visibility and tape](#16-visibility-and-tape) |
| 17 | [Properties, grid and House Style](#17-properties-grid-and-house-style) |
| 18 | [Slices and page layout](#18-slices-and-page-layout) |
| 19 | [Saving, printing and troubleshooting](#19-saving-printing-and-troubleshooting) |

### Appendices

[A   Command matrix](#a1-workspaces-and-projects)  ·  [B   Mark catalogue](#b1-articulations-and-pauses)  ·  [C   Keyboard and mouse](#c1-files-navigation-and-layout)  ·  [D   A to Z](#d1-index-from-symbols-to-diminuendo)

[Full appendix directory](#reference-directory)

## 01 Finding your way

A **project** is a .urs file. It holds a sequence of **slices**. Each slice is one system, with its own staves, bars and engraving. A page may contain several slices. To put a system break after bar 4, end the first slice there and begin another with `NXT`. Adding more bars to one slice keeps them on the same system.

### Choose the workspace for the change

| Key | Workspace | What to change |
| --- | --- | --- |
| F2 | `SET` · Setup | Staff count, grouping, meter, signatures and barlines. |
| F3 | `INP` · Input | Pitches, rhythms, rests and the voices that own them. |
| F4 | `ENG` · Engrave | Spacing, display staves, stems, marks and individual details. |
| F5 | `LAY` · Layout | Page breaks, system positions, titles and page output. |

You can return to an earlier workspace. F4 fills empty time with temporary rests and aligns the voices. F3 shows the written material again. To change the number of bars after engraving, use F2. Shift+F5 from Engrave opens a narrower set of layout changes.

### Three ways to give an instruction

Click a name in the left palette, choose a menu item, or press **/** on the score to focus the command field. Type `BAR 4` and press Enter in Setup. You can also type `BAR` alone and answer its prompt. Press Esc to cancel an unfinished prompt. The status row tells you what is selected or why an instruction failed.

Press **F1** or enter `HELP` or `?`. Search by task, shortcut or command. Clear **This workspace only** if a command seems missing. Double-click a result or choose **Insert command**. Replace the highlighted argument names, including the angle brackets, then press Enter. Keyboard and mouse results are for reference. **Keyboard notes** opens the shorter workspace reference.

### Keep the score in view

F8 toggles the palette. Click a heading to fold its group. Use Ctrl+wheel to zoom and middle-drag to pan. Ctrl+0 restores fit in Layout. The letters at the left identify staff rows. They stay in view as you scroll sideways and do not print. Use `LBL` for a printed name.

F12 or `HIS` opens command history. In the command field, Up and Down recall lines for editing. If a shortcut behaves unexpectedly, return focus to the score. `KBD` toggles a monitor that shows which keys Ursus receives.

## 02 Staves and system dimensions

Choose the staff count before assigning clefs. Rows run from A through Z and then AA through AZ. A pair of voices occupies two rows in Setup and Input, even when it prints on a single staff.

### Set the working area

| Instruction | Effect |
| --- | --- |
| `SYS 3 8 2` | Create three rows with 8 sp left and 2 sp right margins. |
| `PLT 90` | Request a 90 sp plate. The printable page limits its width. |
| `EDGE B 3 1` | Inset B by another 3 sp on the left and 1 sp on the right. |
| `EDGE ALL 5 0` | Set the common margins. Individual insets still apply. |
| `TOP 6` | Set the top staff inset. `TOP AUTO` restores automatic placement. |
| `GAP 8` | Set a common 8 sp gap and clear individual gap overrides. |
| `GAP A 10` | Set the gap below A. Use `GAP A AUTO` to clear it. |

One **space** (sp) is the distance between neighbouring staff lines. The plate uses the largest staff space in the system as its reference. `PLT` accepts 30–500 sp. Explicit gaps accept 1–28 sp. Margins and insets must leave a positive width. Use `MGN` for the paper margins.

### Choose staff size and line count

In Setup, select a row on the right. Edit its opening clef, number of staff lines, size or gap below. A zero-line staff still has pitch positions. This is useful for unstaffed cues or text aligned with a rhythm. Reducing the line count does not transpose the music.

`RAS B 6` sets B to rastral 6. `RAS B 1.4mm` sets the physical height of one space directly. Use 0.5–3.5 mm. `RAS ALL DEFAULT` returns all rows to House Style.

| Rastral | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| mm per sp | 2.30 | 1.975 | 1.85 | 1.75 | 1.625 | 1.50 | 1.375 | 1.20 | 0.925 |

### Finish a change

Use `DONE` to finish the current system edit or `INP` to continue in Input. If reducing a system would cut through an event, remove music or leave a mark without its anchor, first edit the affected passage in Input. Recheck staff labels after removing a staff.

## 03 Bars and signatures

### Set the meter before the bar count

`TSG 6/8` sets the opening meter. `TSG COMMON` prints common time. Use numerators 1–16 and denominators 1, 2, 4, 8, 16 or 32. Then use `BAR` with the number of real bars. In a mixed-meter system, add up the actual durations on each row.

| Staff rows | Whole notes per row | 4/4 bars | 3/4 bars | 2/4 bars |
| --- | --- | --- | --- | --- |
| 1–26 | 16 | 16 | 21 | 32 |
| 27–52 | 8 | 8 | 10 | 16 |

These are storage limits. A long system can be too crowded to read well before it reaches the limit. Try `BAR 12` on a single staff in 4/4. If the result is crowded, revise the system division or widen the printable area.

### Address the right place

In Setup, `A2` means the beginning of bar 2 on A. `*2` means bar 2 on every row. Count bars from 1 in each slice. For the right edge use `ANEXT` or `*NEXT`. On a six-bar system A7 is a courtesy position. On a longer system it is a real bar.

| Command | Result |
| --- | --- |
| `KSG -3` | Start with three flats. Use a positive count for sharps or 0 for none. The range is −7 to +7. |
| `KSC B1 2` | Override the opening key on B with two sharps. |
| `KSC *3 0` | Cancel the old key at bar 3. Ursus supplies the naturals. |
| `TSC A2 3/4` | Start 3/4 on A at bar 2. Later bars keep it until changed. |
| `TSC *NEXT 2/4` | Print a courtesy meter after the last real bar. |
| `KSC ANEXT NONE` | Remove the courtesy key on A. |

A value of `0` explicitly changes to an empty key. `NONE` removes the change, allowing the previous setting to carry through. A courtesy change consumes no time. `NXT` uses the ending settings when preparing the next slice.

### Show, suppress or reserve

`VIS *1 TIME KEEP` suppresses the printed meter and reserves its room. Substitute `HIDE` to release that room or `SHOW` to print it. Use `KEY` for key signatures. Hiding a time signature leaves the meter in force.

## 04 Clefs and staff groups

### Opening, inline and courtesy clefs

In Setup, enter `CLF` followed by one code per row in order. For example, `CLF TR AL BA` assigns treble, alto and bass. The other codes are `TE` for tenor and `PE` for percussion. Use the staff list when only one opening clef needs changing.

In Input, go to the onset that needs the new clef and enter `CLF BA`. Use `CLF NONE` to clear an inline clef. At an interior bar boundary the small clef prints before the barline. At an ordinary onset the following note receives a little extra room.

For a courtesy clef, use `CLC ANEXT TR` in Setup or `CLF NEXT TR` on the active Input staff. Substitute `NONE` to clear it. To move a printed key accidental or meter digit independently, see [Staff details](#11-spacing-and-staff-details).

### Group the staves

| Task | Example | Result |
| --- | --- | --- |
| Enclose a section | `BRK A D BRK` | A regular bracket from A through D. |
| Show a subgroup | `BRK B C SBK` | A smaller bracket attached to the last enclosing regular bracket. |
| Group a keyboard | `BRK A B BRC` | A brace scaled to fit the span. |
| Choose its shape | `BRC A B BRC2` | Replace the brace on that span. Use 1–4 or `AUTO` as alternatives. |
| Undo a layer | `BRK POP` | Remove the last enclosing mark added. `BRK NONE` clears the stack. |

When creating a brace, `BRC1` through `BRC4` choose a specific glyph. Add the enclosing bracket before its subgroup. To name an instrument or a group, use `LBL A` or `LBL A B`.

### Connect and style barlines

`SBL` toggles the systemic line at the left. `BLC A D` joins barlines through the group. `BLC ALL` joins all, and `BLC NONE` clears the joins.

`BLN A2 DOUBLE` changes the boundary **after** bar 2 on A. Use `BLN *2 BOTH` for an end repeat followed by a start repeat on every row. Other types are `SINGLE`, `START`, `END` and `FINAL`. `BLN LAST FINAL` closes the system. At position 0 use `START` or `SINGLE` to clear it.

## 05 Pitch and duration

In Input, the caret represents the next place you can write. Choose the pitch first. The **duration key commits the event**. You can change your mind about the pitch up to that point.

### Choose the pitch

Press A–G for the nearest occurrence of a letter. Up and Down move one staff step. Use the left bracket to go down an octave and the right bracket to go up. Check the preview head before committing a large leap.

| Before committing | Sign | Example on the score |
| --- | --- | --- |
| `-` | Flat | `B  -  6` writes a B-flat quarter. |
| `=` | Sharp | `F  =  5` writes an F-sharp eighth. |
| `0` | Natural | `C  0  7` writes a C-natural half. |
| Repeat `-` or `=` quickly | Double flat or sharp | Release the key between presses. |

### Choose the written value

| Key | Value | Key | Value |
| --- | --- | --- | --- |
| 8 | Whole | 4 | Sixteenth |
| 7 | Half | 3 | Thirty-second |
| 6 | Quarter | 2 | Sixty-fourth |
| 5 | Eighth | 1 | One hundred twenty-eighth |

Press the period key immediately **after** the duration to add a dot. Repeat promptly for additional dots, up to four. `G  6  .  A  5` fills two quarter-note beats. If a dot will not fit before a barline or another event, move the following event or use a shorter value.

### Move without writing

Left and Right visit onsets and gaps. Shift+Up or Shift+Down moves between staves, choosing the closest rhythmic onset. Equal distances favour the earlier one. An empty staff begins at its first beat. Click the intended onset if you need an exact destination.

In Input, Ctrl+Up and Ctrl+Down move the pointed pitch by a step. In Engrave, those keys adjust a free stem tip. Check the workspace and the selected part before correcting a pitch.

### Repeat the previous event

Press Shift+R at an empty position to repeat the previous event. Leave chord entry first. For a longer rhythm or a passage with marks, use [Copy and repeat](#07-select-copy-and-repeat).

## 06 Chords and rests

### Hold one time position

Press Tab or enter `CHD`. Choose a pitch and duration, then add further pitches at that same duration. Press Tab again to advance. Up to eight pitches can share a chord. If a different rhythm is needed within the chord, give that rhythm a separate voice.

For a C–E–G quarter chord, press `Tab  C  6  E  6  G  6  Tab`. Within an existing chord, choose another pitch and press Enter to reuse the chord duration. Add accidentals before committing each member.

### Correct one event

| Target | Operation |
| --- | --- |
| Current event | In Input, press Delete to clear it. Refill the resulting gap. |
| Previous event | Press Backspace. At a change, check the signature first. |
| One chord member | Point to the pitch and press Shift+Delete or Ctrl+Backspace. Another pitch must remain. |
| A wrong edit | Ctrl+Z undoes. Ctrl+Shift+Z or Ctrl+Y redoes on the score. |

At a signature boundary, Backspace can remove a small clef, remove a key change or hide a time signature while retaining its meter. For a paired voice, make shared key changes in Setup. If you meant to delete music, check the caret location before pressing Backspace again.

### Choose the right kind of rest

| Need | Method |
| --- | --- |
| Written rest | Press R, then the duration. `R  5` writes an eighth rest. |
| Silent time that should keep its space | Enter `HR`, then a duration key. |
| Centered full-bar rest | At the start of an empty bar enter `MBR`. Its duration follows the meter. |
| Temporary proof of incomplete music | Press F4. Empty time fills for engraving. F3 shows the original gaps. |

A red gap has a definite duration. After deleting a quarter, two eighths can fill its place. A half note will fail if it would run over the next event. To change a bar occupied by a centered rest, remove the rest, change the meter and insert the rest again.

In Engrave, select a rest and use Up or Down for vertical placement. Use [Visibility and tape](#16-visibility-and-tape) to hide a rest or remove its influence on spacing.

## 07 Select, copy and repeat

### Select the smallest useful unit

Click an onset for a note, chord or rest. Hold Shift and use Left or Right, or drag across the events, to select a **range on one source row**. The endpoints count. A backward selection works too. Esc releases the current selection or editing handle.

Click a mark to select it. Shift-click other marks to add or remove them. F7 cycles marks, and Ctrl+F7 cycles nearby marks at the current onset. Use these keys when two shapes overlap. For individual chord members see [Display staves](#08-voices-and-display-staves).

### Decide what should travel

| Selection | Copy and paste |
| --- | --- |
| Written events | In Input, use Ctrl+C, move to empty time, then Ctrl+V. Include complete beams and outer tuplets. |
| Marks alone | Select the actual marks, copy, then paste on compatible onsets. A tie needs matching pitches. |
| Marks at unchanged times | Copy marks alone and enter `PST B` to place them on B at their original rhythmic positions. |
| Grace group | Copy within one host group. Paste at a suitable Input onset with room for the new attacks. |

`CPY` and `PST` are the command equivalents. A paste can fail when it overlaps existing music, crosses a bar boundary inside a note, or needs an endpoint beyond the system. Recheck the first and last onsets before shortening the selection. To paste measured events from an Engrave selection, return to Input.

### Repeat a continuous passage

Select the complete pattern in Input and enter `RPT 3` for three further copies. The count is 1–99. Bare `RPT` adds one copy. Leave enough empty time and include all members of any beam or tuplet. Ctrl+Z reverses the operation together.

### Delete or flip by category

`DEV` removes selected events in Input. `DEL` removes selected marks or a focused grace note. Check which object is highlighted before using Delete. For a passage, `FST` flips stems and `FLM` flips marks. Use `FLP` or X for the current selection, including a single mark. For consistent direction throughout a passage, use `SU`, `SD` or `SO`.

## 08 Voices and display staves

A **source row** owns the music. A **display staff** is where you see it in Engrave. Changing the display staff preserves the source rhythm, beam membership and voice. This distinction matters when you later copy or revise the passage.

### Put two voices on one printed staff

In Setup create adjacent rows with matching key and meter changes. Use `VOI A B`. Enter the parts separately in Input. Switch rows with Shift+Up or Shift+Down. F4 combines them using the upper row’s staff lines and opposite default stems. F3 separates them again for entry.

Use `VOI A OFF` to split that pair, or `VOI NONE` to remove all pairs. Pairs cannot overlap. To change the key of a pair together use a shared location such as `KSC *2 -1`.

### Send music to another staff in Engrave

| Selection and instruction | What moves |
| --- | --- |
| Select a passage, then `XST C` | The selected notes appear on C. A beam or a voice pair is optional. |
| Click a chord pitch, then `XST B NOTE` | Only the focused pitch moves. |
| Select a chord, then `XST B 1 3` | The lowest and third-lowest written pitches move. |
| `XST UP` or `XST DOWN` | Use the visible staff next to the source. |
| `XST HOME` or `XST HOME 1` | Restore the selection or just its lowest member. |

Double-click a notehead to select it. Shift-click extends within one chord. Ctrl-click toggles individual heads across chords in the same voice. To work by number, select a passage and enter `SEL 1 3`. Every pitched event must contain those members. Count from the lowest written pitch even after a split. Esc or `SEL ALL` returns to whole events.

Alt+Up and Alt+Down step from each selected head’s **current** display staff. Alt+Home returns it to the source. A paired staff counts once. If any head would leave the system, the move is refused. A grace run can move within one host group.

### Read a crowded chord

With matching stems, the lower voice normally moves right by at least half a space. Seconds and unisons get head clearance first. Opposing stems can require a smaller shift when voices cross. Split heads move together to keep the stem continuous. Correct an individual onset with `XOF` after checking which voice owns it.

## 09 Grace notes, cues and tuplets

### Enter small notes

Use `GRA` for unslashed or `GRS` for slashed grace entry at the host position in Input. Enter pitch and duration for each attack. Esc or `GRA OFF` returns to measured entry. Complete the host event if it is still empty. A group holds up to eight pitched grace notes. A slash needs a stem.

`GRA DEL` removes the last grace note. To remove a particular grace note, focus it and use `DEL`. Select notes within a grace group for `BEM`, `UNB`, stem direction, tremolo or cue size. A beamed slashed group carries its slash at the start. Slurs can run from a grace attack to the main note.

`CUE ON` starts small measured entry. `CUE OFF` ends it. Use `CUE` alone to toggle the size of an existing note or selection. A cue keeps its metrical duration. A cue-sized grace attack still consumes no metrical time.

### Make a tuplet with editable rests

1. Choose unused time inside one bar. End chord or grace entry first.
2. Enter `TUP 5 3 2`. The first argument is the duration key, here an eighth. Three written eighths will occupy the time of two.
3. Enter `C  5  D  5  E  5`. To keep a placeholder rest, step past it with Right. Use R and a duration to write a rest explicitly.
4. To regroup the rhythm, write a shorter or longer value within the unused portion. A dot also needs spare time inside the group.

`TUP 5 3:2` is equivalent. The older form `TUP 3:2` takes its unit from the first note and expects equal values. `TUP OFF` cancels pending entry. To remove an empty duration-first group, first clear its entered events and attached marks, then use `TUP DEL` on a remaining tuplet rest.

### Nest and edit

For a quintuplet of eighths in the time of four, use `TUP 5 5 4`. At an unused outer eighth enter `TUP 4 3 2` to subdivide it into three sixteenths. One inner level is available.

In Engrave, single-click to move the group. Double-click the number or bracket to adjust that part. X flips placement. In Input or Engrave, select a member and use `TUN` for the number or `TUB` for the bracket. Follow with `SHOW`, `HIDE`, `LEFT`, `RIGHT`, `UP`, `DOWN` or `RESET`. Insert `IN` for the inner group, as in `TUB IN SHOW`.

## 10 Beams, stems and tremolos

### Beam across a beat or barline

Select consecutive eighths or shorter values, then enter `BEM` or press Shift+B. Alternatively start the beam on the first event, travel to the other end and press Enter. Choose a continuous range on one source row. A thin barline may fall inside it. Remove an overlapping beam with `UNB` before replacing it.

Rests can be inside the beam or at either end. The beam starts at the left edge of a starting rest and stops at the right edge of a final rest. Dots do not extend the beam. For repeated groups select all the events and enter `GRP 4`. Rests count. The selection must divide exactly into complete groups of 2–99. Bare `GRP` groups by three.

### Break only the inner levels

Point to the pitched note **after** the desired break. `BSB` breaks all shared levels except the primary. `BSB 1` breaks one inner level. Use `BSB 0` to reconnect. The primary must stay joined. At a secondary beam end the stem closes the gap between levels, including with French beaming.

### Edit geometry

Use `SU` for stems up, `SD` for down and `SO` for automatic direction. X flips a stem or the selected object. In Engrave use Ctrl+Up or Ctrl+Down on a free stem and Ctrl+Home to reset its tip.

F6 switches between notes and beams. Select a beam, use Tab to cycle the whole beam and its ends, then use Up or Down or drag. Home resets the selected adjustment. Left and Right travel between beams except when adjusting a virtual endpoint. Use F6 again for notes.

### Continue or tremolate

`BEM NEXT` extends from a real event towards the next system. On the next slice use `BEM PREV` for the other half. You can also start `BEM` and press End or Home. Adjust the virtual end in Engrave. Each half belongs to its own slice.

`TRM 2` adds two strokes to one note. For `TR2 3`, choose two adjacent, equal, unbeamed values from eighth through half with matching dots. The strokes follow the stems. Adjust either end in Engrave. Both commands accept 1–4 strokes, default to three and take 0 to remove them. Remove a two-note tremolo before beaming its notes.

## 11 Spacing and staff details

### Decide what should move

Suppose the upper voice looks cramped after a barline, while the bass is correctly placed. Start with an event offset. If both voices need the same displacement, move their shared column. If the following music should make room, use a spacer.

| Target | Command | Result |
| --- | --- | --- |
| Every voice at this time | `COL 0.5` | Shift the column right by half a reference space. |
| This event | `XOF -0.25` | Shift a note, chord or written rest left on its source staff. |
| More room before the event | `SPR 1.5` | Reserve 1.5 sp in spacing. Use `SPR 0` to remove it. |
| Recompute the spacing | `RSP` | Refit the system using the recorded offsets. |

`SPC` or Space aligns and justifies the music. F4 also supplies temporary rests. Manual adjustments can overlap nearby ink. Check the result at the final plate width. A spacer accepts up to 50 sp in tenths and its editing label does not print.

### Use the spacing ruler

In Engrave press Ctrl+J or enter `COL` alone. Each tick marks a rhythmic position. Longer ticks identify bar starts. Drag a tick for the column or its lettered tab for a particular source voice. The letter keeps its original meaning after a cross-staff move. Centered bar rests retain automatic centering.

Shift+Left or Shift+Right visits another position. Tab cycles the column and its voices. Shift+Tab reverses direction. Left and Right nudge the target. Home or a numeric value of zero resets just that offset. Esc cancels a drag or leaves the ruler. Click the score to resume ordinary selection.

### Correct an accidental or dot

Click an accidental and drag horizontally, or press F9 at the event and use Tab to cycle signs. Shift+F9 or a click selects augmentation dots. Left and Right nudge. Home restores automatic placement. All dots of a chord move together. Grace notes have their own dot and accidental offsets.

Click a key signature or time signature to select the whole sign. Double-click an individual accidental or digit to move it separately. Recheck clearance with `RSP`. Ctrl+Shift+click near a staff selects its lines. Use `EXT` to toggle staff extension guides.

## 12 Curves, ties and hairpins

### Make a span

Select the first onset and Shift-select the last, or drag across the passage. Enter the command after selecting. You may instead start `SLR` on a note, move to the other end and press Enter or double-click it. Esc cancels an unfinished span.

| Command | Shape and anchors |
| --- | --- |
| `SLR` | A curved slur between pitched endpoints. Shift+S starts it. |
| `FSL` | A slur with a flatter central section. |
| `TIE` | A tie for each matching pitch. Shift+T starts it. |
| `CRE` | A crescendo hairpin opening towards the end. |
| `DIM` | A diminuendo hairpin closing towards the end. |

With two chords selected, ties connect their matching pitches. To restrict the result, select individual heads in Engrave before Shift+T. A tie approaching a stem reserves the **Tie stem gap** in House Style. On a very short span check both ends after respacing.

### Shape the curve

Click a curve in Engrave, then Tab through the handles. The centre moves both shoulders. The outer double square moves the complete curve. Choose a tip to change its attachment or a shoulder to refine the arch. Shift mirrors a shoulder adjustment. `SYM` recentres the shoulders horizontally. X flips the object.

Drag or use the arrow keys. Home resets the chosen part. Esc leaves an individual handle before clearing the whole selection. Use F7 if a curve is difficult to pick. Check that the curve clears accidentals, staff lines, articulations and other voices.

### Set a hairpin opening and direction

A hairpin may start or finish on a rest. Move the middle handle for a parallel shift. Move either endpoint to rotate the axis, even to vertical. The opening stays perpendicular to the axis. Set its width in Properties. Check the distance to the adjoining dynamics after moving an end.

### Carry a shape across a system break

Select the last real note and enter `SLR NEXT`. At the first note in the next slice use `SLR PREV`. Edit the two halves separately. The same forms work with `FSL`, `TIE`, `CRE`, `DIM`, `GLI`, `POR` and `LIN`. For a pending slur or tie, Home reaches the previous system and End reaches the next.

## 13 Point marks and voice indications

### Choose by name or appearance

Select a written onset and enter `MRK`. Browse the groups for articulations, ornaments, bowing and strings, fermatas, breaths and pauses, winds and brass, or voice. The chooser previews available signs in the current music font. Pick a sign and confirm. For a familiar sign, type its code directly.

| Musical task | Common commands |
| --- | --- |
| Articulation | `ACC` accent, `STA` staccato, `TEN` tenuto, `STI` staccatissimo, `MAR` marcato. |
| Pause | `FER` fermata, `SFR` short, `LFR` long, `VFR` very long. |
| Ornament | `TR` trill sign, `TURN` turn, `MOR` mordent, `INV` inverted turn. |
| Strings | `DBW` down bow, `UBW` up bow, `HAR` harmonic, `MUT` mute on, `UMT` mute off. |

A normal point-mark command over a range marks each eligible onset. For just one accent, clear the range first. Select the resulting sign to flip, hide, resize or reposition it. The [mark catalogue](#b1-articulations-and-pauses) lists every named and numbered code.

### Mark a leading or subsidiary voice

A voice indication behaves differently from a repeated articulation. `HPT` adds Hauptstimme, and `NBN` adds Nebenstimme. Select **one onset** for the opening sign alone. Select a **range first** for the opening sign and a matching closing corner at the far end. There is no connecting rule. Selecting in reverse gives the same pair.

For a passage that crosses a system, place the opening sign on its own. In the later slice select the final onset and enter `STE` for the closing corner. On a range `STE` chooses its last onset.

In Engrave, click either sign of a pair to select both. Tab visits the opening and closing handles, then the whole pair. Move the closing corner with the arrows while keeping the opening fixed. Use Home to reset the selected part.

### Add dynamics

Use `DYN pp`, `DYN mf` or `DYN sfz` for engraved music symbols. The accepted letters are p, m, f, s, z, r and n. Use `TXT` for words such as dolce. Attach a dynamic to one onset, then choose the range separately for the hairpin.

## 14 Lines, trills and ottavas

### Choose the line by its anchors

| Instruction | Use |
| --- | --- |
| `ARP` | Select one chord for a vertical arpeggio. Move either end to cover the intended notes. |
| `GLI` | Select two pitched endpoints for a wavy glissando with its default label. `GLI -` omits the label. |
| `POR` | Add a straight portamento. Supply a label or use `POR -` for no words. |
| `LIN` | Draw a general line. Add text after the command for a centred label. The endpoints may be rests. |
| `LIN tr` | Place the trill sign and its extension on a range. `TR` alone is a point mark. |

The trill, glissando and arpeggio use repeated music-font segments. Adjust the endpoints to change length or slope. To extend an existing trill sign, create an unlabelled line and choose **Trill** as the pattern. This avoids a second printed sign.

### Make an octave indication

| Distance | Above | Below | Numeral alone |
| --- | --- | --- | --- |
| One octave | `OTT 8va` | `OTT 8ba` or `OTT 8vb` | `OTT 8` |
| Two octaves | `OTT 15ma` | `OTT 15ba` or `OTT 15mb` | `OTT 15` |
| Three octaves | `OTT 22ma` | `OTT 22ba` or `OTT 22mb` | `OTT 22` |

Bare `OTT` uses 8va. Append `ABOVE` or `BELOW` to specify placement, as in `OTT 15 BELOW`. Ottavas leave the written pitches unchanged. The label starts at the beginning of the line with its baseline on the rule. `LIN 8va` keeps the ordinary centred line label.

Click once to move the group. Double-click the label, line or endpoint to adjust it independently. Tab cycles the handles. X flips placement, including the hook.

### Control the corners

Open Properties with Alt+Enter. Choose Solid, Dashed, Dotted, Wavy or Trill. Set the dash, gap and start or end hooks. **Fit dash gaps to hooks** keeps the dash length and adjusts the uniform gap as little as possible so a dash meets each end. Very short spans become a single stroke. Turn fitting off for exact gaps. **Dashed hooks** is a separate switch, off by default.

## 15 Text, labels and page titles

### Choose the anchor before typing

| Where the words belong | How to create them |
| --- | --- |
| At a rhythmic position | Select the event and enter `TXT` for the editor or `TXT dolce` for a plain label. |
| Beside one staff | In Setup enter `LBL A`. Use a printed name such as Viola. |
| Beside a staff group | Enter `LBL A B` for one label spanning A and B. |
| At a fixed page position | In Layout use `PTX 20mm 18mm` for x and y from the page origin. |
| Centred on a page | Use `PTX CENTER 15mm`. The argument is the vertical position. |

Use an attached label if the words should follow the music when you change spacing. Use page text for a running title or a credit. The letters A, B and C in the editor identify staff rows and do not replace printed labels.

### Format a passage of text

Open the text editor with `TXT` or double-click an existing label. Select characters before changing their font, style or size. Choose Regular, Bold, Italic or Bold italic. Use **Set font**, **Set style** or **Set size** to apply just that attribute. **Scale** adjusts selected text by a percentage.

Use the accidental buttons for music signs. For an accented character use the corresponding accent control on a supported letter. Templates give starting text for tempo and expression markings. Enter inserts a new line, Ctrl+Enter applies the text, and Esc cancels. Keep each label within 255 characters and 24 formatting runs.

Choose Left, Center or Right to align lines inside a block. Auto aligns staff names to the right and centred page text to the centre. Inspect line ends after a font change. Kerning depends on the font and the pairs available to Windows.

### Align several labels

In Engrave select a range containing attached text and enter `ALN`. The first label supplies the vertical reference. Move a single label afterwards if it needs local clearance. In Layout, select a page text object and use `PXC` to centre it horizontally. Press Enter or use `PTX` to edit it. Use H to hide it or `PTD` to remove it.

## 16 Visibility and tape

### Choose what happens to space

| Action | On the page | In the spacing calculation |
| --- | --- | --- |
| H or `HID` | Hide the selected ink. | Retain its contribution. |
| Shift+H or `HNG` | Hide and Neglect. | Remove the selected contribution. |
| `TAPE` | Mask chosen ink inside a rectangle. | Keep the underlying layout. |

A neglected note still consumes its duration. Its column can collapse only if no other item at that time needs space. Use a normal hide when a silent alignment point should remain. Press H on hidden ink to restore it, or set Visibility directly in the inspector.

**Workspace → Show hidden ink** toggles faint editing shadows. Hidden ink stays out of printing and vector export. If you cannot select something you hid, turn the shadows on first.

### Separate the note from its attachments

H on an event affects its heads, stem, flag and inherited attachments. A beam is a separate object. Select the beam itself to hide it. Choose Inherit, Visible or Hidden for a note part where the inspector offers those choices. Select an accidental directly to override its own visibility. Leave a chord-member selection before hiding a whole chord.

### Mask just part of an object

1. In Engrave select an object or range and enter `TAPE`. The initial rectangle fits around the selection. Four green guides show its boundaries.
2. Drag a guide to resize. The opposite edge stays still. Drag inside to move the box. Tab cycles the edges and the whole rectangle. Use arrows for a nudge, Shift for a larger step or Esc to cancel a drag.
3. Open **Coverage (...)** in the inspector. Choose the kinds of ink to mask. Start with **All off** to cover only one kind. **All on** selects all kinds.
4. Use the button beside a kind to pick individual objects in score order. Confirm with OK. An object’s **Tape exempt** switch takes precedence.

For example, to interrupt a staff line behind a label, frame the label, enable staff lines alone, and inspect both ends of the gap. H disables a selected tape. Delete removes it. The guides are editing aids. The mask remains visible in Layout and in output.

## 17 Properties, grid and House Style

### Make a local correction

In Engrave, select the item and read the list on the right. Click the value to type or open a list. A button with three dots opens a dialog. Use Ctrl+F6 to focus the grid, Up and Down to select a row, Enter to edit or apply, and Esc to leave. Alt+Enter or `PRP` opens the full properties dialog for supported selections.

A selection exposes properties it can share. A mixed value means the items differ. Editing it applies the chosen value to the selection. To move several marks together, select marks alone. A vertical note movement can change a pitch, so handle it separately. Choose **Auto** on a style-backed value to resume inheritance.

### Set the movement step

Choose 1, 0.5, 0.25 or 0.125 sp from the Grid menu. Off allows finer positioning within each object’s stored precision. A drag, numeric edit or nudge snaps the coordinate being changed. Existing off-grid adjustments stay in place until edited. Positive X moves right and positive Y moves down. Whole-group moves preserve relative positions. The red crosshairs show the active point.

### Change the project defaults

Open `HST`. Apply or OK attaches the settings to the project. Save the project afterwards. Save As inside House Style writes a portable INI. Applying an unmodified file keeps the link. Current projects retain a fallback if the linked file cannot be found. Preserve a separate copy of any style you intend to reuse.

| Page | What it controls |
| --- | --- |
| Staff and plate | Rastral, width, small clefs, brace width, labels, ledger protrusion and ledger thickness as a percentage of staff-line weight. |
| Spacing | Accidental gaps and interlocking, tuplet evenness, short-note balance, crossing offset and system-edge clearance. |
| Stems and beams | Stem length, beam weight and gap, French beaming, snapping and clearance above or below rests. |
| Slurs and taper | Tip and centre thickness and slur lift. |
| Ties | Inset, vertical offset, lift and stem clearance. |
| Grace and cue | Note and beam sizes and the grace-to-note gap. |
| Text | Text family and sizes for text, tempo and expression. |
| Brackets | Overlap and gaps for brackets, layers, subgroups and braces. |
| Lines and tape | Ordinary and ottava dash lengths and gaps, default tape size. |

## 18 Slices and page layout

### Add a system without replacing the project

Use `NXT` to prepare another slice from the preceding setup. Check the inherited ending clefs, key and meter, then adjust `BAR` before entering music. Confirm with `INP`. Ctrl+N starts a new project. Save before changing slices because the event undo history belongs to the live editor.

`SLC` opens the slice list. `SLC 3` goes to the third slice. `PRE` and `NXS` move one slice back and forward, as do Ctrl+PgUp and Ctrl+PgDn. The current project format allows up to 256 slices.

### Set paper and units

| Command | Effect |
| --- | --- |
| `UNT mm` | Set the default publication unit. Also available are cm, in, pt and pc. |
| `PAG` | Open Page Setup. Review dimensions, orientation and margins. |
| `PAG A4` | Choose a named size. `PAG 9in 12in` gives a custom size. |
| `MGN 18 20 16 22` | Set left, top, right and bottom margins in the current unit. |

Named formats include A0–A6, B0–B6, LETTER, LEGAL, TABLOID, LEDGER, CONCERT, OCTAVO, SCORE and PART. Add a suffix when mixing units. Page measurements use physical units. Staff and note offsets use musical spaces.

### Arrange the page in Layout

Select a system in the right list or on the page. Left and Right visit systems. PgUp and PgDn change pages. Drag a system vertically or nudge it with Up and Down. Shift gives a larger step. `YOF -2mm` sets an upward offset and `RST` or Home clears it.

Use B or `PBK` to toggle a page break before the selected system. To distribute systems, select one end of a group, Shift-click the other on the same page, then use D or `DST`. Check the clear gaps and any titles or low notes that project into them.

### Change the order

`SLU` moves a slice earlier and `SLN` later. `SLM 4` moves it to fourth position. `SLD` removes the selected slice. Ctrl+Z in Layout uses its own history. Recheck signature changes and continuation marks after a move. Press Enter on a selected system to return to Engrave.

## 19 Saving, printing and troubleshooting

### Save the editable score

Ctrl+O opens a project. Ctrl+S saves. Ctrl+Shift+S saves a separate copy. Keep the .urs file as your editable master. Use copies when moving between preview and public builds. The File menu also offers a built-in practice score. Save before loading it because it replaces the active draft.

The preview reads earlier scores and writes an older slice format when possible. A new voice indication, more than six bars or a duration above eight whole notes requires **slice format 27**. Reduced-line staves and the new trill pattern need at least format 26. An applied House Style can also require a newer project container. Keep a Beta 1 copy if another engraver uses that build.

### Check the page before exporting

1. Press F4. Check unfilled time, ties at stems, stacked accidentals beside barlines, tuplets and the ends of beams. Use `RSP` if the spacing needs recalculation.
2. Press F5. Check the page size, system breaks, staff labels, title positions and masks. Compare the two halves of any system continuation.
3. In File, choose **Export current page** in Layout or **Export selected slice** for one system. Give the file the required .pdf, .svg or .eps extension. Export additional pages individually.
4. Use Ctrl+P to print the current page in Layout or the selected slice in Input or Engrave. Match the printer paper size and orientation to the project. Inspect a proof at actual size.

### When something looks wrong

| Symptom | What to check first |
| --- | --- |
| A key types letters instead of music. | Press Esc or click the score. Close any property editor. Use `KBD` to check the key. |
| The command is missing in F1. | Clear the workspace filter and search by action. Check that you selected a suitable object. |
| A bar count is refused. | Check the meter on every row, later changes and the duration budget. Change the meter before increasing the count. |
| A sign has disappeared. | Show hidden ink, check part inheritance and temporarily hide any nearby tape. |
| The voices moved together. | Reset the column and use `XOF` for the source event. |
| A file fails in an older build. | Reopen it in the preview that saved it. Use a backup for the earlier build. |

For a reproducible report include the Help > About build number, Windows version, slice, staff, bar, exact steps and the expected and observed results. A small .urs example is particularly useful.

## Reference directory

Select a table. Chapter numbers in the command matrix link back to the relevant explanation. The mark catalogue includes every code offered by the point-mark chooser, grouped by use.

| Table | Reference |
| --- | --- |
| A1 | [Workspaces and projects](#a1-workspaces-and-projects) |
| A2 | [Staff setup and signatures](#a2-staff-setup-and-signatures) |
| A3 | [Grouping and note entry](#a3-grouping-and-note-entry) |
| A4 | [Tuplets and beams](#a4-tuplets-and-beams) |
| A5 | [Selection and display](#a5-selection-and-display) |
| A6 | [Phrasing and continuations](#a6-phrasing-and-continuations) |
| A7 | [Text, lines and spacing](#a7-text-lines-and-spacing) |
| A8 | [Page composition](#a8-page-composition) |
| B1 | [Articulations and pauses](#b1-articulations-and-pauses) |
| B2 | [Ornaments and breaths](#b2-ornaments-and-breaths) |
| B3 | [Winds and brass](#b3-winds-and-brass) |
| B4 | [Bowing and strings](#b4-bowing-and-strings) |
| B5 | [Voice and other indications](#b5-voice-and-other-indications) |
| C1 | [Files, navigation and Layout](#c1-files-navigation-and-layout) |
| C2 | [Pitch entry and selection](#c2-pitch-entry-and-selection) |
| C3 | [Handles and positioning](#c3-handles-and-positioning) |
| D1 | [Index from symbols to Diminuendo](#d1-index-from-symbols-to-diminuendo) |
| D2 | [Index from Display staff to LAY](#d2-index-from-display-staff-to-lay) |
| D3 | [Index from LAYOUT to M61D](#d3-index-from-layout-to-m61d) |
| D4 | [Index from M61E to Page text](#d4-index-from-m61e-to-page-text) |
| D5 | [Index from Pair voices to Stems](#d5-index-from-pair-voices-to-stems) |
| D6 | [Index from STI to Zoom](#d6-index-from-sti-to-zoom) |

## A1 Workspaces and projects

Press / on the score to type. Use Enter to run a command. Commands are case-insensitive. The matrix uses S for Setup, I for Input, E for Engrave and L for Layout. “All” applies outside an unfinished prompt.

| Command and arguments | Mode | Action or shortcut | Ch. |
| --- | --- | --- | --- |
| `SET` | All | Setup · F2 | [01](#01-finding-your-way) |
| `INP` | All | Input · F3 | [01](#01-finding-your-way) |
| `ENG` | All | Engrave · F4 | [01](#01-finding-your-way) |
| `LAY` | All | Layout · F5 | [01](#01-finding-your-way) |
| `HIS` | All | Command history · F12 | [01](#01-finding-your-way) |
| `KBD` | All | Toggle keyboard monitor | [01](#01-finding-your-way) |
| `HST` | All | House Style | [17](#17-properties-grid-and-house-style) |
| `PAG` | All | Page setup | [18](#18-slices-and-page-layout) |
| `PAG <format>` | All | Set paper format | [18](#18-slices-and-page-layout) |
| `PAG <width> <height>` | All | Custom paper size | [18](#18-slices-and-page-layout) |
| `MGN <left> <top> <right> <bottom>` | All | Page margins | [18](#18-slices-and-page-layout) |
| `UNT <unit>` | All | Publication units | [18](#18-slices-and-page-layout) |
| `SLC` | All | Slice list | [18](#18-slices-and-page-layout) |
| `SLC <slice number>` | All | Go to slice | [18](#18-slices-and-page-layout) |
| `NXT` | All | Append slice from previous | [18](#18-slices-and-page-layout) |
| `PRE` | All | Previous slice · Ctrl+PgUp | [18](#18-slices-and-page-layout) |
| `NXS` | All | Next slice · Ctrl+PgDn | [18](#18-slices-and-page-layout) |

Use `HELP` or `?` for F1. Long forms include `SETUP`, `INPUT`, `ENGRAVE`, `LAYOUT` and `HISTORY`. `ASM` still opens Layout. `IN` is the shorter Input form outside Setup.

## A2 Staff setup and signatures

Enter staff letters from top to bottom. Use * for all staves at a numbered location. A change at the first position overrides the opening value. NEXT indicates the courtesy position.

| Command and arguments | Mode | Action or shortcut | Ch. |
| --- | --- | --- | --- |
| `SYS <staves> <left margin> <right margin>` | S | System staves and margins | [02](#02-staves-and-system-dimensions) |
| `PLT <plate width>` | S | Plate width | [02](#02-staves-and-system-dimensions) |
| `GAP <gap>` | S | All staff gaps | [02](#02-staves-and-system-dimensions) |
| `GAP <staff> <gap>` | S | Gap below staff | [02](#02-staves-and-system-dimensions) |
| `EDGE <staff> <left inset> <right inset>` | S | Staff margins | [02](#02-staves-and-system-dimensions) |
| `RAS <staff> <size>` | S | Staff size | [02](#02-staves-and-system-dimensions) |
| `TOP <inset>` | S | Top staff inset | [02](#02-staves-and-system-dimensions) |
| `DONE` | S | Finish system edit | [02](#02-staves-and-system-dimensions) |
| `BAR <bar count>` | S | Bar count | [03](#03-bars-and-signatures) |
| `TSG <meter>` | S | Time signature | [03](#03-bars-and-signatures) |
| `KSG <signed accidental count>` | S | Key signature | [03](#03-bars-and-signatures) |
| `KSC <staff and bar> <key>` | S | Change key at bar | [03](#03-bars-and-signatures) |
| `TSC <staff and bar> <meter>` | S | Change meter at bar | [03](#03-bars-and-signatures) |
| `VIS <location> <signature> <visibility>` | S | Signature visibility | [03](#03-bars-and-signatures) |
| `CLF <clefs in staff order>` | S | Initial clefs | [04](#04-clefs-and-staff-groups) |
| `CLC <staff and bar> <clef>` | S | Courtesy clef | [04](#04-clefs-and-staff-groups) |
| `SBL` | S | Toggle systemic barline | [04](#04-clefs-and-staff-groups) |
| `BLC <top staff> <bottom staff>` | S | Join barlines | [04](#04-clefs-and-staff-groups) |
| `BLN <bar> <barline type>` | S | Barline type | [04](#04-clefs-and-staff-groups) |

Barline types are SINGLE, DOUBLE, FINAL, START, END and BOTH. VIS takes KEY or TIME, then SHOW, KEEP or HIDE. BLC accepts ALL or NONE.

## A3 Grouping and note entry

A range includes both endpoints. To change an existing brace use BRC as the command. To add one, use BRC as the final argument of BRK. A label can take a second staff letter for a group.

| Command and arguments | Mode | Action or shortcut | Ch. |
| --- | --- | --- | --- |
| `BRK <top staff> <bottom staff> <type>` | S | Group staves | [04](#04-clefs-and-staff-groups) |
| `BRK NONE` | S | Clear groups | [04](#04-clefs-and-staff-groups) |
| `BRK POP` | S | Remove last group | [04](#04-clefs-and-staff-groups) |
| `BRC <top staff> <bottom staff> <size>` | S | Brace size | [04](#04-clefs-and-staff-groups) |
| `VOI NONE` | S | Split all voice pairs | [08](#08-voices-and-display-staves) |
| `VOI <upper staff> <lower staff>` | S | Pair voices | [08](#08-voices-and-display-staves) |
| `VOI <upper staff> OFF` | S | Split voices | [08](#08-voices-and-display-staves) |
| `LBL <staff>` | S I E | Staff label | [15](#15-text-labels-and-page-titles) |
| `CLF NEXT <clef>` | I | Courtesy clef at system end | [04](#04-clefs-and-staff-groups) |
| `CLF <clef>` | I | Change clef | [04](#04-clefs-and-staff-groups) |
| `CHD` | I | Chord entry · Tab | [06](#06-chords-and-rests) |
| `HR` | I | Hidden rest entry | [06](#06-chords-and-rests) |
| `MBR` | I | Centered bar rest | [06](#06-chords-and-rests) |
| `GRA` | I | Grace note entry | [09](#09-grace-notes-cues-and-tuplets) |
| `GRA OFF` | I | End grace entry | [09](#09-grace-notes-cues-and-tuplets) |
| `GRA DEL` | I | Remove last grace attack | [09](#09-grace-notes-cues-and-tuplets) |
| `GRS` | I | Slashed grace note entry | [09](#09-grace-notes-cues-and-tuplets) |
| `CUE ON` | I | Begin cue note entry | [09](#09-grace-notes-cues-and-tuplets) |
| `CUE OFF` | I | End cue note entry | [09](#09-grace-notes-cues-and-tuplets) |
| `CUE` | I E | Toggle cue size | [09](#09-grace-notes-cues-and-tuplets) |

Use `GRA OFF` to leave either grace mode. The grace slash needs a stem. A cue retains time unless the event itself is a grace note.

## A4 Tuplets and beams

TUP takes the duration key first. For TUB and TUN choose SHOW, HIDE, LEFT, RIGHT, UP, DOWN or RESET. IN addresses one nested level. Rests may start, interrupt or finish a measured beam.

| Command and arguments | Mode | Action or shortcut | Ch. |
| --- | --- | --- | --- |
| `TUP <duration key> <notes> <in time of>` | I | Tuplet entry | [09](#09-grace-notes-cues-and-tuplets) |
| `TUP OFF` | I | Cancel pending entry | [09](#09-grace-notes-cues-and-tuplets) |
| `TUP DEL` | I | Remove empty group | [09](#09-grace-notes-cues-and-tuplets) |
| `TUB <action>` | I E | Tuplet bracket | [09](#09-grace-notes-cues-and-tuplets) |
| `TUB IN <action>` | I E | Nested tuplet bracket | [09](#09-grace-notes-cues-and-tuplets) |
| `TUN <action>` | I E | Tuplet number | [09](#09-grace-notes-cues-and-tuplets) |
| `TUN IN <action>` | I E | Nested tuplet number | [09](#09-grace-notes-cues-and-tuplets) |
| `BEM` | I E | Beam the selection · Shift+B | [10](#10-beams-stems-and-tremolos) |
| `BEM PREV` | I E | Beam from previous system | [10](#10-beams-stems-and-tremolos) |
| `BEM NEXT` | I E | Beam to next system | [10](#10-beams-stems-and-tremolos) |
| `UNB` | I E | Remove beam | [10](#10-beams-stems-and-tremolos) |
| `BSB` | I E | Break all but primary | [10](#10-beams-stems-and-tremolos) |
| `BSB <level>` | I E | Break inner beams | [10](#10-beams-stems-and-tremolos) |
| `BSB 0` | I E | Rejoin inner beams | [10](#10-beams-stems-and-tremolos) |
| `GRP <notes per group>` | I E | Beam passage in groups | [10](#10-beams-stems-and-tremolos) |
| `SU` | I E | Stem up | [10](#10-beams-stems-and-tremolos) |
| `SD` | I E | Stem down | [10](#10-beams-stems-and-tremolos) |
| `SO` | I E | Automatic stem direction | [10](#10-beams-stems-and-tremolos) |
| `TRM <strokes>` | I E | Single note tremolo | [10](#10-beams-stems-and-tremolos) |
| `TR2 <strokes>` | I E | Two note tremolo | [10](#10-beams-stems-and-tremolos) |

`TUP 5 3:2` and `TUP 5 3 2` are equivalent. The legacy form `TUP 3:2` expects equal values. `TRM` and `TR2` default to three strokes. Use 0 for removal.

## A5 Selection and display

Numbers count from the bottom of each written chord. XST changes appearance while the source row retains the rhythm. A destination after PST applies to copied marks alone at their original times.

| Command and arguments | Mode | Action or shortcut | Ch. |
| --- | --- | --- | --- |
| `SEL <members>` | E | Select chord heads | [08](#08-voices-and-display-staves) |
| `SEL ALL` | E | Leave head selection | [08](#08-voices-and-display-staves) |
| `XST <staff>` | E | Display on staff | [08](#08-voices-and-display-staves) |
| `XST <staff> NOTE` | E | Move the focused pitch | [08](#08-voices-and-display-staves) |
| `XST <staff> <members>` | E | Split chord | [08](#08-voices-and-display-staves) |
| `XST UP` | E | Cross-staff above | [08](#08-voices-and-display-staves) |
| `XST DOWN` | E | Cross-staff below | [08](#08-voices-and-display-staves) |
| `XST HOME` | E | Return to home staff | [08](#08-voices-and-display-staves) |
| `CPY` | I E | Copy selection · Ctrl+C | [07](#07-select-copy-and-repeat) |
| `PST` | I E | Paste selection · Ctrl+V | [07](#07-select-copy-and-repeat) |
| `PST <destination staff>` | I E | Paste to staff | [07](#07-select-copy-and-repeat) |
| `RPT <repetitions>` | I | Repeat passage | [07](#07-select-copy-and-repeat) |
| `DEV` | I | Delete range events | [07](#07-select-copy-and-repeat) |
| `DEL` | I E | Delete marks or focused grace note | [07](#07-select-copy-and-repeat) |
| `FLP` | I E | Flip selection · X | [07](#07-select-copy-and-repeat) |
| `FST` | I E | Flip stems in range | [07](#07-select-copy-and-repeat) |
| `FLM` | I E | Flip marks in range | [07](#07-select-copy-and-repeat) |
| `HID` | I E | Hide / show · H | [16](#16-visibility-and-tape) |
| `HNG` | I E | Hide and Neglect · Shift+H | [16](#16-visibility-and-tape) |
| `TAPE` | E | Mask a rectangle in Engrave | [16](#16-visibility-and-tape) |

Use XST HOME with a member list to restore just those heads. For a whole-chord hide, first leave individual head selection.

## A6 Phrasing and continuations

A bare command starts a span or uses the selected range. PREV and NEXT draw the part on this slice alone. The older argument 0 also means PREV. Select a real onset for each half.

| Command and arguments | Mode | Action or shortcut | Ch. |
| --- | --- | --- | --- |
| `SLR` | I E | Slur · Shift+S | [12](#12-curves-ties-and-hairpins) |
| `SLR PREV` | I E | Slur from previous system | [12](#12-curves-ties-and-hairpins) |
| `SLR NEXT` | I E | Slur to next system | [12](#12-curves-ties-and-hairpins) |
| `FSL` | I E | Flat slur | [12](#12-curves-ties-and-hairpins) |
| `FSL PREV` | I E | Flat slur from previous system | [12](#12-curves-ties-and-hairpins) |
| `FSL NEXT` | I E | Flat slur to next system | [12](#12-curves-ties-and-hairpins) |
| `TIE` | I E | Tie matching pitches · Shift+T | [12](#12-curves-ties-and-hairpins) |
| `TIE PREV` | I E | Tie from previous system | [12](#12-curves-ties-and-hairpins) |
| `TIE NEXT` | I E | Tie to next system | [12](#12-curves-ties-and-hairpins) |
| `SYM` | E | Center curve shoulders | [12](#12-curves-ties-and-hairpins) |
| `CRE` | I E | Crescendo hairpin | [12](#12-curves-ties-and-hairpins) |
| `CRE PREV` | I E | Crescendo from previous system | [12](#12-curves-ties-and-hairpins) |
| `CRE NEXT` | I E | Crescendo to next system | [12](#12-curves-ties-and-hairpins) |
| `DIM` | I E | Diminuendo hairpin | [12](#12-curves-ties-and-hairpins) |
| `DIM PREV` | I E | Diminuendo from previous system | [12](#12-curves-ties-and-hairpins) |
| `DIM NEXT` | I E | Diminuendo to next system | [12](#12-curves-ties-and-hairpins) |
| `GLI PREV` | I E | Glissando from previous system | [12](#12-curves-ties-and-hairpins) |
| `GLI NEXT` | I E | Glissando to next system | [12](#12-curves-ties-and-hairpins) |
| `POR PREV` | I E | Portamento from previous system | [12](#12-curves-ties-and-hairpins) |
| `POR NEXT` | I E | Portamento to next system | [12](#12-curves-ties-and-hairpins) |
| `LIN PREV` | I E | Line from previous system | [12](#12-curves-ties-and-hairpins) |
| `LIN NEXT` | I E | Line to next system | [12](#12-curves-ties-and-hairpins) |

For beams see [A4](#a4-tuplets-and-beams). For voice indications use [HPT, NBN and STE](#13-point-marks-and-voice-indications).

## A7 Text, lines and spacing

Omit the label from LIN for a plain line. GLI and POR use default words unless you supply a replacement or a single hyphen. Column and event positions accept signed values from −80 to 80 sp.

| Command and arguments | Mode | Action or shortcut | Ch. |
| --- | --- | --- | --- |
| `MRK` | I E | Point mark chooser | [13](#13-point-marks-and-voice-indications) |
| `DYN <dynamic>` | I E | Dynamic | [13](#13-point-marks-and-voice-indications) |
| `TXT` | I E | Text editor | [15](#15-text-labels-and-page-titles) |
| `TXT <text>` | I E | Insert plain text | [15](#15-text-labels-and-page-titles) |
| `ALN` | E | Align text to first label | [15](#15-text-labels-and-page-titles) |
| `ARP` | I E | Arpeggio | [14](#14-lines-trills-and-ottavas) |
| `GLI <label>` | I E | Glissando | [14](#14-lines-trills-and-ottavas) |
| `POR <label>` | I E | Portamento | [14](#14-lines-trills-and-ottavas) |
| `LIN <label>` | I E | Line with label | [14](#14-lines-trills-and-ottavas) |
| `OTT <label>` | I E | Ottava line | [14](#14-lines-trills-and-ottavas) |
| `OTT <number> ABOVE` | I E | Octave line above | [14](#14-lines-trills-and-ottavas) |
| `OTT <number> BELOW` | I E | Octave line below | [14](#14-lines-trills-and-ottavas) |
| `PRP` | I E | Properties · Alt+Enter | [17](#17-properties-grid-and-house-style) |
| `SPC` | I E | Line up and justify · Space | [11](#11-spacing-and-staff-details) |
| `COL` | E | Toggle spacing handles · Ctrl+J | [11](#11-spacing-and-staff-details) |
| `COL <spaces>` | E | Set rhythmic column X | [11](#11-spacing-and-staff-details) |
| `XOF <spaces>` | E | Set selected event X | [11](#11-spacing-and-staff-details) |
| `RSP` | I E | Respace with offsets | [11](#11-spacing-and-staff-details) |
| `SPR <width>` | I E | Spacer before onset | [11](#11-spacing-and-staff-details) |
| `EXT` | E | Toggle staff guides | [11](#11-spacing-and-staff-details) |

For a centred line label choose LIN. For a label at the start and a hooked line use OTT. The three numeric labels are 8, 15 and 22.

## A8 Page composition

Distances refer to the selected publication unit unless a suffix specifies another unit. System movement and page text have separate selections. Esc leaves the current one.

| Command and arguments | Mode | Action or shortcut | Ch. |
| --- | --- | --- | --- |
| `PTX` | L | Edit page text | [15](#15-text-labels-and-page-titles) |
| `PTX CENTER <vertical position>` | L | New centered page text | [15](#15-text-labels-and-page-titles) |
| `PTX <x> <y>` | L | New page text | [15](#15-text-labels-and-page-titles) |
| `PXC` | L | Center selected page text | [15](#15-text-labels-and-page-titles) |
| `PTD` | L | Delete selected page text | [15](#15-text-labels-and-page-titles) |
| `PBK` | L | Toggle page break · B | [18](#18-slices-and-page-layout) |
| `DST` | L | Distribute systems · D | [18](#18-slices-and-page-layout) |
| `YOF <vertical offset>` | L | Vertical slice offset | [18](#18-slices-and-page-layout) |
| `RST` | L | Reset slice offset · Home | [18](#18-slices-and-page-layout) |
| `SLU` | L | Move slice earlier | [18](#18-slices-and-page-layout) |
| `SLN` | L | Move slice later | [18](#18-slices-and-page-layout) |
| `SLM <destination slice>` | L | Move slice to position | [18](#18-slices-and-page-layout) |
| `SLD` | L | Remove slice | [18](#18-slices-and-page-layout) |

Use PTX without coordinates to edit selected page text or begin a title. Use SLC and a number to navigate without moving any slice.

## B1 Articulations and pauses

Use MRK or enter the code at a written onset. Ordinary point signs repeat across an event range. I and E mean Input and Engrave. The glyph column identifies the music-font character.

| Code | Name in the chooser | Glyph | Mode |
| --- | --- | --- | --- |
| `ACC` | Accent | U+E4A0 | I E |
| `STA` | Staccato | U+E4A2 | I E |
| `TEN` | Tenuto | U+E4A4 | I E |
| `STI` | Staccatissimo | U+E4A6 | I E |
| `MAR` | Marcato | U+E4AC | I E |
| `FER` | Fermata | U+E4C0 | I E |
| `WED` | Staccatissimo wedge | U+E4A8 | I E |
| `STR` | Staccatissimo stroke | U+E4AA | I E |
| `MST` | Marcato-staccato | U+E4AE | I E |
| `TST` | Tenuto-staccato | U+E4B2 | I E |
| `SFR` | Short fermata | U+E4C4 | I E |
| `LFR` | Long fermata | U+E4C6 | I E |
| `VFR` | Very long fermata | U+E4C8 | I E |
| `M4B0` | Accent Staccato | U+E4B0 | I E |
| `M4B4` | Tenuto Accent | U+E4B4 | I E |
| `M4B6` | Stress | U+E4B6 | I E |
| `M4B8` | Unstress | U+E4B8 | I E |
| `M4BA` | Laissez Vibrer | U+E4BA | I E |
| `M4BC` | Marcato Tenuto | U+E4BC | I E |
| `M4C2` | Fermata Very Short | U+E4C2 | I E |
| `M4CA` | Fermata Long Henze | U+E4CA | I E |
| `M4CC` | Fermata Short Henze | U+E4CC | I E |

## B2 Ornaments and breaths

For the standalone trill choose TR. Use LIN tr to add a wavy extension. Breath marks and caesuras leave metrical time unchanged. The bundled font lacks M4D7 (*). Its availability depends on the music font.

| Code | Name in the chooser | Glyph | Mode |
| --- | --- | --- | --- |
| `TR` | Trill | U+E566 | I E |
| `TURN` | Turn | U+E567 | I E |
| `MOR` | Mordent | U+E56D | I E |
| `INV` | Inverted turn | U+E568 | I E |
| `TRN` | Slashed turn | U+E569 | I E |
| `TRS` | Turn up | U+E56A | I E |
| `SHT` | Short trill | U+E56C | I E |
| `M56B` | Turn Up S | U+E56B | I E |
| `M56E` | Tremblement | U+E56E | I E |
| `M56F` | Haydn | U+E56F | I E |
| `M570` | Port De Voix V | U+E570 | I E |
| `M571` | Right Facing Half Circle | U+E571 | I E |
| `M572` | Left Facing Half Circle | U+E572 | I E |
| `M573` | Right Facing Hook | U+E573 | I E |
| `M574` | Left Facing Hook | U+E574 | I E |
| `M581` | Comma | U+E581 | I E |
| `M582` | Shake3 | U+E582 | I E |
| `M584` | Shake Muffat1 | U+E584 | I E |
| `M587` | Schleifer | U+E587 | I E |
| `M588` | Pince Couperin | U+E588 | I E |
| `M589` | Tremblement Couperin | U+E589 | I E |
| `M5E4` | Jazz Turn | U+E5E4 | I E |
| `M4CE` | Breath Mark Comma | U+E4CE | I E |
| `M4CF` | Breath Mark Tick | U+E4CF | I E |
| `M4D0` | Breath Mark Upbow | U+E4D0 | I E |
| `M4D1` | Caesura | U+E4D1 | I E |
| `M4D2` | Caesura Thick | U+E4D2 | I E |
| `M4D3` | Caesura Short | U+E4D3 | I E |
| `M4D4` | Caesura Curved | U+E4D4 | I E |
| `M4D5` | Breath Mark Salzedo | U+E4D5 | I E |
| `M4D6` | Curlew Sign | U+E4D6 | I E |
| `M4D7` | Caesura Single Stroke | U+E4D7 | I E |

## B3 Winds and brass

Select a written onset. Open MRK to preview available glyphs in the active music font, or type a code. Check the placement and use X to flip a selected mark.

| Code | Name in the chooser | Glyph | Mode |
| --- | --- | --- | --- |
| `M5E5` | Mute Closed | U+E5E5 | I E |
| `M5E6` | Mute Half Closed | U+E5E6 | I E |
| `M5E7` | Mute Open | U+E5E7 | I E |
| `M5E8` | Harmon Mute Closed | U+E5E8 | I E |
| `M5EF` | Valve Trill | U+E5EF | I E |
| `M5F0` | Double Tongue | U+E5F0 | I E |
| `M5F2` | Triple Tongue | U+E5F2 | I E |
| `M5FB` | Flat Embouchure | U+E5FB | I E |
| `M5FC` | Sharp Embouchure | U+E5FC | I E |
| `M5FD` | Relaxed Embouchure | U+E5FD | I E |
| `M5FE` | Less Relaxed Embouchure | U+E5FE | I E |
| `M5FF` | Tight Embouchure | U+E5FF | I E |
| `M600` | Less Tight Embouchure | U+E600 | I E |
| `M601` | Very Tight Embouchure | U+E601 | I E |
| `M602` | Weak Air Pressure | U+E602 | I E |
| `M603` | Strong Air Pressure | U+E603 | I E |
| `M604` | Reed Position Normal | U+E604 | I E |
| `M605` | Reed Position Out | U+E605 | I E |
| `M606` | Reed Position In | U+E606 | I E |
| `M60A` | Mouthpiece Pop | U+E60A | I E |
| `M60B` | Rim Only | U+E60B | I E |

## B4 Bowing and strings

Bowing signs are attached to musical events. Use the staff or event selection to choose their anchor. Use a separate slur for a span.

| Code | Name in the chooser | Glyph | Mode |
| --- | --- | --- | --- |
| `DBW` | Down bow | U+E610 | I E |
| `UBW` | Up bow | U+E612 | I E |
| `HAR` | Harmonic | U+E614 | I E |
| `MUT` | Mute on | U+E616 | I E |
| `UMT` | Mute off | U+E617 | I E |
| `M615` | Half Harmonic | U+E615 | I E |
| `M618` | Bow Behind Bridge | U+E618 | I E |
| `M619` | Bow On Bridge | U+E619 | I E |
| `M61A` | Bow On Tailpiece | U+E61A | I E |
| `M61B` | Overpressure Down Bow | U+E61B | I E |
| `M61C` | Overpressure Up Bow | U+E61C | I E |
| `M61D` | Overpressure Possibile Down Bow | U+E61D | I E |
| `M61E` | Overpressure Possibile Up Bow | U+E61E | I E |
| `M61F` | Overpressure No Direction | U+E61F | I E |
| `M620` | Jete | U+E620 | I E |
| `M622` | Fouette | U+E622 | I E |
| `M624` | Thumb Position | U+E624 | I E |
| `M626` | Change Bow Direction | U+E626 | I E |
| `M627` | Bow Behind Bridge One String | U+E627 | I E |
| `M628` | Bow Behind Bridge Two Strings | U+E628 | I E |
| `M629` | Bow Behind Bridge Three Strings | U+E629 | I E |
| `M62A` | Bow Behind Bridge Four Strings | U+E62A | I E |
| `M631` | Snap Pizzicato | U+E631 | I E |
| `M632` | Buzz Pizzicato | U+E632 | I E |
| `M633` | Left Hand Pizzicato | U+E633 | I E |
| `M636` | With Fingernails | U+E636 | I E |
| `M637` | Fingernail Flick | U+E637 | I E |
| `M638` | Damp | U+E638 | I E |
| `M639` | Damp All | U+E639 | I E |
| `M63A` | Plectrum | U+E63A | I E |

## B5 Voice and other indications

Use HPT or NBN on a single onset for an opening mark. On a range these two codes place a pair. STE always places the closing corner alone. See [voice indications](#13-point-marks-and-voice-indications).

| Code | Name in the chooser | Glyph | Mode |
| --- | --- | --- | --- |
| `M640` | Mouth Closed | U+E640 | I E |
| `M641` | Mouth Slightly Open | U+E641 | I E |
| `M642` | Mouth Open | U+E642 | I E |
| `M643` | Mouth Wide Open | U+E643 | I E |
| `M644` | Mouth Pursed | U+E644 | I E |
| `M645` | Sprechgesang | U+E645 | I E |
| `M646` | Sussurando | U+E646 | I E |
| `M647` | Nasal Voice | U+E647 | I E |
| `M648` | Tongue Click Stockhausen | U+E648 | I E |
| `M649` | Finger Click Stockhausen | U+E649 | I E |
| `M64A` | Tongue Finger Click Stockhausen | U+E64A | I E |
| `M64B` | Halb Gesungen | U+E64B | I E |
| `HPT` | Hauptstimme | U+E860 | I E |
| `NBN` | Nebenstimme | U+E861 | I E |
| `STE` | End of Stimme | U+E863 | I E |

## C1 Files, navigation and Layout

Use the keys on the score unless a field or dialog is specified. S = Setup, I = Input, E = Engrave and L = Layout. A plus sign joins simultaneous keys.

| Key or gesture | Mode | Operation |
| --- | --- | --- |
| `Ctrl+N` | All | New draft · File menu |
| `Ctrl+O` | All | Open project · File menu |
| `Ctrl+S` | All | Save project · File menu |
| `Ctrl+Shift+S` | All | Save project as · File menu |
| `Ctrl+P` | I E L | Print · Page in Layout, selected slice elsewhere |
| `File menu` | I E L | Export · Page in Layout or slice in Input and Engrave |
| `F8` | All | Toggle tool palette · Click group headings to collapse or expand |
| `Up / Down` | All | Recall command history · In the command field |
| `/` | I E L | Focus command field · Type a command and press Enter |
| `Ctrl+Z` | I E L | Undo · Layout has its own placement history |
| `Ctrl+Shift+Z` | I E L | Redo · Ctrl+Y also works on the canvas |
| `Shift+F5` | S I E | Edit current system · Finish the current prompt first |
| `Ctrl+wheel` |  | Zoom · Middle drag to pan |
| `PgUp / PgDn` | L | Change page · Ctrl for previous or next slice |
| `Shift+click` | L | Extend system selection · On the same page |
| `Enter` | L | Edit selected page text · With a slice selected, return to Engrave |
| `Up / Down` | L | Move system or page text · Hold Shift for a larger step |
| `F1` | All | Search commands or insert syntax |
| `F2 / F3 / F4 / F5` | All | Setup, Input, Engrave, Layout |
| `F11` | All | Alternate Layout key |
| `F12` | All | Show command history |
| `B / D / Home` | L | Break page, distribute, reset slice |
| `H / Delete` | L | Hide or remove selected page text |

## C2 Pitch entry and selection

Use the keys on the score unless a field or dialog is specified. S = Setup, I = Input, E = Engrave and L = Layout. A plus sign joins simultaneous keys.

| Key or gesture | Mode | Operation |
| --- | --- | --- |
| `A to G` | I | Choose pitch · Up and Down also change pitch |
| `[ or ]` | I | Change octave · Choose pitch before duration |
| `1 to 8` | I | Note duration · 8 whole, 7 half, 6 quarter, 5 eighth, 4 sixteenth |
| `R` | I | Rest · Then choose duration |
| `Shift+R` | I | Repeat event · Input |
| `0` | I | Natural accidental · Before duration |
| `-` | I | Flat accidental · Before duration |
| `=` | I | Sharp accidental · Before duration |
| `Period` | I | Add rhythm dot · After duration |
| `Shift+Del` | I | Remove chord member · Input |
| `Alt+Up / Alt+Down` | E | Move display staff · Step from each head's current staff |
| `Alt+Home` | E | Restore display staff · Return selected heads to their source |
| `Double-click head` | E | Select individual pitch · Shift extends in chord, Ctrl toggles across chords |
| `Shift+Up/Down` | I E | Switch staff · On the score |
| `Shift+Left/Right` | I E | Extend selection · Or drag across notes |
| `F7` | I E | Cycle marks · Ctrl+F7 for local marks |
| `Ctrl+Up/Down` | I | Move pointed pitch one step |
| `Backspace / Delete` | I | Previous or current event |
| `Tab` | I | Toggle chord entry |
| `Shift+B` | I E | Start or apply a beam |
| `Shift+S / Shift+T` | I E | Slur or tie |
| `X` | I E | Flip the active object |
| `H / Shift+H` | I E | Hide, or Hide and Neglect |

## C3 Handles and positioning

Use the keys on the score unless a field or dialog is specified. S = Setup, I = Input, E = Engrave and L = Layout. A plus sign joins simultaneous keys.

| Key or gesture | Mode | Operation |
| --- | --- | --- |
| `F6` | E | Switch notes and beams · Engrave |
| `Drag ruler tick` | E | Move rhythmic column · COL view. Left or Right to nudge. Home resets. |
| `Drag staff letter tab` | E | Move one voice event · COL view. Tab cycles voices. Esc closes. |
| `Shift+Left/Right` | E | Previous or next column · In the spacing ruler |
| `Ctrl+Tab` | E | Cycle note parts · Heads, accidentals, dots, whole event. Shift reverses. |
| `Shift+F9` | E | Select augmentation dots · Left and Right nudge. Home resets. |
| `Click a dot` | E | Select augmentation dots · Drag or use Left/Right. Home resets. Esc exits. |
| `F9` | E | Select accidental · Tab cycles. Left and Right nudge. Home resets. |
| `Ctrl+Left/Right` | E | Move onset · Home resets |
| `Ctrl+Up/Down` | E | Adjust stem tip · Ctrl+Home resets |
| `Tab` | E | Cycle editing handles · On a beam or slur |
| `Ctrl+J` | E | Toggle column handles |
| `Alt+Enter` | I E | Full properties dialog |
| `Ctrl+F6` | S E | Focus property rows |
| `Double-click` | E | Select a part of an ottava, tuplet or signature |
| `Home` | E | Reset the selected offset |
| `Shift+Tab` | E | Cycle backwards through handles |
| `Shift+click` | I E | Extend a range or toggle marks |
| `Space` | I E | Line up and justify |
| `Ctrl+Enter` | Text | Apply text, Enter inserts a line |
| `Esc` | All | Cancel a drag, prompt or selection |

## D1 Index from symbols to Diminuendo

Read down each column. Choose a term for its explanation or a command code for its reference table.

| Entry | Entry | Entry |
| --- | --- | --- |
| [?](#01-finding-your-way) | [Bow Behind Bridge Two Strings](#b4-bowing-and-strings) | [Clef changes](#04-clefs-and-staff-groups) |
| [ACC](#b1-articulations-and-pauses) | [Bow On Bridge](#b4-bowing-and-strings) | [CLF](#a2-staff-setup-and-signatures) |
| [Accent](#b1-articulations-and-pauses) | [Bow On Tailpiece](#b4-bowing-and-strings) | [COL](#a7-text-lines-and-spacing) |
| [Accent Staccato](#b1-articulations-and-pauses) | [Braces](#04-clefs-and-staff-groups) | [Columns](#11-spacing-and-staff-details) |
| [Accidental offsets](#11-spacing-and-staff-details) | [Brackets](#04-clefs-and-staff-groups) | [Comma](#b2-ornaments-and-breaths) |
| [Accidentals](#05-pitch-and-duration) | [BRC](#a3-grouping-and-note-entry) | [Command field](#01-finding-your-way) |
| [Alignment](#11-spacing-and-staff-details) | [Breaks, page](#18-slices-and-page-layout) | [Copy and paste](#07-select-copy-and-repeat) |
| [ALN](#a7-text-lines-and-spacing) | [Breath Mark Comma](#b2-ornaments-and-breaths) | [Courtesy changes](#03-bars-and-signatures) |
| [ARP](#a7-text-lines-and-spacing) | [Breath Mark Salzedo](#b2-ornaments-and-breaths) | [CPY](#a5-selection-and-display) |
| [Arpeggios](#14-lines-trills-and-ottavas) | [Breath Mark Tick](#b2-ornaments-and-breaths) | [CRE](#a6-phrasing-and-continuations) |
| [ASM](#01-finding-your-way) | [Breath Mark Upbow](#b2-ornaments-and-breaths) | [Crescendo](#12-curves-ties-and-hairpins) |
| [Augmentation dots](#11-spacing-and-staff-details) | [BRK](#a3-grouping-and-note-entry) | [Cross-staff notation](#08-voices-and-display-staves) |
| [Auto defaults](#17-properties-grid-and-house-style) | [BSB](#a4-tuplets-and-beams) | [CUE](#a3-grouping-and-note-entry) |
| [BAR](#a2-staff-setup-and-signatures) | [Buzz Pizzicato](#b4-bowing-and-strings) | [Cue notes](#09-grace-notes-cues-and-tuplets) |
| [Bar count](#03-bars-and-signatures) | [Caesura](#b2-ornaments-and-breaths) | [Curlew Sign](#b2-ornaments-and-breaths) |
| [Barlines](#04-clefs-and-staff-groups) | [Caesura Curved](#b2-ornaments-and-breaths) | [Damp](#b4-bowing-and-strings) |
| [Beaming rests](#10-beams-stems-and-tremolos) | [Caesura Short](#b2-ornaments-and-breaths) | [Damp All](#b4-bowing-and-strings) |
| [Beams](#10-beams-stems-and-tremolos) | [Caesura Single Stroke](#b2-ornaments-and-breaths) | [Dashes and hooks](#14-lines-trills-and-ottavas) |
| [BEM](#a4-tuplets-and-beams) | [Caesura Thick](#b2-ornaments-and-breaths) | [DBW](#b4-bowing-and-strings) |
| [BLC](#a2-staff-setup-and-signatures) | [Centre a title](#15-text-labels-and-page-titles) | [DEL](#a5-selection-and-display) |
| [BLN](#a2-staff-setup-and-signatures) | [Change Bow Direction](#b4-bowing-and-strings) | [Delete](#07-select-copy-and-repeat) |
| [Bow Behind Bridge](#b4-bowing-and-strings) | [CHD](#a3-grouping-and-note-entry) | [DEV](#a5-selection-and-display) |
| [Bow Behind Bridge Four Strings](#b4-bowing-and-strings) | [Chord members](#08-voices-and-display-staves) | [DIM](#a6-phrasing-and-continuations) |
| [Bow Behind Bridge One String](#b4-bowing-and-strings) | [Chords](#06-chords-and-rests) | [Diminuendo](#12-curves-ties-and-hairpins) |
| [Bow Behind Bridge Three Strings](#b4-bowing-and-strings) | [CLC](#a2-staff-setup-and-signatures) |   |

## D2 Index from Display staff to LAY

Read down each column. Choose a term for its explanation or a command code for its reference table.

| Entry | Entry | Entry |
| --- | --- | --- |
| [Display staff](#08-voices-and-display-staves) | [FLP](#a5-selection-and-display) | [Hide and Neglect](#16-visibility-and-tape) |
| [DONE](#a2-staff-setup-and-signatures) | [Font and kerning](#15-text-labels-and-page-titles) | [HIS](#a1-workspaces-and-projects) |
| [Double Tongue](#b3-winds-and-brass) | [Fouette](#b4-bowing-and-strings) | [HISTORY](#01-finding-your-way) |
| [Down bow](#b4-bowing-and-strings) | [French beaming](#10-beams-stems-and-tremolos) | [History](#01-finding-your-way) |
| [DST](#a8-page-composition) | [FSL](#a6-phrasing-and-continuations) | [HNG](#a5-selection-and-display) |
| [Duration keys](#05-pitch-and-duration) | [FST](#a5-selection-and-display) | [House Style](#17-properties-grid-and-house-style) |
| [DYN](#a7-text-lines-and-spacing) | [GAP](#a2-staff-setup-and-signatures) | [HPT](#b5-voice-and-other-indications) |
| [Dynamics](#13-point-marks-and-voice-indications) | [Gaps between staves](#02-staves-and-system-dimensions) | [HR](#a3-grouping-and-note-entry) |
| [EDGE](#a2-staff-setup-and-signatures) | [GLI](#a6-phrasing-and-continuations) | [HST](#a1-workspaces-and-projects) |
| [End of Stimme](#b5-voice-and-other-indications) | [Glissando](#14-lines-trills-and-ottavas) | [IN](#01-finding-your-way) |
| [ENG](#a1-workspaces-and-projects) | [GRA](#a3-grouping-and-note-entry) | [INP](#a1-workspaces-and-projects) |
| [ENGRAVE](#01-finding-your-way) | [Grace notes](#09-grace-notes-cues-and-tuplets) | [INPUT](#01-finding-your-way) |
| [Export](#19-saving-printing-and-troubleshooting) | [Grid](#17-properties-grid-and-house-style) | [Input](#05-pitch-and-duration) |
| [EXT](#a7-text-lines-and-spacing) | [GRP](#a4-tuplets-and-beams) | [Inspector](#17-properties-grid-and-house-style) |
| [FER](#b1-articulations-and-pauses) | [GRS](#a3-grouping-and-note-entry) | [INV](#b2-ornaments-and-breaths) |
| [Fermata](#b1-articulations-and-pauses) | [Hairpins](#12-curves-ties-and-hairpins) | [Inverted turn](#b2-ornaments-and-breaths) |
| [Fermata Long Henze](#b1-articulations-and-pauses) | [Halb Gesungen](#b5-voice-and-other-indications) | [Jazz Turn](#b2-ornaments-and-breaths) |
| [Fermata Short Henze](#b1-articulations-and-pauses) | [Half Harmonic](#b4-bowing-and-strings) | [Jete](#b4-bowing-and-strings) |
| [Fermata Very Short](#b1-articulations-and-pauses) | [HAR](#b4-bowing-and-strings) | [KBD](#a1-workspaces-and-projects) |
| [Files and compatibility](#19-saving-printing-and-troubleshooting) | [Harmon Mute Closed](#b3-winds-and-brass) | [Key signatures](#03-bars-and-signatures) |
| [Finger Click Stockhausen](#b5-voice-and-other-indications) | [Harmonic](#b4-bowing-and-strings) | [KSC](#a2-staff-setup-and-signatures) |
| [Fingernail Flick](#b4-bowing-and-strings) | [Hauptstimme](#b5-voice-and-other-indications) | [KSG](#a2-staff-setup-and-signatures) |
| [Flat Embouchure](#b3-winds-and-brass) | [Haydn](#b2-ornaments-and-breaths) | [Laissez Vibrer](#b1-articulations-and-pauses) |
| [Flip](#07-select-copy-and-repeat) | [HELP](#01-finding-your-way) | [LAY](#a1-workspaces-and-projects) |
| [FLM](#a5-selection-and-display) | [HID](#a5-selection-and-display) |   |

## D3 Index from LAYOUT to M61D

Read down each column. Choose a term for its explanation or a command code for its reference table.

| Entry | Entry | Entry |
| --- | --- | --- |
| [LAYOUT](#01-finding-your-way) | [M4D2](#b2-ornaments-and-breaths) | [M5EF](#b3-winds-and-brass) |
| [Layout](#18-slices-and-page-layout) | [M4D3](#b2-ornaments-and-breaths) | [M5F0](#b3-winds-and-brass) |
| [LBL](#a3-grouping-and-note-entry) | [M4D4](#b2-ornaments-and-breaths) | [M5F2](#b3-winds-and-brass) |
| [Ledger lines](#17-properties-grid-and-house-style) | [M4D5](#b2-ornaments-and-breaths) | [M5FB](#b3-winds-and-brass) |
| [Left Facing Half Circle](#b2-ornaments-and-breaths) | [M4D6](#b2-ornaments-and-breaths) | [M5FC](#b3-winds-and-brass) |
| [Left Facing Hook](#b2-ornaments-and-breaths) | [M4D7](#b2-ornaments-and-breaths) | [M5FD](#b3-winds-and-brass) |
| [Left Hand Pizzicato](#b4-bowing-and-strings) | [M56B](#b2-ornaments-and-breaths) | [M5FE](#b3-winds-and-brass) |
| [Less Relaxed Embouchure](#b3-winds-and-brass) | [M56E](#b2-ornaments-and-breaths) | [M5FF](#b3-winds-and-brass) |
| [Less Tight Embouchure](#b3-winds-and-brass) | [M56F](#b2-ornaments-and-breaths) | [M600](#b3-winds-and-brass) |
| [LFR](#b1-articulations-and-pauses) | [M570](#b2-ornaments-and-breaths) | [M601](#b3-winds-and-brass) |
| [LIN](#a6-phrasing-and-continuations) | [M571](#b2-ornaments-and-breaths) | [M602](#b3-winds-and-brass) |
| [Long fermata](#b1-articulations-and-pauses) | [M572](#b2-ornaments-and-breaths) | [M603](#b3-winds-and-brass) |
| [M4B0](#b1-articulations-and-pauses) | [M573](#b2-ornaments-and-breaths) | [M604](#b3-winds-and-brass) |
| [M4B4](#b1-articulations-and-pauses) | [M574](#b2-ornaments-and-breaths) | [M605](#b3-winds-and-brass) |
| [M4B6](#b1-articulations-and-pauses) | [M581](#b2-ornaments-and-breaths) | [M606](#b3-winds-and-brass) |
| [M4B8](#b1-articulations-and-pauses) | [M582](#b2-ornaments-and-breaths) | [M60A](#b3-winds-and-brass) |
| [M4BA](#b1-articulations-and-pauses) | [M584](#b2-ornaments-and-breaths) | [M60B](#b3-winds-and-brass) |
| [M4BC](#b1-articulations-and-pauses) | [M587](#b2-ornaments-and-breaths) | [M615](#b4-bowing-and-strings) |
| [M4C2](#b1-articulations-and-pauses) | [M588](#b2-ornaments-and-breaths) | [M618](#b4-bowing-and-strings) |
| [M4CA](#b1-articulations-and-pauses) | [M589](#b2-ornaments-and-breaths) | [M619](#b4-bowing-and-strings) |
| [M4CC](#b1-articulations-and-pauses) | [M5E4](#b2-ornaments-and-breaths) | [M61A](#b4-bowing-and-strings) |
| [M4CE](#b2-ornaments-and-breaths) | [M5E5](#b3-winds-and-brass) | [M61B](#b4-bowing-and-strings) |
| [M4CF](#b2-ornaments-and-breaths) | [M5E6](#b3-winds-and-brass) | [M61C](#b4-bowing-and-strings) |
| [M4D0](#b2-ornaments-and-breaths) | [M5E7](#b3-winds-and-brass) | [M61D](#b4-bowing-and-strings) |
| [M4D1](#b2-ornaments-and-breaths) | [M5E8](#b3-winds-and-brass) |   |

## D4 Index from M61E to Page text

Read down each column. Choose a term for its explanation or a command code for its reference table.

| Entry | Entry | Entry |
| --- | --- | --- |
| [M61E](#b4-bowing-and-strings) | [M647](#b5-voice-and-other-indications) | [MUT](#b4-bowing-and-strings) |
| [M61F](#b4-bowing-and-strings) | [M648](#b5-voice-and-other-indications) | [Mute Closed](#b3-winds-and-brass) |
| [M620](#b4-bowing-and-strings) | [M649](#b5-voice-and-other-indications) | [Mute Half Closed](#b3-winds-and-brass) |
| [M622](#b4-bowing-and-strings) | [M64A](#b5-voice-and-other-indications) | [Mute off](#b4-bowing-and-strings) |
| [M624](#b4-bowing-and-strings) | [M64B](#b5-voice-and-other-indications) | [Mute on](#b4-bowing-and-strings) |
| [M626](#b4-bowing-and-strings) | [MAR](#b1-articulations-and-pauses) | [Mute Open](#b3-winds-and-brass) |
| [M627](#b4-bowing-and-strings) | [Marcato](#b1-articulations-and-pauses) | [Nasal Voice](#b5-voice-and-other-indications) |
| [M628](#b4-bowing-and-strings) | [Marcato Tenuto](#b1-articulations-and-pauses) | [NBN](#b5-voice-and-other-indications) |
| [M629](#b4-bowing-and-strings) | [Marcato-staccato](#b1-articulations-and-pauses) | [Nebenstimme](#b5-voice-and-other-indications) |
| [M62A](#b4-bowing-and-strings) | [Marks](#13-point-marks-and-voice-indications) | [Nested tuplets](#09-grace-notes-cues-and-tuplets) |
| [M631](#b4-bowing-and-strings) | [Masks](#16-visibility-and-tape) | [Notes](#05-pitch-and-duration) |
| [M632](#b4-bowing-and-strings) | [MBR](#a3-grouping-and-note-entry) | [NXS](#a1-workspaces-and-projects) |
| [M633](#b4-bowing-and-strings) | [Meter](#03-bars-and-signatures) | [NXT](#a1-workspaces-and-projects) |
| [M636](#b4-bowing-and-strings) | [MGN](#a1-workspaces-and-projects) | [Offset, event](#11-spacing-and-staff-details) |
| [M637](#b4-bowing-and-strings) | [MOR](#b2-ornaments-and-breaths) | [OTT](#a7-text-lines-and-spacing) |
| [M638](#b4-bowing-and-strings) | [Mordent](#b2-ornaments-and-breaths) | [Ottavas](#14-lines-trills-and-ottavas) |
| [M639](#b4-bowing-and-strings) | [Mouth Closed](#b5-voice-and-other-indications) | [Overpressure Down Bow](#b4-bowing-and-strings) |
| [M63A](#b4-bowing-and-strings) | [Mouth Open](#b5-voice-and-other-indications) | [Overpressure No Direction](#b4-bowing-and-strings) |
| [M640](#b5-voice-and-other-indications) | [Mouth Pursed](#b5-voice-and-other-indications) | [Overpressure Possibile Down Bow](#b4-bowing-and-strings) |
| [M641](#b5-voice-and-other-indications) | [Mouth Slightly Open](#b5-voice-and-other-indications) | [Overpressure Possibile Up Bow](#b4-bowing-and-strings) |
| [M642](#b5-voice-and-other-indications) | [Mouth Wide Open](#b5-voice-and-other-indications) | [Overpressure Up Bow](#b4-bowing-and-strings) |
| [M643](#b5-voice-and-other-indications) | [Mouthpiece Pop](#b3-winds-and-brass) | [PAG](#a1-workspaces-and-projects) |
| [M644](#b5-voice-and-other-indications) | [Movement and zoom](#01-finding-your-way) | [Page dimensions](#18-slices-and-page-layout) |
| [M645](#b5-voice-and-other-indications) | [MRK](#a7-text-lines-and-spacing) | [Page text](#15-text-labels-and-page-titles) |
| [M646](#b5-voice-and-other-indications) | [MST](#b1-articulations-and-pauses) |   |

## D5 Index from Pair voices to Stems

Read down each column. Choose a term for its explanation or a command code for its reference table.

| Entry | Entry | Entry |
| --- | --- | --- |
| [Pair voices](#08-voices-and-display-staves) | [Relaxed Embouchure](#b3-winds-and-brass) | [Slashed turn](#b2-ornaments-and-breaths) |
| [Paste](#07-select-copy-and-repeat) | [Repeat](#07-select-copy-and-repeat) | [SLC](#a1-workspaces-and-projects) |
| [PBK](#a8-page-composition) | [Rests](#06-chords-and-rests) | [SLD](#a8-page-composition) |
| [PDF](#19-saving-printing-and-troubleshooting) | [Right Facing Half Circle](#b2-ornaments-and-breaths) | [Slices](#18-slices-and-page-layout) |
| [Pince Couperin](#b2-ornaments-and-breaths) | [Right Facing Hook](#b2-ornaments-and-breaths) | [SLM](#a8-page-composition) |
| [Pitch](#05-pitch-and-duration) | [Rim Only](#b3-winds-and-brass) | [SLN](#a8-page-composition) |
| [Plate](#02-staves-and-system-dimensions) | [RPT](#a5-selection-and-display) | [SLR](#a6-phrasing-and-continuations) |
| [Plectrum](#b4-bowing-and-strings) | [RSP](#a7-text-lines-and-spacing) | [SLU](#a8-page-composition) |
| [PLT](#a2-staff-setup-and-signatures) | [RST](#a8-page-composition) | [Slurs](#12-curves-ties-and-hairpins) |
| [POR](#a6-phrasing-and-continuations) | [Save As](#19-saving-printing-and-troubleshooting) | [Snap Pizzicato](#b4-bowing-and-strings) |
| [Port De Voix V](#b2-ornaments-and-breaths) | [SBL](#a2-staff-setup-and-signatures) | [SO](#a4-tuplets-and-beams) |
| [Portamento](#14-lines-trills-and-ottavas) | [Schleifer](#b2-ornaments-and-breaths) | [Spacing](#11-spacing-and-staff-details) |
| [PRE](#a1-workspaces-and-projects) | [SD](#a4-tuplets-and-beams) | [SPC](#a7-text-lines-and-spacing) |
| [Printing](#19-saving-printing-and-troubleshooting) | [SEL](#a5-selection-and-display) | [SPR](#a7-text-lines-and-spacing) |
| [Properties](#17-properties-grid-and-house-style) | [Selection](#07-select-copy-and-repeat) | [Sprechgesang](#b5-voice-and-other-indications) |
| [PRP](#a7-text-lines-and-spacing) | [SET](#a1-workspaces-and-projects) | [STA](#b1-articulations-and-pauses) |
| [PST](#a5-selection-and-display) | [SETUP](#01-finding-your-way) | [Staccatissimo](#b1-articulations-and-pauses) |
| [PTD](#a8-page-composition) | [SFR](#b1-articulations-and-pauses) | [Staccatissimo stroke](#b1-articulations-and-pauses) |
| [PTX](#a8-page-composition) | [Shake Muffat1](#b2-ornaments-and-breaths) | [Staccatissimo wedge](#b1-articulations-and-pauses) |
| [PXC](#a8-page-composition) | [Shake3](#b2-ornaments-and-breaths) | [Staccato](#b1-articulations-and-pauses) |
| [RAS](#a2-staff-setup-and-signatures) | [Sharp Embouchure](#b3-winds-and-brass) | [Staff labels](#15-text-labels-and-page-titles) |
| [Rastral](#02-staves-and-system-dimensions) | [Short fermata](#b1-articulations-and-pauses) | [Staff lines](#02-staves-and-system-dimensions) |
| [Reed Position In](#b3-winds-and-brass) | [Short trill](#b2-ornaments-and-breaths) | [STE](#b5-voice-and-other-indications) |
| [Reed Position Normal](#b3-winds-and-brass) | [SHT](#b2-ornaments-and-breaths) | [Stems](#10-beams-stems-and-tremolos) |
| [Reed Position Out](#b3-winds-and-brass) | [Signatures](#03-bars-and-signatures) |   |

## D6 Index from STI to Zoom

Read down each column. Choose a term for its explanation or a command code for its reference table.

| Entry | Entry | Entry |
| --- | --- | --- |
| [STI](#b1-articulations-and-pauses) | [TR2](#a4-tuplets-and-beams) | [UMT](#b4-bowing-and-strings) |
| [STR](#b1-articulations-and-pauses) | [Tremblement](#b2-ornaments-and-breaths) | [UNB](#a4-tuplets-and-beams) |
| [Stress](#b1-articulations-and-pauses) | [Tremblement Couperin](#b2-ornaments-and-breaths) | [Undo](#07-select-copy-and-repeat) |
| [Strong Air Pressure](#b3-winds-and-brass) | [Tremolos](#10-beams-stems-and-tremolos) | [Units](#18-slices-and-page-layout) |
| [SU](#a4-tuplets-and-beams) | [Trill](#b2-ornaments-and-breaths) | [Unstress](#b1-articulations-and-pauses) |
| [Sussurando](#b5-voice-and-other-indications) | [Trill lines](#14-lines-trills-and-ottavas) | [UNT](#a1-workspaces-and-projects) |
| [SYM](#a6-phrasing-and-continuations) | [Triple Tongue](#b3-winds-and-brass) | [Up bow](#b4-bowing-and-strings) |
| [SYS](#a2-staff-setup-and-signatures) | [TRM](#a4-tuplets-and-beams) | [Valve Trill](#b3-winds-and-brass) |
| [System continuations](#12-curves-ties-and-hairpins) | [TRN](#b2-ornaments-and-breaths) | [Very long fermata](#b1-articulations-and-pauses) |
| [Tape](#16-visibility-and-tape) | [Troubleshooting](#19-saving-printing-and-troubleshooting) | [Very Tight Embouchure](#b3-winds-and-brass) |
| [TAPE](#a5-selection-and-display) | [TRS](#b2-ornaments-and-breaths) | [VFR](#b1-articulations-and-pauses) |
| [TEN](#b1-articulations-and-pauses) | [TSC](#a2-staff-setup-and-signatures) | [VIS](#a2-staff-setup-and-signatures) |
| [Tenuto](#b1-articulations-and-pauses) | [TSG](#a2-staff-setup-and-signatures) | [Visibility](#16-visibility-and-tape) |
| [Tenuto Accent](#b1-articulations-and-pauses) | [TST](#b1-articulations-and-pauses) | [VOI](#a3-grouping-and-note-entry) |
| [Tenuto-staccato](#b1-articulations-and-pauses) | [TUB](#a4-tuplets-and-beams) | [Voices](#08-voices-and-display-staves) |
| [Text](#15-text-labels-and-page-titles) | [TUN](#a4-tuplets-and-beams) | [Wavy lines](#14-lines-trills-and-ottavas) |
| [Thumb Position](#b4-bowing-and-strings) | [TUP](#a4-tuplets-and-beams) | [Weak Air Pressure](#b3-winds-and-brass) |
| [TIE](#a6-phrasing-and-continuations) | [Tuplets](#09-grace-notes-cues-and-tuplets) | [WED](#b1-articulations-and-pauses) |
| [Ties](#12-curves-ties-and-hairpins) | [Turn](#b2-ornaments-and-breaths) | [With Fingernails](#b4-bowing-and-strings) |
| [Tight Embouchure](#b3-winds-and-brass) | [TURN](#b2-ornaments-and-breaths) | [XOF](#a7-text-lines-and-spacing) |
| [Tongue Click Stockhausen](#b5-voice-and-other-indications) | [Turn up](#b2-ornaments-and-breaths) | [XST](#a5-selection-and-display) |
| [Tongue Finger Click Stockhausen](#b5-voice-and-other-indications) | [Turn Up S](#b2-ornaments-and-breaths) | [YOF](#a8-page-composition) |
| [TOP](#a2-staff-setup-and-signatures) | [TXT](#a7-text-lines-and-spacing) | [Zoom](#01-finding-your-way) |
| [TR](#b2-ornaments-and-breaths) | [UBW](#b4-bowing-and-strings) |   |
