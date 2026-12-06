param(
 [Parameter(Mandatory)][string]$PackageRoot,
 [Parameter(Mandatory)][string]$InstallSource,
 [Parameter(Mandatory)][string]$Observer,
 [Parameter(Mandatory)][string]$OutputRoot,
 [switch]$DosReentry,
 [switch]$NativeScheduling,
 [switch]$RestartCheck
)
$ErrorActionPreference='Stop'
if($DosReentry -and $NativeScheduling){throw 'Select one scheduling child type'}
$schedule=[bool]($DosReentry -or $NativeScheduling)
$repo=(Resolve-Path "$PSScriptRoot/../../..").Path
$output=[IO.Path]::GetFullPath($OutputRoot)
if(!$output.StartsWith((Join-Path $repo 'build')+'\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $output)){throw 'Fresh build-owned output required'}
New-Item -ItemType Directory $output|Out-Null
$mouseTools=Join-Path $repo 'build/.ninja/fixtures-x64/mouse-tools'
if($schedule){
 $build=Start-Process $env:ComSpec -ArgumentList ('/d /s /c ""'+$repo+'/tools/build-fixtures.cmd" x64 private-mouse-tools"') -WindowStyle Hidden -PassThru -RedirectStandardOutput "$output/mouse-build.log" -RedirectStandardError "$output/mouse-build.err"
try{
 if(!$build.WaitForExit(300000)){& taskkill.exe /PID $build.Id /T /F;throw 'Owned mouse build deadline'}
 $build.WaitForExit()
 @{pid=$build.Id;start=$build.StartTime;finish=$build.ExitTime;exit=$build.ExitCode}|ConvertTo-Json|Set-Content "$output/mouse-build.json"
 if($build.ExitCode){throw 'Mouse tools build failed'}
}finally{$build.Dispose()}
}
$rows=@()
foreach($dos in 0,1){foreach($multitask in 0,1){
 if($schedule -and $dos){continue}
 $name="dos$dos-multitask$multitask";$task=Join-Path $output $name
 . "$PSScriptRoot/../../observation/isolated_package_cleanup.ps1"
 $copy=New-GuestProbeCopy -Version 95 -DriverImage "$repo/assets/release/ntvdm64.386" -InstanceDriver "$repo/assets/release/insignia.386" -MouseDriver "$repo/assets/release/MOUSE.DRV" -InstallSource $InstallSource -InstallRoot O:/tmp/q95 -OutputRoot $task
 $dest=$copy.Destination
 try {
 if($schedule){
 & "$repo/tools/build-fixtures.cmd" x86 win31-profile $dest *> "$task/profile-build.log"
 if($LASTEXITCODE){throw 'Matrix witness build failed'}
 $outputLine=Select-String -LiteralPath "$task/profile-build.log" -Pattern '^NTVDM_PROFILE_BIN=(.+)$'
 if(!$outputLine){throw 'Profile build did not report its output directory'}
 $profileCache=$outputLine.Matches[0].Groups[1].Value
 }
  & "$repo/tools/test/select-guest-launch.cmd" $dest $task 95 $dos $multitask install *> "$task/select.log"
  if($LASTEXITCODE){throw 'Dynamic launcher installation or selection failed'}
  foreach($file in 'PIF.EXE','INI.EXE'){
   if((Get-FileHash "$dest/PATCH/$file").Hash -ne (Get-FileHash "$repo/assets/release/$file").Hash){throw "Wrong released launcher tool: $file"}
  }
  $ini=Get-Content "$dest/SYSTEM.INI" -Raw
  foreach($file in 'INSIGNIA.386','NTVDM64.386'){
   $pattern='(?im)^device='+[regex]::Escape("$dest\PATCH\$file")+'\s*$'
   if([regex]::IsMatch($ini,$pattern) -ne [bool]($file -eq 'INSIGNIA.386' -or $multitask)){throw "Unexpected enabled driver: $file"}
  }
  $runtimeOptions=@{}
  if($schedule){
   & "$repo/tools/test/prepare-test-inputs.cmd" -GuestPatch $dest $task "$PackageRoot/system32/COMMAND.COM" COMMAND.COM
   if($LASTEXITCODE){throw 'Cannot stage scheduling COMMAND.COM'}
   & "$repo/assets/release/PIF.EXE" create "$dest/DOSCHECK.PIF" --title 'Scheduling prompt' --program "$dest\PATCH\COMMAND.COM" --directory $dest --arguments '' --config '' --autoexec '' --close-on-exit --w386-flags 0x21002 --min-memory 128 --max-memory 640
   if($LASTEXITCODE){throw 'Cannot create interactive scheduling prompt'}
   & "$repo/tools/test/prepare-test-inputs.cmd" -GuestRoot $dest $task "$profileCache/SCHED.COM" SCHED.COM
   if($LASTEXITCODE){throw 'Cannot stage DOS scheduling witness'}
   $controllerOptions=@('-DW31_SCHEDULING_INTERACTIVE')
   $expectedScheduling='nonblocking';$route='SCHED.COM'
   if($NativeScheduling){
    $nativeCmd=Join-Path ([Environment]::SystemDirectory) 'cmd.exe'
    $hostVersion=(& $nativeCmd /d /c ver | Out-String).Trim()
    if($LASTEXITCODE -or !$hostVersion){throw 'Cannot obtain host CMD version'}
    $nativeScript="$dest\SCHED.CMD"
    & "$repo/tools/test/prepare-test-inputs.cmd" -GuestRoot $dest $task "$PSScriptRoot/scheduling-witness.cmd" SCHED.CMD
    if($LASTEXITCODE){throw 'Cannot stage native scheduling witness'}
    & "$repo/assets/release/PIF.EXE" update "$dest/DOSCHECK.PIF" --arguments "/c $nativeCmd /d /c $nativeScript"
    if($LASTEXITCODE){throw 'Cannot configure explicit native scheduling command'}
    $controllerOptions=@();$route='cmd.exe'
    if(!$multitask){$expectedScheduling='blocking'}
   }
  $controllerName=if($controllerOptions.Count){'INTERACT.EXE'}else{'SCHEDULE.EXE'}
   & "$repo/tools/test/prepare-test-inputs.cmd" $task "$profileCache/$controllerName" controller.exe
   if($LASTEXITCODE){throw 'Cannot stage Windows scheduling witness'}
   $runtimeOptions=@{WindowsProbeImage="$task/controller.exe";Scheduling=$expectedScheduling;ScheduledRun16Command=$route;MouseProbeRoot=$mouseTools}
  }
  & "$repo/test/integration/win31_runtime_matrix_test.ps1" -Windows95 -Win95ExitBoundary -PreparedProfile -PackageRoot $PackageRoot -InstallRoot $dest -Observer $Observer -OutputRoot "$task/startup" -Cases "386-dosonly$dos" -TimeoutMs 90000 @runtimeOptions
  $observed=Get-Content "$task/startup/matrix-results.json" -Raw|ConvertFrom-Json
  if($RestartCheck){
   if($schedule){throw 'Restart control requires the startup/exit controller'}
   & "$repo/test/integration/win31_runtime_matrix_test.ps1" -Windows95 -Win95ExitBoundary -PreparedProfile -PackageRoot $PackageRoot -InstallRoot $dest -Observer $Observer -OutputRoot "$task/restart" -Cases "386-dosonly$dos" -TimeoutMs 90000
  }
  if($DosReentry -and (Get-Content "$dest/PATCH/EXEC.TXT" -Raw) -cne 'S14_OK'){throw 'Incorrect DOS scheduling result'}
  if($NativeScheduling -and ((Get-Content "$dest/PATCH/EXEC.TXT" -Raw).Trim() -cne $hostVersion)){throw 'Incorrect native scheduling result'}
  $rows+= [pscustomobject]@{dosonly=$dos;instanceDriver=$true;multitask=$multitask;startup=$true;normalExit=[bool]$observed.normalExit;exitAccepted=[bool]$observed.exitAccepted;knownExitOne=[bool]$observed.knownExitOne;restartVerified=[bool]$RestartCheck;interaction='pending';passed=$false}
 } catch {
  $failure=$_.Exception.Message
  $observed=if(Test-Path "$task/startup/matrix-results.json"){Get-Content "$task/startup/matrix-results.json" -Raw|ConvertFrom-Json}else{$null}
  $rows+= [pscustomobject]@{dosonly=$dos;instanceDriver=$true;multitask=$multitask;startup=[bool]($observed.probeStarted -and $observed.progmanAndMode);normalExit=[bool]$observed.normalExit;exitAccepted=$false;restartVerified=$false;interaction='pending';passed=$false;error=$failure}
 } finally {
  if($NativeScheduling -and (Test-Path "$dest/PATCH/SCHED.RUN") -and (Test-Path "$dest/PATCH/EXEC.TXT")){
   $started=(Get-Content "$dest/PATCH/SCHED.RUN" -Raw).Trim()
   $completed=(Get-Content "$dest/PATCH/EXEC.TXT" -Raw).Trim()
   [ordered]@{expected=$hostVersion;started=$started;completed=$completed;passed=($started -ceq $hostVersion -and $completed -ceq $hostVersion)} |
    ConvertTo-Json | Set-Content "$task/native-owner.json"
  }
  $rows|ConvertTo-Json -Depth 5|Set-Content "$output/matrix.json"
  . "$repo/test/observation/isolated_package_cleanup.ps1"
  Remove-OwnedGuestProbeCopy $dest $task $copy.Source
 }
}}
if(@($rows|Where-Object {!$_.startup -or !$_.exitAccepted}).Count){throw 'Win95 startup/retirement controls failed; inspect matrix.json'}
if($NativeScheduling){'PASS two explicit native scheduling controls; editor acceptance remains separate'}
elseif($DosReentry){'PASS two interactive DOS reentry scheduling controls; editor acceptance remains separate'}
else{'PASS four startup controls only; interactive acceptance remains pending'}
