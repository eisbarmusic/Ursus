# Windows compatibility: initial investigation

Status: investigation, not a platform decision. Checked 11 December 2026.

## First experiment result

The owner built a CRT-free x86 Win32 window experiment with Zig 0.17.1 and confirmed it opens, draws five lines, redraws on resize and closes in a Windows NT 4.0 build 1381 SP6a VM. The 3,584-byte binary declares OS and subsystem versions 4.0 and statically imports only KERNEL32, USER32 and GDI32. See `../experiments/win32-staff/README.md` for the command and limits. This validates the particular experiment, not a toolchain decision or full application compatibility. The regular Zig CRT build imported modern Universal C Runtime DLLs; the candidate deliberately used its own minimal startup instead.

## Objective and present observations

Seek the broadest practical Windows NT compatibility, with NT 4.0 as a proposed minimum and NT 3.x a possible stretch. A native Win32 x86 application with minimal dependencies is a candidate, not a finalized requirement. Verify the actual minimum by building and running the result; setting a version macro alone is insufficient.

On the current development machine, Windows reports NT 10.0 build 26300 on x64. A PATH lookup found Git, but did not find `cl`, `clang`, `gcc`, `g++`, `cmake`, `dumpbin`, `llvm-readobj` or `objdump`. No Visual Studio installation was established by the available installer lookup. This is not proof that no compiler is installed elsewhere. No application was compiled or tested on an older Windows system during this investigation.

## Toolchain candidates

1. A suitably licensed historical Microsoft C/C++ toolchain and matching SDK: investigate whether it can run on a modern host or in a controlled older build environment, produce x86 binaries, and support the intended code style. Actual versions, licensing, acquisition and runtime dependencies remain to be established.
2. A current or older GCC/Clang-based Windows cross-toolchain: investigate available headers, import libraries, runtime libraries, linker output and compatibility with a deliberately restricted Win32 API surface. Do not assume that current MinGW-w64 distributions target NT 4.0.
3. A current MSVC toolchain for modern development and comparison, potentially alongside a historical-target toolchain. Microsoft documents that current MSVC support targets Windows 7 SP1 and later; this is not evidence of NT 4.0 compatibility. The currently documented x86 minimum subsystem version is 5.01, above NT 4.0. Merely changing version macros or PE metadata cannot prove a binary will run on an older system.

References: [Microsoft: target version macros](https://learn.microsoft.com/en-us/cpp/porting/modifying-winver-and-win32-winnt?view=msvc-170), [Microsoft: subsystem linker option](https://learn.microsoft.com/en-us/cpp/build/reference/subsystem-specify-subsystem?view=msvc-170), [Microsoft: supported platforms](https://learn.microsoft.com/en-us/cpp/overview/supported-platforms-visual-cpp?view=msvc-170), [mingw-w64 toolchain overview](https://www.mingw-w64.org/).

## Small experiment to run when tools and test environments are available

1. Build a minimal 32-bit native Win32 GUI executable that opens a window, paints a line using GDI and exits cleanly. Keep it independent of Ursus application architecture.
2. Record compiler, linker, SDK, runtime, target flags, binary size, PE machine type, subsystem and OS version fields, imported DLLs and imported functions, including runtime dependencies. Inspect the actual binary, not only source declarations.
3. Run the same binary on a modern Windows installation and on legally obtained, appropriately configured target Windows environments, starting with NT 4.0 if available. Record exact OS version and service pack, startup, painting and exit results. A virtual machine may help but is not a substitute for recording its configuration.
4. Repeat with the other candidate toolchains; compare reproducibility, dependency footprint, licensing, development ergonomics and observed compatibility. Verify behavior again as additional application features and libraries are introduced.

No successful legacy compatibility claim is made until those tests are performed. Installation of a toolchain, obtaining older Windows media and configuring a virtual machine are outside the work completed so far.
