# Run from prototype after building Ursus. The proof uses the same fixture,
# resource, fonts and compiler with the two unmodified sets of engine headers.
param([string]$Reference = '0028dc3dcdca109344fcd30b2fd960daf37a5f23')
$ErrorActionPreference = 'Stop'
$root = (Get-Location).Path
$zigDir = (Resolve-Path '..\zig-x86_64-windows-0.17.1').Path
$entry = (Resolve-Path '..\experiments\win32-staff\nt4-entry.c').Path
$fixture = Get-Content -Raw -Encoding UTF8 ..\tools\spacing-proof.h
foreach ($pair in @(@('before',$Reference),@('after','HEAD'))) {
    $tag,$revision = $pair
    $dest = Join-Path $root "cache-local\proof-$tag"
    New-Item -ItemType Directory -Path $dest -Force | Out-Null
    git -C .. archive --format=tar "--output=$dest\src.tar" $revision prototype
    if ($LASTEXITCODE) { throw "Cannot archive $revision" }
    tar.exe -xf "$dest\src.tar" -C $dest
    if ($LASTEXITCODE) { throw 'Cannot extract proof sources' }
    $source = Join-Path $dest 'prototype\ursus.c'
    $c = [IO.File]::ReadAllText($source)
    $c = $c.Replace('int WINAPI WinMain(', $fixture + "`n" + 'int WINAPI WinMain(')
    $c = $c.Replace('if(unattended)return test(win);','if(unattended)return spacingProof();')
    if (!$c.Contains('return spacingProof();')) { throw 'Test entry point changed' }
    [IO.File]::WriteAllText($source,$c)
    & "$zigDir\zig.exe" cc -target x86-windows-gnu -std=c99 -Os -nostdlib -isystem "$zigDir\lib\libc\include\any-windows-any" '-Wl,--entry,ursus_entry' '-Wl,--subsystem,windows' $source ursus.res $entry -o "proof-$tag.exe" -lkernel32 -luser32 -lgdi32
    if ($LASTEXITCODE) { throw 'Cannot compile proof' }
    & ".\proof-$tag.exe" --test | Select-Object -Last 1
    if ($LASTEXITCODE) { throw "Export failed at $LASTEXITCODE" }
    foreach ($i in 0..9) {
        if ($i -eq 9 -and $tag -eq 'before') { continue }
        $file = Join-Path $root "spacing-$i.pdf"
        $bytes = [IO.File]::ReadAllBytes($file)
        if ($bytes.Length -lt 1000) { throw "Empty proof $i" }
        Move-Item $file "$dest\spacing-$i.pdf" -Force
        if ($env:GITHUB_ACTIONS -and $env:GITHUB_REF_NAME -eq 'feature/engraving-tools') {
            # Emit just the synthetic, font-outlined pages for comparison.
            $buf = New-Object IO.MemoryStream
            $stream = New-Object IO.Compression.DeflateStream($buf,[IO.Compression.CompressionMode]::Compress,$true)
            $stream.Write($bytes,0,$bytes.Length)
            $stream.Dispose()
            $data = [Convert]::ToBase64String($buf.ToArray())
            $buf.Dispose()
            for ($n=0; $n -lt $data.Length; $n+=3000) {
                $chunk = $data.Substring($n,[Math]::Min(3000,$data.Length-$n))
                Write-Output "PROOF $tag $i $n $chunk"
            }
        }
    }
}
