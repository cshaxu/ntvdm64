param([ValidateSet('SFTTEST','NODRIVER','WINSTD','WIN386')][string]$Case='SFTTEST',[ValidateRange(10000,60000)][int]$TimeoutMs=30000,[ValidatePattern('^[a-zA-Z0-9-]*$')][string]$Attempt='')
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$log='O:\winnt\logs\sftcon'
$dest='O:\winnt\tests\SFT31'
$tag="$Case$Attempt"
$report="$log/$tag-observation.txt"
if(Test-Path $report){throw 'Keep the earlier observation; select a fresh report before retry'}
$env:MVDM_OBSERVER_PRIVATE_DESKTOP='1'
$env:MVDM_OBSERVER_OWN_JOB='1'
$env:MVDM_OBSERVER_SERIAL_NTVDM='O:\winnt\system32\ntvdm.exe'
$observer="$repo/build/.ninja/fixtures-x64/console-startup-observer.exe"
$arguments="O:\winnt\system32\run16.exe O:\winnt $report $dest\PATCH\$Case.PIF --observation-timeout-ms $TimeoutMs"
$windows=$Case -in 'WINSTD','WIN386'
$markers=if($windows){@('PATCH/W31BOOT.BIN','PATCH/W31READY.BIN','PATCH/W31DOS.BIN')}else{@('SFT.OK','SFT.BAD')}
foreach($name in $markers){if(Test-Path "$dest/$name"){throw "Archive earlier marker before retry: $name"}}
try {
if($windows){
 $build="$repo/build/.ninja/addon/sftcon"
 if(!(Test-Path "$build/W31CHECK.EXE")){
  & nasm -f bin "$repo/test/observation/win31_startup_contract.asm" -o "$build/W31CHECK.EXE"
  if($LASTEXITCODE){throw 'Win16 witness build failed'}
  & nasm -f bin "$repo/test/observation/win31_dosonly_contract.asm" -o "$build/W31DOS.COM"
  if($LASTEXITCODE){throw 'DOSONLY witness build failed'}
  & "$repo/build/.ninja/fixtures-x64/win31-probe-paths.exe" "$build/W31CHECK.EXE" "$build/W31DOS.COM" "$dest\PATCH"
  if($LASTEXITCODE){throw 'Witness path binding failed'}
 }
 Copy-Item "$build/W31CHECK.EXE","$build/W31DOS.COM" "$dest/PATCH"
 Copy-Item "$dest/WIN.INI" "$log/$tag-WIN.INI"
 Copy-Item "$dest/PATCH/AUTOEXEC.NT" "$log/$tag-AUTOEXEC.NT"
 & "$dest/PATCH/INI.EXE" "$dest/WIN.INI" "$build/$Case.candidate" set windows run "$dest\PATCH\W31CHECK.EXE"
 if($LASTEXITCODE){throw 'Witness startup configuration failed'}
 Move-Item "$build/$Case.candidate" "$dest/WIN.INI" -Force
 Add-Content "$dest/PATCH/AUTOEXEC.NT" "$dest\PATCH\W31DOS.COM" -Encoding ascii
}
$p=Start-Process $observer -ArgumentList $arguments -WorkingDirectory $dest -WindowStyle Hidden -PassThru -RedirectStandardOutput "$log/$tag.out" -RedirectStandardError "$log/$tag.err"
@{pid=$p.Id;start=$p.StartTime;command=$arguments} | ConvertTo-Json | Set-Content "$log/$tag-process.json"
if(!$p.WaitForExit($TimeoutMs+20000)){$p.Kill();throw 'Observer exceeded diagnostic deadline'}
$p.Refresh()
@{pid=$p.Id;exit=$p.ExitCode;finished=(Get-Date)} | ConvertTo-Json | Set-Content "$log/$tag-exit.json"
Get-Content $report | Select-Object -First 5
if($Case -eq 'SFTTEST'){
 if(!(Test-Path "$dest/SFT.OK") -or (Test-Path "$dest/SFT.BAD")){throw 'Guest probe did not pass'}
 if([IO.File]::ReadAllBytes("$dest/SFT.OK")[0] -ne 6){throw 'Guest probe did not finish all stages'}
 'PASS SFTCON three cycles of ten opens, extended open, NUL, disk read/write and DOS error propagation'
}
if($Case -eq 'NODRIVER'){
 if(!(Test-Path "$dest/SFT.BAD") -or [IO.File]::ReadAllBytes("$dest/SFT.BAD")[0] -ne 1){throw 'No-driver negative control did not reject missing driver'}
 'PASS no-driver negative control'
}
if($windows){
 $ready=[IO.File]::ReadAllBytes("$dest/PATCH/W31READY.BIN")
 $dos=[IO.File]::ReadAllBytes("$dest/PATCH/W31DOS.BIN")
 if($ready.Length -ne 10 -or [Text.Encoding]::ASCII.GetString($ready,0,4) -ne 'W31C'){throw 'Missing Win16 witness'}
 $flags=[BitConverter]::ToUInt32($ready,4)
 $hwnd=[BitConverter]::ToUInt16($ready,8)
 if(!$hwnd -or (($flags -band 0x20) -ne 0) -ne ($Case -eq 'WIN386')){throw 'Wrong Windows mode or missing Program Manager'}
 if($dos.Length -ne 5 -or $dos[4] -ne 0){throw 'Expected DOSONLY=0'}
 if((Get-Content $report -Raw) -notmatch '(?m)^exit=0x00000000\r?$'){throw 'Windows did not exit normally'}
 @{mode=$Case;flags=$flags;progman=$hwnd;dosonly=$dos[4];normalExit=$true} | ConvertTo-Json | Set-Content "$log/$tag-result.json"
 'PASS original SFT probes, Program Manager, requested Windows mode and normal ExitWindows'
}
} finally {
 if($windows){
  if(Test-Path "$log/$tag-WIN.INI"){Copy-Item "$log/$tag-WIN.INI" "$dest/WIN.INI"}
  if(Test-Path "$log/$tag-AUTOEXEC.NT"){Copy-Item "$log/$tag-AUTOEXEC.NT" "$dest/PATCH/AUTOEXEC.NT"}
  foreach($name in 'W31BOOT.BIN','W31READY.BIN','W31DOS.BIN'){
   if(Test-Path "$dest/PATCH/$name"){Move-Item "$dest/PATCH/$name" "$log/$tag-$name"}
  }
 }
}
