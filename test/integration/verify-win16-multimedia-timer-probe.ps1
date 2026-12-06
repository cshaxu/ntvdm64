[CmdletBinding()]
param([Parameter(Mandatory)][string]$PackageRoot,
 [Parameter(Mandatory)][string]$Observer,
 [Parameter(Mandatory)][string]$BuildRoot,
 [switch]$LoadOnly,
 [switch]$MciOle,
 [switch]$OleServer,
 [switch]$AppLocalMmsystem,
 [switch]$NoTimer,
 [switch]$UserTimer,
 [string]$DebugObserver,
    [string]$Node='node'
)
# Independently authored fixed Win16 DLL callback; original MMSYSTEM unchanged.
# No Win16 Style modes or original guest build. Owned background invocation only.
$ErrorActionPreference='Stop'
$runtimeNode=(Get-Command $Node -CommandType Application -ErrorAction Stop).Source
if($UserTimer -and ($LoadOnly -or $MciOle -or $OleServer -or $AppLocalMmsystem -or $NoTimer)){throw 'UserTimer is a separate USER callback probe'}
if(($MciOle -and $OleServer) -or (($MciOle -or $OleServer) -and ($LoadOnly -or $NoTimer -or $AppLocalMmsystem))){throw 'Choose one independent DLL probe mode'}
$repo=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
$root=[IO.Path]::GetFullPath($BuildRoot)
if(!$root.StartsWith($repo+'\build\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $root)){throw 'Fresh build-owned root required'}
$null=New-Item -ItemType Directory $root
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
function Owned($name,$exe,$line,$seconds){
 $p=Start-Process $exe -ArgumentList $line -WindowStyle Hidden -WorkingDirectory $repo -PassThru -RedirectStandardOutput "$root/$name.out" -RedirectStandardError "$root/$name.err";$null=$p.Handle
 @{pid=$p.Id;start=$p.StartTime.ToUniversalTime().ToString('o');command=$line;timeoutSeconds=$seconds}|ConvertTo-Json|Set-Content "$root/$name.process.json"
 if(!$p.WaitForExit($seconds*1000)){taskkill.exe /PID $p.Id /T /F;throw "Owned deadline $name"}
 $p.WaitForExit();$code=$p.ExitCode;$p.Dispose();$code|Set-Content "$root/$name.exit";if($code){throw "$name failed"}
}
$runtime=$null;$scope=$null;$process=$null
try {
 Owned token whoami.exe '/groups /fo csv /nh' 15
 $label=[regex]::Match((Get-Content "$root/token.out" -Raw),'S-1-16-\d+').Value
 if($label -ne 'S-1-16-8192'){throw 'Require desktop-capable medium token'}
 @{pid=$PID;host=(Get-Process -Id $PID).Path;integrity=$label;script_sha256=(Get-FileHash $PSCommandPath).Hash}|ConvertTo-Json|Set-Content "$root/runner-context.json"
 $source=if($UserTimer){"$PSScriptRoot/../observation/win16_timer_probe.asm"}else{"$PSScriptRoot/../observation/win16_multimedia_timer_probe.asm"}
 $library="$PSScriptRoot/../observation/win16_multimedia_timer_library.asm"
 $probe=if($UserTimer){'TMRPROBE'}else{'MMTPROB'};$assembler=(Get-Command nasm.exe).Source
 Owned assemble $env:ComSpec ('/d /s /c ""'+$repo+'/tools/build-fixtures.cmd" x86 win16-probes"') 300
 $cache="$repo/build/.ninja/fixtures-x86/guest-probes/win16"
 if(!$UserTimer){Copy-Item "$cache/MMTPROBE.DLL" "$root/MMTPROBE.DLL"}
 $variant=if($OleServer){'MMTPROB-olesvr'}elseif($MciOle){'MMTPROB-mciole'}elseif($LoadOnly){'MMTPROB-load'}elseif($NoTimer){'MMTPROB-no-timer'}else{$probe}
 Copy-Item "$cache/$variant.EXE" "$root/$probe.EXE"
 if(!$UserTimer){Get-FileHash $library,"$root/MMTPROBE.DLL"|Export-Csv -NoTypeInformation "$root/library-inputs.csv"}
 $runtime=New-PhysicalRuntimeStage (Resolve-Path $PackageRoot).Path -FreshPackageIdentity
 Save-IsolatedPackageManifest $runtime "$root/manifest.json"
 $scope=New-IsolatedPackageScope $runtime
 $tests=Join-Path $runtime 'tests';$null=New-Item -ItemType Directory $tests -Force
 Copy-Item "$root/$probe.EXE" "$tests/$probe.EXE"
 if(!$UserTimer){Copy-Item "$root/MMTPROBE.DLL" "$tests/MMTPROBE.DLL"}
 if($AppLocalMmsystem){
  Copy-Item "$runtime/system/MMSYSTEM.DLL" "$tests/MMSYSTEM.DLL"
  if((Get-FileHash "$tests/MMSYSTEM.DLL").Hash -ne (Get-FileHash "$runtime/system/MMSYSTEM.DLL").Hash){throw 'App-local immutable copy differs'}
 }

 Get-FileHash $source,$PSCommandPath,$Observer,$assembler,"$root/$probe.EXE"|Export-Csv -NoTypeInformation "$root/inputs.csv"
 Get-ChildItem "$runtime/system32" -File|Get-FileHash|Export-Csv -NoTypeInformation "$root/runtime-inputs.csv"
 Owned environment-build $env:ComSpec ('/d /s /c ""'+$repo+'/tools/build-fixtures.cmd" x64 logon-environment"') 300
 $environmentExe=Join-Path $repo 'build/.ninja/fixtures-x64/logon-environment.exe'
 Get-FileHash $environmentExe,"$PSScriptRoot/../observation/logon-environment.mjs"|Export-Csv -NoTypeInformation -Append "$root/inputs.csv"
 $entries=@(& $runtimeNode "$PSScriptRoot/../observation/logon-environment.mjs" $environmentExe "$root/environment-process.json" | ConvertFrom-Json)
 if($LASTEXITCODE){throw 'Current-token environment query failed'}
 $info=[Diagnostics.ProcessStartInfo]::new((Resolve-Path $Observer).Path);$info.UseShellExecute=$false;$info.CreateNoWindow=$true
 $info.EnvironmentVariables.Clear()
 foreach($entry in $entries){$at=$entry.IndexOf('=',1);$info.EnvironmentVariables[$entry.Substring(0,$at)]=$entry.Substring($at+1)}
 $info.EnvironmentVariables['TEMP']=$runtime;$info.EnvironmentVariables['TMP']=$runtime
 $info.EnvironmentVariables['MVDM_OBSERVER_PRIVATE_DESKTOP']='1'
 $info.EnvironmentVariables['MVDM_WOW_CALLBACK_CPU_TRACE_PATH']="$root/cpu.txt"
 $info.EnvironmentVariables['MVDM_WOW_DISPATCH_TRACE_PATH']="$root/dispatch.txt"
 $info.EnvironmentVariables['MVDM_WOW_WINDOW_TRACE_PATH']="$root/windows.txt"
 $info.EnvironmentVariables.Keys|ForEach-Object {[pscustomobject]@{name=$_;characters=$_.Length+$info.EnvironmentVariables[$_].Length+2}}|Export-Csv -NoTypeInformation "$root/environment-shape.csv"
 foreach($arg in @("$runtime/system32/run16.exe",$tests,"$root/observer.txt",'--wait',"$tests/$probe.EXE",'--observation-timeout-ms','45000')){$info.ArgumentList.Add($arg)}
 if($DebugObserver){
  # Observe the existing private-desktop runner's owned process tree. This is
  # diagnostic only; preserving exceptions is not a capability acceptance.
  $line=(@($info.ArgumentList)|ForEach-Object {'"'+$_+'"'}) -join ' '
  $observed=$info.FileName
  $info.FileName=(Resolve-Path $DebugObserver).Path
  $info.ArgumentList.Clear()
  foreach($arg in @('--exe',$observed,$line,"$root/exceptions.txt")){$info.ArgumentList.Add($arg)}
  Get-FileHash $DebugObserver,"$PSScriptRoot/../observation/wow_exception_observer.c"|Export-Csv -NoTypeInformation "$root/debugger-inputs.csv"
 }
 $process=[Diagnostics.Process]::Start($info);$null=$process.Handle
 @{pid=$process.Id;start=$process.StartTime.ToUniversalTime().ToString('o');arguments=@($info.ArgumentList);timeoutSeconds=$(if($DebugObserver){135}else{55})}|ConvertTo-Json|Set-Content "$root/observer.process.json"
 if(!$process.WaitForExit($(if($DebugObserver){135000}else{55000}))){throw 'Owned guest observer deadline'}
 $process.WaitForExit();$process.ExitCode|Set-Content "$root/observer.exit"
 if(Test-Path "$tests/$probe.BIN"){Copy-Item "$tests/$probe.BIN" "$root/interim.bin"}
 $report=Get-Content "$root/observer.txt" -Raw
 if($DebugObserver){throw 'Diagnostic debugger run; inspect exceptions, not acceptance'}
 if($process.ExitCode -or $report -notmatch 'result=exited' -or $report -notmatch 'exit=0x00000000'){throw 'Guest/launcher did not complete normally'}
 Copy-Item "$tests/$probe.BIN" "$root/guest-report.bin"
 $bytes=[IO.File]::ReadAllBytes("$root/guest-report.bin")
 if($UserTimer){
  if($bytes.Length -ne 66){throw 'Invalid USER timer receipt size'}
  $names=@('phase','errors','ordinary','modal','killed','modal_result','freed','fonts','font_reads')
  $records=@(for($offset=0;$offset -lt $bytes.Length;$offset+=22){
   if([Text.Encoding]::ASCII.GetString($bytes,$offset,4) -ne 'TMR1'){throw 'Invalid USER timer receipt marker'}
   $record=[ordered]@{}
   for($i=0;$i -lt $names.Count;$i++){$record[$names[$i]]=[BitConverter]::ToUInt16($bytes,$offset+4+2*$i)}
   [pscustomobject]$record
  })
  $records|ConvertTo-Json|Set-Content "$root/guest-report.json"
  if($records[0].phase -ne 0 -or $records[1].phase -ne 1 -or $records[1].ordinary -ne 1 -or $records[1].modal -ne 0 -or @($records|Where-Object errors).Count){throw 'USER ordinary timer phase failed'}
  $last=$records[-1]
  if($last.phase -ne 2 -or $last.ordinary -ne 1 -or $last.modal -ne 1 -or $last.killed -ne 2 -or $last.modal_result -ne 1 -or $last.freed -ne 1 -or $last.fonts -ne 2 -or $last.font_reads -ne 2){throw 'USER modal/nested timer/cancellation contract failed'}
  'PASS original USER timers: ordinary and native modal callbacks, exact cancellation, nested EnumFonts and cleanup'|Set-Content "$root/result.txt"
  '0'|Set-Content "$root/exit.txt"
  return
 }
 if($bytes.Length -ne 276 -or [Text.Encoding]::ASCII.GetString($bytes,0,4) -ne 'MMT1'){throw 'Invalid multimedia receipt'}
 $record=[ordered]@{};$names=@('timer','before','stop','settled','final','bad')
 for($i=0;$i -lt $names.Count;$i++){$record[$names[$i]]=[BitConverter]::ToUInt16($bytes,4+2*$i)}
 if($true){
  $end=[array]::IndexOf($bytes,[byte]0,16)
  $record.modulePath=[Text.Encoding]::ASCII.GetString($bytes,16,$end-16)
  if($record.modulePath){$record.moduleHash=(Get-FileHash $record.modulePath).Hash}
 }
 $record|ConvertTo-Json|Set-Content "$root/guest-report.json"
 if($OleServer){
  if($record.timer -lt 32 -or $record.before -lt 32 -or $record.settled -ne 0x1001 -or $record.bad -or $record.stop -ne 18){throw 'OLESVR version/invalid-handle contract failed'}
  if($record.moduleHash -ne (Get-FileHash "$runtime/system/OLESVR.DLL").Hash){throw 'OLESVR module differs from original runtime image'}
  'PASS original OLESVR load/imports, version and invalid-handle return'|Set-Content "$root/result.txt"
 }elseif($MciOle){
  if($record.timer -lt 32 -or $record.before -lt 32 -or $record.stop -ne 7 -or $record.final -or $record.bad){throw 'MCIOLE original no-active-object contract failed'}
  $expected=(Get-FileHash "$runtime/system32/MCIOLE16.DLL").Hash
  if($record.moduleHash -ne $expected){throw 'MCIOLE module differs from original runtime image'}
  'PASS original MCIOLE load/imports and OleQueryObjPos empty result, cleared output and intact guard'|Set-Content "$root/result.txt"
 }elseif($LoadOnly){if($record.timer -lt 32 -or $record.before -lt 32){throw 'Original MMSYSTEM or test DLL failed to load'}}
 elseif($NoTimer){if($record.timer -or $record.before -or $record.stop -or $record.final -or $record.bad){throw 'No-event control differs'}}
 elseif(!$record.timer -or $record.before -lt 17 -or $record.stop -ne 0 -or $record.settled -ne $record.final -or $record.bad){throw 'Multimedia callback/cancel contract failed'}
 if(!$OleServer -and !$MciOle -and !$LoadOnly -and !$NoTimer){'PASS original Win16 multimedia periodic callback, user data and cancellation'|Set-Content "$root/result.txt"}
 '0'|Set-Content "$root/exit.txt"
} catch { $_|Out-String|Set-Content "$root/failure.txt";'1'|Set-Content "$root/exit.txt";throw }
finally {
 if($process){if(!$process.HasExited){taskkill.exe /PID $process.Id /T /F | Out-Null};$process.Dispose()}
 try {if($scope){Stop-IsolatedPackageScope $scope}}finally {
  if($tests -and $probe -and (Test-Path "$tests/$probe.BIN")){Copy-Item "$tests/$probe.BIN" "$root/interim.bin" -Force}
  if($runtime){Remove-PhysicalRuntimeStage $runtime}
 }
}
