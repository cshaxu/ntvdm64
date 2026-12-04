param([Parameter(Mandatory)][string]$PackageRoot,
      [Parameter(Mandatory)][string]$Output)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../../..").Path
$root=(Resolve-Path -LiteralPath $PackageRoot).Path
if(Test-Path $Output){throw 'Output must be new'}
$rows=@(Get-Content "$root/SHA256SUMS.TXT")
$seen=@{}
foreach($row in $rows){
 $hash,$path=$row.Split('|',2)
 if($hash -notmatch '^[0-9A-Fa-f]{64}$' -or $seen.ContainsKey($path)){throw 'Invalid manifest row'}
 $file=[IO.Path]::GetFullPath((Join-Path $root $path))
 if(!$file.StartsWith($root+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Path outside package'}
 if((Get-FileHash -LiteralPath $file).Hash -ine $hash){throw "Package hash mismatch: $path"}
 if((Get-FileHash -LiteralPath (Join-Path $repo $path)).Hash -ine $hash){throw "Source/release mismatch: $path"}
 $seen[$path]=$true
}
$actual=@(Get-ChildItem $root -Recurse -File)
if($actual.Count -ne $rows.Count+1){throw 'Unregistered package member'}
if(Test-Path "$root/tools/win95-launch"){throw 'Retired package included'}
foreach($name in 'APPLY','UNAPPLY','INSTALL','REMOVE','SETUP','WIN','PREPARE-CABS','PACKAGE'){
 $file="$root/tools/win95-setup/$name.CMD"
 $text=[IO.File]::ReadAllText($file)
 if($text -match '(?<!\r)\n' -or $text.Contains('win95-launch')){throw "Invalid CMD checkout or retired dependency: $name"}
}
@{passed=$true;members=$rows.Count;scope='Complete manifest, current released payload identity, self-contained scripts and CMD line endings'}|
 ConvertTo-Json|Set-Content $Output
