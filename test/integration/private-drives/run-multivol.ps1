#requires -Version 7.0
param([Parameter(Mandatory)][string]$PackageRoot,[switch]$MissingDll,
 [switch]$InvalidConfig,[switch]$DuplicateDriver)
$ErrorActionPreference='Stop'
Import-Module Microsoft.PowerShell.Utility
$repo=(Resolve-Path "$PSScriptRoot/../../..").Path
. "$repo/test/observation/isolated_package_cleanup.ps1"
$out=Join-Path $repo ('build/private-drives/multivol-'+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory $out|Out-Null
$out|Set-Content "$repo/build/private-drives/latest-multivol.txt"
$inputPackage=(Resolve-Path $PackageRoot).Path
$bin="$repo/build/private-drives/setup-addon"
$unavailable=$MissingDll -or $InvalidConfig
$probe=if($unavailable){'MULTINOD.COM'}else{'MULTIDOS.COM'}
$stage=New-PhysicalRuntimeStage $inputPackage -TestFiles @("$bin/$probe")
$scope=New-IsolatedPackageScope $stage
$child=$null
$oldPath=$env:PATH;$oldDesktop=$env:MVDM_OBSERVER_PRIVATE_DESKTOP
$oldVolumes=$env:NTVDM_FAT_CONFIG;$oldLog=$env:NTVDM_FAT_LOG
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
 [IO.File]::WriteAllText("$c/MARKER.TXT",'C',[Text.Encoding]::ASCII)
 [IO.File]::WriteAllText("$d/MARKER.TXT",'D',[Text.Encoding]::ASCII)
 Copy-Item "$repo/assets/release/FATADD.SYS" "$c/FATADD.SYS"
 foreach($sys in "$stage/system32","$guestRoot/system32"){
  [IO.File]::AppendAllText("$sys/CONFIG.NT","`r`ndevice=C:\FATADD.SYS`r`n",[Text.Encoding]::ASCII)
  if($DuplicateDriver){[IO.File]::AppendAllText("$sys/CONFIG.NT","device=C:\FATADD.SYS`r`n",[Text.Encoding]::ASCII)}
 }
 Copy-Item "$stage/system32/CONFIG.NT" "$out/CONFIG.NT"
 if(!$MissingDll){Copy-Item "$repo/assets/release/FATADD.DLL" "$stage/system32/FATADD.DLL"}
 elseif(Test-Path "$stage/system32/FATADD.DLL"){Remove-Item -LiteralPath "$stage/system32/FATADD.DLL"}
 [IO.File]::WriteAllText("$out/volumes.ini","[Storage]`r`nDirectory=$out`r`n[Volumes]`r`nC=$c`r`nD=$d`r`n",[Text.Encoding]::Unicode)
 if($InvalidConfig){[IO.File]::WriteAllText("$out/volumes.ini","[Storage]`r`nDirectory=$out`r`n[Volumes]`r`nC=$out/nonexistent`r`n",[Text.Encoding]::Unicode)}
 $env:NTVDM_FAT_CONFIG="$out/volumes.ini";$env:NTVDM_FAT_LOG="$out/fat.log"
 $env:PATH="$stage/system32;$env:SystemRoot/System32";$env:MVDM_OBSERVER_PRIVATE_DESKTOP='1'
 @("$repo/assets/release/FATADD.SYS","$repo/assets/release/FATADD.DLL","$bin/$probe") | ForEach-Object { @{path=$_;sha256=(Get-IsolatedFileSha256 $_)} } | ConvertTo-Json | Set-Content "$out/inputs.json"
 $observer="$repo/build/.ninja/fixtures-x64/console-startup-observer.exe"
 Assert-TestEnvironment $observer @('private-desktop') "$out/environment.txt"
 $timeout=30000
 $arguments=@("$stage\system32\run16.exe",$stage,"$out/observer.txt",'--wait',"$stage/system32/FORCEDOS.EXE","$stage/tests/$probe",'--observation-timeout-ms',"$timeout")
 $child=Start-Process $observer -ArgumentList $arguments -WindowStyle Hidden -PassThru -RedirectStandardOutput "$out/observer.log" -RedirectStandardError "$out/observer.err"
 @{pid=$child.Id;start=$child.StartTime;arguments=$arguments}|ConvertTo-Json|Set-Content "$out/run.json"
 $timer=[Diagnostics.Stopwatch]::StartNew()
 $passed=$false
 $guestChecksPassed=$false
 while(!$child.WaitForExit(500)){
  if($timer.ElapsedMilliseconds -gt $timeout+10000){throw 'Owned observer deadline'}
  $witness=if($unavailable){"$c/NOADDON.TXT"}else{"$c/MULTIDOS.TXT"}
  if(Test-Path $witness){$guestChecksPassed=$true;$passed=$true;break}
 }
 $witness=if($unavailable){"$c/NOADDON.TXT"}else{"$c/MULTIDOS.TXT"}
 if(Test-Path $witness){$guestChecksPassed=$true;$passed=$true}
 if(!$child.WaitForExit(10000)){throw 'DOS process did not return after the disk witness'}
 $normalExit=$child.HasExited -and ((Get-Content "$out/observer.txt" -Raw) -match '(?m)^result=exited')
 foreach($name in 'NOADDON.TXT','MULTIDOS.TXT'){
  if(Test-Path "$c/$name"){Copy-Item "$c/$name" $out}
 }
 if(!$unavailable){foreach($letter in 'C','D'){
  $boot=[IO.File]::ReadAllBytes("$out/$letter.boot")
  if($boot.Length -ne 1024 -or $boot[0] -ne [byte][char]$letter){throw 'Private MBR identity mismatch'}
  $expect=[byte][char]$letter
  if($boot[515] -ne $expect){throw 'Private VBR identity mismatch'}
 }
 }
 if($unavailable -and ((Test-Path "$out/C.boot") -or (Test-Path "$out/D.boot"))){throw "Rejected driver wrote boot state"}
 if($InvalidConfig -and !(Select-String -LiteralPath "$out/fat.log" -SimpleMatch 'INIT FAILED' -Quiet)){throw 'FatInit failure was not reached'}
 @{missingDll=[bool]$MissingDll;invalidConfig=[bool]$InvalidConfig;duplicateDriver=[bool]$DuplicateDriver;passed=$passed;guestChecksPassed=$guestChecksPassed;normalExit=$normalExit;isolated=$true;hostCoreChanged=$false;out=$out}|ConvertTo-Json|Set-Content "$out/result.json"
 if(!$passed -or !$normalExit){throw "Multi-volume witness incomplete: $out"}
 "PASS $out"
} finally {
 if($child){if(!$child.HasExited){$child.Kill();$null=$child.WaitForExit(5000)};$child.Dispose()}
 $env:PATH=$oldPath;$env:MVDM_OBSERVER_PRIVATE_DESKTOP=$oldDesktop
 $env:NTVDM_FAT_CONFIG=$oldVolumes;$env:NTVDM_FAT_LOG=$oldLog
 Stop-IsolatedPackageScope $scope
 Remove-PhysicalRuntimeStage $stage
 @{stageRemoved=(!(Test-Path $stage));scopeStopped=$true}|ConvertTo-Json|Set-Content "$out/cleanup.json"
}
