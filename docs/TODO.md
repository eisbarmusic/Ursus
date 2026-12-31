# Ursus development backlog

Urgency runs from 0 (least urgent) to 5 (most urgent). Higher numbers come first.

## R0 development branch

Checked items are implemented. The Windows suite exercises
spacing, continuation marks, courtesy signatures and project round trips.
Before publishing, check the engraved result at normal size and at high zoom.
Save test scores separately from originals. See [commands](../prototype/README.md).

## 5 — Generalized copy and paste

- [x] First clipboard pass: single-staff passages, attached marks and rich text, or one or several selected marks. Preserve relative timing and formatting. Omit incomplete spans and system-edge continuations in passage copies. Reject overlaps and partial tuplets before mutation; undo as a unit.
- [ ] Extend the clipboard to multi-staff passage selections and, if useful, separate running instances. Test copying between different keys and decide how to preserve sounding pitches.
- [x] Shift+click toggles individual marks; Delete and Flip act on this group.
- [ ] Consider a dedicated object marquee tool for dense scores; retain the staff-span gesture.

## 5 — Text editing and House Style

- [x] Let House Style specify the default text font and sizes. Explore reusable templates for tempo indications and expressive or dynamic text such as *cresc.*, *dim.* and *poco*.
- [x] Resize a mixed selection in one operation while preserving each run’s font, weight, italics and music symbols. Test a tempo marking that combines bold and regular text with a metronome symbol. Decide how resizing should treat differences in the original point sizes.
- [x] Put font family, style and size dropdowns directly in the text entry dialog. Consider reusing those controls in a floating editor when text boxes are introduced.
- [x] Add staff labels for individual staves and instrument groups. Center a label vertically on one staff or midway between the top line of the first staff and the bottom line of the last staff in the group. Keep the label centered when staff sizes or gaps change.

## 5 — Remove and reorder slices

- [x] Let users remove a selected slice and change the order of slices in the project. Make both operations undoable. Distinguish changing the sequence from nudging a system vertically in Assembly. Verify the new order after saving and reopening, including across page breaks.

## 0.3 preview review

See the [engraving review](ENGRAVING_REVIEW.md) for findings, compatibility and test scope.

- [x] Separate the spring solver, multi-voice column ordering, accidental allocation and selected command decoders from Windows. Exercise them as plain C99.
- [ ] Extract the remaining layout inputs, mutations and drawing operations behind host-independent interfaces.
- [ ] Verify issue #11 with the reporter's fonts and display scaling on Windows 10.
- [ ] Test the 0.3 candidate on the target legacy Windows VM and a physical printer before beta.

## 5 — Horizontal spacing

- [x] Preserve independent regular subdivisions between common attacks and balance inner tuplets against concurrent regular runs.
- [x] Add House Style controls for short runs, crossed voices and accidental interlocking.
- [x] Add an Engrave ruler for shared rhythmic X and individual event X. Preserve earlier formats when possible.
- [ ] Repeat the [spacing checks](SPACING_TESTS.md) at different staff sizes and widths. Record any lost manual offsets or changes in common onset alignment.

- [x] Exclude hairpins and slurs from horizontal spacing calculations. Audit other spanning marks for the same issue. Verify that adding or moving these marks and running RSP leaves note and barline positions unchanged.

  Implemented on this branch for slurs, flat slurs, ties, both hairpins, glissandi, portamenti and generic lines. Arpeggios still reserve local space. Manually compare RSP before and after dragging both endpoints.

## 5 — Vector export

- [x] Fix incorrect rendering of sharp signs in PDF. Check other glyphs with overlapping strokes and compare PDF, SVG and EPS output against the on-screen rendering.

  Glyph outlines now use nonzero winding. For visual verification, export a sharp, natural, flat and time-signature zero in all three formats. Check all four sharp intersections stay black and enclosed white areas stay open at high zoom.

## 4 — Ctrl shortcuts on Mac keyboards in UTM (provisional)

- [ ] Investigate intermittent or missing Ctrl shortcuts in the Windows guest. Some combinations failed on the built-in Mac keyboard. A Windows external keyboard worked in a previous session. Confirm both in the same session before assigning a cause.
  - KBD now reports the received key, Ctrl (including left/right), Shift/Alt and focus. Test in the same guest with both keyboards.
  - Record the exact shortcuts, UTM version and backend, Windows version, capture state and modifier mapping. Compare Ctrl+O in Windows Notepad and Ursus with the score focused. Also check Ctrl+arrows in Engrave and whether command-strip focus changes the result.
  - If only Ursus fails, check which window receives the key event and whether Windows reports VK_CONTROL as pressed. If both apps fail, check host shortcut interception and UTM input capture or remapping first.

## 4 — Staff-head alignment across different rastral sizes

- [x] On Space and RSP, align corresponding staff-head components in shared columns across the system. Keep each staff’s own glyph scale. Left-align the visible edges of the clefs. Align other components by their left edges or horizontal centers as appropriate. Allow enough room in each column for its widest item.

  Test with a smaller treble staff with one flat above full-size treble and bass staves with four flats. The clefs share a left edge, the first flat of each key signature shares a left edge, and all three 4/4 signatures share a horizontal center. Check the result in Engrave, Assembly and vector exports.

## 4 — Pitch range, staff count and margins

Implemented 52 rows (A–AZ) and C0–B9; format 12 retains reading of old 26-row headers. Static EDGE overrides are excluded from systemic barline endpoints.

- [x] Remove or substantially raise the pitch and ledger-line limits so conventional repertoire can be entered in full. Check keyboard entry, preview, engraving, saving, reopening and export at both extremes.
- [x] Support more than 26 staves. Continue staff labels after Z with AA, AB, AC and so on. Test multi-letter addresses such as AA2 in commands, selections and saved projects.
- [x] Remove the fixed 0–12 sp limits on left and right margins in Setup. Validate the resulting horizontal span and reject negative spans. Check both SYS and EDGE.
- [ ] Explore extending the existing per-staff EDGE insets with independent left and right edge objects. Consider placing them like key and time signature changes. If adopted, exclude staves with these overrides from the systemic barline (SBL).

## 4 — Spacing and workspace transitions

- [x] Include note flags in collision checks. Keep accidentals clear of the preceding note’s flag where their vertical extents overlap. Check both stem directions, multiple flags and stacked accidentals. Avoid adding space when the shapes clear each other.
- [x] Investigate skipping automatic respacing on the way from Engrave to Assembly. Preserve the last engraved horizontal positions, including manual edits, in Assembly and page exports. Keep explicit RSP available and define the fallback for slices that have never been spaced.
- [x] Keep Esc within Engrave. Let it cancel an active edit or clear the selection without switching workspaces. Retain F3 for returning to Input.

## 4 — Smooth curves in vector exports

- [x] Remove visible ripples in slurs, ties and braces in PDF, SVG and EPS. Compare source outlines and exported paths at high zoom. For slurs and ties, test higher precision through sampling, taper and normal calculation before changing segment counts. For braces, compare Bézier tangents across smooth joins before and after fitting the glyph. Preserve intentional cusps and check all brace sizes.

## 4 — System boundaries and courtesy changes

- [x] For a system with real bars 1 through n, provide virtual bar 0 to the left of bar 1 and virtual bar n+1 to the right of bar n. These positions add no metrical time and do not change bar numbering.
- [x] Provide attachment points in bar 0 for ties, slurs and other spanning marks arriving from the previous system, and in bar n+1 for marks continuing onto the next system.
- [x] Use bar n+1 to specify courtesy changes for the next system. Place a courtesy clef **before** the final barline. Reserve a dedicated span of staff **after** the final barline for courtesy key signatures (KSG) and time signatures (TSG). Verify placement with all three changes present together.
- [x] Support key-signature cancellation, including cancellation naturals when changing to a key with no sharps or flats. Check both ordinary changes and courtesy changes at system breaks.

  Check both ends of a system break using HST > Spacing. Defaults are 0.50 sp after visible staff-head ink and 0.75 sp before the closing barline or courtesy clef.

## 3.5 — Assembly and page-attached objects

First pass supports single-line rich text anchored to a numbered page, whole-page centering, drag/nudge, undo/redo, saving and all page export formats. Multi-line boxes, automatic headers/footers and page numbering remain future work.

- [x] Extend Assembly to support objects attached directly to a page, starting with editable text boxes. Keep them anchored to the page when slices move or reflow. Preserve them through save, reopen, printing and page export.
- [x] Let users center a title horizontally across the full page, including when the margins are asymmetric. Keep the title centered as its text or the page width changes.
- [ ] Explore other page objects and uses for page text, such as composer credits, running headers, footers and page numbers.

## 3 — Lyric input

- [ ] Plan lyric entry as a larger update with dedicated testing and iteration. Prototype syllable placement, hyphens, melismas and multiple verses. Test editing and reflow across system breaks with real vocal scores.

## 3 — Explicit space object

- [x] Add a dedicated space object for reserving horizontal room at a musical position without adding rhythmic time. Give it a width in sp and honor it during Space and RSP. Text remains independent of horizontal spacing.

## 3 — Clefs

- [x] Add the percussion, alto and tenor clefs. Cover initial clefs in Setup and clef changes in Input. Check placement in Engrave and vector output.

## 2 — MIDI keyboard input

- [ ] Explore pitch entry from a MIDI keyboard. Enter a single held key as one pitch and two or more keys pressed together as a chord. Retain the existing duration controls. Test slightly staggered key presses and releases. Playback, sequencing and broader MIDI support are outside this proposal.

## 2 — Time signatures

- [x] Adjust the vertical positioning of numeric time-signature digits to eliminate the hairline gap above the staff line immediately underneath. Check both rows of digits at different staff sizes and high magnification in PDF and SVG.

