# Win32 staff compatibility experiment

This is a small, disposable compatibility experiment, not the Ursus engraving engine. It opens a native window and draws five horizontal lines with GDI. The source uses conservative C syntax and explicit Win32 ANSI calls; these choices do not by themselves establish compatibility with any particular Windows version.

## Status

Built with Zig 0.17.1 on the owner's Windows machine using the command below. The owner confirmed that the window displayed five lines, redrew on resize and closed normally. The executable is 69,120 bytes; inspection of its PE header found x86 machine type 0x014c, Windows GUI subsystem, and OS and subsystem versions 6.0. Imported dependencies have not yet been inspected. Windows NT 4.0 compatibility is unverified.

The assistant's sandbox could not build or inspect with Zig because temporary compiler file operations failed; the owner ran the build in their own PowerShell session.

## Candidate modern-host build

One possible first comparison toolchain is a portable Zig distribution providing `zig cc`; this is a candidate for an experiment, not an approved project toolchain or a promise of legacy compatibility. Obtain it from the [official download page](https://ziglang.org/download/), verify the release's published checksum, and make its `zig.exe` available on PATH. Exact version and setup should be recorded with the results.

From this directory, the following is a proposed x86 Windows GNU-target command; its behavior still needs to be verified with the selected Zig version:

```powershell
zig cc -target x86-windows-gnu -std=c89 -Os "-Wl,--subsystem,windows" staff.c -o staff.exe -luser32 -lgdi32
```

Run `staff.exe`, check that the window displays five lines and redraws correctly when resized, then close it. Record toolchain version, file size, PE headers, imported DLLs and functions, and the operating system used. Also test on a properly configured NT 4.0 installation before making any compatibility claim. A historical toolchain or another cross-compiler may be needed for older systems; changing PE version fields alone cannot establish compatibility.

Do not commit the generated executable. See `../../docs/WINDOWS_COMPATIBILITY.md` for the wider comparison plan.

## CRT-free candidate (unverified)

`nt4-entry.c` supplies a minimal startup routine so that an experiment can link without the compiler's C runtime. The owner built it with Zig 0.17.1 and confirmed it opens, displays the five staff lines, redraws when resized and closes on Windows NT 4.0 build 1381 SP6a in a VM. This is a proof for this small executable, not a compatibility guarantee for future application code or dependencies. Run from this directory in ordinary PowerShell:

```powershell
& "..\..\zig-x86_64-windows-0.17.1\zig.exe" cc -target x86-windows-gnu -std=c89 -Os -nostdlib -isystem "..\..\zig-x86_64-windows-0.17.1\lib\libc\include\any-windows-any" "-Wl,--entry,ursus_entry" "-Wl,--subsystem,windows" "-Wl,--major-subsystem-version,4" "-Wl,--minor-subsystem-version,0" staff.c nt4-entry.c -o staff-nt4-candidate.exe -lkernel32 -luser32 -lgdi32
```

The resulting executable was 3,584 bytes. Its PE header identifies x86, Windows GUI, OS version 4.0 and subsystem version 4.0. Its static imports are limited to `KERNEL32.dll`, `USER32.dll` and `GDI32.dll`; no modern Universal C Runtime DLLs were imported. Removing the C runtime and changing metadata alone do not establish compatibility: the successful VM run tested this particular binary and functionality only. Future builds require renewed inspection and testing.
