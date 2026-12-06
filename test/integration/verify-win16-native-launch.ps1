[CmdletBinding()]
param(
 [Parameter(Mandatory)][string]$PackageRoot,
 [Parameter(Mandatory)][string]$Observer,
 [Parameter(Mandatory)][string]$BuildRoot,
 [string]$OriginalModule='',
    [string]$Node='node'
)
# Actual Win16 -> native process -> original WINOLDAP retirement.
# OriginalModule is an explicit admission experiment; defaults never patch a package.
$ErrorActionPreference='Stop'
$runtimeNode=(Get-Command $Node -CommandType Application -ErrorAction Stop).Source
$repo=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
$root=[IO.Path]::GetFullPath($BuildRoot)
if(!$root.StartsWith($repo+'\build\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path -LiteralPath $root)){
 throw 'Fresh build-owned output required'
}
$null=New-Item -ItemType Directory -Path $root
. "$repo/test/observation/isolated_package_cleanup.ps1"
$runtime=$null;$scope=$null;$process=$null
try {
 $mediaOverride=[bool]$OriginalModule
 $package=(Resolve-Path -LiteralPath $PackageRoot).Path
 if(!$OriginalModule){$OriginalModule=Join-Path (Get-PackageBinaryRoot $package) 'WINOLDAP.MOD'}
 $original=(Resolve-Path -LiteralPath $OriginalModule).Path
 if((Get-FileHash $original).Hash -ne '506718E946B08B485E637DCCD62BD786B242618045DFD2F51E8FD6DE830A29DD'){throw 'Original XP WINOLDAP identity mismatch'}
 & $runtimeNode "$PSScriptRoot/prepare-guest-probes.mjs" win16 --output-root $root --name WOACALL
 if($LASTEXITCODE){throw 'Guest probe preparation failed'}
 $probe="$root/WOACALL.EXE"
 $runtime=New-PhysicalRuntimeStage (Resolve-Path -LiteralPath $PackageRoot).Path
 $scope=New-IsolatedPackageScope $runtime
 $tests=Join-Path $runtime 'tests';$null=New-Item -ItemType Directory -Path $tests -Force
 Copy-Item -LiteralPath $probe -Destination $tests
 Copy-Item -LiteralPath $original -Destination (Join-Path (Get-PackageBinaryRoot $runtime) 'WINOLDAP.MOD')
 Save-IsolatedPackageManifest $runtime "$root/product-system32-manifest.json"
 Get-FileHash $probe,$original,$PSCommandPath | Export-Csv -NoTypeInformation "$root/inputs.csv"
 $saved=@{};foreach($name in @('TEMP','TMP','PATH','MVDM_OBSERVER_PRIVATE_DESKTOP')){$saved[$name]=[Environment]::GetEnvironmentVariable($name)}
 try {
  $binary=Get-PackageBinaryRoot $runtime
  $env:TEMP=$runtime;$env:TMP=$runtime;$env:PATH="$binary;"+$env:SystemRoot+'\System32';$env:MVDM_OBSERVER_PRIVATE_DESKTOP='1'
  $start=[Diagnostics.ProcessStartInfo]::new((Resolve-Path -LiteralPath $Observer).Path)
  $entries=@(& $runtimeNode "$PSScriptRoot/../observation/logon-environment.mjs" "$repo/build/.ninja/fixtures-x64/logon-environment.exe" "$root/environment-process.json" | ConvertFrom-Json)
  if($LASTEXITCODE){throw 'Current-token environment query failed'}
  $start.UseShellExecute=$false;$start.CreateNoWindow=$true
  $start.EnvironmentVariables.Clear()
  foreach($entry in $entries){$at=$entry.IndexOf('=',1);$start.EnvironmentVariables[$entry.Substring(0,$at)]=$entry.Substring($at+1)}
  $start.EnvironmentVariables['TEMP']=$runtime;$start.EnvironmentVariables['TMP']=$runtime
  $start.EnvironmentVariables['PATH']="$binary;"+$env:SystemRoot+'\System32'
  $start.EnvironmentVariables['MVDM_OBSERVER_PRIVATE_DESKTOP']='1'
  foreach($arg in @((Join-Path $binary 'run16.exe'),$tests,"$root/observer.txt",'--wait',"$tests/WOACALL.EXE",'--observation-timeout-ms','40000')){$start.ArgumentList.Add($arg)}
  $process=[Diagnostics.Process]::Start($start);$null=$process.Handle
  if(!$process.WaitForExit(45000)){throw 'WinExec observer timeout'};$process.Refresh()
  if($process.ExitCode){throw "WinExec observer failed $($process.ExitCode)"}
  $bytes=[IO.File]::ReadAllBytes("$tests/RESULT.BIN")
  if($bytes.Length -ne 8 -or [Text.Encoding]::ASCII.GetString($bytes,0,4) -ne 'WOA1'){throw 'Invalid guest report'}
  $row=[ordered]@{originalModule=$original;explicitMediaOverride=$mediaOverride;winExec=[BitConverter]::ToUInt16($bytes,4);finalModuleUsage=[BitConverter]::ToUInt16($bytes,6);nativeReport=$null;observerExit=$process.ExitCode}
  if(Test-Path "$tests/CHILD.TXT"){$row.nativeReport=Get-Content "$tests/CHILD.TXT" -Raw;Copy-Item "$tests/CHILD.TXT" "$root/CHILD.TXT"}
  Copy-Item "$tests/RESULT.BIN" "$root/RESULT.BIN"
  $row|ConvertTo-Json|Set-Content "$root/guest-report.json"
  if($row.winExec -le 31 -or $row.finalModuleUsage -ne 0 -or !$row.nativeReport -or $row.nativeReport.Trim() -ne 'WOA-NATIVE'){throw 'Original WINOLDAP chain failed'}
  $log=Get-Content "$root/observer.txt" -Raw
  if($log -notmatch 'result=exited' -or $log -notmatch 'exit=0x00000000'){throw 'Guest did not retire normally'}
  'PASS original WINOLDAP launch, native output and module retirement'|Set-Content "$root/result.txt"
  '0'|Set-Content "$root/result.exit"
 } finally {foreach($name in $saved.Keys){[Environment]::SetEnvironmentVariable($name,$saved[$name])}}
} catch { $_|Out-String|Set-Content "$root/failure.txt";'1'|Set-Content "$root/result.exit";throw }
finally {
 if($process){if(!$process.HasExited){$process.Kill($true);$process.WaitForExit()};$process.Dispose()}
 try {if($scope){Stop-IsolatedPackageScope $scope}}finally {if($runtime){Remove-PhysicalRuntimeStage $runtime}}
}
