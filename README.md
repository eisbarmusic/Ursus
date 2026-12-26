# Ursus Music Engraving System

## Latest release

**[Download the latest Windows release (portable ZIP)](https://github.com/eisbarmusic/Ursus/releases/download/R0.2.1/Ursus-R0.2.1-Windows.zip)** · [Windows installer](https://github.com/eisbarmusic/Ursus/releases/download/R0.2.1/Ursus-R0.2.1-Setup.exe) · [Release notes and earlier builds](https://github.com/eisbarmusic/Ursus/releases)

The current alpha is [R0.2.1](https://github.com/eisbarmusic/Ursus/releases/tag/R0.2.1). Use Help > About to identify your build. The file BUILD.txt in the download links to its exact source revision and test run.

## Latest preview build

[Browse successful Windows previews](https://github.com/eisbarmusic/Ursus/actions/workflows/windows.yml?query=branch%3Afeature%2Fengraving-tools+status%3Asuccess) · [Changes being tested](https://github.com/eisbarmusic/Ursus/pull/13)

Sign in to GitHub, open the newest successful run, then download **Ursus-Windows-〈build number〉** under **Artifacts**. Preview downloads expire after seven days. If the newest download has expired, use the release above.

Test on copies of your scores. A preview may save files that earlier builds cannot open.

[Spacing test guide](docs/SPACING_TESTS.md) · [Spacing rules](docs/SPACING.md)

## R0.2.1 testing notes

Use `OTT 8va` or `OTT 15 BELOW` for octave lines. Click once to move an ottava or tuplet together. Double-click a component to move it independently. New ottavas, dashed hooks and fixed-gap overrides require slice format 20. Keep copies for build 42.

Press **F1** to search the command index. Replace names in angle brackets with your values. [Command guide](docs/COMMAND_INDEX.md)

Use ordinary note commands to beam, slur and edit grace and cue notes. House Style controls small beam thickness and ledger line dimensions.

**Save a copy first.** Grace beams, grace anchors and extended grace edits can require slice format 19. R0.2.0 cannot open those slices.

Open examples/Spacing-Studies.urs and press F5 to compare eight systems on two pages. Slice 5 tests the four inner triplets and the even sixteenths beneath them. Use RSP after an edit to refit the music. Crowded means clearances have been compressed. Overfull means the protected distances exceed the available width.

House Style > Spacing controls short-note balance, the offset for crossed voices and accidental column sharing. Individual accidental and key-signature edits remain available. Two-note tremolos follow stem tips. Secondary beam ends close against the stems in both beaming styles.

Select a tuplet bracket and press X to flip it and its number. Inner and outer brackets flip independently. Save a copy first. Flipped brackets require slice format 18 and cannot be opened by 0.1.x.

Use Save As before adding spacers or selecting custom brace glyphs. These features require slice format 11, which earlier builds cannot open.

## Trying R0

Run Setup and choose a new, writable folder, or extract the entire Windows ZIP. Keep Fonts beside Ursus.exe. Setup requires no administrator rights. Back up scores and settings before removing the installed folder. Open examples/Assembly.urs with Ctrl+O and press F5. To try the built-in two-bar score choose File > Mary Had a Little Lamb.

F2 opens Setup, F3 Input, F4 Engrave and F5 Layout. Shift+F5 edits the system or layout. Ctrl+S updates the active project. Use Ctrl+Shift+S for a separate copy. Keep originals when testing, especially if you use older versions.

See the [English reference](docs/manuals/Ursus-R0-English.md), [中文操作手册](docs/manuals/Ursus-R0-Chinese.md), [Windows notes](prototype/README.md), [build history](CHANGELOG.md) and [backlog](docs/TODO.md). Include the build number from Help > About in bug reports.

## Building

Use Windows PowerShell or PowerShell on Windows with Zig 0.17.1 for x86_64 Windows extracted to `zig-x86_64-windows-0.17.1` at the project root. Run the following from that root with write access to the working directory.

```powershell
./prototype/build.ps1 -Test
```

The local development machine also supports `./prototype/build-local.ps1` using three cached x86 import libraries under the Win32 experiment. Those libraries and Zig are local build dependencies and are excluded from Git. The output is `prototype/Ursus-22c.exe`. The program loads the bundled [EB-Vivace font](prototype/Fonts/NOTICE.txt) privately on supported systems. Windows NT 4.0 compatibility remains unverified.

## Project layout

- `prototype/` contains application sources, resources, house style and icon templates.
- `experiments/win32-staff/` contains the original GDI study and the CRT-free entry point used by the prototype.
- `examples/` contains sample scores. The tester ZIP includes `Assembly.urs` and `Spacing-Studies.urs`.
- `docs/` contains design notes, spacing rules, manuals and the development backlog.
- `usertests/` holds test projects. New tester scores remain local by default.
- `archive/` holds older builds, proofs and working material on the development machine.
