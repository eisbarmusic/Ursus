# Horizontal spacing

## R0.2.0 behavior

Run **RSP** in Engrave to refit the music. Check the result in Layout with **F5**. See the [eight-system test guide](SPACING_TESTS.md) for examples.

- **Rhythm.** Doubling a duration retains the 1.6 spacing ratio. Intermediate durations use their tick counts. Short runs can use up to 67% of spare space by default. The correction stops at barlines.
- **Simultaneous rhythms.** Where regular subdivisions share endpoints, each rhythm divides the same span independently. Intervening attacks in the other voice should not create extra gaps. The voices meet again at the shared onset.
- **Nested tuplets.** Within eligible inner groups of three to nine equal subdivisions, the engine distributes attacks between the group boundaries. A regular run on another staff can keep its own spacing across the outer group. Irregular passages and hard clearance constraints can still produce unequal gaps.
- **Voices.** For intervals larger than a second, ordinary voice order needs no shift. When the up-stem note is lower, it moves right by 0.6 staff spaces by default. Unisons and seconds retain their own clearance rules.
- **Accidentals.** The fitter allows extra room after the staff opening and for the first accidental columns when width permits. Accidentals can share a column when their measured vertical extents leave enough clearance. Individual accidental and key-signature nudges remain editable.

House Style > Spacing exposes `ShortRunBalance`, `VoiceCrossingOffset` and `InterlockAccidentals`. Disable interlocking to use the older octave rule.

The fitter tries normal and then tighter clearances. **Crowded** means the remaining clearances have been compressed and ink may touch. **Overfull** means the protected distances alone exceed the available width. Manual offsets can move ink outside the fitted area.

## Original design notes

Status: owner-described workflow and preliminary design, 11 December 2026. This is not an implementation specification. Preserve distinctions between stated requirements, tentative rules and unresolved details.

## Owner-described workflow

1. Project musical event onsets from all input staves of a slice onto an imaginary sum stave, with links to their originating objects. Pitch is not encoded there. Also project space-taking non-musical events, including barlines and the staff head (initial systemic barline, clef, key signature and time signature). If a head component differs across staves, use the larger nominal width; equal widths are interchangeable.
2. Determine a base nominal spacing for the shortest occurring musical duration in the slice. A configurable duration proportion defaults to 1.6: each doubling of duration increases nominal rhythmic spacing by that factor. Barlines and other objects have minimum widths; their width may increase during justification at very low priority. Staff-head internal spacing is locked; the space following it might scale minimally. At this preliminary stage non-musical components, including accidentals, receive fixed values. Accidentals and chord notes ideally have stacking logic.
3. Calculate the actual geometric width of each onset. Dynamics contribute space at a lower scaling weight than notes (perhaps half); the gap between a dynamic and the note it modifies is locked. Avoid collisions where possible.
4. Justify the nominal spacing to the staff width. Lock the absolute left edge to the staff's left edge or a user-specified margin, and align the absolute right edge of geometry, usually the rightmost barline, with the right edge of the staff lines. Apply spacing priorities and weights throughout. Monitor collisions; permit them only at the lowest priority.

## Rhythmic alignment

- At this iteration every input staff in a slice must have exactly the same total rhythmic duration. A mismatch is an error. Each Input voice is its own staff and obeys this rule.
- A voice that starts late or ends early needs invisible rests to fill the remaining duration.
- A whole note against four quarter notes spans the sum of the four quarter-note widths; the quarter notes ordinarily determine the nominal spacing over that span.
- An object can be configured to be ignored for spacing, meaning its nominal spacing contribution is zero. This can apply to invisible rests and other objects. If all four quarter notes in the example are ignored, the whole note's nominal width takes precedence. Ignoring an object does not remove its rhythmic duration or onset.

## Tentative and open

- Tentative: position ignored onsets proportionally within the width supplied by a longer non-ignored event. How this interacts with collision handling remains open.
- Clarify how to select and combine spacing contributions for partial overlaps, mixed note values, tuplets and dotted values; do not assume a specific algorithm.
- Clarify how a shortest duration that is ignored affects the base unit, and what happens when all relevant events are ignored.
- Clarify whether and how ignored visible objects participate in collision avoidance and geometric width calculations; clarify handling of non-musical ignored objects.
- Define priorities, weights, minimum distances, locked gaps and their behavior in overfull systems, including what is reported to the engraver. The precise relationship between a collision and the left/right boundary requirements remains to be specified.
- Define staff-head alignment, mid-system changes, accidental/chord stacking, and dynamic attachment and geometry in detail.
- Specify how alignment and individual manual adjustments survive later respacing; the earlier brief's alignment-column model is a proposal, not a decision.
- Decide whether invisible rests are ignored by default. No default has been established.

Do not adopt or implement a conventional spacing algorithm as a substitute for this workflow.

## Engrave spacing ruler

The [spacing ruler](COMMAND_INDEX.md#spacing-ruler) operates on the final automatic fit. After the rhythmic springs and optical corrections settle, a shared offset at time *t* moves the column for all staves in the slice. Time-anchored marks follow it. Automatic voice displacements and the individual event offset then determine the note position. Manual changes do not rewrite durations, alter membership in a voice or change the barline coordinates. A centered full-bar rest retains its own placement rule.

A column edit is an override keyed by local tick. Inserting different music at that time reuses the adjustment. Reset it with Home on the tick or `COL 0`. RSP can recalculate clearance for individual event edits. It preserves the independent column adjustment.

## Workflow update, 11 December 2026

The owner proposes calculating spacing by default when Input is committed and the user proceeds to Engrave, and making the same operation available as an explicit respacing command in Engrave. Individual cosmetic offsets should survive respacing separately from nominal spacing positions. The spacing workflow above remains authoritative; timing does not settle its open algorithmic questions. See [WORKFLOW_AND_INPUT.md](WORKFLOW_AND_INPUT.md) for system setup, input, editing and assembly details.

## Input spacing and Space (14 December 2026)

During Input each staff fits its own specified left and right bounds independently.
Simultaneous onsets and internal barlines may occupy different horizontal positions.
The engraver can invoke Space while still in Input. Following SCORE's LJ approach,
Lineup establishes shared horizontal positions for corresponding onsets across
staves. Justify distributes the intervals to fit the available width while preserving
that alignment. The transition into Engrave invokes both operations by default.

In [prototype 01](../prototype/README.md), the next music edit restores independent
spacing. That choice is provisional. The prototype uses simplified interval weights
and common staff bounds. Optical widths, collision handling and partial staves
remain open for the full spacing engine.
