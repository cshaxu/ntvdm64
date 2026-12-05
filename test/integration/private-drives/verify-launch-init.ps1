param([Parameter(Mandatory)][string]$InstalledRoot,
      [Parameter(Mandatory)][string]$Output)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../../..").Path
if(Test-Path -LiteralPath $Output){throw 'Output must be new'}
$out=(New-Item -ItemType Directory -Path $Output).FullName
$source=(Resolve-Path -LiteralPath $InstalledRoot).Path
$stage=Join-Path 'O:\tmp' ('s8-'+[guid]::NewGuid().ToString('N').Substring(0,8))
if(Test-Path -LiteralPath $stage){throw 'Stage must be new'}
$drive=New-Item -ItemType Directory -Path "$stage/drivec"
$payload=New-Item -ItemType Directory -Path "$stage/payload"
$bin=New-Item -ItemType Directory -Path "$stage/bin"
$stage|Set-Content "$out/stage.txt"
Get-ChildItem -LiteralPath $source -Force|Copy-Item -Destination $drive.FullName -Recurse
foreach($name in 'PIF.EXE','INI.EXE','KRNLEXEC.SYS','MOUSE.DRV','INSIGNIA.386','NTVDM64.386','rmmcmp95.386','ioscmp95.386','pdbcmp95.386','lfncmp95.386','LFNCMP95.DLL'){
 Copy-Item "$repo/assets/release/$name" $payload.FullName
}
Copy-Item "$repo/assets/release/compat95.sys" $payload.FullName
Copy-Item "$repo/assets/release/FATADD.SYS","$repo/assets/release/FATADD.DLL" $payload.FullName
Copy-Item "$repo/tools/win95-setup/SETUP.CMD" "$payload/SETUP.CMD"
Copy-Item "$repo/tools/win95-setup/WIN.CMD","$repo/tools/common/drvcfg.cmd" $payload.FullName
# Restore the fresh-install mouse value in this copied, formerly patched input.
& "$payload/INI.EXE" "$drive/WINDOWS/SYSTEM.INI" "$out/system.ini" set boot mouse.drv mouse.drv
if($LASTEXITCODE){throw 'Cannot prepare original mouse binding'}
Move-Item "$out/system.ini" "$drive/WINDOWS/SYSTEM.INI" -Force
$original=@{}
foreach($file in 'WIN.COM','WININIT.EXE','SYSTEM/KRNL386.EXE','SYSTEM/VMM32.VXD'){
 $original[$file]=(Get-FileHash -LiteralPath "$drive/WINDOWS/$file").Hash
}
& $env:ComSpec /d /c "call `"$payload/SETUP.CMD`" --install `"$drive/WINDOWS`" `"$payload`" `"$payload\drvcfg.cmd`"" > "$out/install.log" 2> "$out/install.err"
foreach($file in 'FATADD.SYS','FATADD.DLL'){Copy-Item "$payload/$file" "$drive/WINDOWS/PATCH/$file" -Force}
if($LASTEXITCODE){throw "Launch preparation failed: $LASTEXITCODE"}
$patch="$drive/WINDOWS/PATCH"
if(([IO.File]::ReadAllText("$patch/ROOT.DOS")).Trim() -ine "$drive\WINDOWS"){throw 'Guest root metadata mismatch'}
[IO.File]::WriteAllText("$bin/run16.cmd","@echo off`r`necho %*`r`nexit /b 0`r`n")
[IO.File]::WriteAllText("$out/choices.txt","0`r`n0`r`n")
$oldPath=$env:PATH
try {
 $env:PATH="$bin;$oldPath"
 & $env:ComSpec /d /c "call `"$patch/WIN.CMD`" < `"$out/choices.txt`"" > "$out/profile.log" 2> "$out/profile.err"
 if($LASTEXITCODE){throw "Setup profile failed: $LASTEXITCODE"}
} finally {$env:PATH=$oldPath}
$config=[IO.File]::ReadAllText("$patch/CONFIG.NT")
$auto=[IO.File]::ReadAllText("$patch/AUTOEXEC.NT")
if(!$config.Contains("device=$drive\WINDOWS\PATCH\FATADD.SYS") -or $config -match '(?i)SETVER'){throw 'Wrong disk/version devices'}
if(!$auto.Contains("$drive\WINDOWS\WININIT.EXE")){throw 'Original initializer is not scheduled'}
foreach($file in $original.Keys){if((Get-FileHash -LiteralPath "$drive/WINDOWS/$file").Hash -ne $original[$file]){throw "Original changed: $file"}}
foreach($file in 'FATADD.SYS','FATADD.DLL','compat95.sys','lfncmp95.386','LFNCMP95.DLL'){
 if((Get-FileHash "$patch/$file").Hash -ne (Get-FileHash "$payload/$file").Hash){throw "Payload mismatch: $file"}
}
# A completed WININIT removes/renames its INI; normal launch must then omit it.
Move-Item -LiteralPath "$drive/WINDOWS/WININIT.INI" -Destination "$out/pending-wininit.ini"
try {
 $env:PATH="$bin;$oldPath"
 & $env:ComSpec /d /c "call `"$patch/WIN.CMD`" < `"$out/choices.txt`"" > "$out/ordinary.log" 2> "$out/ordinary.err"
 if($LASTEXITCODE){throw 'Ordinary profile failed'}
 if([IO.File]::ReadAllText("$patch/AUTOEXEC.NT") -match 'WININIT.EXE'){throw 'No pending work but initializer scheduled'}
} finally {$env:PATH=$oldPath}
@{passed=$true;stage=$stage;originals=$original;scope='Actual first-stage tree, package deployment and profile generation; run16 is a test shim, no guest execution'}|
 ConvertTo-Json -Depth 4|Set-Content "$out/result.json"
