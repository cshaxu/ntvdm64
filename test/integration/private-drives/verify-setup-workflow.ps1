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
foreach($name in 'HASH.EXE','PIF.EXE','INI.EXE','FATADD.SYS','FATADD.DLL','compat95.sys','KRNLEXEC.SYS','MOUSE.DRV','INSIGNIA.386','NTVDM64.386','rmmcmp95.386','ioscmp95.386','pdbcmp95.386'){
 Copy-Item "$repo/assets/release/$name" $patch
}
Copy-Item "$repo/tools/win95-setup/SETUP.CMD","$repo/tools/win95-setup/WIN.CMD","$repo/tools/common/DRVCFG.CMD" $patch
Copy-Item "$repo/tools/win95-setup/INSTALL.CMD" "$patch/INSTALL.CMD"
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
  if(args.Length==2 && args[0]=="--resolve-guest-path") {
   var start=new ProcessStartInfo(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"query.exe"));
   start.UseShellExecute=false;
   start.Arguments="--resolve-guest-path "+args[1];
   using(var process=Process.Start(start)){process.WaitForExit();return process.ExitCode;}
  }
  if(args.Length!=3 || args[0]!="--wait") return 64;
  File.Copy(Environment.GetEnvironmentVariable("SETUP_FIXTURE_INPUT"),
            Environment.GetEnvironmentVariable("SETUP_FIXTURE_LOG"),true);
  return 233;
 }
}
'@ | Set-Content "$out/shim.cs"
& "$env:SystemRoot/Microsoft.NET/Framework64/v4.0.30319/csc.exe" /nologo /target:exe "/out:$bin\run16.exe" "$out\shim.cs" > "$out/compile.log"
if($LASTEXITCODE){throw 'Fixture compile failed'}
Copy-Item "$repo/assets/release/run16.exe" "$bin/query.exe"
[IO.File]::WriteAllText("$stage/ntvdm64.ini","[Drives]"+[Environment]::NewLine+"F=$stage\source"+[Environment]::NewLine+"D=$drive"+[Environment]::NewLine,[Text.Encoding]::ASCII)
$saved=@{}
foreach($key in 'PATH','SETUP_FIXTURE_INPUT','SETUP_FIXTURE_LOG'){$saved[$key]=[Environment]::GetEnvironmentVariable($key)}
try {
 $env:PATH="$bin;$env:PATH"
 $env:SETUP_FIXTURE_INPUT="$out/input.log"
 $env:SETUP_FIXTURE_LOG="$drive/SETUPLOG.TXT"
 function Run([string]$name,[int]$expected){
  & $env:ComSpec /d /c "call `"$patch\SETUP.CMD`" F:\ --skip-scandisk" > "$out/$name.log" 2> "$out/$name.err"
  if($LASTEXITCODE -ne $expected){throw "$name returned $LASTEXITCODE, expected $expected"}
 }
 $log="[Setup]`r`nInstallDir=D:\WINDOWS,1,0`r`n[Started]`r`nFilePath=F:\`r`nFileCopy=Passed`r`nRootFilesRenamed=OK`r`nRestart=Passed`r`n"
 [IO.File]::WriteAllText($env:SETUP_FIXTURE_INPUT,$log)
 Run 'complete' 0
 if(([IO.File]::ReadAllText("$drive/WINDOWS/PATCH/ROOT.DOS")).Trim() -cne 'D:\WINDOWS'){throw 'Wrong target drive'}
 foreach($name in 'FATADD.SYS','FATADD.DLL','WIN.CMD'){
  if((Get-FileHash "$drive/WINDOWS/PATCH/$name").Hash -ne (Get-FileHash "$patch/$name").Hash){throw "Target payload mismatch: $name"}
 }
 Run 'unchanged-old-log' 3
 [IO.File]::WriteAllText($env:SETUP_FIXTURE_INPUT,$log.Replace('FileCopy=Passed','FileCopy=Failed'))
 Run 'incomplete-copy' 3
 [IO.File]::WriteAllText($env:SETUP_FIXTURE_INPUT,$log.Replace('Restart=Passed','Restart=Failed'))
 Run 'copy-without-restart' 3
 [IO.File]::WriteAllText($env:SETUP_FIXTURE_INPUT,$log.Replace('FilePath=F:\','FilePath=X:\'))
 Run 'wrong-source' 3
 [IO.File]::WriteAllText($env:SETUP_FIXTURE_INPUT,$log.Replace('InstallDir=D:\WINDOWS,1,0',"InstallDir=D:\WINDOWS,1,0`r`nInstallDir=D:\OTHER,1,0"))
 Run 'ambiguous-target' 3
 @{passed=$true;stage=$stage;scope='Script-only completion fixture with source F and target D; no guest installation'}|ConvertTo-Json|Set-Content "$out/result.json"
} finally {
 foreach($key in $saved.Keys){[Environment]::SetEnvironmentVariable($key,$saved[$key])}
}
