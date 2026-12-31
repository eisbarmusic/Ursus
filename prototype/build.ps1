param([switch]$Test)
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    $zig = '..\zig-x86_64-windows-0.17.1'
    $env:ZIG_GLOBAL_CACHE_DIR = "$PSScriptRoot\cache-global"
    $env:ZIG_LOCAL_CACHE_DIR = "$PSScriptRoot\cache-local"
    & .\make-resource.ps1
    & "$zig\zig.exe" cc -target x86-windows-gnu -std=c99 -Wall -Os -nostdlib -isystem "$zig\lib\libc\include\any-windows-any" "-Wl,--entry,ursus_entry" "-Wl,--subsystem,windows" "-Wl,--major-subsystem-version,4" "-Wl,--minor-subsystem-version,0" ursus.c ursus.res ..\experiments\win32-staff\nt4-entry.c -o Ursus-22c.exe -lkernel32 -luser32 -lgdi32
    if ($LASTEXITCODE) { throw 'Build failed' }
    if ($env:GITHUB_REF_NAME -eq 'feature/engraving-tools') {
        & ..\tools\spacing-proof.ps1
    }
    if ($Test) {
        # Piping a GUI process makes Windows PowerShell wait for its exit.
        & .\Ursus-22c.exe --test | Select-Object -Last 1
        if ($LASTEXITCODE) { throw "Test failed at source line or startup code $LASTEXITCODE" }
        Write-Output 'Passed'
    }
} finally { Pop-Location }






