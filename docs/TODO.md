# Ursus development backlog

Urgency runs from 0 (least urgent) to 5 (most urgent). Higher numbers come first.

## 5 — Horizontal spacing

- [ ] Exclude hairpins and slurs from horizontal spacing calculations. Audit other spanning marks for the same issue. Verify that adding or moving these marks and running RSP leaves note and barline positions unchanged.

## 5 — Vector export

- [ ] Fix incorrect rendering of sharp signs in PDF. Check other glyphs with overlapping strokes and compare PDF, SVG and EPS output against the on-screen rendering.

## 3 — Clefs

- [ ] Add the percussion clef and additional clefs. Cover initial clefs in Setup and clef changes in Input. Check placement in Engrave and vector output.

## 2 — Time signatures

- [ ] Adjust the vertical positioning of numeric time-signature digits to eliminate the hairline gap above the staff line immediately underneath. Check both rows of digits at different staff sizes and high magnification in PDF and SVG.

