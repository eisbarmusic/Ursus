# Ursus development backlog

Urgency runs from 0 (least urgent) to 5 (most urgent). Higher numbers come first.

## 5 — Horizontal spacing

- [ ] Exclude hairpins and slurs from horizontal spacing calculations. Audit other spanning marks for the same issue. Verify that adding or moving these marks and running RSP leaves note and barline positions unchanged.

  Implemented on this branch for slurs, flat slurs, ties, both hairpins, glissandi, portamenti and generic lines. Arpeggios still reserve local space. Pending Windows verification with `./prototype/build.ps1 -Test` and a manual RSP check after dragging.

## 5 — Vector export

- [ ] Fix incorrect rendering of sharp signs in PDF. Check other glyphs with overlapping strokes and compare PDF, SVG and EPS output against the on-screen rendering.

  Glyph outlines now use nonzero winding. Pending Windows verification, export a sharp, natural, flat and time-signature zero in all three formats. Check all four sharp intersections stay black and enclosed white areas stay open at high zoom.

## 4 — System boundaries and courtesy changes

- [ ] For a system with real bars 1 through n, provide virtual bar 0 to the left of bar 1 and virtual bar n+1 to the right of bar n. These positions add no metrical time and do not change bar numbering.
- [ ] Provide attachment points in bar 0 for ties, slurs and other spanning marks arriving from the previous system, and in bar n+1 for marks continuing onto the next system.
- [ ] Use bar n+1 to specify courtesy changes for the next system. Place a courtesy clef **before** the final barline. Reserve a dedicated span of staff **after** the final barline for courtesy key signatures (KSG) and time signatures (TSG). Verify placement with all three changes present together.
- [ ] Support key-signature cancellation, including cancellation naturals when changing to a key with no sharps or flats. Check both ordinary changes and courtesy changes at system breaks.

## 3 — Clefs

- [ ] Add the percussion clef and additional clefs. Cover initial clefs in Setup and clef changes in Input. Check placement in Engrave and vector output.

## 2 — Time signatures

- [ ] Adjust the vertical positioning of numeric time-signature digits to eliminate the hairline gap above the staff line immediately underneath. Check both rows of digits at different staff sizes and high magnification in PDF and SVG.
