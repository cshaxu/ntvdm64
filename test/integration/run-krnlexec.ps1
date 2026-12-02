param([Parameter(Mandatory)][ValidatePattern('^[A-Z0-9]{1,8}$')][string]$Case,
      [switch]$NoDriver)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$root="O:\winnt\tests\$Case"
$log="$repo\build\krnlexec\$Case"
if((Test-Path $root) -or (Test-Path $log)){throw 'Fresh case required'}
New-Item -ItemType Directory $root,$log|Out-Null
& nasm -f bin "$PSScriptRoot/krnlexec_fixture.asm" -o "$log/KRNTEST.EXE"
if($LASTEXITCODE){throw 'Fixture assembly failed'}
& nasm -f bin "$PSScriptRoot/krnlexec_probe.asm" -o "$log/KRNPROBE.COM"
if($LASTEXITCODE){throw 'Probe assembly failed'}
Copy-Item "$log/KRNTEST.EXE","$log/KRNPROBE.COM" $root
Copy-Item "$repo/build/.ninja/addon/krnlexec/KRNLEXEC.SYS" $root
$config="dos=high, umb`r`ndevice=%SystemRoot%\system32\himem.sys`r`nfiles=128`r`n"
if(!$NoDriver){$config+="device=$root\KRNLEXEC.SYS`r`n"}
[IO.File]::WriteAllText("$root/CONFIG.NT",$config)
[IO.File]::WriteAllText("$root/AUTOEXEC.NT","@echo off`r`n")
& "$repo/assets/release/PIF.EXE" create "$root\KRN.PIF" --title "KRNLEXEC $Case" --program "$root\KRNPROBE.COM" --directory $root --arguments "" --config "$root\CONFIG.NT" --autoexec "$root\AUTOEXEC.NT" --close-on-exit --w386-max-xms 65535 --w386-flags 0x1003 --nt31-flags 1
if($LASTEXITCODE){throw 'PIF creation failed'}
$env:MVDM_OBSERVER_PRIVATE_DESKTOP='1'
$env:MVDM_OBSERVER_OWN_JOB='1'
$env:MVDM_OBSERVER_SERIAL_NTVDM='O:\winnt\system32\ntvdm.exe'
$observer="$repo/build/.ninja/fixtures-x64/console-startup-observer.exe"
$arguments="O:\winnt\system32\run16.exe O:\winnt $log\observer.txt $root\KRN.PIF --observation-timeout-ms 30000"
$p=Start-Process $observer -ArgumentList $arguments -WorkingDirectory $root -WindowStyle Hidden -PassThru -RedirectStandardOutput "$log/observer.out" -RedirectStandardError "$log/observer.err"
@{pid=$p.Id;started=$p.StartTime;arguments=$arguments}|ConvertTo-Json|Set-Content "$log/process.json"
if(!$p.WaitForExit(50000)){$p.Kill();throw 'Owned observer deadline exceeded'}
$p.Refresh()
if($NoDriver){
 if(!(Test-Path "$root/KRN.BAD") -or (Test-Path "$root/KRN.OK")){throw 'No-driver control did not reject'}
}else{
 if(!(Test-Path "$root/KRN.OK") -or (Test-Path "$root/KRN.BAD")){throw 'Real guest driver probe failed'}
 if((Get-Content "$log/observer.txt" -Raw) -notmatch '(?m)^exit=0x00000000\r?$'){throw 'Guest did not exit normally'}
}
@{case=$Case;noDriver=[bool]$NoDriver;driverHash=(Get-FileHash "$root/KRNLEXEC.SYS").Hash;observerExit=$p.ExitCode;passed=$true}|ConvertTo-Json|Set-Content "$log/result.json"
'PASS real NTDOS driver boundary'
