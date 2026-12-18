# Spacing regression checks

Open a copy of `examples/Spacing-Studies.urs` in R0.2.0. Press **F5** for Layout. The eight systems span two pages. Compare at the same staff size and system width. In Engrave, run **RSP** and check again. Compare notehead positions, since stem direction and accidental width can disguise an even rhythm.

| Slice | Passage | What to check |
| --- | --- | --- |
| 1 | 3 against 2, 5 against 4, 7 against 4 | Follow each staff separately. Each regular run stays even and both rhythms meet at the next shared onset. |
| 2 | 5 against 3, 7 against 5, 9 against 8 | Check closely spaced attacks near the ends of the groups. Distinct attacks should remain distinct. |
| 3 | Chromatic passage | Check accidental columns and the space before the first note. |
| 4 | Same passage at reduced width | Compare with slice 3. Flexible gaps should shrink first. Inspect crowded spots for touching ink. |
| 5 | Triplets inside quintuplets | Check all four triplets. The middle accidental should leave the two notehead gaps nearly equal. On the lower staff compare successive sixteenths within each span independently. Check alignment at the shared boundaries. |
| 6 | Dotted rhythms, grace notes and cue notes | Check the main pulse and clearance around smaller notes. |
| 7 | Cross-staff notation | Inspect crossed voices and the ends of secondary beams. Both ends must close in standard and French beaming. |
| 8 | Two-note tremolos against 32nd notes | Check that the tremolo follows the stem tips and the short notes retain their pulse. |

## Editing checks

1. Nudge one accidental and one key-signature accidental separately. Run RSP, save a copy and reopen it. Check both offsets.
2. Toggle accidental interlocking in House Style and compare slices 3 and 4. Restore the original setting.
3. Narrow a system and widen it again. Check the [spacing warnings](SPACING.md) and compare the restored width with the original.
4. On a separate copy, select an inner tuplet bracket and press **X**. Its number should follow it and the outer bracket should stay put. Save and reopen. Flipped brackets require slice format 18, which 0.1.x cannot read.

For a discrepancy, include the build, slice, staff, system width, House Style changes and a screenshot taken before and after RSP.
