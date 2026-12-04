param([switch]$Windows95,[switch]$MissingDll)
if($Windows95 -and $MissingDll){throw "Missing DLL is a separate DOS initialization control"}
$ErrorActionPreference='Stop'
Import-Module Microsoft.PowerShell.Utility
$repo=(Resolve-Path "$PSScriptRoot/../../..").Path
. "$repo/test/observation/isolated_package_cleanup.ps1"
$out=Join-Path $repo ('build/private-drives/multivol-'+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory $out|Out-Null
$out|Set-Content "$repo/build/private-drives/latest-multivol.txt"
$inputPackage="$repo/build/private-drives/setup-research/runtime6"
$bin="$repo/build/private-drives/setup-addon"
$probe=if($MissingDll){'MULTINOD.COM'}elseif($Windows95){'MULTIWIN.COM'}else{'MULTIDOS.COM'}
$stage=New-PhysicalRuntimeStage $inputPackage -TestFiles @("$bin/$probe")
$scope=New-IsolatedPackageScope $stage
$child=$null
$oldPath=$env:PATH;$oldDesktop=$env:MVDM_OBSERVER_PRIVATE_DESKTOP
$oldVolumes=$env:NTVDM_TEST_FAT_VOLUMES;$oldLog=$env:NTVDM_TEST_FAT_LOG
try {
 $stage|Set-Content "$out/stage.txt"
 Save-IsolatedPackageManifest $stage "$out/components.json"
 $c="$stage/drivec";$d="$stage/drived";$empty="$stage/empty";$runtime="$stage/driveroot"
 New-Item -ItemType Directory $c,$d,$empty,$runtime|Out-Null
 $guestRoot=Join-Path $runtime $stage.Substring(3)
 New-Item -ItemType Directory $guestRoot -Force|Out-Null
 foreach($name in 'system32','system','softpc','SYSTEM.INI','tests'){
  if(Test-Path "$stage/$name"){Copy-Item -LiteralPath "$stage/$name" -Destination $guestRoot -Recurse}
 }
 $ini="[Drives]`r`n"
 foreach($code in 65..90){$letter=[char]$code;$target=$empty
  if($letter -eq 'C'){$target=$c};if($letter -eq 'D'){$target=$d};if($letter -eq $stage[0]){$target=$runtime}
  $ini+="$letter=$target`r`n"
 }
 [IO.File]::WriteAllText("$stage/ntvdm64.ini",$ini,[Text.Encoding]::ASCII)
 Copy-Item "$stage/ntvdm64.ini" $out
 if($Windows95){
  $prior="$repo/build/private-drives/dos-b3ec62676c7940658619cd7caa2c9ec7"
  Get-ChildItem "$prior/retained-drivec" -Force|Copy-Item -Destination $c -Recurse
  foreach($sys in "$stage/system32","$guestRoot/system32"){
   Copy-Item "$prior/launch-config.nt" "$sys/CONFIG.NT"
   Copy-Item "$prior/launch-autoexec.nt" "$sys/AUTOEXEC.NT"
  }
  $bytes=[IO.File]::ReadAllBytes("$bin/MULTIPM.EXE")
  foreach($pair in @(@('@W31_BOOT_PATH@','C:\PMBOOT.BIN'),@('@W31_READY_PATH@','C:\PMREADY.BIN'))){
   $ascii=[Text.Encoding]::ASCII.GetString($bytes);$at=$ascii.IndexOf($pair[0]);if($at -lt 0){throw 'Missing probe placeholder'}
   [Array]::Clear($bytes,$at,128);[Text.Encoding]::ASCII.GetBytes($pair[1]).CopyTo($bytes,$at)
  }
  [IO.File]::WriteAllBytes("$c/MULTIPM.EXE",$bytes)
  Copy-Item "$c/MULTIPM.EXE" "$out/MULTIPM.EXE"
  $winini=[IO.File]::ReadAllText("$c/W31/WIN.INI",[Text.Encoding]::GetEncoding(1252))
  $winini=[regex]::Replace($winini,'(?im)^run=.*$','run=C:\MULTIPM.EXE')
  if($winini -notmatch '(?im)^run='){throw 'No Win95 run entry'}
  [IO.File]::WriteAllText("$c/W31/WIN.INI",$winini,[Text.Encoding]::GetEncoding(1252))
 }
 [IO.File]::WriteAllText("$c/MARKER.TXT",'C',[Text.Encoding]::ASCII)
 [IO.File]::WriteAllText("$d/MARKER.TXT",'D',[Text.Encoding]::ASCII)
 Copy-Item "$bin/FATADD.SYS" "$c/FATADD.SYS"
 foreach($sys in "$stage/system32","$guestRoot/system32"){
  [IO.File]::AppendAllText("$sys/CONFIG.NT","`r`ndevice=C:\FATADD.SYS`r`n",[Text.Encoding]::ASCII)
 }
 Copy-Item "$stage/system32/CONFIG.NT" "$out/CONFIG.NT"
 if(!$MissingDll){Copy-Item "$bin/FATADD.DLL" "$stage/system32/FATADD.DLL"}
 [IO.File]::WriteAllText("$out/volumes.ini","[Volumes]`r`nC=$c`r`nD=$d`r`n",[Text.Encoding]::Unicode)
 $env:NTVDM_TEST_FAT_VOLUMES="$out/volumes.ini";$env:NTVDM_TEST_FAT_LOG="$out/fat.log"
 $env:PATH="$stage/system32;$env:SystemRoot/System32";$env:MVDM_OBSERVER_PRIVATE_DESKTOP='1'
 @("$bin/FATADD.SYS","$bin/FATADD.DLL","$bin/$probe") | ForEach-Object { @{path=$_;sha256=(Get-IsolatedFileSha256 $_)} } | ConvertTo-Json | Set-Content "$out/inputs.json"
 $observer="$repo/build/.ninja/fixtures-x64/console-startup-observer.exe"
 Assert-TestEnvironment $observer @('private-desktop') "$out/environment.txt"
 $timeout=if($Windows95){180000}else{30000}
 $arguments=@("$stage\system32\run16.exe",$stage,"$out/observer.txt",'--wait',"$stage/system32/FORCEDOS.EXE","$stage/tests/$probe",'--observation-timeout-ms',"$timeout")
 $child=Start-Process $observer -ArgumentList $arguments -WindowStyle Hidden -PassThru -RedirectStandardOutput "$out/observer.log" -RedirectStandardError "$out/observer.err"
 @{pid=$child.Id;start=$child.StartTime;arguments=$arguments}|ConvertTo-Json|Set-Content "$out/run.json"
 $timer=[Diagnostics.Stopwatch]::StartNew()
 $serialChecks=0;$lastDialogMs=-2000
 $passed=$false
 $guestChecksPassed=$false
 while(!$child.WaitForExit(500)){
  if($timer.ElapsedMilliseconds -gt $timeout+10000){throw 'Owned observer deadline'}
  if($Windows95 -and $serialChecks -lt 3 -and $timer.ElapsedMilliseconds-$lastDialogMs -ge 2000){
   $lastDialogMs=$timer.ElapsedMilliseconds
   $workers=@(Get-CimInstance Win32_Process|Where-Object {$_.ExecutablePath -ieq "$stage\system32\ntvdm.exe"})
   if($workers.Count -eq 1){
    $worker=$workers[0];$tag="dialog-$lastDialogMs"
    $ctl=Start-Process "$repo/build/private-drives/setup-research/setup-window-control.exe" -ArgumentList @($worker.ProcessId,$worker.ExecutablePath,"$out/$tag",'dialog',"NTVDMConsoleTest-$($child.Id)") -WindowStyle Hidden -PassThru -RedirectStandardOutput "$out/$tag.log" -RedirectStandardError "$out/$tag.err"
    if(!$ctl.WaitForExit(5000)){$ctl.Kill();throw 'Owned dialog inspector deadline'};$ctl.Dispose()
    if((Get-Content "$out/$tag.log" -Raw) -match 'The system cannot open COM[124] port requested by the application\.'){
     $serialChecks++
     $ctl=Start-Process "$repo/build/private-drives/setup-research/setup-window-control.exe" -ArgumentList @($worker.ProcessId,$worker.ExecutablePath,"$out/ignore-$serialChecks",'ignore',"NTVDMConsoleTest-$($child.Id)") -WindowStyle Hidden -PassThru -RedirectStandardOutput "$out/ignore-$serialChecks.log" -RedirectStandardError "$out/ignore-$serialChecks.err"
     if(!$ctl.WaitForExit(5000)){$ctl.Kill();throw 'Owned Ignore deadline'};$ctl.Dispose()
    }
   }
  }
  $witness=if($MissingDll){"$c/NOADDON.TXT"}elseif($Windows95){"$c/MULTIPM.TXT"}else{"$c/MULTIDOS.TXT"}
  if(Test-Path $witness){$guestChecksPassed=$true;$passed=$true;break}
 }
 $witness=if($MissingDll){"$c/NOADDON.TXT"}elseif($Windows95){"$c/MULTIPM.TXT"}else{"$c/MULTIDOS.TXT"}
 if(Test-Path $witness){$guestChecksPassed=$true;$passed=$true}
 $normalExit=$child.HasExited -and ((Get-Content "$out/observer.txt" -Raw) -match '(?m)^result=exited')
 foreach($name in 'NOADDON.TXT','MULTIDOS.TXT','MULTIPM.TXT','PMBOOT.BIN','PMREADY.BIN'){
  if(Test-Path "$c/$name"){Copy-Item "$c/$name" $out}
 }
 if(!$MissingDll){foreach($letter in 'C','D'){
  $boot=[IO.File]::ReadAllBytes("$out/fat.log.$letter.boot")
  if($boot.Length -ne 1024 -or $boot[0] -ne [byte][char]$letter){throw 'Private MBR identity mismatch'}
  $expect=if($Windows95 -and $passed){[byte]([int][char]$letter+30)}else{[byte][char]$letter}
  if($boot[515] -ne $expect){throw 'Private VBR identity mismatch'}
 }
 }
 if($MissingDll -and ((Test-Path "$out/fat.log.C.boot") -or (Test-Path "$out/fat.log.D.boot"))){throw "Rejected driver wrote boot state"}
 @{missingDll=[bool]$MissingDll;passed=$passed;guestChecksPassed=$guestChecksPassed;normalExit=$normalExit;windows95=[bool]$Windows95;isolated=$true;hostCoreChanged=$false;out=$out}|ConvertTo-Json|Set-Content "$out/result.json"
 if(!$passed){throw "Multi-volume witness incomplete: $out"}
 "PASS $out"
} finally {
 if($child){if(!$child.HasExited){$child.Kill();$null=$child.WaitForExit(5000)};$child.Dispose()}
 $env:PATH=$oldPath;$env:MVDM_OBSERVER_PRIVATE_DESKTOP=$oldDesktop
 $env:NTVDM_TEST_FAT_VOLUMES=$oldVolumes;$env:NTVDM_TEST_FAT_LOG=$oldLog
 Stop-IsolatedPackageScope $scope
 Remove-PhysicalRuntimeStage $stage
 @{stageRemoved=(!(Test-Path $stage));scopeStopped=$true}|ConvertTo-Json|Set-Content "$out/cleanup.json"
}
