# Ursus Music Engraving System

Alpha 0.1.22c is the December 2026 tester build. It is a native 32-bit Windows application.

## Testing

The local distribution is `Ursus-alpha-0.1.22c-Testers.zip`. Extract the whole package and keep the Fonts folder beside Ursus.exe. Open Assembly.urs with Ctrl+O and press F11. Save test projects under new names.

The [bilingual manual source](docs/manuals/manual.txt) covers the keyboard exercise and command reference. Both rendered PDFs are in the local tester package. See the [prototype notes](prototype/README.md) for implementation details and the [backlog](docs/TODO.md) for known follow-ups.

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
