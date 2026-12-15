# Ursus workflow and input design

Status: working design notes, 11 December 2026. This records the project owner's latest direction alongside the existing project brief and SPACING.md. Examples of commands and key mappings are provisional; questions at the end are not settled decisions.

## From setup to a slice

The engraver defines the intended system before entering notes: its staves, staff heads, bars and meters. Input holds the musical material and system setup; committing it when proceeding to Engrave converts the input into graphical objects and calculates horizontal spacing by default. The resulting independently editable engraved system is a slice. System setup in Input therefore describes the future slice without requiring an already engraved slice to exist.

The same horizontal spacing operation should also be available as an explicit command in Engrave. It uses the owner-described process in SPACING.md; the transition to Engrave specifies when that process runs, not a replacement algorithm. It should not run continuously as a consequence of every graphical edit. The user may make a note's pitch correction while preserving its horizontal position and retained duration.

An individual cosmetic horizontal offset is distinct from the nominal position used by spacing. Respacing recalculates nominal placement while retaining the offset; consequently the final position follows any change to the nominal position, plus the same offset. The exact treatment of other manual changes and attachments on respacing remains to be designed.

Input's complete temporary musical representation may be discarded after commitment. The graphical result is authoritative, with duration retained for spacing and any other useful properties to be determined. EDI-style reconstruction of input from engraved objects is a later goal.

## System setup pass

Before note entry, provide a pass for defining:

- The number of destination staves, their scale factors (default 1), and their left and right margins. An ossia might use scale 0.75 and custom margins so that it occupies only part of the slice.
- The system head, including systemic barline, brackets and braces, clefs, key signatures and initial time signatures.
- The number of bars and their meters, establishing total rhythmic length and its division into bars.
- Key and time changes between bars. A clef change can occur within a bar and is expected to be entered during note entry.

For the present, an open-time section could be represented by a deliberately long meter, such as 50/4 for 50 quarter notes, with its time signature hidden and ignored for spacing. This is a proposed workaround, not a definition of a permanent open-meter model. The exact placement and scope of signature changes, barlines and staff heads remain to be worked out.

Independent input staves can represent separate voices that merge onto a destination staff. As specified in SPACING.md, all input staves currently need equal total duration, with invisible rests used for unoccupied time; whether invisible rests are ignored for spacing by default is open.

## Note entry

Input uses a caret on a staff. Up and down move its pitch position; left and right navigate onsets on the same staff. Before any note is entered, its horizontal position is locked at the beginning of the metrical area, after the fixed staff head. Input display positions need not be final engraved spacing.

The following are candidate entry approaches, not a requirement to implement all three simultaneously:

1. **Duration commits.** Move the caret to a pitch, then press a duration key to enter the note and normally advance. Alternatively specify pitch using C, D, E, F, G, A or B, with [ and ] for octave down and up. Prefix = for sharp, - for flat, or 0 for natural; == and -- indicate double sharp and double flat, with the interval related to the Windows double-click setting. Tab toggles automatic caret advancement, allowing chord entry at one onset. R toggles rest entry; R then 6, for example, enters a quarter rest.
2. **Pitch commits.** Select a duration first, then enter a pitch by letter or move the caret vertically and press Enter. R commits a rest.
3. **Mouse pitch commits.** With duration selected, hovering over the staff through three ledger lines above and below displays a cursor snapped to the nearest staff position. A click chooses pitch and appends a note after the rightmost existing note, regardless of the click's horizontal position.

The proposed duration keys map 1 to 1/128, 2 to 1/64, 3 to 1/32, 4 to 1/16, 5 to 1/8, 6 to 1/4, 7 to 1/2, and 8 to a whole note. This mapping follows Dorico's duration-key mapping, as intended by the project owner. The exact interaction of letter pitch selection, accidental prefixes, the rest toggle, chord entry and caret advancement also needs specification.

## Marks and graphical editing

Marks may be added in Input or Engrave, preferably Engrave. For a single-note mark such as an articulation, select a note and invoke a typed command (for example ACC Enter for accent or TEN Enter for tenuto), palette or dropdown. Marquee or Shift selection can apply a mark to multiple notes in one operation. Command names are examples.

For a mark spanning notes, such as a slur, tie between two notes, hairpin, horizontal bracket or line, select an endpoint and invoke the command, then select the other endpoint by double-clicking or using the Engrave caret and Enter. Alternatively select two notes or a range first and invoke the command to span the selection. Either endpoint may be selected first. Open or laissez-vibrer ties and ties continuing at the beginning or end of a slice are treated as single-note marks; ties between two notes use the spanning workflow.

Engrave has its own caret, serving a different function from the Input caret. Users can adjust engraving graphically, numerically or with arrow keys. For example, a slur or tie's control points can be selected and moved with arrows, entered as values, or dragged. Dragging should offer a configurable grid, such as half a staff space, one staff space or two staff spaces. Detailed selection, snapping and attachment semantics remain open.

## Assembly and output

In Assembly, the user places slices on pages. Default nominal vertical placement prioritizes consistent distances from the bottommost staff line of one system to the topmost staff line of the next. The user can adjust placement with arrows, numerical values or dragging. Page-bound objects, including text boxes, can be added independently of slices. Collision handling, justification and the effects of later slice edits remain to be specified.

The project is saved in files describing its individual objects. Output should include printing to paper and export to PDF and EPS. The native format and whether project information is stored in one file or several remain undecided.

## Questions for subsequent design

- Which entry approach should be the first implementation, and should the others coexist as modes?
- How are bar, key and time changes scoped when staves differ, and how are clefs inserted at an onset?
- What should happen if a voice is incomplete or exceeds its prescribed duration when committing? The existing spacing rule requires equal total durations, but the interaction for resolving errors is not yet defined.
- How are nominal positions, individual offsets, attachments and other manual edits represented and preserved when spacing is recalculated? What should happen when the user wants to reset an offset?
- How should Engrave caret selection, range endpoints and batch application handle ambiguous or incompatible selections?
- How should the open-time workaround interact with barlines, invisible rests and the equal-duration rule?

## Worked input example

See [MARY_HAD_A_LITTLE_LAMB_EXAMPLE.md](MARY_HAD_A_LITTLE_LAMB_EXAMPLE.md) for the owner's two-staff setup and note-entry walkthrough, including chord mode, rest preview, deletion and rhythmic gaps, and the transition to Engrave. Its setup commands and caret details refine the initial proposals above. Whether Setup is a separate workspace remains open.

## Input behavior clarified

When entering a staff, the caret goes to the right edge of its entered music, or its beginning if empty. Left and right arrows navigate onsets. Tab turns chord mode off and advances past a completed chord; provisional Shift+R repeats the preceding chord and advances. Delete removes a whole chord; Shift+Delete to remove the pointed-to chord member is a proposal. Gaps can be filled in portions; a replacement too long for the gap is an error. Trailing unentered space is unfulfilled but not marked red. On proceeding to Engrave, remaining unfulfilled time is filled with appropriate rests by default. See [MARY_HAD_A_LITTLE_LAMB_EXAMPLE.md](MARY_HAD_A_LITTLE_LAMB_EXAMPLE.md) for details and open questions.

## Rhythmic position coordinates

The owner chooses to count positions using the time-signature denominator in both simple and compound meters. A coordinate consists of staff letter and system-local bar number, a colon, and a one-based denominator-unit number with an optional fraction of that unit. Thus `A2:2 1/2` is halfway through unit 2; `A2:2 2/3` is two thirds of the way through unit 2. In 6/8, the six eighth-note units are numbered 1 through 6, regardless of compound grouping. Exact rational representation of positions is recommended; syntax for input and display of fractions and behavior under meter changes remain to be specified.
