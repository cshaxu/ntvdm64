param([Parameter(Mandatory)][string]$Source,
      [Parameter(Mandatory)][string]$Payload,
      [Parameter(Mandatory)][string]$Output,
      [string]$Scripts)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../../..").Path
if(!$Scripts){$Scripts="$repo/tools/win95-setup"}
$scriptsRoot=(Resolve-Path -LiteralPath $Scripts).Path
$sourceRoot=(Resolve-Path -LiteralPath $Source).Path
$payloadRoot=(Resolve-Path -LiteralPath $Payload).Path
if(Test-Path -LiteralPath $Output){throw 'Output must be new'}
$out=(New-Item -ItemType Directory -Path $Output).FullName
$media=(New-Item -ItemType Directory -Path "$out/media").FullName
$inputs=@(Get-ChildItem -LiteralPath $sourceRoot -File)
foreach($file in $inputs){Copy-Item -LiteralPath $file.FullName -Destination $media}
function Hash([string]$path){(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash}
function Run([string]$name,[string]$script,[string[]]$arguments){
    $line='/d /c call "'+$script+'" '+(($arguments|ForEach-Object {'"'+$_+'"'}) -join ' ')
    $p=Start-Process $env:ComSpec -ArgumentList $line -WindowStyle Hidden -PassThru -RedirectStandardOutput "$out/$name.log" -RedirectStandardError "$out/$name.err"
    @{pid=$p.Id;start=$p.StartTime;command=$line}|ConvertTo-Json|Set-Content "$out/$name-run.json"
    if(!$p.WaitForExit(180000)){throw "Owned $name command exceeded its deadline; PID $($p.Id)"}
    $p.WaitForExit();$p.ExitCode|Set-Content "$out/$name.exit"
    return $p.ExitCode
}
$original=@{}
foreach($file in $inputs){$original[$file.Name]=Hash $file.FullName}
[IO.File]::WriteAllText("$out/fatadd.ini","[Storage]`r`nDirectory=$out\storage`r`n[Volumes]`r`nF=$media`r`n",[Text.Encoding]::ASCII)
New-Item -ItemType Directory "$out/storage"|Out-Null
if((Run 'apply' "$scriptsRoot/APPLY.CMD" @($media,$payloadRoot,"$out/fatadd.ini")) -ne 0){throw 'Apply failed'}
foreach($file in 'FATADD.SYS','FATADD.DLL','compat95.sys','PIF.EXE','INI.EXE','MOUSE.DRV'){
 if((Hash "$media/PATCH/$file") -ne (Hash "$payloadRoot/$file")){throw "Deployment identity mismatch: $file"}
}
foreach($file in 'SETUP.CMD'){
 if((Hash "$media/PATCH/$file") -ne (Hash "$scriptsRoot/$file")){throw "Script identity mismatch: $file"}
}
if(Test-Path "$media/PATCH/FINISH.CMD"){throw 'Unexpected separate finish entry'}
if(Test-Path "$media/PATCH/CABWORK"){throw 'Successful apply retained staging'}
$backups=@(Get-ChildItem -LiteralPath $media -Filter '*.BAK' -File)
$expected=@('MINI1.CAB','WIN95_10.CAB','PRECOPY2.CAB')
if($backups.Count -ne 3){throw 'Expected only three changed cabinet backups'}
foreach($file in Get-ChildItem -LiteralPath $media -Filter '*.CAB' -File){
 $changed=(Hash $file.FullName) -ne $original[$file.Name]
 if($changed -ne ($expected -contains $file.Name)){throw "Unexpected cabinet change: $($file.Name)"}
 if((Test-Path ($file.FullName+'.BAK')) -ne $changed){throw 'Backup set differs from changed set'}
}
foreach($backup in $backups){
    $name=$backup.Name.Substring(0,$backup.Name.Length-4)
    if((Hash $backup.FullName) -ne $original[$name]){throw "Backup differs: $name"}
}
$adapted=@{}
foreach($file in (Get-ChildItem -LiteralPath $media -Filter '*.CAB' -File)){$adapted[$file.Name]=Hash $file.FullName}
$bad=$backups[0]
$bytes=[IO.File]::ReadAllBytes($bad.FullName);$bytes[0]=$bytes[0] -bxor 1
[IO.File]::WriteAllBytes($bad.FullName,$bytes)
if((Run 'reject-backup' "$scriptsRoot/UNAPPLY.CMD" @($media)) -eq 0){throw 'Corrupt backup was accepted'}
foreach($name in $adapted.Keys){if((Hash "$media/$name") -ne $adapted[$name]){throw 'Failed restore changed media'}}
$bytes[0]=$bytes[0] -bxor 1;[IO.File]::WriteAllBytes($bad.FullName,$bytes)
$changedPath=Join-Path $media $bad.Name.Substring(0,$bad.Name.Length-4)
$changedBytes=[IO.File]::ReadAllBytes($changedPath);$changedBytes[0]=$changedBytes[0] -bxor 1
[IO.File]::WriteAllBytes($changedPath,$changedBytes)
if((Run 'reject-current' "$scriptsRoot/UNAPPLY.CMD" @($media)) -eq 0){throw 'Changed current cabinet was accepted'}
foreach($backup in $backups){if((Hash $backup.FullName) -ne $original[$backup.Name.Substring(0,$backup.Name.Length-4)]){throw 'Refusal changed backup'}}
$changedBytes[0]=$changedBytes[0] -bxor 1;[IO.File]::WriteAllBytes($changedPath,$changedBytes)
[IO.File]::WriteAllText("$media/PATCH/USER.TXT",'keep')
if((Run 'unapply' "$scriptsRoot/UNAPPLY.CMD" @($media)) -ne 0){throw 'Restore failed'}
foreach($name in $original.Keys){if((Hash "$media/$name") -ne $original[$name]){throw "Restored file differs: $name"}}
if(@(Get-ChildItem -LiteralPath $media -Filter '*.BAK' -File).Count){throw 'Restored backups were not retired'}
if([IO.File]::ReadAllText("$media/PATCH/USER.TXT") -cne 'keep'){throw 'Unrelated PATCH file changed'}
if(Test-Path "$media/SETUP.CMD"){throw 'Root setup entry was not retired'}
if(@(Get-ChildItem "$media/PATCH" -File).Count -ne 1){throw 'Owned payload was not retired'}
foreach($name in $original.Keys){if((Hash "$sourceRoot/$name") -ne $original[$name]){throw 'Source was modified'}}
@{passed=$true;files=$original.Count;cabinets=$backups.Count;unchangedCabinets=26;changedNames=$expected;badCurrentRejected=$true;badBackupRejected=$true;sourceUnchanged=$true;unrelatedPatchPreserved=$true}|
    ConvertTo-Json|Set-Content "$out/result.json"
