param([Parameter(Mandatory)][string]$Launcher,
      [Parameter(Mandatory)][string]$Output)
$ErrorActionPreference='Stop'
if(Test-Path $Output){throw 'Output must be new'}
$out=(New-Item -ItemType Directory $Output).FullName
$bin=(New-Item -ItemType Directory "$out/system32").FullName
$c=(New-Item -ItemType Directory "$out/drivec").FullName
$d=(New-Item -ItemType Directory "$out/drived").FullName
Copy-Item -LiteralPath $Launcher -Destination "$bin/run16.exe"
$ini="$out/ntvdm64.ini"
[IO.File]::WriteAllText($ini,"[Drives]"+[Environment]::NewLine+"C=$c"+[Environment]::NewLine+"D=$d"+[Environment]::NewLine)
function Query([string]$path,[string]$expected) {
 $actual=(& "$bin/run16.exe" --resolve-guest-path $path | Out-String).Trim()
 $code=$LASTEXITCODE
 if($expected){
  if($code -or $actual -ine $expected){throw "Query mismatch: $path code=$code output=$actual"}
 }elseif(!$code -or $actual){throw "Invalid query accepted: $path"}
}
# Keep the fixture under an existing short repository path.
Query 'C:\.' $c
Query 'D:\.' $d
Query 'C:\absent' ''
Query 'C:relative' ''
[IO.File]::WriteAllText($ini,"[Drives]"+[Environment]::NewLine+"C=$out\absent"+[Environment]::NewLine)
Query 'C:\.' ''
Remove-Item -LiteralPath $ini
Query $c $c
@{passed=$true;launcher=(Get-FileHash $Launcher).Hash;
 scope='Actual launcher; mapped and ordinary directories, missing path, relative path and invalid map; no guest launch'} |
 ConvertTo-Json | Set-Content "$out/result.json"
