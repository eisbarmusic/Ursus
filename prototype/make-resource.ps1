# Emit the two Windows icon groups from the offline kit's ICO output.
$ErrorActionPreference='Stop'
$writer=[IO.BinaryWriter]::new([IO.File]::Create("$PSScriptRoot/ursus.res"))
function Write-Resource([int]$type,[int]$id,[byte[]]$data){
    $writer.Write([int]$data.Length); $writer.Write([int]32)
    foreach($n in 65535,$type,65535,$id){$writer.Write([uint16]$n)}
    $writer.Write([int]0);$writer.Write([int]0);$writer.Write([int]0);$writer.Write([int]0)
    $writer.Write($data)
    while($writer.BaseStream.Position%4){$writer.Write([byte]0)}
}
try {
    Write-Resource 0 0 @()
    Add-Type -AssemblyName System.Drawing
    function Read-Dib([string]$file) {
        $image=[Drawing.Bitmap]::new("$PSScriptRoot/Artwork/$file")
        $bmp=[Drawing.Bitmap]::new($image.Width,$image.Height,[Drawing.Imaging.PixelFormat]::Format24bppRgb)
        $g=[Drawing.Graphics]::FromImage($bmp)
        $stream=[IO.MemoryStream]::new()
        try {
            $g.DrawImage($image,0,0,$image.Width,$image.Height)
            $bmp.Save($stream,[Drawing.Imaging.ImageFormat]::Bmp)
            $bytes=$stream.ToArray()
            return ,([byte[]]$bytes[14..($bytes.Length-1)])
        } finally {$stream.Dispose();$g.Dispose();$bmp.Dispose();$image.Dispose()}
    }
    Write-Resource 2 100 (Read-Dib 'Alpha.png')
    $index=0;$group=0
    foreach($name in 'Application','Document'){
        $group++
        if($name -eq 'Application'){
            # The supplied artwork is opaque. Classic icon DIBs include a zero AND mask.
            $sizes=16,20,24,32,40,48,64,128,256
            $set=[IO.MemoryStream]::new()
            $dir=[IO.BinaryWriter]::new($set)
            foreach($v in 0,1,$sizes.Count){$dir.Write([uint16]$v)}
            foreach($n in $sizes){
                $dib=Read-Dib "Application-$n.png"
                if([BitConverter]::ToInt32($dib,4) -ne $n -or [BitConverter]::ToInt32($dib,8) -ne $n){throw "Incorrect icon dimensions for $n"}
                [BitConverter]::GetBytes([int](2*$n)).CopyTo($dib,8)
                $mask=[byte[]]::new([Math]::Ceiling($n/32)*4*$n)
                [byte[]]$blob=$dib+$mask
                $index++
                Write-Resource 3 $index $blob
                $dir.Write([byte]($n%256));$dir.Write([byte]($n%256))
                foreach($v in 0,1,24){$dir.Write([uint16]$v)}
                $dir.Write([int]$blob.Length);$dir.Write([uint16]$index)
            }
            Write-Resource 14 $group $set.ToArray()
            $dir.Dispose()
            continue
        }
        $path="$PSScriptRoot/Icons/$name.ico"
        if(!(Test-Path $path)){continue}
        $bytes=[IO.File]::ReadAllBytes($path)
        $set=[IO.MemoryStream]::new()
        $dir=[IO.BinaryWriter]::new($set)
        $dir.Write($bytes,0,6)
        $count=[BitConverter]::ToUInt16($bytes,4)
        for($i=0;$i -lt $count;$i++){
            $pos=6+$i*16;$index++
            $size=[BitConverter]::ToInt32($bytes,$pos+8)
            $start=[BitConverter]::ToInt32($bytes,$pos+12)
            $dir.Write($bytes,$pos,12);$dir.Write([uint16]$index)
            $blob=[byte[]]::new($size)
            [Array]::Copy($bytes,$start,$blob,0,$size)
            Write-Resource 3 $index $blob
        }
        Write-Resource 14 $group $set.ToArray()
        $dir.Dispose()
    }
}finally{$writer.Dispose()}
