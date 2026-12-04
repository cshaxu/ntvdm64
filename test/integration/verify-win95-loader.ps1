[CmdletBinding()]
param(
 [Parameter(Mandatory)][string]$OutputRoot,
 [Parameter(Mandatory)][string]$RuntimeRoot,
 [Parameter(Mandatory)][string]$InstallSource,
 [Parameter(Mandatory)][string]$Observer,
 [Parameter(Mandatory)][string]$GuestProbe,
 [ValidateSet('PagingOff','PagingOn','Menu','MenuPaths','AppsOnly')][string]$Case='PagingOn',
 [ValidateRange(30000,180000)][int]$ObservationTimeoutMs=60000
)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$release=Join-Path $repo 'assets/release'
$out=[IO.Path]::GetFullPath($OutputRoot)
if(!$out.StartsWith($repo+'\build\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $out)){throw 'Fresh build output required'}
$source=(Resolve-Path -LiteralPath $InstallSource).Path
$runtime=(Resolve-Path -LiteralPath $RuntimeRoot).Path
$observerPath=(Resolve-Path -LiteralPath $Observer).Path
$probe=(Resolve-Path -LiteralPath $GuestProbe).Path
$isMenu=$Case -in @('Menu','MenuPaths','AppsOnly')
$paging=if($Case -eq 'PagingOff'){'Off'}else{'On'}
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
$null=New-Item -ItemType Directory -Path $out
Assert-TestEnvironment $observerPath (@('private-desktop')+@(Get-GuestAudioRequirements $source -Windows95)) "$out/environment.txt"

$copy=$null;$stage=$null;$scope=$null;$process=$null;$diagnostic=$null;$child=$null
try {
 $copy=& "$PSScriptRoot/ntvdm64-386/New-Win95ProbeCopy.ps1" -DriverImage "$release/NTVDM64.386" `
   -InstanceDriver "$release/INSIGNIA.386" -InstallSource $source `
   -InstallRoot (Get-FreshGuestProbePath $source -MatchSourceLength) -OutputRoot "$out/guest"
 $dest=$copy.Destination
 $patch=Join-Path $dest 'PATCH'
 $diagnostic=Join-Path $patch 'MENU95.LOG'
 $child=Join-Path $patch 'CHILD95.LOG'
 foreach($path in @($diagnostic,$child,"$patch/INSPECT.TAG","$patch/APPS.TAG")){
  if([IO.File]::Exists($path)){Remove-Item -LiteralPath $path -Force}
 }
 & "$repo/tools/test/prepare-test-inputs.cmd" -GuestPatch $dest $copy.Task "$release/compat95.sys" compat95.sys $probe MENU95.EXE *> "$out/stage-inputs.txt"
 if($LASTEXITCODE){throw 'Owned diagnostic input staging failed'}
 & "$repo/tools/test/select-guest-launch.cmd" $dest $copy.Task 95 0 0 install *> "$out/select.txt"
 if($LASTEXITCODE){throw 'Owned Win95 launch profile failed'}
 & "$release/INI.EXE" "$dest/SYSTEM.INI" "$out/SYSTEM.INI.candidate" set 386Enh Paging $paging
 if($LASTEXITCODE){throw 'Owned Paging setup failed'}
 Copy-Item -LiteralPath "$out/SYSTEM.INI.candidate" -Destination "$dest/SYSTEM.INI" -Force
 & "$release/INI.EXE" "$dest/WIN.INI" "$out/WIN.INI.run" set windows run "$patch\MENU95.EXE"
 if($LASTEXITCODE){throw 'Owned WIN.INI diagnostic setup failed'}
 & "$release/INI.EXE" "$out/WIN.INI.run" "$out/WIN.INI.candidate" set windows load ''
 if($LASTEXITCODE){throw 'Owned WIN.INI load isolation failed'}
 Copy-Item -LiteralPath "$out/WIN.INI.candidate" -Destination "$dest/WIN.INI" -Force

 $targets=[ordered]@{'NOTE.LNK'="$dest\NOTEPAD.EXE";'PAINT.LNK'="$dest\APPS95\ACCESS~1\MSPAINT.EXE";'WORD.LNK'="$dest\APPS95\ACCESS~1\WORDPAD.EXE"}
 if($isMenu){
  $encoding=[Text.Encoding]::GetEncoding(936)
  $chinese=[Text.Encoding]::GetEncoding(437).GetString([byte[]](0xb2,0xe2,0xca,0xd4))+'.LNK'
  $targets[$chinese]=$targets['NOTE.LNK']
  foreach($link in $targets.Keys){
   $target=$targets[$link]
   if(!(Test-Path -LiteralPath $target -PathType Leaf)){throw "Missing owned canary input: $target"}
   & "$release/LNK.EXE" create (Join-Path $patch $link) --target $target --directory (Split-Path $target) --codepage 936
   if($LASTEXITCODE){throw "Canary link preparation failed: $link"}
  }
  if($Case -eq 'MenuPaths'){[IO.File]::WriteAllText("$patch/INSPECT.TAG",'path inspection')}
  if($Case -eq 'AppsOnly'){[IO.File]::WriteAllText("$patch/APPS.TAG",'application lifecycle')}
 }

 $stage=New-PhysicalRuntimeStage $runtime -FreshPackageIdentity
 $scope=New-IsolatedPackageScope $stage
 Save-IsolatedPackageManifest $stage "$out/runtime-manifest.json"
 $system=Get-PackageBinaryRoot $stage
 $start=[Diagnostics.ProcessStartInfo]::new($observerPath)
 $start.UseShellExecute=$false;$start.CreateNoWindow=$true;$start.WorkingDirectory=$dest
 $start.Environment['MVDM_OBSERVER_PRIVATE_DESKTOP']='1';$start.Environment['MVDM_OBSERVER_OWN_JOB']='1'
 $start.Environment['PATH']="$system;$env:SystemRoot\System32"
 $start.Environment['TEMP']="$patch\TEMP";$start.Environment['TMP']="$patch\TEMP"
 foreach($arg in @("$system/run16.exe",$dest,"$out/observer.txt","$patch/WIN.PIF",'--observation-timeout-ms',[string]$ObservationTimeoutMs)){$start.ArgumentList.Add($arg)}
 $process=[Diagnostics.Process]::Start($start)
 if(!$process.WaitForExit($ObservationTimeoutMs+20000)){throw 'Owned Win95 diagnostic deadline'}
 $record=Get-Content -LiteralPath "$out/observer.txt" -Raw
 $guestExited=$process.ExitCode -eq 0 -and $record -match '(?m)^result=exited\r?$' -and $record -match '(?m)^exit=0x0000000[01]\r?$'
 $log=[IO.File]::ReadAllText($diagnostic,[Text.Encoding]::GetEncoding(936))
 # Win95 can close the probe before ExitWindowsEx returns to write its result.
 $desktop=$log -match '(?m)^DESKTOP=READY\r?$' -and $log -notmatch '(?m)^SHUTDOWN_REQUESTED=00000000\r?$'
 $complete=if($isMenu){$log -match '(?m)^MENU_INSPECTION_COMPLETE\r?$'}else{$log -match '(?m)^LOADER_DIAGNOSTIC_COMPLETE=1\r?$'}
 $result=@{diagnosticComplete=($guestExited -and $desktop -and $complete);case=$Case;paging=$paging;install=$dest;stage=$stage;guestExited=$guestExited;observerExit=$process.ExitCode;probeSha256=(Get-IsolatedFileSha256 $probe);workerSha256=(Get-IsolatedFileSha256 "$(Get-PackageBinaryRoot $runtime)/ntvdm.exe")}
 if($isMenu){
  $menuCount=[Convert]::ToInt32([regex]::Match($log,'MENU_LINKS=([0-9A-F]{8})').Groups[1].Value,16)
  $missing=[Convert]::ToInt32([regex]::Match($log,'MENU_MISSING=([0-9A-F]{8})').Groups[1].Value,16)
  $enumReport=[regex]::Match($log,'(?m)^MENU_ENUM_ERRORS=([0-9A-F]{8})\r?$')
  if(!$enumReport.Success){throw 'Win95 menu probe did not report enumeration status'}
  $enumErrors=[Convert]::ToInt32($enumReport.Groups[1].Value,16)
  $result.menuLinks=$menuCount;$result.missingTargets=$missing;$result.enumerationErrors=$enumErrors
  $prefix=($log -split '(?m)^CANARY=',2)[0]
  $chineseTarget='(?m)^TARGET='+[regex]::Escape($targets['NOTE.LNK'])+'\r?$'
  $result.chinese=($prefix -match '(?m)^LINK=.*测试\.LNK\r?$' -and $prefix -match $chineseTarget -and $prefix -match '(?m)^CHINESE_FILENAME=00000001\r?$')
  $result.canaries=[ordered]@{}
  foreach($pair in @(@('NOTEPAD','NOTE.LNK'),@('PAINT','PAINT.LNK'),@('WORDPAD','WORD.LNK'))){
   $canary=[regex]::Match($log,'(?ms)^CANARY='+$pair[0]+'\r?\n(.*?)(?=^CANARY=|^MENU_INSPECTION_COMPLETE)')
   $details=$canary.Groups[1].Value
   $target='(?im)^TARGET='+[regex]::Escape($targets[$pair[1]])+'\r?$'
   $result.canaries[$pair[0]]=@{
    target=($details -match $target -and $details -match '(?m)^CANARY_TARGET_OK=00000001\r?$')
    launched=($details -match '(?m)^CREATEPROCESS=00000001\r?$')
    window=($details -match '(?m)^CANARY_WINDOW=00000001\r?$')
    closed=($details -match '(?m)^CANARY_CLOSE_WAIT=00000000\r?$')
   }
  }
  $result.pathsPassed=$result.chinese -and @($result.canaries.Values|Where-Object {!$_.target}).Count -eq 0
  $result.launchPassed=@($result.canaries.Values|Where-Object {!$_.launched -or !$_.window -or !$_.closed}).Count -eq 0
  $result.passed=$result.diagnosticComplete -and $result.pathsPassed -and ($Case -eq 'MenuPaths' -or $result.launchPassed) -and ($Case -eq 'AppsOnly' -or ($menuCount -ge 25 -and $missing -eq 0 -and $enumErrors -eq 0))
 }else{
  $result.childEntry=(Test-Path -LiteralPath $child) -and (Get-Content -LiteralPath $child -Raw) -match '(?m)^CHILD_ENTRY=OK\r?$'
  $result.passed=$result.diagnosticComplete -and $result.childEntry
 }
 $changed=@($copy.Original|Where-Object {(Get-IsolatedFileSha256 ($copy.Source+$_.path)) -ne $_.sha256})
 $result.originalChanged=$changed
 $result|ConvertTo-Json -Depth 5|Set-Content "$out/result.json"
 if($changed.Count){throw 'Win95 source changed during isolated integration test'}
 if(!$result.passed){throw 'Win95 diagnostic contract failed. Inspect result and guest output.'}
} finally {
 try{
  if($process){if(!$process.HasExited){$process.Kill($true);$process.WaitForExit()};$process.Dispose()}
  if($scope){Stop-IsolatedPackageScope $scope}
 } finally {
  try {if($stage){Remove-PhysicalRuntimeStage $stage}}
  finally {
   if($copy){
    try{foreach($path in @($diagnostic,$child)){if($path -and [IO.File]::Exists($path)){Copy-Item -LiteralPath $path -Destination $out -Force}}}
    finally{Remove-OwnedGuestProbeCopy $copy.Destination $copy.Task $copy.Source}
   }
  }
 }
}
