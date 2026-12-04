param([Parameter(Mandatory)][string]$InstallRoot,[Parameter(Mandatory)][string]$Apply,[Parameter(Mandatory)][string]$Unapply,[Parameter(Mandatory)][string]$BuildRoot)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $InstallRoot).Path.TrimEnd('\')
$build=[IO.Path]::GetFullPath($BuildRoot)
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
if(!$root.StartsWith($repo+'\build\',[StringComparison]::OrdinalIgnoreCase)){throw 'Build-owned installation required'}
if(Test-Path "$root/.WINPATH"){throw 'Existing journal must be preserved'}
New-Item -ItemType Directory -Force $build|Out-Null
function Snapshot {
 $files=@{};Get-ChildItem -LiteralPath $root -File -Recurse | Where-Object {$_.FullName -notmatch '(?i)\\\.WINPATH\\'} | ForEach-Object {$files[$_.FullName.Substring($root.Length)]=(Get-FileHash -LiteralPath $_.FullName).Hash};return $files
}
function Invoke-Package($script) {
 & cmd.exe /d /c "`"$script`" 31 `"$root`"" | Out-Null
 return $LASTEXITCODE
}
$before=Snapshot
if((Invoke-Package $Apply) -ne 0){throw 'Apply failed'}
if(!(Test-Path "$root/.WINPATH/JOURNAL")){throw 'Missing journal'}
if((Invoke-Package $Apply) -eq 0){throw 'Repeated apply did not refuse existing journal'}
if((Invoke-Package $Unapply) -ne 0){throw 'Undo failed'}
if(Test-Path "$root/.WINPATH"){throw 'Journal not removed'}
$after=Snapshot
if($before.Count -ne $after.Count){throw 'File count changed'}
foreach($key in $before.Keys){if($before[$key] -ne $after[$key]){throw "File not restored: $key"}}
'PASS migration journal, repeat refusal and exact restoration'
