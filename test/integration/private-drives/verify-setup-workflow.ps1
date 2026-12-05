param([Parameter(Mandatory)][string]$InstalledRoot,
      [Parameter(Mandatory)][string]$Output)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../../..").Path
if(Test-Path $Output){throw 'Output must be new'}
$out=(New-Item -ItemType Directory $Output).FullName
$stage=Join-Path 'O:\tmp' ('s8-'+[guid]::NewGuid().ToString('N').Substring(0,8))
$patch=(New-Item -ItemType Directory "$stage/source/PATCH" -Force).FullName
$drive=(New-Item -ItemType Directory "$stage/target").FullName
$bin=(New-Item -ItemType Directory "$stage/bin").FullName
$stage|Set-Content "$out/stage.txt"
Copy-Item -LiteralPath "$InstalledRoot/WINDOWS" -Destination $drive -Recurse
foreach($name in 'HASH.EXE','PIF.EXE','INI.EXE','FATADD.SYS','FATADD.DLL','compat95.sys','KRNLEXEC.SYS','MOUSE.DRV','INSIGNIA.386','NTVDM64.386','rmmcmp95.386','ioscmp95.386','pdbcmp95.386','lfncmp95.386','LFNCMP95.DLL'){
 Copy-Item "$repo/assets/release/$name" $patch
}
Copy-Item "$repo/tools/win95-setup/SETUP.CMD","$repo/tools/win95-setup/WIN.CMD","$repo/tools/common/DRVCFG.CMD" $patch
# The retained first-stage input may already have a C: PATCH mouse binding.
# This fixture models a fresh D: installation, with the original system driver.
& "$patch/INI.EXE" "$drive/WINDOWS/SYSTEM.INI" "$out/system.ini" set boot mouse.drv mouse.drv
if($LASTEXITCODE){throw 'Cannot prepare original mouse binding in fixture'}
Move-Item "$out/system.ini" "$drive/WINDOWS/SYSTEM.INI" -Force
foreach($file in "$stage/source/SETUP.EXE","$bin/FORCEDOS.EXE"){
 [IO.File]::WriteAllText($file,'presence-only fixture; never executed')
}
# This shim tests the CMD completion boundary, not guest installation.
@'
using System;
using System.IO;
using System.Diagnostics;
class SetupFixture {
 static int Main(string[] args) {
  if(args.Length!=3 || args[0]!="--wait") return 64;
  return 233;
 }
}
'@ | Set-Content "$out/shim.cs"
& "$env:SystemRoot/Microsoft.NET/Framework64/v4.0.30319/csc.exe" /nologo /target:exe "/out:$bin\run16.exe" "$out\shim.cs" > "$out/compile.log"
if($LASTEXITCODE){throw 'Fixture compile failed'}
# The target is a host directory, deliberately not a native drive root.
# Guest C/D mappings and InstallDir log strings cannot select or redirect it.
$target="$drive\WINDOWS"
$oldPath=$env:PATH
try {
 $env:PATH="$bin;$env:PATH"
 function Run([string]$name,[string]$answer,[int]$expected){
  [IO.File]::WriteAllText("$out/$name.input.txt",$answer+"`r`n",[Text.Encoding]::ASCII)
  & $env:ComSpec /d /c "call `"$patch\SETUP.CMD`" --skip-scandisk < `"$out\$name.input.txt`"" > "$out/$name.log" 2> "$out/$name.err"
  if($LASTEXITCODE -ne $expected){throw "$name returned $LASTEXITCODE, expected $expected"}
 }
 Run 'empty-target' '' 3
 Run 'missing-target' "$stage\missing\WINDOWS" 3
 if(Test-Path "$stage/missing"){throw 'Invalid target was created'}
 $init=[IO.File]::ReadAllBytes("$target/WININIT.INI")
 Remove-Item -LiteralPath "$target/WININIT.INI"
 Run 'incomplete-target' $target 3
 [IO.File]::WriteAllBytes("$target/WININIT.INI",$init)
 # This misleading guest log must have no influence on the chosen host target.
 [IO.File]::WriteAllText("$stage/target/SETUPLOG.TXT","InstallDir=D:\WINDOWS,1,0`r`nFileCopy=Passed`r`n")
 Run 'complete-host-target' $target 0
 if(([IO.File]::ReadAllText("$target/PATCH/ROOT.DOS")).Trim() -ine $target){throw 'Wrong host target'}
 foreach($name in 'FATADD.SYS','FATADD.DLL','WIN.CMD','compat95.sys','lfncmp95.386','LFNCMP95.DLL'){
  if((Get-FileHash "$target/PATCH/$name").Hash -ne (Get-FileHash "$patch/$name").Hash){throw "Target payload mismatch: $name"}
 }
 if(!(Select-String -LiteralPath "$out/complete-host-target.log" -SimpleMatch 'directory on the host')){throw 'Missing explicit host prompt'}
 if(Test-Path "$patch/TEMP/setup-before-C.txt"){throw 'Obsolete automatic drive scan ran'}
 @{passed=$true;stage=$stage;scope='Actual CMD/PIF/INI configuration with mocked original launcher return233 and explicit host-directory input; no guest installation';cases=@('empty-target','missing-target','incomplete-target','complete-host-target')}|ConvertTo-Json|Set-Content "$out/result.json"
} finally {
 $env:PATH=$oldPath
}
