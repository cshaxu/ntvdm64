param([Parameter(Mandatory)][string]$BuildRoot,[Parameter(Mandatory)][string]$OutputRoot)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$build=(Resolve-Path $BuildRoot).Path
$output=(Resolve-Path $OutputRoot).Path
if(!$build.StartsWith("$repo\build\.ninja\") -or $build -eq "$repo\build\.ninja\addon" -or !$output.StartsWith("$repo\build\")){throw 'Require an independent build and owned output'}
$manifest=Get-Content "$output/addon-manifest.json" -Raw|ConvertFrom-Json
$expected=@{cab=4;hash=4;grp=4;ini=4;lnk=4;szdd=4;pif=5;winpath=8;reg=8}
if($manifest.utilities.Count -ne 9){throw 'utility count'}
foreach($u in $manifest.utilities){
 if($u.sources.Count -ne $expected[$u.id]){throw "source count $($u.id)"}
 foreach($s in $u.sources){if((Get-FileHash "$repo/$($s.path)").Hash -ine $s.sha256){throw "input $($s.path)"}}
 if((Get-FileHash "$output/$($u.file)").Hash -ine $u.sha256){throw "binary $($u.file)"}
}
$before=@(Get-ChildItem $output -File|ForEach-Object{[pscustomobject]@{name=$_.Name;sha256=(Get-FileHash $_.FullName).Hash}})
$verifier="$build/reg/verify-inputs.cmd"
$bytes=[IO.File]::ReadAllBytes($verifier)
$target="$output/../input-under-test.h"
$header="$repo/src/addon/common/file-helpers.h"
$replacement=[Text.Encoding]::UTF8.GetString($bytes).Replace($header.Replace('/','\'),([IO.Path]::GetFullPath($target)))
if($replacement -eq [Text.Encoding]::UTF8.GetString($bytes)){throw 'Input substitution missing'}
try {
 [IO.File]::WriteAllText($verifier,$replacement,[Text.UTF8Encoding]::new($false))
 foreach($case in 'missing','changed'){
  if($case -eq 'changed'){[IO.File]::WriteAllText($target,'modified test header',[Text.UTF8Encoding]::new($false))}
  & "$build/publish-addons.cmd" $output *> "$output/../reject-$case.log"
  if(!$LASTEXITCODE){throw "accepted $case input"}
  $after=@(Get-ChildItem $output -File|ForEach-Object{[pscustomobject]@{name=$_.Name;sha256=(Get-FileHash $_.FullName).Hash}})
  if(Compare-Object $before $after -Property name,sha256){throw "published output changed on $case failure"}
 }
} finally {
 [IO.File]::WriteAllBytes($verifier,$bytes)
 if(Test-Path $target){Remove-Item -LiteralPath $target}
}
'PASS nine input closures; missing/changed header rejected before any published output mutation'
exit 0
