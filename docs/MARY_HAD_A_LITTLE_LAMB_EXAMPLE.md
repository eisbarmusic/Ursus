# Worked example: Mary Had a Little Lamb

Status: owner-described workflow, 11 December 2026. Command names and shortcuts are examples where described as provisional. This example expands WORKFLOW_AND_INPUT.md and SPACING.md; it does not settle their remaining open questions.

## Intended material

Two 4/4 bars on a piano grand staff:

| Staff | Bar 1 | Bar 2 |
|---|---|---|
| A, treble | E4 D4 C4 D4, quarter notes | C4–E4, C4–E4, C4–E4, quarter rest; each chord a quarter |
| B, bass | C3, G2, half notes | C3, half rest; both half-note durations |

A later correction replaces the second chord of bar 2 with E4–G4, still a quarter note.

## Setup

1. Invoke `SYS`, or the System tool in a palette or menu. At the command area prompts define two staves, a left margin of 10 staff spaces (sp), and a right margin of 0. These are additional system margins inside the slice/page area; the first system is indented. Arguments are optional: the defaults are one staff, zero margins and scale 1. Staves are labeled alphabetically from top to bottom; bars are numbered within the system, not by their score-wide bar numbers.
2. Invoke `SBL` to create the systemic barline from the topmost to bottommost staff, regardless of whether later barlines are connected.
3. Invoke `CLF` and respond `TR` for staff A and `BA` for staff B. `KSG` sets an initial key signature; none needs to be entered here for C major.
4. Invoke `TSG` and enter `4/4` or `COMMON` to set the initial time signature across all staves.
5. Invoke `BRK`, enter A and B as the top and bottom staves, and select `BRACE` for the piano brace.
6. Invoke `BAR` and enter 2. Without this command the system defaults to one bar of the specified meter. A staff and bar are addressed together, such as A1. `TSC` and `KSC` are envisioned for changes of time and key at a barline, prompting for a location and signature; `TSG` and `KSG` set initial signatures.

Setup might become a separate workspace because its workflow differs from note entry; that is an open design question.

## Input

The caret initially sits at A1:1: staff A, bar 1, denominator unit 1. A letter selects the nearest instance of that note name relative to the current pitch position; initially, the reference is the staff's middle line. Arrow keys move the pitch pointer by staff positions, and [ moves it down an octave.

Enter E to select E5, the E closest to the treble staff middle line B4; press [ to move down an octave to E4, or use the arrow keys to reach E4. Press 6 to commit an E4 quarter note. The caret advances but retains its vertical pitch position. Enter D or move down one staff position, then press 6. Continue with C4 and D4, each committed with 6. After the last quarter note, the caret advances across the barline.

At A2, press Tab to toggle chord mode, disabling automatic advancement. Select C4 and press 6, then move up twice to E4 and press 6. All notes in a chord must share a rhythmic value: changing one member's value changes the others. For example, committing E with 5 would also change C to an eighth note. Press Tab to leave chord mode. Use a repeat shortcut, provisionally Shift+R, twice to repeat the chord; after the three chords the caret reaches A2:4.

Press R to enter a rest: the pointer goes to the staff center and an R shadow preview represents a rest of indeterminate duration. Press 6 to commit a quarter rest.

To revise the second-to-last C4–E4 chord to E4–G4, navigate left to it and press Delete. Deleting the chord leaves a red dashed rectangle marking an unfulfilled rhythmic position of the appropriate duration. Toggle chord mode and enter E4 and G4 as quarter notes in that gap; the outline disappears once it is filled.

Use Shift+Down Arrow to move to staff B, where the caret parks at B1:1. In the same manner, enter C3 and G2 as half notes in bar 1, then C3 and a half rest in bar 2. Duration key 7 represents a half note.

## Engrave and Assembly

Proceeding to Engrave commits the input and automatically calculates and justifies spacing using the workflow in SPACING.md. Add marks and make graphical adjustments in Engrave. The resulting slice can then be placed on a page in Assembly.

## Details to resolve

- Choose whether the initial pitch pointer starts on the center line or on the nearest C.
- Define the repeat command for situations where the preceding event is not a chord.
- Determine whether Shift+Delete should remove the chord member indicated by the pitch pointer.
- Define how default rests fill remaining gaps, including notation across beats and barlines.
- Clarify whether a signature change specified at A1 applies to one staff or all staves. Define the relationship between slice, page margins and system margins, including placement when slices are reused.

## Owner clarifications: caret, chords and gaps

- On arriving at a staff, the caret goes to the right edge of its entered music, like a text cursor; on an empty staff it starts at the beginning (B1:1 in this example). Left and right arrows navigate to the previous and next musical onset. The initial vertical position is undecided: either the C nearest the center line or the center-line note (on bass staff, C3 or D3 respectively).
- Turning chord mode off with Tab advances the caret past the completed chord. Provisional Shift+R repeats the preceding chord at the caret and advances; repeating twice yields three chords total.
- Delete removes the whole chord. A possible Shift+Delete command would remove the chord note indicated by the pitch pointer without creating an unfulfilled rhythmic gap. This single-note deletion is a proposal.
- Deleting a whole event leaves a marked unfulfilled gap. A shorter replacement fills part of it, leaving the remainder unfulfilled; an event longer than the available gap produces an error. Unentered space at the right edge is also unfulfilled but is not marked red. By default, remaining unfulfilled time is filled with appropriate rests when proceeding to Engrave. Details of how these rests are selected, displayed, and interact with spacing remain open.
- Positions count time-signature denominator units, regardless of meter grouping: A2:2 1/2 is halfway through unit 2, and A2:2 2/3 is the third eighth-note triplet onset over the second quarter-note unit in 4/4. See WORKFLOW_AND_INPUT.md.
