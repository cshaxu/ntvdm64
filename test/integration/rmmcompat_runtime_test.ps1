param(
 [Parameter(Mandatory)][string]$InstallRoot,
 [Parameter(Mandatory)][string]$OutputRoot,
 [Parameter(Mandatory)][string]$PackageRoot
)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$install=(Resolve-Path $InstallRoot).Path.TrimEnd('\')
$base=[IO.Path]::GetFullPath($OutputRoot)
if(!$base.StartsWith("$repo\build\",[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $base)){throw 'Fresh build-owned output required'}
if(!(Test-Path "$install/.ntvdm64-guest-owner") -or (Split-Path $install) -ine 'O:\tmp'){throw 'Owned isolated guest required'}
New-Item -ItemType Directory $base|Out-Null
# Native preflight checks the same private desktop and installed audio path.
. "$repo/test/observation/isolated_package_cleanup.ps1"
Assert-TestEnvironment "$repo/build/.ninja/fixtures-x64/console-startup-observer.exe" @('private-desktop','wave-output') "$base/environment.txt"
Copy-Item "$repo/assets/release/rmmcmp95.386" "$install/PATCH/rmmcmp95.386" -Force
Copy-Item "$repo/tools/win95-launch/WIN.CMD" "$install/PATCH/WIN.CMD" -Force
Copy-Item "$repo/tools/common/drvcfg.cmd" "$install/PATCH/DRVCFG.CMD" -Force
Copy-Item "$repo/assets/release/INI.EXE" "$install/PATCH/INI.EXE" -Force
& cmd.exe /d /c "`"$install\PATCH\WIN.CMD`" --install"
if($LASTEXITCODE){throw 'Driver entry installation failed'}
& nasm -f bin '-DW31_EDITOR_ACTIONS="test/integration/rmmcompat-witness.inc"' ('-DRMM_WITNESS_PATH="'+$install+'\PATCH\RMM.BIN"') test/observation/win31_startup_contract.asm -o "$base/W31RMM-final.EXE"
if($LASTEXITCODE){throw 'witness build'}
New-Item -ItemType Directory "$base/runtime-selector" | Out-Null
[IO.File]::WriteAllText("$base/runtime-selector/run16.cmd","@echo off`r`nexit /b 0`r`n")
$original=(Get-FileHash "$install/SYSTEM/IOSUBSYS/RMM.PDR").Hash
if($original -ne '209F29406247807C4193BFC443661A003B69F9391C11BB0B4E4F8A60AEFBE2B0'){throw 'RMM identity'}
foreach($row in @(@(0,0),@(0,1),@(1,0),@(1,1))) {
 $dos,$multi=$row
 $output="$base/final-d${dos}-m${multi}"
 $oldPath=$env:PATH
 try {
  $env:PATH="$base/runtime-selector;$oldPath"
  [IO.File]::WriteAllText("$base/selection.txt","$dos`r`n$([int](!$multi))`r`n")
  & cmd.exe /d /c "`"$install\PATCH\WIN.CMD`" < `"$base/selection.txt`""
  if($LASTEXITCODE){throw 'selection failed'}
 } finally {$env:PATH=$oldPath}
 if(Test-Path "$install/PATCH/RMM.BIN"){Remove-Item -LiteralPath "$install/PATCH/RMM.BIN"}
 & "$repo/test/integration/win31_runtime_matrix_test.ps1" -Windows95 -Win95ExitBoundary -PreparedProfile -PackageRoot $PackageRoot -InstallRoot $install -Observer "$repo/build/.ninja/fixtures-x64/console-startup-observer.exe" -OutputRoot $output -Cases "386-dosonly$dos" -TimeoutMs 90000 -WindowsProbeImage "$base/W31RMM-final.EXE"
 $diag=[IO.File]::ReadAllBytes("$install/PATCH/RMM.BIN")
 if($diag.Length -ne 8 -or [BitConverter]::ToUInt16($diag,0) -ne 0x4d52 -or [BitConverter]::ToUInt16($diag,2) -ne 1 -or [BitConverter]::ToUInt16($diag,4) -ne 1){throw 'RMM queries not witnessed'}
 if((Get-FileHash "$install/SYSTEM/IOSUBSYS/RMM.PDR").Hash -ne $original){throw 'RMM changed'}
 Copy-Item "$install/PATCH/RMM.BIN" "$output/RMM.BIN"
 Copy-Item "$install/SYSTEM.INI" "$output/selected-system.ini"
 [ordered]@{rmmSha256=$original;adapterSha256=(Get-FileHash "$install/PATCH/rmmcmp95.386").Hash;ddt=1;list=1;dosonly=$dos;multitask=$multi}|ConvertTo-Json|Set-Content "$output/rmm-receipt.json"
}
