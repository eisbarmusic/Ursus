# Ursus Music Engraving System

[R0 alpha 0.1.23](https://github.com/eisbarmusic/Ursus/releases/tag/R0) is a public prerelease of the native 32-bit Windows application.

## Trying R0

Extract the entire Windows ZIP. Keep Fonts beside Ursus.exe. Open examples/Assembly.urs with Ctrl+O and press F5. To try the built-in two-bar score choose File > Mary Had a Little Lamb.

F2 opens Setup, F3 Input, F4 Engrave and F5 Assembly. Shift+F5 edits the system or layout. Ctrl+S updates the active project. Use Ctrl+Shift+S for a separate copy. Keep originals when testing, especially if you use older versions.

See the [user guide in English and Chinese](docs/manuals/manual.txt), [Windows notes](prototype/README.md), [build history](CHANGELOG.md) and [backlog](docs/TODO.md). Include the build number from Help > About in bug reports.

## Building

Use Windows PowerShell or PowerShell on Windows with Zig 0.17.1 for x86_64 Windows extracted to `zig-x86_64-windows-0.17.1` at the project root. Run the following from that root with write access to the working directory.

```powershell
./prototype/build.ps1 -Test
```

The local development machine also supports `./prototype/build-local.ps1` using three cached x86 import libraries under the Win32 experiment. Those libraries and Zig are local build dependencies and are excluded from Git. The output is `prototype/Ursus-22c.exe`. The program loads the bundled [EB-Vivace font](prototype/Fonts/NOTICE.txt) privately on supported systems. Windows NT 4.0 compatibility remains unverified.

## Project layout

- `prototype/` contains application sources, resources, house style and icon templates.
- `experiments/win32-staff/` contains the original GDI study and the CRT-free entry point used by the prototype.
- `examples/` contains sample scores. The tester ZIP includes Assembly.urs.
- `docs/` contains design notes, spacing rules, manuals and the development backlog.
- `usertests/` holds test projects. New tester scores remain local by default.
- `archive/` holds older builds, proofs and working material on the development machine.
