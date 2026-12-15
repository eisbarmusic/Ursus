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
    $index=0;$group=0
    foreach($name in 'Application','Document'){
        $group++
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
