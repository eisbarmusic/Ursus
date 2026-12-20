# Ursus R0.2.1 command index

## Find an action

Press **F1** in Setup, Input, Engrave or Layout. You can also use Help > Command index, or type `HELP` or `?` in the command field. Try *beam*, *slashed grace*, *fermata*, *page margins* or *Ctrl+S*. Search accepts several words in any order.

- Leave **This workspace only** off to see where an unfamiliar action belongs. Turn it on to narrow the results.
- Tab to the list and use the arrow keys. Double-click a command or choose **Insert command** to insert its syntax. Replace the highlighted argument names, including the angle brackets, with your values. For `TUP <duration key> <notes> <in time of>`, type `5 3 2` over the highlighted part for an eighth-note triplet and press Enter to run it.
- Keyboard and mouse references show how to perform the action. **Close index** returns to the editor.
- Esc closes the index without replacing the draft. **Keyboard notes** opens the previous F1 reference for the current workspace.
- During a multi-step prompt you can look things up. Finish the prompt or press Esc before inserting a new command.

## A first pass through a score

| Workspace | Start here | Try next |
| --- | --- | --- |
| F2 Setup | Type `SYS` and follow the prompts for staff count and margins. | For a piano system try `SYS 2 10 0`, then `CLF TR BA` and `BRK A B BRACE`. |
| F3 Input | Choose pitch with A to G and duration with 1 to 8. A quarter note uses 6. | Choose slashed grace entry with `GRS`, enter short notes, press Esc, then enter the main note. |
| F4 Engrave | Select notes with Shift+Left or Shift+Right. Use Shift+B to beam or Shift+S to slur. | F9 selects an accidental. Nudge with Left or Right, reset with Home. Alt+Enter opens properties. |
| F5 Layout | Select a slice and nudge it with Up or Down. Home resets the offset. | Try `UNT mm` then `YOF -2mm`. Enter returns to Engrave when a slice is selected. |

**Command field.** Press / on the score to type. Up and Down recall earlier commands. F12 shows the history. For extra guidance, enter the command alone in Setup and follow its prompts. Each command goes on its own line.

**House Style.** File > House Style and `HST` work in Layout without leaving it. Use F8 for the tool palette. Click a palette heading to fold or reopen it.

**Undo.** On the score, use Ctrl+Z to undo and Ctrl+Shift+Z or Ctrl+Y to redo. Layout keeps its own placement history while open. Use Undo before leaving Layout if you want to revert a placement.

**Compatibility.** The short names SET, INP, ENG and LAY work alongside SETUP, INPUT, ENGRAVE and LAYOUT. ASM still opens Layout. Grace beams and extended grace edits may require slice format 19, which R0.2.0 cannot open. Keep a backup of scores when comparing builds.

## Checks for testers

- Open F1 from the command field with a half-written command, then cancel and verify the draft. Repeat from the score and the history list.
- Compare a grace beam created with Shift+B, the palette and `BEM`. Check the selected grace accidental's offset in Engrave and verify that deleting a mark leaves its note intact.
- In Layout, move a slice, open and close House Style, then undo the move. Try an invalid slice number and correct it in place.
- Check the index and the palette at your usual display resolution and text size. Report the workspace, selection, command or gesture and what you expected to happen.
