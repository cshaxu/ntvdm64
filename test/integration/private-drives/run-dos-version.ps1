#requires -Version 7.0
param([Parameter(Mandatory)][string]$PackageRoot,
 [Parameter(Mandatory)][string]$Driver,
 [Parameter(Mandatory)][string]$OutputRoot)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../../..").Path
. "$repo/test/observation/isolated_package_cleanup.ps1"
$out=[IO.Path]::GetFullPath($OutputRoot)
if(!$out.StartsWith("$repo\build\",[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $out)){throw 'Fresh repository build output required'}
New-Item -ItemType Directory $out|Out-Null
$probe="$repo/build/.ninja/addon/compat95-tests/DOSVER.COM"
$execProbe="$repo/build/.ninja/addon/compat95-exec-test/DOSEXEC.COM"
$observer="$repo/build/.ninja/fixtures-x64/console-startup-observer.exe"
Assert-TestEnvironment $observer @('private-desktop') "$out/environment.txt"
$results=@()
$oldPath=$env:PATH;$oldDesktop=$env:MVDM_OBSERVER_PRIVATE_DESKTOP
try {
 foreach($mode in 'native','compat','duplicate'){
  foreach($name in 'CONTROL.COM','WIN.COM','VMM32.VXD','WININIT.EXE'){
   $case=Join-Path $out "$mode-$name"
   New-Item -ItemType Directory $case|Out-Null
   $stage=New-PhysicalRuntimeStage $PackageRoot -TestFiles @($probe,$execProbe)
   $scope=New-IsolatedPackageScope $stage
   $child=$null
   try {
    New-Item -ItemType Directory "$stage/drivec"|Out-Null
    [IO.File]::WriteAllText("$stage/ntvdm64.ini","[Drives]`r`nC=$stage\drivec`r`n",[Text.Encoding]::ASCII)
    Copy-Item $probe "$stage/tests/$name"
    if($mode -ne 'native'){
     Copy-Item $Driver "$stage/system32/compat95.sys"
     if($mode -eq 'duplicate'){
      Copy-Item "$repo/assets/release/SETVER.EXE" "$stage/system32/SETVER.EXE" -Force
      [IO.File]::AppendAllText("$stage/system32/CONFIG.NT","`r`ndevice=$stage\system32\SETVER.EXE`r`n",[Text.Encoding]::ASCII)
     }
     [IO.File]::AppendAllText("$stage/system32/CONFIG.NT","`r`ndevice=$stage\system32\compat95.sys /ROOT=$stage`r`n",[Text.Encoding]::ASCII)
    }
    Copy-Item "$stage/system32/CONFIG.NT" "$case/CONFIG.NT"
    Save-IsolatedPackageManifest $stage "$case/components.json"
    $env:PATH="$stage/system32;$env:SystemRoot/System32"
    $env:MVDM_OBSERVER_PRIVATE_DESKTOP='1'
    $arguments=@("$stage\system32\run16.exe",$stage,"$case/observer.txt",'--wait',"$stage/system32/FORCEDOS.EXE","$stage/tests/DOSEXEC.COM","$stage\tests\$name",'--observation-timeout-ms','30000')
    $child=Start-Process $observer -ArgumentList $arguments -WindowStyle Hidden -PassThru -RedirectStandardOutput "$case/observer.log" -RedirectStandardError "$case/observer.err"
    @{pid=$child.Id;arguments=$arguments}|ConvertTo-Json|Set-Content "$case/run.json"
    if(!$child.WaitForExit(40000)){throw 'Owned version observer deadline'}
    $child.WaitForExit()
    if((Get-Content "$case/observer.txt" -Raw) -notmatch '(?m)^result=exited'){throw "Version program did not return: $case"}
    Copy-Item "$stage/drivec/VERSION.BIN" "$case/VERSION.BIN"
    $b=[IO.File]::ReadAllBytes("$case/VERSION.BIN")
    if($b.Length -ne 34 -or [Text.Encoding]::ASCII.GetString($b,0,4) -ne 'VER1'){throw 'Invalid version record'}
    $words=@(for($i=4;$i -lt $b.Length;$i+=2){[BitConverter]::ToUInt16($b,$i)})
    $row=[ordered]@{mode=$mode;name=$name;ah30=$words[0..6];ax3306=$words[7..13];presence=$words[14]}
    $row|ConvertTo-Json -Depth 4|Set-Content "$case/result.json"
    $results+= [pscustomobject]$row
   } finally {
    if($child){if(!$child.HasExited){$child.Kill();$null=$child.WaitForExit(5000)};$child.Dispose()}
    Stop-IsolatedPackageScope $scope
    Remove-PhysicalRuntimeStage $stage
   }
  }
 }
 $results|ConvertTo-Json -Depth 5|Set-Content "$out/observations.json"
 foreach($r in $results){
  $baseline=$results|Where-Object {$_.mode -eq 'native' -and $_.name -eq $r.name}
  $selected=$r.mode -eq 'compat' -and $r.name -ne 'CONTROL.COM'
  if($r.ah30[0] -ne $(if($selected){7}else{$baseline.ah30[0]})){throw "AH30 version mismatch: $($r.mode)/$($r.name)"}
  foreach($i in 1..6){if($r.ah30[$i] -ne $baseline.ah30[$i]){throw "AH30 register/FLAGS mismatch index $i : $($r.mode)/$($r.name)"}}
  if($r.ax3306[1] -ne $(if($selected){7}else{$baseline.ax3306[1]})){throw "AX3306 version mismatch: $($r.mode)/$($r.name)"}
  if(($r.presence -eq 0) -ne ($r.mode -eq 'compat')){throw "Wrong provider presence: $($r.mode)"}
  foreach($i in 0,2,3,4,5,6){if($r.ax3306[$i] -ne $baseline.ax3306[$i]){throw "AX3306 register/FLAGS mismatch index $i : $($r.mode)/$($r.name)"}}
 }
 @{passed=$true;cases=$results.Count;probe=(Get-FileHash $probe).Hash;driver=(Get-FileHash $Driver).Hash}|ConvertTo-Json|Set-Content "$out/result.json"
 "PASS DOS version selection, native query registers/FLAGS and duplicate-provider rejection ($($results.Count) cases)"
} finally {$env:PATH=$oldPath;$env:MVDM_OBSERVER_PRIVATE_DESKTOP=$oldDesktop}
