param([Parameter(Mandatory)][string]$PackageRoot,[Parameter(Mandatory)][string]$OutputRoot)
$ErrorActionPreference='Stop'
if(Test-Path $OutputRoot){throw 'Fresh evidence directory required'}
$evidence=(New-Item -ItemType Directory $OutputRoot).FullName
$runners=@();$workers=@();$reports=@()
try {
 foreach($id in @('A','B')){
  $gate=Join-Path $evidence "$id.go"
  $args="-NoProfile -File test/integration/private-drives/run-dos.ps1 -PackageRoot $PackageRoot -SkipBuild -FreshPackageIdentity -SubstCheck -SubstReleaseGate $gate"
  $p=Start-Process pwsh.exe -ArgumentList $args -WindowStyle Hidden -PassThru -RedirectStandardOutput "$evidence/$id.out" -RedirectStandardError "$evidence/$id.err"
  $runners+= $p
  @{pid=$p.Id;start=$p.StartTime;args=$args}|ConvertTo-Json|Set-Content "$evidence/$id.process.json" -Encoding UTF8
 }
 $deadline=[DateTime]::UtcNow.AddSeconds(75)
 while(!(Test-Path "$evidence/A.go.ready.json") -or !(Test-Path "$evidence/B.go.ready.json")){
  if(@($runners|Where-Object HasExited).Count -or [DateTime]::UtcNow -gt $deadline){throw 'Both worker readiness reports required'}
  Start-Sleep -Milliseconds 100
 }
 $rows=@(Get-CimInstance Win32_Process)
 foreach($id in @('A','B')){
  $report=Get-Content "$evidence/$id.go.ready.json" -Raw|ConvertFrom-Json
  $reports+=$report
  $matches=@($rows|Where-Object {$_.ExecutablePath -ieq "$($report.stage)\system32\ntvdm.exe"})
  if($matches.Count -ne 1){throw 'One exact-stage live worker required per package'}
  $worker=[Diagnostics.Process]::GetProcessById($matches[0].ProcessId)
  $null=$worker.Handle
  $workers+=$worker
  if($worker.HasExited -or (Test-Path "$($report.stage)/drivec/RESULT.TXT")){throw 'Worker completed before release'}
  $manifest=Get-Content "$($report.output)/components.json" -Raw|ConvertFrom-Json
  @{role=$id;pid=$worker.Id;stage=$report.stage;output=$report.output;packageId=$manifest[0].PackageId;time=[DateTime]::UtcNow.ToString('o')}|ConvertTo-Json|Set-Content "$evidence/$id.live.json" -Encoding UTF8
 }
 $a=Get-Content "$evidence/A.live.json" -Raw|ConvertFrom-Json
 $b=Get-Content "$evidence/B.live.json" -Raw|ConvertFrom-Json
 if($a.packageId -eq $b.packageId -or $a.pid -eq $b.pid){throw 'Independent worker/package identities required'}
 [IO.File]::WriteAllText("$evidence/A.go",'release')
 $deadline=[DateTime]::UtcNow.AddSeconds(25)
 while(!(Test-Path "$($reports[0].output)/result.json")){
  if([DateTime]::UtcNow -gt $deadline){throw 'First worker result deadline'}
  Start-Sleep -Milliseconds 100
 }
 $first=Get-Content "$($reports[0].output)/result.json" -Raw|ConvertFrom-Json
 if(!$first.passed -or !$first.workerExitObserved -or !$workers[0].HasExited -or $workers[1].HasExited -or (Test-Path "$($reports[1].stage)/drivec/RESULT.TXT")){throw 'First completion while second remains held not proved'}
 @{firstExited=$true;secondAlive=$true;secondResultAbsent=$true;time=[DateTime]::UtcNow.ToString('o')}|ConvertTo-Json|Set-Content "$evidence/first-completed.json" -Encoding UTF8
 [IO.File]::WriteAllText("$evidence/B.go",'release')
 foreach($p in $runners){if(!$p.WaitForExit(45000)){throw 'Runner retirement deadline'};if($p.ExitCode){throw 'Worker runner failed'}}
 foreach($report in $reports){
  $result=Get-Content "$($report.output)/result.json" -Raw|ConvertFrom-Json
  if(!$result.passed -or !$result.workerExitObserved -or (Test-Path $report.stage)){throw 'Mapped result/retirement/cleanup failed'}
 }
 if([IO.Directory]::GetLogicalDrives() -contains 'Z:\'){throw 'Host Z leaked'}
 'PASS distinct package workers overlap; first completes while second waits; both mapped results and retirement pass'|Set-Content "$evidence/result.txt"
 Get-Content "$evidence/result.txt"
} finally {
 # Release only our gates; individual bounded runners own all guest cleanup.
 foreach($id in @('A','B')){[IO.File]::WriteAllText("$evidence/$id.go",'release')}
 foreach($p in $runners){[void]$p.WaitForExit(60000);$p.Dispose()}
 foreach($p in $workers){$p.Dispose()}
}
