# Ursus project direction

Status: working documentation, 11 December 2026. The project owner is the design authority. The original `Ursus Project Design Brief.txt` remains the fuller source for project context; this document does not replace it.

## Established direction

- Ursus comprises a SCORE-inspired music engraving application and a specialized SMuFL music font editor.
- The engraver is a graphical plotting and typesetting environment. Its graphical output is authoritative; musical understanding serves engraving rather than requiring a continuous composition-wide semantic model.
- The event is the unit of musical input, the independent system or slice is the unit of engraving, and the page is the unit of publication.
- Input supports musical entry in passes. On commitment, input becomes graphical engraving objects; the complete temporary musical representation may be discarded. Duration should remain available for spacing and useful editing.
- Input, Engrave and Assembly are complementary workspaces. Assembly positions slices without needing to interpret their music.
- Keyboard efficiency, precise graphical control, user-invoked automation, lightweight operation and broad practical Windows NT compatibility are central goals.
- Intelligent editing should assist engraving while leaving room for literal graphical control. A pitch correction can preserve its horizontal position and duration.
- Each Input voice is represented by its own input staff; several input staves may eventually be merged onto a destination staff. Stem directions are under the user's control.
- EDI-style reconstruction from engraved objects is a later goal, not a prerequisite for initial input.

## Proposals and unresolved decisions

Native Win32, 32-bit x86, C or conservative C++, NT 4.0 as a minimum target, a platform-independent shared core and the repository layout in the original brief are proposals, not approved commitments. The minimum Windows version and toolchain require empirical investigation. NT 3.x is a possible stretch goal.

Input syntax and pass structure, exact retained attributes, object and file formats, coordinate units, rendering and font architecture, page anchoring, component names and initial release scope remain open. A complete semantic score, playback and automatic reflow are not required initially.

See [SPACING.md](SPACING.md) for the owner's spacing workflow and [WINDOWS_COMPATIBILITY.md](WINDOWS_COMPATIBILITY.md) for the initial toolchain investigation.

## Workflow update, 11 December 2026

The latest proposed system setup, entry approaches, transition into Engrave, mark editing, assembly and output requirements are recorded in [WORKFLOW_AND_INPUT.md](WORKFLOW_AND_INPUT.md). Initial horizontal spacing is proposed on commitment to Engrave, with an explicit respacing command thereafter; see [SPACING.md](SPACING.md). The details and unresolved questions are distinguished in those documents.
