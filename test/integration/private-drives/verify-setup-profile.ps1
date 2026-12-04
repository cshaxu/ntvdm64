param([Parameter(Mandatory)][string]$Output)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../../..").Path
if(Test-Path -LiteralPath $Output){throw 'Output must be new'}
$out=(New-Item -ItemType Directory $Output).FullName
$stage=Join-Path 'O:\tmp' ('s8-'+[guid]::NewGuid().ToString('N').Substring(0,8))
if(Test-Path -LiteralPath $stage){throw 'Stage must be new'}
$patch=New-Item -ItemType Directory "$stage/media/PATCH"
$bin=New-Item -ItemType Directory "$stage/bin"
$stage|Set-Content "$out/stage.txt"
Copy-Item "$repo/tools/win95-setup/SETUP.CMD" $patch.FullName
foreach($file in 'INI.EXE','PIF.EXE','HASH.EXE'){Copy-Item "$repo/assets/release/$file" $patch.FullName}
foreach($file in 'FATADD.SYS','FATADD.DLL'){Copy-Item "$repo/assets/release/$file" $patch.FullName}
# Presence-only placeholders: prepare-only must never execute any of them.
foreach($file in @("$stage/media/SETUP.EXE","$bin/FORCEDOS.EXE","$patch/WIN.CMD","$patch/DRVCFG.CMD")){
 [IO.File]::WriteAllText($file,'not executable')
}
# Presence-only launcher; prepare-only must not launch a guest.
[IO.File]::WriteAllText("$bin/run16.exe",'must never execute')
$oldPath=$env:PATH
try {
 $env:PATH="$bin;$oldPath"
 foreach($option in @('','--skip-scandisk')){
  $label=if($option){'skip-scan'}else{'ordinary'}
  & $env:ComSpec /d /c "call `"$patch/SETUP.CMD`" $option --prepare-only" > "$out/$label.log" 2> "$out/$label.err"
  if($LASTEXITCODE){throw "Profile preparation failed: $label/$LASTEXITCODE"}
  & "$patch/PIF.EXE" show "$patch/TEMP/SETUP.PIF" > "$out/$label.pif.txt"
  if($LASTEXITCODE){throw 'Invalid generated PIF'}
  $pif=Get-Content "$out/$label.pif.txt" -Raw
  if($pif.Contains('FORCEDOS.EXE') -or !$pif.Contains("$stage\media\SETUP.EXE")){throw 'Wrong original setup entry'}
  if(($pif -match ' /IS') -ne [bool]$option -or $pif -match ' /IW'){throw 'Unexpected skipped setup checks'}
  $config=Get-Content "$patch/TEMP/CONFIG.NT" -Raw
  if(!$config.Contains("device=$stage\media\PATCH\FATADD.SYS")){throw 'Disk addon guest path mismatch'}
  if(Test-Path "$patch/TEMP/SETUPCFG"){throw 'Configuration stage not removed'}
  foreach($name in 'CONFIG.NT','AUTOEXEC.NT','SETUP.PIF','INSTALL.CMD','DATA'){
   if(Test-Path "$patch/$name"){throw "Unexpected root-level Setup output: $name"}
  }
 }
 $before=(Get-FileHash "$patch/TEMP/SETUP.PIF").Hash
 & $env:ComSpec /d /c "call `"$patch/SETUP.CMD`" --invalid-option --prepare-only" > "$out/wrong-source.log" 2> "$out/wrong-source.err"
 if($LASTEXITCODE -ne 64 -or (Get-FileHash "$patch/TEMP/SETUP.PIF").Hash -ne $before){throw 'Wrong source was not rejected before mutation'}
}finally{$env:PATH=$oldPath}
@{passed=$true;stage=$stage;scope='Real PIF generation using automatic host media path; explicit scan option and invalid-option refusal; no guest execution'}|
 ConvertTo-Json|Set-Content "$out/result.json"
