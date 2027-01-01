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
    # Opt in to a side-by-side proof only for a flagged preview commit.
    if ($env:GITHUB_ACTIONS -and $env:GITHUB_REF_NAME -eq 'feature/engraving-tools' -and
        ((git log -1 --format=%s) -match '\[spacing proof\]')) {
        & ..\tools\spacing-proof.ps1
    }
    # Render this preview's manual on Windows with the system Times New Roman fonts.
    if ($env:GITHUB_ACTIONS -and $env:GITHUB_REF_NAME -eq 'feature/engraving-tools' -and
        ((git log -1 --format=%s) -match '\[manual proof\]')) {
        & python -m pip install --disable-pip-version-check --quiet reportlab==4.4.10
        if ($LASTEXITCODE) { throw 'Cannot install manual renderer' }
        & python ..\tools\render-manual.py
        if ($LASTEXITCODE) { throw 'Manual rendering failed' }
        # Transport only the public PDF proof for review before committing it.
        & python -c "import base64,zlib,pathlib; s=base64.b64encode(zlib.compress(pathlib.Path('../docs/manuals/Ursus-0.3.0.pdf').read_bytes(),9)).decode(); [print('MANUAL',i,s[i:i+3000]) for i in range(0,len(s),3000)]"
    }
    if ($Test) {
        # Piping a GUI process makes Windows PowerShell wait for its exit.
        & .\Ursus-22c.exe --test | Select-Object -Last 1
        if ($LASTEXITCODE) { throw "Test failed at source line or startup code $LASTEXITCODE" }
        Write-Output 'Passed'
    }
} finally { Pop-Location }






