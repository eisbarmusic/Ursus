param([string]$Output=(Join-Path $PSScriptRoot 'Icons'))
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
[void][IO.Directory]::CreateDirectory($Output)
function Write-IconSet($name,$files) {
    $images=@()
    foreach($item in $files){
        $b=[Drawing.Bitmap]::new($item.FullName)
        try {
            $n=$b.Width
            $spec=if($item.Directory.Name -eq 'Toolbar'){24}else{[int]($item.BaseName.Split('-')[-1])}
            if($n -ne $spec -or $n -ne $b.Height -or $n -gt 256){throw "Wrong size for $($item.Name)"}
            $visible=$false
            for($y=0;$y -lt $n -and !$visible;$y++){
                for($x=0;$x -lt $n;$x++){if($b.GetPixel($x,$y).A){$visible=$true;break}}
            }
            if(!$visible){continue}
            $ms=[IO.MemoryStream]::new()
            $b.Save($ms,[Drawing.Imaging.ImageFormat]::Png)
            $images+=@{Size=($n%256);Bytes=$ms.ToArray()}
            $ms.Dispose()
        }finally{$b.Dispose()}
    }
    if(!$images.Count){return}
    $path=Join-Path $Output "$name.ico"
    $bw=[IO.BinaryWriter]::new([IO.File]::Create($path))
    try {
        $bw.Write([uint16]0);$bw.Write([uint16]1);$bw.Write([uint16]$images.Count)
        $offset=6+16*$images.Count
        foreach($im in $images){
            $bw.Write([byte]$im.Size);$bw.Write([byte]$im.Size);$bw.Write([uint16]0)
            $bw.Write([uint16]1);$bw.Write([uint16]32)
            $bw.Write([int]$im.Bytes.Length);$bw.Write([int]$offset);$offset+=$im.Bytes.Length
        }
        foreach($im in $images){$bw.Write([byte[]]$im.Bytes)}
    }finally{$bw.Dispose()}
    Write-Output $path
}
foreach($f in Get-ChildItem "$PSScriptRoot/Toolbar" -Filter *.png -File){Write-IconSet $f.BaseName @($f)}
foreach($name in 'Application','Document'){
    Write-IconSet $name (Get-ChildItem "$PSScriptRoot/$name" -Filter *.png -File | Sort-Object {[int]($_.BaseName.Split('-')[-1])})
}
