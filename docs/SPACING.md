# Horizontal spacing: working specification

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
