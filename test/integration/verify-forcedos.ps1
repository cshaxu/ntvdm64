param(
 [Parameter(Mandatory=$true)][string]$PackageRoot,
 [Parameter(Mandatory=$true)][string]$BuildRoot,
 [Parameter(Mandatory=$true)][string]$Observer,
 [string]$NativeParent,
 [string]$GenericHostDll,
 [ValidateSet('forced','normal','nested','native','sequence')][string]$Case='forced',
 [switch]$Ansi
)
$ErrorActionPreference='Stop'
$r=(Resolve-Path "$PSScriptRoot/../..").Path
$root=[IO.Path]::GetFullPath($BuildRoot)
if(!$root.StartsWith($r+'\build\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $root)){throw 'Use a fresh repository-build evidence directory'}
$Observer=(Resolve-Path $Observer).Path
$cache="$r/build/.ninja/fixtures-x86/guest-probes/forcedos"
if(!$NativeParent){$NativeParent="$r/build/.ninja/fixtures-x86/forcedos-parent.exe"}
if(!$GenericHostDll){$GenericHostDll="$r/build/.ninja/fixtures-x86/guest-probes/generic-normal/GENHOST.DLL"}
foreach($file in @("$cache/DUAL.EXE","$cache/PARENT.EXE",$NativeParent,$GenericHostDll)){
 if(!(Test-Path -LiteralPath $file -PathType Leaf)){throw 'Build the fixtures with tools\build-fixtures.cmd x86 guest-forcedos'}
}
$null=New-Item -ItemType Directory $root
$NativeParent=(Resolve-Path $NativeParent).Path
$GenericHostDll=(Resolve-Path $GenericHostDll).Path
$template=if($Case.Contains('nested')){'PARENT.EXE'}else{'DUAL.EXE'}
$copyArgs=@($root,"$cache/$template",'DUAL.EXE',$GenericHostDll,'GENHOST.DLL',$NativeParent,'PARENT.EXE')
$inputs=@("$root/DUAL.EXE","$root/GENHOST.DLL","$root/PARENT.EXE")
if($Case.Contains('nested')){$copyArgs+=@("$cache/DUAL.EXE",'FCHILD.EXE');$inputs+="$root/FCHILD.EXE"}
& "$r/tools/test/prepare-test-inputs.cmd" @copyArgs
if($LASTEXITCODE){throw 'ForceDOS input preparation failed'}
. "$r/test/observation/isolated_package_cleanup.ps1"
$runtime=$null;$scope=$null
$saved=@{};foreach($n in @('PATH','TEMP','TMP','MVDM_OBSERVER_PRIVATE_DESKTOP')){$saved[$n]=[Environment]::GetEnvironmentVariable($n)}
try {
 $runtime=New-PhysicalRuntimeStage $PackageRoot -FreshPackageIdentity -TestFiles $inputs
 $scope=New-IsolatedPackageScope $runtime
 Save-IsolatedPackageManifest $runtime "$root/manifest.json"
 $target=if($Case.Contains("native")){"$runtime/tests/PARENT.EXE"}else{"$runtime/tests/DUAL.EXE"}
 $flags=if($Case -ne 'normal'){'0x2000'}else{'0'}
 $env:PATH="$runtime/system32;"+$env:SystemRoot+'\System32';$env:TEMP=$runtime;$env:TMP=$runtime;$env:MVDM_OBSERVER_PRIVATE_DESKTOP='1'
 $api=if($Case -eq 'sequence'){'sequence'}elseif($Ansi){'ansi'}else{'unicode'}
 & $Observer "$runtime/system32/run16.exe" "$runtime/tests" "$root/observer.txt" --wait "$runtime/tests/PARENT.EXE" $target $flags "$runtime/tests/output.txt" $api --observation-timeout-ms 30000
 if($LASTEXITCODE){throw 'Observer failed'}
 Copy-Item "$runtime/tests/output.txt" "$root/output.txt"
 $report=Get-Content "$root/observer.txt" -Raw
 if($report -notmatch '(?m)^result=exited\r?$'){throw 'ForceDOS observer did not record an actual exit'}
 if($Case.Contains('native')) {
  if($report -notmatch 'exit=0x0000005a'){throw 'Native PE route changed'}
 } elseif($flags -ne '0' -and $Case -ne 'sequence') {
  $expected=if($Case.Contains('nested')){'exit=0x00000037'}else{'exit=0x00000035'}
  if($report -notmatch $expected -or (Get-Content "$root/output.txt" -Raw) -notmatch 'FORCEDOS_STUB_MARKER'){throw 'Forced DOS result mismatch'}
  $markers=([regex]::Matches((Get-Content "$root/output.txt" -Raw),'FORCEDOS_STUB_MARKER')).Count
  if($markers -ne $(if($Case -eq 'nested'){2}else{1})){throw 'DOS marker count mismatch'}
  if(Test-Path "$runtime/tests/GENPROBE.BIN"){throw 'Unexpected Win16 execution'}
 } else {
  if($Case -eq 'sequence' -and (Get-Content "$root/output.txt" -Raw) -notmatch 'FORCEDOS_STUB_MARKER'){throw 'First forced request did not run DOS'}
  $limit=[DateTime]::UtcNow.AddSeconds(5)
  while(!(Test-Path "$runtime/tests/GENPROBE.BIN") -and [DateTime]::UtcNow -lt $limit){Start-Sleep -Milliseconds 100}
  Copy-Item "$runtime/tests/GENPROBE.BIN" "$root/guest.bin"
  $b=[IO.File]::ReadAllBytes("$root/guest.bin")
  if($b.Length -ne 54 -or $report -notmatch 'exit=0x00000000'){throw 'Ordinary WOW did not complete'}
  for($i=0;$i -lt 3;$i++) {
   $o=$i*18
   if([Text.Encoding]::ASCII.GetString($b,$o,4) -ne 'GEN1' -or
      [BitConverter]::ToUInt16($b,$o+4) -ne $i -or
      [BitConverter]::ToUInt16($b,$o+6) -ne 0){throw 'Ordinary WOW callback report failed'}
  }
 }
 'PASS '+$Case | Set-Content "$root/result.txt"
} finally {
 try {if($scope){Stop-IsolatedPackageScope $scope}}
 finally {
  foreach($n in $saved.Keys){[Environment]::SetEnvironmentVariable($n,$saved[$n])}
  if($runtime){Remove-PhysicalRuntimeStage $runtime}
 }
}
