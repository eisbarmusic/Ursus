# Grace-note editing preview

Use copies of scores. A grace beam, a mark anchored to a grace note or an extended grace edit can require slice format 19. R0.2.0 build 38 cannot open these slices. Opening an older file does not convert it on disk.

## Try the included Grace-Study.urs

1. Open the study in this preview and press F5. The first measure has three slashed sixteenths sharing one beam group and one slash. The next measure has one slashed eighth with a flag.
2. In Input, click a small head or move left from the main note. Shift plus Left or Right extends a selection. Use UNB to remove the beam. Select the first and last heads and use BEM or Shift+B to restore it. BSB on the second note breaks secondary levels. BSB 0 restores them.
3. Use Shift+S or SLR on a grace note, move right to the main note and press Enter. Try the same gesture in reverse. A tie needs matching pitches. Select a mark to adjust its handles as usual.
4. Try X, SU, SD, SO, CUE or Alt+Enter. The Slashed checkbox changes the group when toggled on a beamed note. In Engrave try selecting and dragging a beam handle, nudging an accidental, or moving a small note with Ctrl+Left or Ctrl+Right.
5. In House Style > Grace and cue, change Grace beam thickness to 80%. Compare the PDF export against the included study. The noteheads, flags and normal beams should retain their size.

## Entry and scaling

GRA and GRS still start entry. Esc returns to measured entry. Each group holds up to eight pitches before its host and consumes no metrical time. Beam membership is explicit. Select two notes in one group using the usual commands. A group containing a slashed note draws one stroke at the first stem. Removing the beam restores independent flags and slash markings.

GraceBeamPercent and CueBeamPercent are independent percentages of the regular beam thickness, from 10 to 100. Defaults are 65 and 75. The factors multiply for a cue-grace beam (48.75%). A beam containing mixed sizes uses the largest applicable weight throughout. At low zoom the one-pixel minimum can conceal the difference.

## Preview scope

Grace notes have individual pitch, written value, cue size, stem, accidental, dot and offset controls. Test cross-staff placement with XST on a beam between adjacent unpaired staves of equal size. Use Ctrl+C and Ctrl+V in Input to append a copied grace selection before another onset.

This preview does not provide grace chords or grace tuplets. Beam endpoints stay within a single grace run. Some operations spanning both measured and grace notes, including mixed-range clipboard operations, remain limited. The format and legacy Windows memory requirements still need compatibility testing.
