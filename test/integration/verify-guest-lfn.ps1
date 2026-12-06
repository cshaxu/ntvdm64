[CmdletBinding()]
param([Parameter(Mandatory)][string]$PackageRoot,
      [Parameter(Mandatory)][string]$Observer,
      [Parameter(Mandatory)][string]$BuildRoot,
    [string]$Node='node'
)
$ErrorActionPreference='Stop'
$runtimeNode=(Get-Command $Node -CommandType Application -ErrorAction Stop).Source
$repo=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
$root=[IO.Path]::GetFullPath($BuildRoot)
if(!$root.StartsWith($repo+'\build\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $root)){throw 'Fresh build-owned evidence root required'}
$null=New-Item -ItemType Directory $root
. "$repo/test/observation/isolated_package_cleanup.ps1"
& "$repo/tools/build-fixtures.cmd" x86 guest-lfn *> "$root/build.log"
if($LASTEXITCODE){throw 'LFN fixture assembly failed'}
$entries=@(& $runtimeNode "$PSScriptRoot/../observation/logon-environment.mjs" "$repo/build/.ninja/fixtures-x64/logon-environment.exe" "$root/environment-process.json" | ConvertFrom-Json)
if($LASTEXITCODE){throw 'Current-token environment query failed'}
$results=@();$runs=@();$stage=$null;$scope=$null
try {
$stage=New-PhysicalRuntimeStage (Resolve-Path $PackageRoot).Path
$scope=New-IsolatedPackageScope $stage
foreach($kind in 'COM','EXE'){
 $child=$null
 $case=Join-Path $root $kind;$null=New-Item -ItemType Directory $case
  $probe="$repo/build/.ninja/fixtures-x86/guest-probes/lfn/LFNTEST.$kind"
  $work=Join-Path $stage "tests/LFN$kind"
  $null=New-Item -ItemType Directory $work
  Copy-Item $probe $work
  Save-IsolatedPackageManifest $stage "$case/manifest.json"
  Get-FileHash $probe,$PSCommandPath,"$repo/test/observation/guest_lfn_probe.asm"|Export-Csv -NoTypeInformation "$case/inputs.csv"
  $info=[Diagnostics.ProcessStartInfo]::new((Resolve-Path $Observer).Path)
  $info.UseShellExecute=$false;$info.CreateNoWindow=$true;$info.Environment.Clear()
  foreach($entry in $entries){$at=$entry.IndexOf('=',1);$info.Environment[$entry.Substring(0,$at)]=$entry.Substring($at+1)}
  $info.Environment['MVDM_OBSERVER_PRIVATE_DESKTOP']='1'
  foreach($arg in @("$stage/system32/run16.exe","$work","$case/observer.txt",'--wait',"$work/LFNTEST.$kind",'--observation-timeout-ms','45000')){$info.ArgumentList.Add($arg)}
  $child=[Diagnostics.Process]::Start($info)
  @{pid=$child.Id;stage=$stage;timeoutSeconds=45}|ConvertTo-Json|Set-Content "$case/process.json"
  $runs+=@{kind=$kind;stage=$stage;scope=$scope;child=$child;case=$case;work=$work;passed=$false}
  # Establish the package broker with the first guest before launching its
  # peer. The overlap requirement concerns live LFN searches, not broker startup.
  if($runs.Count -eq 1){
   $startup=[Diagnostics.Stopwatch]::StartNew()
   while(!(Test-Path "$work/READY.BIN")){
    if($child.HasExited){throw 'First guest exited before holding searches'}
    if($startup.ElapsedMilliseconds -gt 20000){throw 'First LFN guest startup timeout'}
    Start-Sleep -Milliseconds 25
   }
  }
}
# Test-only barrier: both guests must hold two distinct search handles before
# either continues. This is not product synchronization or a product deadline.
$deadline=[Diagnostics.Stopwatch]::StartNew()
do {
 $ready=$true
 foreach($run in $runs){
  if($run.child.HasExited){throw 'Guest exited before concurrent barrier'}
  $path="$($run.work)/READY.BIN"
  if(!(Test-Path $path) -or (Get-Item $path).Length -ne 4){$ready=$false}
 }
 if(!$ready){Start-Sleep -Milliseconds 25}
 if($deadline.ElapsedMilliseconds -gt 20000){throw 'Concurrent LFN barrier timeout'}
} until($ready)
foreach($run in $runs){
 $handles=[IO.File]::ReadAllBytes("$($run.work)/READY.BIN")
 if([BitConverter]::ToUInt16($handles,0) -eq [BitConverter]::ToUInt16($handles,2)){throw 'Search handles alias'}
 Copy-Item "$($run.work)/READY.BIN" "$($run.case)/READY.BIN"
}
@{simultaneouslyReady=2;handlesPerGuest=2;scope='Independent DOS and WOW workers'}|ConvertTo-Json|Set-Content "$root/concurrency.json"
foreach($run in $runs){[IO.File]::WriteAllBytes("$($run.work)/GO",[byte[]]@())}
foreach($run in $runs){
 $kind=$run.kind;$work=$run.work;$case=$run.case;$child=$run.child
 if(!$child.WaitForExit(30000)){throw 'LFN guest deadline exceeded'}
  $text=Get-Content "$case/observer.txt" -Raw
  if($child.ExitCode -or $text -notmatch '(?m)^result=exited\r?$' -or $text -notmatch '(?m)^exit=0x00000000\r?$'){throw 'LFN guest did not exit normally'}
  Copy-Item "$work/RESULT.BIN" "$case/RESULT.BIN"
  $bytes=[IO.File]::ReadAllBytes("$case/RESULT.BIN")
  if($bytes.Length -ne 652 -or [Text.Encoding]::ASCII.GetString($bytes,0,4) -ne 'LFN1' -or [BitConverter]::ToUInt16($bytes,4) -ne 7){throw 'LFN operation sequence failed'}
  $cp=[BitConverter]::ToUInt16($bytes,650)
  if($cp -notin 437,850){throw "Non-ASCII fixture requires guest CP437/850; actual=$cp"}
  [byte[]]$expected=@([Text.Encoding]::ASCII.GetBytes('Long file caf'))+@(0x82)+@([Text.Encoding]::ASCII.GetBytes(' renamed by guest.txt'))+@(0)
  for($i=0;$i -lt $expected.Length;$i++){if($bytes[54+$i] -ne $expected[$i]){throw "LFN enumeration OEM byte mismatch at $i"}}
  if(Test-Path "$work/Long directory created by guest"){throw 'LFN directory cleanup incomplete'}
  $results+=@{kind=$kind;codepage=$cp;exit=0;phase=7;enumerationOemBytes='exact';result='PASS'}
  $run.passed=$true
}
} catch {$_|Out-String|Set-Content "$root/failure.txt";throw}
finally {
 foreach($run in $runs){
  if(!$run.child.HasExited){$run.child.Kill();$null=$run.child.WaitForExit(5000)}
  $run.child.Dispose()
 }
 if($scope){Stop-IsolatedPackageScope $scope}
 if($stage -and $runs.Count -eq 2 -and !($runs|Where-Object {!$_.passed})){
  Remove-PhysicalRuntimeStage $stage
 }

}
$results|ConvertTo-Json|Set-Content "$root/result.json"
'PASS DOS and WOW LFN create/write/rename/read/enumerate/EOF/delete/missing/cleanup with exact OEM name bytes'
