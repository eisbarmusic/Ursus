# Direct build using the compiler and cached import libraries in this checkout.
$ErrorActionPreference='Stop'
Push-Location (Split-Path $PSScriptRoot -Parent)
try {
$z = '.\zig-x86_64-windows-0.17.1'
& .\prototype\make-resource.ps1
foreach ($src in 'prototype/ursus','experiments/win32-staff/nt4-entry') {
$obj = 'prototype/' + (Split-Path $src -Leaf) + '.obj'
& "$z\zig.exe" -cc1 -triple i386-w64-windows-gnu "-fgnuc-version=4.2.1" -ferror-limit 3 -emit-obj -Os -Wall -isystem "$z\lib\include" -isystem "$z\lib\libc\include\any-windows-any" "$src.c" -o $obj
if ($LASTEXITCODE) {throw 'compile'}
}
$libs = Get-ChildItem experiments/win32-staff/cache-global -Recurse -Include kernel32.lib,user32.lib,gdi32.lib
& "$z\zig.exe" lld-link /entry:ursus_entry /subsystem:windows,4.0 /machine:x86 /out:prototype/Ursus-22c.exe prototype/ursus.obj prototype/nt4-entry.obj prototype/ursus.res $libs.FullName
if ($LASTEXITCODE) {throw 'link'}
$run=Start-Process .\prototype\Ursus-22c.exe -ArgumentList '--test' -WindowStyle Hidden -PassThru
if ($run.WaitForExit(5000)) {
    if ($run.ExitCode) {throw "Check failed at source line $($run.ExitCode)"}
    Write-Output 'Walkthrough and paint checks passed'
} else {throw 'test timeout'}
} finally { Pop-Location }






