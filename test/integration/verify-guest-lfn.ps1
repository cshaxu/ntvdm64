[CmdletBinding()]
param([Parameter(Mandatory)][string]$PackageRoot,
      [Parameter(Mandatory)][string]$Observer,
      [Parameter(Mandatory)][string]$BuildRoot)
$ErrorActionPreference='Stop'
$repo=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
$root=[IO.Path]::GetFullPath($BuildRoot)
if(!$root.StartsWith($repo+'\build\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $root)){throw 'Fresh build-owned evidence root required'}
$null=New-Item -ItemType Directory $root
. "$repo/test/observation/isolated_package_cleanup.ps1"
. "$repo/test/observation/logon-environment.ps1"
& "$repo/tools/build-fixtures.cmd" x86 guest-lfn *> "$root/build.log"
if($LASTEXITCODE){throw 'LFN fixture assembly failed'}
$entries=Read-TestLogonEnvironment "$repo/build/.ninja/fixtures-x64/logon-environment.exe" "$root/environment-process.json"
$results=@()
foreach($kind in 'COM','EXE'){
 $stage=$null;$scope=$null;$child=$null;$passed=$false
 $case=Join-Path $root $kind;$null=New-Item -ItemType Directory $case
 try {
  $probe="$repo/build/.ninja/fixtures-x86/guest-probes/lfn/LFNTEST.$kind"
  $stage=New-PhysicalRuntimeStage (Resolve-Path $PackageRoot).Path -TestSubdirectory LFN01 -TestFiles @($probe)
  $scope=New-IsolatedPackageScope $stage
  Save-IsolatedPackageManifest $stage "$case/manifest.json"
  Get-FileHash $probe,$PSCommandPath,"$repo/test/observation/guest_lfn_probe.asm"|Export-Csv -NoTypeInformation "$case/inputs.csv"
  $info=[Diagnostics.ProcessStartInfo]::new((Resolve-Path $Observer).Path)
  $info.UseShellExecute=$false;$info.CreateNoWindow=$true;$info.Environment.Clear()
  foreach($entry in $entries){$at=$entry.IndexOf('=',1);$info.Environment[$entry.Substring(0,$at)]=$entry.Substring($at+1)}
  $info.Environment['MVDM_OBSERVER_PRIVATE_DESKTOP']='1'
  foreach($arg in @("$stage/system32/run16.exe","$stage/tests/LFN01","$case/observer.txt",'--wait',"$stage/tests/LFN01/LFNTEST.$kind",'--observation-timeout-ms','20000')){$info.ArgumentList.Add($arg)}
  $child=[Diagnostics.Process]::Start($info)
  @{pid=$child.Id;stage=$stage;timeoutSeconds=30}|ConvertTo-Json|Set-Content "$case/process.json"
  if(!$child.WaitForExit(30000)){throw 'LFN guest deadline exceeded'}
  $text=Get-Content "$case/observer.txt" -Raw
  if($child.ExitCode -or $text -notmatch '(?m)^result=exited\r?$' -or $text -notmatch '(?m)^exit=0x00000000\r?$'){throw 'LFN guest did not exit normally'}
  Copy-Item "$stage/tests/LFN01/RESULT.BIN" "$case/RESULT.BIN"
  $bytes=[IO.File]::ReadAllBytes("$case/RESULT.BIN")
  if($bytes.Length -ne 652 -or [Text.Encoding]::ASCII.GetString($bytes,0,4) -ne 'LFN1' -or [BitConverter]::ToUInt16($bytes,4) -ne 7){throw 'LFN operation sequence failed'}
  $cp=[BitConverter]::ToUInt16($bytes,650)
  if($cp -notin 437,850){throw "Non-ASCII fixture requires guest CP437/850; actual=$cp"}
  [byte[]]$expected=@([Text.Encoding]::ASCII.GetBytes('Long file caf'))+@(0x82)+@([Text.Encoding]::ASCII.GetBytes(' renamed by guest.txt'))+@(0)
  for($i=0;$i -lt $expected.Length;$i++){if($bytes[54+$i] -ne $expected[$i]){throw "LFN enumeration OEM byte mismatch at $i"}}
  if(Test-Path "$stage/tests/LFN01/Long directory created by guest"){throw 'LFN directory cleanup incomplete'}
  $results+=@{kind=$kind;codepage=$cp;exit=0;phase=7;enumerationOemBytes='exact';result='PASS'}
  $passed=$true
 } catch {$_|Out-String|Set-Content "$case/failure.txt";throw}
 finally {
  if($child){if(!$child.HasExited){$child.Kill();$null=$child.WaitForExit(5000)};$child.Dispose()}
  if($scope){Stop-IsolatedPackageScope $scope}
  if($stage -and $passed){Remove-PhysicalRuntimeStage $stage}
 }
}
$results|ConvertTo-Json|Set-Content "$root/result.json"
'PASS DOS and WOW LFN create/write/rename/read/enumerate/EOF/delete/missing/cleanup with exact OEM name bytes'
