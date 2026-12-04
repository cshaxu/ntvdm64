param([Parameter(Mandatory)][string]$Output)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
if(Test-Path $Output){throw 'Output must be new'}
$out=(New-Item -ItemType Directory $Output).FullName
$check="$repo/tools/build/addon/check-destination.cmd"
$cases=@(@('O:\WINNT',2),@('O:\WINNT\',2),@('O:\WINNT\system32\',2),@('o:/winnt/system32',2),@('O:\WINNT\packages\nested',2),
 @('O:\WINNT\system32\..\tests',2),@("$repo\assets\release",0),@('O:\WINNT-other',0))
foreach($case in $cases){
 & $check $case[0] *> "$out/case-$($cases.IndexOf($case)).log"
 if($LASTEXITCODE -ne $case[1]){throw "Destination result mismatch: $($case[0])"}
}
# Exercise the real wrapper and generated publisher guard before any build/copy.
$template=[IO.File]::ReadAllText("$repo/tools/build/addon/publish-addons.cmd.in")
$candidate=$template.Replace('@publish_repo@',$repo).Replace('@publish_build@',$out)
[IO.File]::WriteAllText("$out/publisher.cmd",$candidate.Replace("`r`n","`n").Replace("`n","`r`n"),[Text.Encoding]::ASCII)
foreach($entry in @("$repo/tools/publish-addons.cmd","$out/publisher.cmd")){
 & $entry 'O:\WINNT\system32' *> "$out/reject-$([IO.Path]::GetFileName($entry)).log"
 if($LASTEXITCODE -ne 2){throw 'Publisher did not reject runtime destination'}
 if((Get-Content "$out/reject-$([IO.Path]::GetFileName($entry)).log" -Raw) -notmatch 'publication into O:\\WINNT is prohibited'){throw 'Wrong rejection reason'}
}
$guest=Get-Content "$repo/assets/winnt-guest-manifest.json" -Raw|ConvertFrom-Json
$addon=Get-Content "$repo/assets/release/addon-manifest.json" -Raw|ConvertFrom-Json
$hashes=@($addon.drivers.sha256)+@($addon.utilities.sha256)
$archive="$repo/assets/winnt.zip"
if((Get-FileHash $archive).Hash -ine $guest.archive_sha256){throw 'Guest archive changed'}
Add-Type -AssemblyName System.IO.Compression.FileSystem
$zip=[IO.Compression.ZipFile]::OpenRead($archive)
$count=0
try {
 foreach($e in $zip.Entries){
  if(!$e.Name){continue}
  if($e.FullName -match '(?i)(^|/)(packages|PATCH)/|\.cmd$|win\d+-(setup|launch)\.zip$'){throw "Tool package in guest archive: $($e.FullName)"}
  $row=@(@($guest.files)+@($guest.archive_only)|Where-Object path -eq $e.FullName)
  if($row.Count -ne 1){throw "Unmanifested member: $($e.FullName)"}
  $stream=$e.Open();$sha=[Security.Cryptography.SHA256]::Create()
  try {$hash=[BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','')}finally{$stream.Dispose();$sha.Dispose()}
  if($hash -ine $row[0].sha256 -or $hash -in $hashes){throw "Wrong member identity: $($e.FullName)"}
  $count++
 }
}finally{$zip.Dispose()}
@{passed=$true;destinationCases=$cases.Count;publisherChecks=2;guestMembers=$count;archiveSha256=$guest.archive_sha256}|ConvertTo-Json|Set-Content "$out/result.json"
'PASS publication destinations and original guest archive identities'
