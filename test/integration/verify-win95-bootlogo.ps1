[CmdletBinding()]
param(
 [Parameter(Mandatory)][string]$RuntimeRoot,
 [Parameter(Mandatory)][string]$InstallSource,
 [Parameter(Mandatory)][string]$ProbeInstallRoot,
 [Parameter(Mandatory)][string]$AddonBuildRoot,
 [Parameter(Mandatory)][string]$Logo,
 [Parameter(Mandatory)][string]$Observer,
 [Parameter(Mandatory)][string]$GuestObserver,
 [Parameter(Mandatory)][string]$Python,
 [Parameter(Mandatory)][string]$WorkerBuildRoot,
 [Parameter(Mandatory)][string]$NativeLayout,
 [Parameter(Mandatory)][string]$OutputRoot,
 [ValidateSet('Enabled','Missing','Invalid','Disabled')][string]$LogoCase='Enabled'
)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$release=Join-Path $repo 'assets/release'
$out=[IO.Path]::GetFullPath($OutputRoot)
if(!$out.StartsWith($repo+'\build\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $out)){throw 'Fresh build-owned evidence required'}
$runtime=(Resolve-Path -LiteralPath $RuntimeRoot).Path
$source=(Resolve-Path -LiteralPath $InstallSource).Path
$observerPath=(Resolve-Path -LiteralPath $Observer).Path
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
$manifest=Join-Path $runtime 'product-system32-manifest.json'
$worker=@((Get-Content -LiteralPath $manifest -Raw|ConvertFrom-Json)|Where-Object Name -eq 'ntvdm.exe')
if($worker.Count -ne 1 -or $worker[0].InputSha256 -ne (Get-IsolatedFileSha256 "$WorkerBuildRoot/ntvdm.exe")){throw 'Worker MAP and layout must describe the build input of the selected package'}
$logoHash=Get-IsolatedFileSha256 $Logo
if($logoHash -ne 'D955E60ED9BFF8056DC3829832DE7AB35CCD33752DB4481287B4B1CA9524C62F'){throw 'Expected the documented Windows 95 boot-logo fixture'}
$driverHash=Get-IsolatedFileSha256 "$AddonBuildRoot/compat95.sys"
if($driverHash -ne (Get-IsolatedFileSha256 "$release/compat95.sys")){throw 'Driver listing must match the released compat95.sys build'}

New-Item -ItemType Directory $out|Out-Null
Assert-TestEnvironment $observerPath (@('private-desktop')+@(Get-GuestAudioRequirements $source -Windows95)) "$out/environment.txt"
Copy-Item -LiteralPath $Logo -Destination "$out/LOGO.SYS"
Copy-Item -LiteralPath "$WorkerBuildRoot/ntvdm.exe.map" -Destination "$out/current-worker.map"
Copy-Item -LiteralPath $NativeLayout -Destination "$out/layout.json"
Copy-Item -LiteralPath "$AddonBuildRoot/compat95.lst","$AddonBuildRoot/compat95.sys" -Destination $out
@{inputSha256=$worker[0].InputSha256;mapSha256=(Get-IsolatedFileSha256 "$out/current-worker.map");layoutSha256=(Get-IsolatedFileSha256 "$out/layout.json");logoSha256=$logoHash;driverSha256=$driverHash;listingSha256=(Get-IsolatedFileSha256 "$out/compat95.lst");guestObserverSha256=(Get-IsolatedFileSha256 $GuestObserver)}|ConvertTo-Json|Set-Content "$out/inputs.json"

$copy=$null;$stage=$null;$scope=$null;$process=$null;$logPath=$null
$logoExact=$false;$desktop=$false
$phases=[Collections.Generic.HashSet[int]]::new();$retired=$false;$stopped=$null;$postHandoffSamples=0
try {
 $copy=& "$PSScriptRoot/ntvdm64-386/New-Win95ProbeCopy.ps1" `
    -DriverImage "$release/NTVDM64.386" -InstanceDriver "$release/INSIGNIA.386" `
    -InstallSource $source -InstallRoot $ProbeInstallRoot -OutputRoot "$out/guest"
 $dest=$copy.Destination
 $patch=Join-Path $dest 'PATCH'
 $logoPath=Join-Path $patch 'LOGO.SYS'
 $logPath=Join-Path $patch 'OBS95.LOG'
 foreach($file in @($logoPath,$logPath)){
  if([IO.File]::Exists($file)){Remove-Item -LiteralPath $file -Force}
 }
 if($LogoCase -eq 'Enabled'){
  Copy-Item -LiteralPath "$out/LOGO.SYS" -Destination $logoPath
 }elseif($LogoCase -in @('Invalid','Missing')){
  [IO.File]::WriteAllBytes($logoPath,[byte[]](1,2,3))
 }

 & "$repo/tools/test/prepare-test-inputs.cmd" -GuestPatch $dest $copy.Task "$release/compat95.sys" compat95.sys *> "$out/stage-driver.txt"
 if($LASTEXITCODE){throw 'Owned compat95 driver preparation failed'}
 & "$repo/tools/test/select-guest-launch.cmd" $dest $copy.Task 95 0 0 install *> "$out/launch.txt"
 if($LASTEXITCODE){throw 'Owned Win95 launcher preparation failed'}
 if($LogoCase -eq 'Missing'){Remove-Item -LiteralPath $logoPath -Force}
 $config=@(Get-Content -LiteralPath "$patch/CONFIG.NT"|Where-Object {$_ -match '(?i)^device=.*\\compat95\.sys\b'})
 $expected="device=$patch\compat95.sys /ROOT=$dest"
 if($LogoCase -ne 'Disabled'){$expected+=" /LOGO=$logoPath"}
 if($config.Count -ne 1 -or $config[0] -ine $expected -or
      (Get-IsolatedFileSha256 "$patch/compat95.sys") -ne $driverHash){throw 'Owned launch does not use the expected /ROOT, /LOGO and driver'}
 Copy-Item -LiteralPath "$patch/CONFIG.NT" -Destination "$out/CONFIG.NT"
 & "$repo/tools/test/prepare-test-inputs.cmd" -GuestPatch $dest $copy.Task $GuestObserver DSP95.EXE *> "$out/stage-witness.txt"
 if($LASTEXITCODE){throw 'Owned Win95 shell witness preparation failed'}
 & "$release/INI.EXE" "$dest/WIN.INI" "$out/WIN.INI.candidate" set windows run "$patch\DSP95.EXE" *> "$out/win-ini.txt"
 if($LASTEXITCODE){throw 'Owned WIN.INI guest witness binding failed'}
 Copy-Item -LiteralPath "$out/WIN.INI.candidate" -Destination "$dest/WIN.INI" -Force

 $stage=New-PhysicalRuntimeStage $runtime -FreshPackageIdentity
 $scope=New-IsolatedPackageScope $stage
 Save-IsolatedPackageManifest $stage "$out/runtime-manifest.json"
 $system=Get-PackageBinaryRoot $stage
 $workerPath=Join-Path $system 'ntvdm.exe'
 (Get-IsolatedFileSha256 $workerPath)|Set-Content -Encoding ASCII "$out/current-worker.sha256"
 $start=[Diagnostics.ProcessStartInfo]::new($observerPath)
 $start.UseShellExecute=$false;$start.WindowStyle='Hidden';$start.WorkingDirectory=$dest
 $start.Environment['MVDM_OBSERVER_PRIVATE_DESKTOP']='1';$start.Environment['MVDM_OBSERVER_OWN_JOB']='1'
 $start.Environment['PATH']="$system;$env:SystemRoot\System32;$env:SystemRoot"
 $start.Environment['TEMP']="$patch\TEMP";$start.Environment['TMP']="$patch\TEMP"
 foreach($arg in @("$system/run16.exe",$dest,"$out/observer.txt","$patch/WIN.PIF",'--observation-timeout-ms','65000')){$start.ArgumentList.Add($arg)}
 $process=[Diagnostics.Process]::Start($start)
 @{pid=$process.Id;started=$process.StartTime;command=$start.FileName;arguments=@($start.ArgumentList);stage=$stage;install=$dest}|ConvertTo-Json -Depth 4|Set-Content "$out/process.json"
 $watch=[Diagnostics.Stopwatch]::StartNew();$sample=0;$next=0
 while(!$process.WaitForExit(200)) {
  if($watch.Elapsed.TotalSeconds -gt 85){throw 'Owned boot observation deadline'}
  if($watch.Elapsed.TotalSeconds -lt $next){continue};$next=$watch.Elapsed.TotalSeconds+0.5
  $running=@(Get-CimInstance Win32_Process -Filter "Name='ntvdm.exe'"|Where-Object ExecutablePath -eq $workerPath)
  if($running.Count -ne 1){continue}
  $prefix=Join-Path $out ('frame-'+$sample.ToString('000'));$sample++
  & $Python "$PSScriptRoot/../observation/capture-win95-bootlogo.py" $running[0].ProcessId $prefix $out $workerPath *> ($prefix+'.capture.txt')
  if(Test-Path ($prefix+'.json')) {
   $frame=Get-Content ($prefix+'.json') -Raw|ConvertFrom-Json
   if($LogoCase -ne 'Enabled' -and ($frame.driver.logo_active -ne 0 -or $frame.driver.logo_timer_hooked -ne 0 -or $frame.driver.logo_frames -ne 0 -or $frame.driver.timerVectorOwned -or $frame.driver.videoVectorOwned)){throw 'Negative logo case installed animation hooks'}
   if($frame.logoExact){$logoExact=$true}
   if($frame.logoExact -and $null -ne $frame.palettePhase){$null=$phases.Add([int]$frame.palettePhase)}
   if($frame.driver.logo_handoffs -gt 0 -and $frame.driver.logo_active -eq 0 -and $frame.driver.logo_timer_hooked -in @(0,2) -and !$frame.driver.timerVectorOwned -and !$frame.driver.videoVectorOwned){
    if($null -eq $stopped){$stopped=$frame.driver.logo_frames}
    if($frame.driver.logo_frames -ne $stopped -or $frame.driver.logo_stopped_frames -ne $stopped){throw 'Animation continued after display handoff'}
    $postHandoffSamples++;if($postHandoffSamples -ge 3){$retired=$true}
   }
   if(($logoExact -or $LogoCase -ne 'Enabled') -and $frame.width -eq 640 -and [Math]::Abs($frame.height) -eq 480 -and $frame.rowsNonzero -eq 480){$desktop=$true}
  }
 }
 $guest=if([IO.File]::Exists($logPath)){[IO.File]::ReadAllText($logPath)}else{''}
 $report=Get-Content -LiteralPath "$out/observer.txt" -Raw
 $exitObserved=$process.ExitCode -eq 0 -and $report -match '(?m)^result=exited\r?$' -and $report -match '(?m)^exit=0x0000000[01]\r?$'
 $logoPassed=if($LogoCase -eq 'Enabled'){$logoExact -and $phases.Count -ge 2 -and $retired}else{!$logoExact -and $phases.Count -eq 0}
 $passed=$logoPassed -and $desktop -and $exitObserved -and $guest.Contains('OBSERVE_COMPLETE') -and $guest.Contains('class=Shell_TrayWnd') -and $guest.Contains('class=Progman')
 $changed=@($copy.Original|Where-Object {(Get-IsolatedFileSha256 ($copy.Source+$_.path)) -ne $_.sha256})
 @{passed=($passed -and !$changed.Count);logoCase=$LogoCase;logoExact=$logoExact;animationPhases=@($phases);animationRetired=$retired;postHandoffSamples=$postHandoffSamples;desktopAfterLogo=$desktop;samples=$sample;observerExit=$process.ExitCode;guestExitObserved=$exitObserved;originalFiles=$copy.Original.Count;originalChanged=$changed;inputInjected=$false;workerSha256=(Get-IsolatedFileSha256 $workerPath);driverSha256=$driverHash}|ConvertTo-Json|Set-Content "$out/result.json"
 if($changed.Count){throw 'Win95 source changed during the owned test'}
 if(!$passed){throw 'Exact guest logo, subsequent desktop or confirmed Windows exit gate failed'}
} catch {($_|Out-String)+$_.ScriptStackTrace|Set-Content "$out/failure.txt";throw}
finally {
 try {
  if($process){if(!$process.HasExited){$process.Kill($true);$process.WaitForExit()};$process.Dispose()}
  if($scope){Stop-IsolatedPackageScope $scope}
 } finally {
  try {if($stage){Remove-PhysicalRuntimeStage $stage}}
  finally {
   if($copy){
    try {if($logPath -and [IO.File]::Exists($logPath)){Copy-Item -LiteralPath $logPath -Destination "$out/OBS95.LOG" -Force}}
    finally {Remove-OwnedGuestProbeCopy $copy.Destination $copy.Task $copy.Source}
   }
  }
 }
}
