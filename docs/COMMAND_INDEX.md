# Ursus 0.3.0 Beta 1 command index

For the current preview, see the [0.3.0 manual](manuals/Ursus-0.3.0.md), [command matrix](manuals/Ursus-0.3.0.md#a1-workspaces-and-projects) or [printable PDF](manuals/Ursus-0.3.0.pdf). The guide below covers Beta 1.

## Find an action

Press **F1** in Setup, Input, Engrave or Layout. You can also use Help > Command index, or type `HELP` or `?` in the command field. Try *beam*, *slashed grace*, *fermata*, *page margins* or *Ctrl+S*. Search accepts several words in any order.

- Leave **This workspace only** off to see where an unfamiliar action belongs. Turn it on to narrow the results.
- Tab to the list and use the arrow keys. Double-click a command or choose **Insert command** to insert its syntax. Replace the highlighted argument names, including the angle brackets, with your values. For `TUP <duration key> <notes> <in time of>`, type `5 3 2` over the highlighted part for an eighth-note triplet and press Enter to run it.
- Keyboard and mouse references show how to perform the action. **Close index** returns to the editor.
- Esc closes the index without replacing the draft. **Keyboard notes** opens the previous F1 reference for the current workspace.
- During a multi-step prompt you can look things up. Finish the prompt or press Esc before inserting a new command.

## Grid and offsets

Choose 1, 0.5, 0.25 or 0.125 sp in Grid. Set **Off** for finer edits. In Engrave, dragging, arrow keys and numeric position edits snap the edited coordinate. Existing off-grid values stay intact until you move them. Tape fits round outward to cover the selection. When resizing, the opposite edge stays fixed. A group move preserves the relative positions of its members.

Beam tips and rests use the multiples their existing storage permits. Layout continues to use the selected publication unit for page text and slice movement. Grid changes leave durations and automatic spacing intact.

## Spacing ruler

In Engrave press **Ctrl+J**, choose **Spacing → Columns** on the left or type `COL`. The ruler and its guides appear only in the editor. Each tick marks a timed onset, including rests. Bar starts have longer ticks. Full-bar rests keep their automatic centering.

| To adjust | On the score | In Properties | In the command field |
| --- | --- | --- | --- |
| All staves at one rhythmic position | Drag the ruler tick | Column X | `COL <spaces>` |
| One voice's note, chord or written rest | Drag its lettered tab at that position | X offset | `XOF <spaces>` |

The letter names the source voice, even after moving a note to another staff. The column moves the shared time position. The voice offset moves its event relative to the automatically stacked position. A chord still moves as one event. Existing head selection, grace, accidental and dot edits stay separate.

- Use **Shift+Left/Right** to visit adjacent positions. **Tab** cycles the written voices and the whole position. **Shift+Tab** reverses the cycle.
- **Left/Right** nudge the active target using the current grid. **Home** clears only that offset. **Esc** cancels an unfinished drag, or closes the ruler. Click the score to return to ordinary selection.
- Numeric commands set signed offsets in spaces. Use zero to reset. Column offsets use the reference space and event offsets use the source staff's space. The renderer rounds into the existing layout grid. Manual movement can create overlaps.
- **RSP** refits the music. The column adjustment stays attached to the same time in the slice. Use `SPR` to reserve additional width instead.
- Save a copy before using column offsets. A slice with one or more nonzero column offsets uses format 25. Earlier builds cannot open it. Resetting the last column offset allows the writer to choose the earlier format required by the remaining features.

## Voice indications and bar count

| Command | Selection | Result |
| --- | --- | --- |
| `HPT` | One onset or a range | Hauptstimme sign, with a closing bracket for a range |
| `NBN` | One onset or a range | Nebenstimme sign, with a closing bracket for a range |
| `STE` | One onset or a range | Closing bracket alone at the last selected onset |

In Input or Engrave, Shift-select the range first. In Engrave, click either sign to select the pair. Use Tab to switch between the whole pair and each end. Drag or use the arrow keys. Home resets the selected handle.

In Setup, set `TSG` before `BAR <bar count>`. Systems with 1–26 staves can hold 16 whole notes per staff, or 32 bars in 2/4. Systems with 27–52 staves can hold 8 whole notes per staff. Use `*NEXT` for courtesy signatures so adding more bars leaves the courtesy change at the end.

## Staff lines, text and House Style

- In **Setup**, select a staff and set **Staff lines** to 0–5. Pitch positions remain available. Paired voices use the upper staff's lines when combined.
- Use **TXT** for attached text, **LBL** for staff labels and **PTX** for page text. In the editor press Enter for a new line and Ctrl+Enter to apply. Choose Left, Center or Right to align the lines. Auto aligns staff labels to the right and centered page titles to the center.
- In **HST**, Apply or OK attaches the settings. Save the project to keep them. Save As in the style dialog writes a reusable INI. Applying an unmodified file keeps it linked.
- Select a range and enter `LIN tr` for a trill sign and extension. Choose **Trill** on an unlabeled line for just the extension. **GLI** draws a wavy glissando, **GLI -** omits the label and **ARP** draws an arpeggio beside the chord. Drag either endpoint to change the length or angle. The music font supplies the repeated segments.
- Drag either end of **CRE** or **DIM** to rotate the hairpin. The opening remains perpendicular to the edited axis.

## Brackets and braces

Use `BRK <top staff> <bottom staff> <type>`. The default is `BRK` for a bracket. Use `BRC` for an automatically sized brace or `BRC1` through `BRC4` for a specific glyph. `SBK` is a sub-bracket inside an existing regular bracket. To change a brace on that span use `BRC <top staff> <bottom staff> <size>`. It accepts `BRC1` through `BRC4`, the numbers 1 through 4 and `AUTO`. Existing long spellings continue to work.

## Engraving tools preview

- **Keyboard selection in Engrave.** Ctrl+Tab cycles through individual chord heads from lowest to highest, their accidentals, the dot group and the whole event. Ctrl+Shift+Tab goes backwards. F9 goes directly to accidentals and Tab cycles them. Shift+F9 selects the dots. With the whole note selected, Ctrl+Left/Right adjusts the onset and Ctrl+Up/Down adjusts a free stem tip. F6 switches to beam editing, where Tab cycles handles.
- **Augmentation dots.** In Engrave, click a dot and drag horizontally or use Left/Right to nudge it on the grid. Home restores automatic placement and Esc leaves dot selection. For a precise adjustment, select the dotted event and enter **Dot X offset** in staff spaces. Positive values move right. All dots of one chord move together. Grace notes have their own offsets. The adjustment affects drawing only and leaves rhythmic spacing unchanged. Saving an offset uses slice version 24, which requires a build with dot editing support.
- **Display staff.** In Engrave, select a note, chord or passage and type `XST C` to display it on staff C. The music still belongs to the original staff and voice. Click a moved head to edit the original note. The inspector offers a staff dropdown for each pitch.
- **Split chords.** `XST C NOTE` moves the focused pitch. `XST C 1 3` moves the lowest and third-lowest notes of one chord. Numbers always count from the lowest written pitch, including notes already displayed elsewhere. `XST HOME 1` returns just the lowest pitch. `XST HOME` resets the whole selection. `XST UP` and `XST DOWN` use the adjacent visible staff relative to home. These commands also work for individual grace notes and runs at one onset.
- **Select individual heads.** In Engrave, double-click a head, then Shift-click to include the pitches between two heads in that chord. Ctrl-click toggles any individual head in that voice, including in other chords. For keyboard selection, select a passage and enter `SEL 1 3` to pick the lowest and third-lowest heads in each chord. Every pitched event must have the requested members. Esc or `SEL ALL` leaves head selection.
- **Move selected heads.** Alt+Up and Alt+Down move each head one visible staff from its current position. Paired voices count as one staff. If any head would leave the system, nothing moves. Alt+Home restores the source staff. Use `XST C` or the Display staff property to send the selection to one destination. Undo restores the entire move. The Accidentals property changes only the selected heads’ existing signs. With two chords selected, Shift+T ties only matching selected pitches. Hide acts on whole chords, so press Esc before hiding a chord.
- **Voice spacing.** At each onset Ursus compares all voices sharing a displayed staff, including incoming notes. With matching stem directions, the lower voice moves right by at least half a space. Three equal-direction voices a third apart normally sit at 0, ½ and 1 space from highest to lowest. Unisons and seconds require full head clearance, including room for dots. Opposing stems keep their usual crossing rules. A split chord moves together so the stem stays continuous. When placements conflict across staves, same-direction pitch order takes priority and source order breaks ties. Manual nudges still apply.
- **Beams.** Select consecutive eighth notes or shorter values and use `BEM` or Shift+B. Rests may occupy any position. `GRP <notes per group>` counts each rest as an event. The outer edge of a starting or ending rest sets the beam endpoint. Dots do not extend the beam.
- **Across systems.** Select the real end of a beam and use `BEM PREV` or `BEM NEXT`. Alternatively start `BEM` and press Home or End. In Engrave drag the virtual end, or use Tab to select it and the arrow keys to adjust it. Draw the corresponding continuation in the adjacent slice independently. `UNB` removes the beam.
- **Visibility.** Press H (`HID`) to hide and keep spacing. Shift+H (`HNG`, Hide and Neglect) hides and removes the selection's spacing contribution. A neglected note keeps its musical duration. Its column collapses only if no other event needs it. H restores hidden ink. The Visibility row also lets you switch states directly. Neglect uses slice format 22, so keep copies for older builds. Workspace > Show hidden ink toggles faint shadows. The beam has independent visibility. For a note part, choose Inherit, Visible or Hidden in the inspector. Click an accidental to change its own setting. Ctrl+Shift+click near a staff selects its lines. H also works on selected page text in Layout. Hidden ink stays out of printing and vector export.
- **Inspector.** Click a value to edit it. Enter applies a typed length in staff spaces and Esc cancels. Auto restores inheritance for style-backed lengths. A range of events exposes common switches. Multiple selected marks can also move together. Use Enter on the score for the full properties dialog. In Setup, select a staff to edit its opening clef, size or gap below. Tab from the list or press Ctrl+F6 to focus the grid. Click a label or use Up and Down to select a row, Enter to edit and Esc to leave.
- **Tape.** Select an object or range in Engrave and use `TAPE` to frame the selection. Drag any green guide to resize or drag inside to move. Tab cycles the four edges and the whole box. Arrows nudge, Shift takes larger steps. Esc cancels a drag. Click Coverage (...) for ink types, All on or All off. Use ... beside a type to choose individual objects in score order. OK applies the entire dialog in one undo step. Tape exempt on an object takes precedence. H disables a tape. Delete removes it. The outline is an editing aid. The mask applies to that slice in Layout, on paper and in vector output.
- **Styles.** Stems and beams includes minimum rest clearance. Lines and tape includes ordinary and ottava dash lengths, gaps and rectangle sizes. Existing explicit line settings are preserved.
- **Compatibility.** Save a copy before testing. Cross-staff projects saved with this preview use slice format 23. Opening an older score does not change its file until you save it. A score using new overrides, tapes, system beams or inherited line settings may require slice format 21. Earlier builds cannot open those slices. Keep the original for use with R0.2.1. Tape exceptions for rhythmic events refer to staff, tick and member. Recheck them after changing the rhythms. Each tape allows 64 individual exceptions.

## A first pass through a score

| Workspace | Start here | Try next |
| --- | --- | --- |
| F2 Setup | Type `SYS` and follow the prompts for staff count and margins. | For a piano system try `SYS 2 10 0`, then `CLF TR BA` and `BRK A B BRC`. |
| F3 Input | Choose pitch with A to G and duration with 1 to 8. A quarter note uses 6. | Choose slashed grace entry with `GRS`, enter short notes, press Esc, then enter the main note. |
| F4 Engrave | Select notes with Shift+Left or Shift+Right. Use Shift+B to beam or Shift+S to slur. | F9 selects an accidental. Nudge with Left or Right, reset with Home. Alt+Enter opens properties. |
| F5 Layout | Select a slice and nudge it with Up or Down. Home resets the offset. | Try `UNT mm` then `YOF -2mm`. Enter returns to Engrave when a slice is selected. |

**Command field.** Press / on the score to type. Up and Down recall earlier commands. F12 shows the history. For extra guidance, enter the command alone in Setup and follow its prompts. Each command goes on its own line.

**House Style.** File > House Style and `HST` work in Layout without leaving it. Use F8 for the tool palette. Click a palette heading to fold or reopen it.

**Undo.** On the score, use Ctrl+Z to undo and Ctrl+Shift+Z or Ctrl+Y to redo. Layout keeps its own placement history while open. Use Undo before leaving Layout if you want to revert a placement.

**Compatibility.** The short names SET, INP, ENG and LAY work alongside SETUP, INPUT, ENGRAVE and LAYOUT. ASM still opens Layout. Grace beams and extended grace edits may require slice format 19, which R0.2.0 cannot open. Keep a backup of scores when comparing builds.

## Ottavas and dashed lines

Select a span, or enter the command on the first note and press Enter at the other end. Use the Ottava submenu under Lines and arpeggios or type a command.

| Placement | With letters | Numerals only |
| --- | --- | --- |
| Above | `OTT 8va`, `OTT 15ma`, `OTT 22ma` | `OTT 8`, `OTT 15`, `OTT 22` |
| Below | `OTT 8ba`, `OTT 15ba`, `OTT 22ba` | `OTT 8 BELOW`, `OTT 15 BELOW`, `OTT 22 BELOW` |

The spellings 8vb, 15mb and 22mb also work. OTT is an engraving mark and leaves pitches unchanged. LIN keeps its centered label.

In Engrave, click once and drag the whole ottava or tuplet. Double-click and drag the label, line, number or bracket to move it separately. Double-click a line endpoint to reshape the line. Tab cycles editing handles. X flips placement. The ottava label starts on the baseline of the dashed line. Double-click the label to adjust it independently or edit its text in Properties.

Press Alt+Enter on a line and select Dashed. **Fit dash gaps to hooks** is on by default. Ursus keeps the dash length and chooses the nearest even gap that puts ink at both ends of the span. A span too short for two dashes and a gap becomes a single stroke. Turn fitting off to keep exactly the entered gap. **Dashed hooks** is independent and off by default. Hooks start with ink at the corner and follow the shaft spacing. A hook shorter than one dash remains solid.

Save a copy before sharing with older builds. Ottavas, dashed hooks and opting out of fitting require slice format 20, which R0.2.1 cannot open. Group movement of tuplets uses existing number and bracket offsets.

## Tie clearance

House Style > Ties > Tie stem gap defaults to 0.5 sp. It applies separately at each endpoint facing a stem, including strokes running through chords. The ordinary horizontal inset still applies if it provides more room. Set the gap to zero to use only the ordinary inset. Very short ties can compress to retain a visible curve. Manual edits remain relative to the automatic anchors.

## Checks for testers

- Open F1 from the command field with a half-written command, then cancel and verify the draft. Repeat from the score and the history list.
- Compare a grace beam created with Shift+B, the palette and `BEM`. Check the selected grace accidental's offset in Engrave and verify that deleting a mark leaves its note intact.
- In Layout, move a slice, open and close House Style, then undo the move. Try an invalid slice number and correct it in place.
- Check the index and the palette at your usual display resolution and text size. Report the workspace, selection, command or gesture and what you expected to happen.
