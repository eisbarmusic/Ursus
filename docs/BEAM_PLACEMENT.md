# Beam placement in Ursus

The user determines membership. BEM works on consecutive pitched events
shorter than a quarter on a single staff. Rests and holes break eligibility.
Barlines and clef, key or meter changes can occur inside a group.
Stem direction and slope compare staff positions under each local clef.
At a crossing, both adjacent stems must leave room for the intervening
symbols and the innermost continuous beam. Manual adjustments apply last. Geometry is recomputed from
the current staff and horizontal spacing. A forced stem direction on
the first member governs the group.

## Published principles

[Steinberg, Beam slants](https://www.steinberg.help/r/dorico-pro/6.2/en/dorico/topics/notation_reference/notation_reference_beaming/notation_reference_beaming_slants_c.html)
describes the relationship of contour to slant, horizontal concave groups,
and the three staff-line placements attributed to Ted Ross. It also
discusses clearance and narrow wedges. [LilyPond regression cases](https://lilypond.org/doc/v2.23/input/regression/collated-files.html)
include beam-position, beam-quant-standard and beam-damp examples.
These provide comparison cases. The complete Ross tables have not been
verified or transcribed.

## Current interpretation

The prototype takes the head closest to the beam in each chord. Equal
endpoints and a middle note projecting farther toward the beam than both
ends give a horizontal beam. Otherwise it follows the endpoint interval.
The following numerical choices are provisional Ursus settings.

- Target rise is 0.25 sp per diatonic step, capped at 1 sp and at one
  quarter of the horizontal run. Search in steps of 0.05 sp.
- At each candidate slant, calculate the clearance required by every stem,
  including secondary beams. The minimum clear stem below the inner edge
  is 1.5 sp. Ledger notes at least 3 sp from the center extend to it.
- Test both ends against staff lines. Favor sitting, straddling or hanging.
  Penalize a narrow wedge where a slanted beam departs from the wrong
  side of a line. Compare distance from the target slant and stem length.
- Sloped strips and stems follow the same line. Secondary levels are
  separated by 0.8 sp. Isolated secondary hooks use a simple direction rule.

## Cross-staff rendering in R0.2.0

For each secondary segment, the stem toward the interior of the group
determines the side. An up-stem puts the segment above the primary beam.
A down-stem puts it below. At each end of a connected segment the stem
must reach the farthest required level, closing every gap between levels.
This also applies to French beaming. Interior stems in French beaming
can stop at the nearest beam.

Two-note tremolos follow the independently determined stem tips.
Changing the tremolo slope should never be the reason to lengthen a stem.

The model does not cover knees, feathering, independent
secondary breaks, every repeated pattern or manual endpoint nudging.
The selection gesture can be reused by slurs, repeat brackets and other
spans. Each tool will need its own endpoint rules and drawing code.
