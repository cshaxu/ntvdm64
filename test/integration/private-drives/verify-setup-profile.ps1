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
foreach($file in @("$stage/media/SETUP.EXE","$bin/FORCEDOS.EXE","$patch/INSTALL.CMD","$patch/WIN.CMD","$patch/DRVCFG.CMD")){
 [IO.File]::WriteAllText($file,'not executable')
}
# Query-only production launcher; prepare-only must not launch a guest.
Copy-Item "$repo/assets/release/run16.exe" "$bin/run16.exe"
[IO.File]::WriteAllText("$stage/ntvdm64.ini","[Drives]"+[Environment]::NewLine+"F=$stage"+[Environment]::NewLine,[Text.Encoding]::ASCII)
$oldPath=$env:PATH
try {
 $env:PATH="$bin;$oldPath"
 foreach($option in @('','--skip-scandisk')){
  $label=if($option){'skip-scan'}else{'ordinary'}
  & $env:ComSpec /d /c "call `"$patch/SETUP.CMD`" F:\media `"$option`" --prepare-only" > "$out/$label.log" 2> "$out/$label.err"
  if($LASTEXITCODE){throw "Profile preparation failed: $label/$LASTEXITCODE"}
  & "$patch/PIF.EXE" show "$patch/SETUP.PIF" > "$out/$label.pif.txt"
  if($LASTEXITCODE){throw 'Invalid generated PIF'}
  $pif=Get-Content "$out/$label.pif.txt" -Raw
  if($pif.Contains('FORCEDOS.EXE') -or !$pif.Contains('F:\media\SETUP.EXE')){throw 'Wrong original setup entry'}
  if(($pif -match ' /IS') -ne [bool]$option -or $pif -match ' /IW'){throw 'Unexpected skipped setup checks'}
  $config=Get-Content "$patch/CONFIG.NT" -Raw
  if(!$config.Contains('device=F:\media\PATCH\FATADD.SYS')){throw 'Disk addon guest path mismatch'}
  if(Test-Path "$patch/SETUPCFG"){throw 'Configuration stage not removed'}
 }
 $before=(Get-FileHash "$patch/SETUP.PIF").Hash
 & $env:ComSpec /d /c "call `"$patch/SETUP.CMD`" F:\wrong `"`" --prepare-only" > "$out/wrong-source.log" 2> "$out/wrong-source.err"
 if($LASTEXITCODE -ne 2 -or (Get-FileHash "$patch/SETUP.PIF").Hash -ne $before){throw 'Wrong source was not rejected before mutation'}
}finally{$env:PATH=$oldPath}
@{passed=$true;stage=$stage;scope='Real PIF generation on guest F; explicit scan option and mismatched-source refusal; no guest execution'}|
 ConvertTo-Json|Set-Content "$out/result.json"
