[CmdletBinding()]
param(
 [Parameter(Mandatory)][string]$PackageRoot,
 [Parameter(Mandatory)][string]$Observer,
 [Parameter(Mandatory)][string]$EnvironmentProbe,
 [Parameter(Mandatory)][string]$LogRoot
)
$ErrorActionPreference='Stop'
$runtimeNode=(Get-Command node -CommandType Application -ErrorAction Stop).Source
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
$guestNode=(Get-Command node -CommandType Application -ErrorAction Stop).Source
$guestArchive="$PSScriptRoot/../observation/guest-archive.mjs"
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
if(Test-Path $LogRoot){throw 'Use fresh evidence'}
New-Item -ItemType Directory $LogRoot|Out-Null
$logs=(Resolve-Path $LogRoot).Path
$observerPath=(Resolve-Path $Observer).Path
$probePath=(Resolve-Path $EnvironmentProbe).Path
& "$repo/tools/build-fixtures.cmd" x86 guest-forcedos
if($LASTEXITCODE){throw 'Authored DOS fixture build failed'}
$stage=New-PhysicalRuntimeStage $PackageRoot
$scope=New-IsolatedPackageScope $stage
$child=$null
try {
 & $guestNode $guestArchive copy $stage 'WINNT/SYSTEM32/FORCEDOS.EXE' 'system32/FORCEDOS.EXE' 'WINNT/SYSTEM32/GRAFTABL.COM' 'system32/GRAFTABL.COM' 'WINNT/SYSTEM32/WIN.COM' 'system32/WIN.COM' | Set-Content "$logs/guest-media.json"
 if($LASTEXITCODE){throw 'Guest archive preparation failed'}
 Copy-Item "$repo/build/.ninja/fixtures-x86/guest-probes/forcedos/DUAL.EXE" "$stage/DUAL.EXE"
 $entries=@(& $runtimeNode "$PSScriptRoot/../observation/logon-environment.mjs" $probePath "$logs/environment-process.json" | ConvertFrom-Json)
 if($LASTEXITCODE){throw 'Current-token environment query failed'}
 $cases=@(
  @{Name='forcedos';Args=@("$stage\system32\FORCEDOS.EXE","$stage\DUAL.EXE");Exit='00000035';Text='FORCEDOS_STUB_MARKER'},
  @{Name='win-forward';Args=@("$stage\system32\WIN.COM",'/r',"$env:SystemRoot\System32\cmd.exe",'/d','/c','exit','37');Exit='00000025';Text=$null},
  @{Name='graftabl-status';Args=@("$stage\system32\GRAFTABL.COM",'/STATUS');Exit='00000000';Text='Active Code Page: [0-9]+'},
  @{Name='graftabl-set';Args=@("$stage\system32\GRAFTABL.COM",'437');Exit='00000000';Text='Active Code Page: 437'}
 )
 foreach($case in $cases){
  $report="$logs/$($case.Name).txt"
  $info=[Diagnostics.ProcessStartInfo]::new($observerPath)
  $info.UseShellExecute=$false;$info.CreateNoWindow=$true;$info.Environment.Clear()
  foreach($entry in $entries){$split=$entry.IndexOf('=',1);$info.Environment[$entry.Substring(0,$split)]=$entry.Substring($split+1)}
  $info.Environment['MVDM_OBSERVER_PRIVATE_DESKTOP']='1'
  foreach($arg in @("$stage\system32\run16.exe",$stage,$report,'--wait')+$case.Args+@('--observation-timeout-ms','30000')){$info.ArgumentList.Add($arg)}
  $child=[Diagnostics.Process]::Start($info)
  if(!$child.WaitForExit(40000)){throw "$($case.Name) timed out"}
  $result=Get-Content $report -Raw
  if($result -notmatch '(?m)^result=exited\r?$' -or $result -notmatch "(?m)^exit=0x$($case.Exit)\r?$"){throw "$($case.Name) exit mismatch"}
  if($case.Text -and (Get-Content "$report.console.txt" -Raw) -notmatch $case.Text){throw "$($case.Name) output mismatch"}
  $child.Dispose();$child=$null
  Write-Output "PASS original $($case.Name) exit=$($case.Exit)"
 }
} finally {
 if($child){if(!$child.HasExited){$child.Kill();$null=$child.WaitForExit(5000)};$child.Dispose()}
 try {Stop-IsolatedPackageScope $scope} finally {Remove-PhysicalRuntimeStage $stage}
}
