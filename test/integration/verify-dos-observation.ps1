[CmdletBinding()]
param(
 [Parameter(Mandatory)][string]$RuntimeRoot,
 [Parameter(Mandatory)][string]$Observer,
 [Parameter(Mandatory)][string]$MonitorRpc,
 [Parameter(Mandatory)][string]$ProbeRoot,
 [Parameter(Mandatory)][string]$LogRoot,
 [string]$MonitorUi='',
 [ValidateSet('Normal','Reuse','Tsr','Exclusions')][string]$Case='Normal',
 [switch]$Command,
 [switch]$NativeFirst,
 [ValidateSet(0,1)][Nullable[int]]$DosOnly=$null
)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
$log=[IO.Path]::GetFullPath($LogRoot)
if(!$log.StartsWith((Join-Path $repo 'build')+'\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $log)){throw 'Fresh build evidence required'}
New-Item -ItemType Directory -Path $log|Out-Null
$root=(Resolve-Path $ProbeRoot).Path
$oldPrivate=$env:MVDM_OBSERVER_PRIVATE_DESKTOP
$stage=$null;$scope=$null;$fixture=$null;$process=$null
$monitorSource=(Resolve-Path $MonitorRpc).Path
function Journal {
 $path=Join-Path $fixture 'J.BIN';if(!(Test-Path $path)){return @()}
 $stream=$null
 try {
  $stream=[IO.File]::Open($path,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::ReadWrite)
  $buffer=[IO.MemoryStream]::new();$stream.CopyTo($buffer);$bytes=$buffer.ToArray();$buffer.Dispose()
 }catch [IO.IOException] {
  # A currently open DOS create may temporarily exclude readers. This is
  # readiness of this invocation's journal, not a retry of a failed case.
  $native=$_.Exception.HResult -band 0xffff
  if($native -in @(32,33)){return @()};throw
 }finally{if($stream){$stream.Dispose()}}
 $rows=@()
 for($index=0;$index+10 -le $bytes.Length;$index+=10){
  if([BitConverter]::ToUInt16($bytes,$index) -ne 0x4344){throw 'This invocation journal corrupt'}
  $rows+=,[pscustomobject]@{Role=[char]$bytes[$index+2];Stage=$bytes[$index+3];PSP=[BitConverter]::ToUInt16($bytes,$index+4);Parent=[BitConverter]::ToUInt16($bytes,$index+6);Result=[BitConverter]::ToUInt16($bytes,$index+8)}
 }
 return $rows
}
function Trace([int]$WorkerId,[string]$Name) {
 $text=& $tool --trace-json $WorkerId;if($LASTEXITCODE){throw 'Actual trace RPC failed'}
 $text|Set-Content "$log/$Name.json";return (($text -join "`n")|ConvertFrom-Json)
}
try {
 Assert-TestEnvironment $Observer @('private-desktop') "$log/environment.txt"
 $stage=New-PhysicalRuntimeStage $RuntimeRoot -FreshPackageIdentity -TestFiles @($monitorSource) -BindTestIdentity -ReplaceTestFiles
 $scope=New-IsolatedPackageScope $stage
 $binary=Get-PackageBinaryRoot $stage
 $tool=Join-Path $binary (Split-Path -Leaf $monitorSource)
 $scope.Paths+=$tool
 Save-IsolatedPackageManifest $stage "$log/stage-manifest.json"
 $fixture=Join-Path $stage 'tests\OBS'
 New-Item -ItemType Directory -Path $fixture|Out-Null
 $parent=Join-Path $fixture 'P.COM';$shell=Join-Path $binary 'COMMAND.COM'
 Copy-Item -LiteralPath (Join-Path $root $(if($Case -eq 'Reuse'){'P2.COM'}elseif($Case -eq 'Exclusions'){'PN.COM'}else{'P.COM'})) -Destination $parent
 Copy-Item -LiteralPath (Join-Path $root $(if($Case -eq 'Tsr'){'TSR.COM'}else{'C.COM'})) -Destination (Join-Path $fixture 'C.COM')
 Copy-Item -LiteralPath (Join-Path $root 'F.COM') -Destination (Join-Path $fixture 'F.COM')
 $target=@($parent)
 if($Command){$target=@($shell,'/c',$parent)}
 if($NativeFirst) {
  $Command=$true;$batchPath=Join-Path $fixture 'B.BAT'
  $batch=[IO.File]::ReadAllText("$PSScriptRoot/../observation/dos-observation-resume.bat").Replace('@NATIVE_CMD@',(Join-Path $env:SystemRoot 'System32\cmd.exe'))
  [IO.File]::WriteAllText($batchPath,[regex]::Replace($batch,'\r?\n',"`r`n"),[Text.Encoding]::ASCII)
  $target=@($shell,'/c',$batchPath)
 }
 if($null -ne $DosOnly) {
  $entry=if($NativeFirst){$batchPath}else{$parent}
  $Command=$true;$pif=Join-Path $fixture 'P.PIF';$config=Join-Path $fixture 'CONFIG.NT'
  $lines=@(Get-Content -LiteralPath (Join-Path $binary 'config.nt') | Where-Object {$_ -notmatch '^\s*dosonly\s*$'})
  if($DosOnly -eq 1){$lines+='dosonly'}
  [IO.File]::WriteAllLines($config,$lines,[Text.Encoding]::ASCII)
  & "$repo/assets/release/PIF.EXE" create $pif --title 'DOS observation' --program $shell --directory $fixture `
      --arguments "/c $entry" --config $config --autoexec (Join-Path $binary 'autoexec.nt') --close-on-exit `
      --w386-max-xms 65535 --w386-flags 0x1003 --nt31-flags 1 *> "$log/pif.log"
  if($LASTEXITCODE){throw 'Released PIF tool did not create the observation profile'}
  Copy-Item -LiteralPath $pif,$config -Destination $log
  $target=@($pif)
 }
 $env:MVDM_OBSERVER_PRIVATE_DESKTOP='1'
 $report=Join-Path $log 'observer.txt'
 $start=[Diagnostics.ProcessStartInfo]::new((Resolve-Path $Observer).Path)
 $start.UseShellExecute=$false;$start.CreateNoWindow=$true
 $arguments=@((Join-Path $binary 'run16.exe'),$fixture,$report)+$target+@('--observation-timeout-ms','20000')
 foreach($argument in $arguments){$start.ArgumentList.Add($argument)}
 $process=[Diagnostics.Process]::Start($start)
 $deadline=[DateTime]::UtcNow.AddSeconds(10)
 $childIndex=if($Case -eq 'Exclusions'){4}else{1};$afterIndex=$childIndex+1
 do {$journal=@(Journal);if($journal.Count -ge $childIndex+1){break};if($process.HasExited){throw 'Guest ended before actual child witness'};Start-Sleep -Milliseconds 20}while([DateTime]::UtcNow -lt $deadline)
 if($journal.Count -ne $childIndex+1 -or $journal[0].Role -ne 'R' -or $journal[$childIndex].Role -ne 'C' -or
    $journal[$childIndex].Parent -ne $journal[0].PSP){throw 'Actual DOS EXEC/PSP witness absent'}
 if($Case -eq 'Exclusions' -and ($journal[1].Stage -ne 10 -or $journal[1].Result -ne 2 -or
    $journal[2].Stage -ne 11 -or $journal[2].Result -ne 0 -or $journal[3].Stage -ne 12 -or $journal[3].Result -ne 0)){throw 'Actual failed/load-only/overlay operations unproved'}
 $text=& $tool --tree-json;if($LASTEXITCODE){throw 'Actual management snapshot failed'}
 $workers=@(($text -join "`n")|ConvertFrom-Json|Where-Object {$_.category -eq 2 -and $_.kind -eq 0})
 if($workers.Count -ne 1 -or $workers[0].stack -ne 1){throw 'Internal EXEC changed Direct stack'}
 $worker=$workers[0];$deadline=[DateTime]::UtcNow.AddSeconds(5)
 do {
  $created=Trace $worker.pid 'created'
  $directPsp=if($Command){$journal[0].Parent}else{$journal[0].PSP}
  $direct=@($created.nodes|Where-Object {$_.relation -eq 1 -and $_.psp -eq $directPsp})
  # PSP is a source address, not an occurrence identity. The held program
  # must not be confused with an earlier exited program at the same address.
  $program=@($created.nodes|Where-Object {$_.psp -eq $journal[0].PSP -and $_.state -ne 2})
  $child=@($created.nodes|Where-Object {$_.relation -eq 2 -and $_.psp -eq $journal[$childIndex].PSP -and $_.state -ne 2})
  if($direct.Count -eq 1 -and $child.Count -eq 1){break};Start-Sleep -Milliseconds 20
 }while([DateTime]::UtcNow -lt $deadline)
 if($direct.Count -ne 1 -or $program.Count -ne 1 -or $child.Count -ne 1 -or
    $child[0].parent -ne $program[0].node -or $child[0].source -ne 3){throw 'Real root/child PSP association wrong or missing'}
 if($Command -and ($program[0].relation -ne 2 -or $program[0].parent -ne $direct[0].node)){throw 'COMMAND internal EXEC invented a Direct record or lost parent'}
 if($Case -eq 'Exclusions' -and $created.nodes.Count -ne $(if($Command){3}else{2})){throw 'Failed/load-only/overlay created fake running nodes'}
 if($NativeFirst -and (!(Test-Path (Join-Path $fixture 'N.OK')) -or
    !(Get-Content (Join-Path $fixture 'N.OK') -Raw).Contains('S4-NATIVE-RETURN') -or
    @($created.nodes|Where-Object {$_.state -ne 2}).Count -ne 3)){
    throw 'Native shell-out/resume or active occurrence isolation not proved'
 }
 if($MonitorUi) {
  & "$PSScriptRoot/../observation/capture-ntmon-live-view.ps1" -Probe $MonitorUi -Observer $Observer -WorkerId $worker.pid -OutputRoot $log
 }
 [IO.File]::WriteAllBytes((Join-Path $fixture 'GO0'),[byte[]]@(1))
 $needed=if($Case -eq 'Reuse'){5}else{$afterIndex+1};$deadline=[DateTime]::UtcNow.AddSeconds(5)
 do {$journal=@(Journal);if($journal.Count -ge $needed){break};Start-Sleep -Milliseconds 20}while([DateTime]::UtcNow -lt $deadline)
 if($journal.Count -ne $needed -or ($journal[$afterIndex].Result -band 255) -ne 7){throw 'Actual child completion/result absent'}
 $deadline=[DateTime]::UtcNow.AddSeconds(5)
 do {
  $finished=Trace $worker.pid 'finished'
  $old=@($finished.nodes|Where-Object {$_.node -eq $child[0].node})
  if($Case -eq 'Tsr' -or !$old.Count){break};Start-Sleep -Milliseconds 20
 }while([DateTime]::UtcNow -lt $deadline)
 if($Case -eq 'Tsr') {
  if(($journal[2].Result -shr 8) -ne 3 -or $old.Count -ne 1 -or $old[0].state -ne 3){throw 'TSR return was falsely presented as terminal EXIT'}
 }elseif($old.Count){throw 'Terminated DOS child retained as history'}
 if($Case -eq 'Reuse') {
  $last=@($finished.nodes|Where-Object {$_.relation -eq 2 -and $_.psp -eq $journal[3].PSP})
  if($journal[3].Role -ne 'F' -or $journal[3].PSP -ne $journal[1].PSP -or
     $last.Count){throw 'Actual PSP reuse/result failed or ended occurrence retained'}
 }
 if($process.HasExited){throw 'Observed child completion completed Direct early'}
 [IO.File]::WriteAllBytes((Join-Path $fixture 'GO1'),[byte[]]@(1))
 if($Case -eq 'Tsr') {
  # Same S3 baseline keeps the launcher waiting at COMMAND after a TSR.
  # Verify the real root's termination callback without manufacturing a
  # receipt or treating the stay-resident child as dead. Cleanup is explicit.
  $deadline=[DateTime]::UtcNow.AddSeconds(5)
  do {
   $returned=Trace $worker.pid 'root-returned'
   $rootFact=@($returned.nodes|Where-Object {$_.node -eq $program[0].node})
   if(!$rootFact.Count){break};Start-Sleep -Milliseconds 20
  }while([DateTime]::UtcNow -lt $deadline)
  if($rootFact.Count -or $process.HasExited){throw 'TSR retained ended root or changed original wait contract'}
  Copy-Item (Join-Path $fixture 'J.BIN') "$log/journal.bin"
  $journal|ConvertTo-Json|Set-Content "$log/journal.json"
  'PASS actual TSR entry/return uncertainty, real root EXIT fact and unchanged baseline launcher wait; explicit cleanup'
  return
 }
 if(!$process.WaitForExit(5000)){throw 'Actual root completion stranded'}
 $expected=if($Command -and !$NativeFirst){'00000000'}else{'00000025'}
 if($process.ExitCode -or (Get-Content $report -Raw) -notmatch "(?m)^exit=0x$expected\r?`$"){throw 'Actual baseline Direct completion changed'}
 Copy-Item (Join-Path $fixture 'J.BIN') "$log/journal.bin"
 $journal|ConvertTo-Json|Set-Content "$log/journal.json"
 "PASS actual DOS $Case PSP/parent/exit facts; baseline Direct$expected unchanged"
}finally {
 if($fixture -and (Test-Path -LiteralPath $fixture)) {
  $journalPath=Join-Path $fixture 'J.BIN'
  if((Test-Path -LiteralPath $journalPath) -and !(Test-Path -LiteralPath "$log/journal.bin")) {
   $rows=@(Journal)
   if($rows.Count){$rows|ConvertTo-Json|Set-Content "$log/journal.json"}
  }
  foreach($name in @('GO0','GO1')){[IO.File]::WriteAllBytes((Join-Path $fixture $name),[byte[]]@(1))}
 }
 if($process){if(!$process.HasExited){$null=$process.WaitForExit(3000)};if(!$process.HasExited){$process.Kill();$null=$process.WaitForExit(5000)};$process.Dispose()}
 $env:MVDM_OBSERVER_PRIVATE_DESKTOP=$oldPrivate
 try{if($scope){Stop-IsolatedPackageScope $scope}}finally{if($stage){Remove-PhysicalRuntimeStage $stage}}
}
