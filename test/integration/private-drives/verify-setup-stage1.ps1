param([Parameter(Mandatory)][string]$CaseRoot,
      [Parameter(Mandatory)][string]$Prepared,
      [Parameter(Mandatory)][string]$Mouse,
      [switch]$RequirePreparedTarget,
      [string]$Command="$PSScriptRoot/../../../assets/release/COMMAND.COM")
$ErrorActionPreference='Stop'
$case=(Resolve-Path -LiteralPath $CaseRoot).Path
$source=(Resolve-Path -LiteralPath $Prepared).Path
$mousePath=(Resolve-Path -LiteralPath $Mouse).Path
$stage=(Get-Content -LiteralPath "$case/stage.txt" -Raw).Trim()
if(Test-Path -LiteralPath $stage){throw 'Requires a stopped case with removed runtime stage'}
$drive=Join-Path $case 'retained-drivec'
$log=[Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes("$drive/SETUPLOG.TXT"))
foreach($marker in 'FileCopy=Passed','Detection=Passed','RootFilesRenamed=OK'){
 if($log -notmatch ('(?m)^'+[regex]::Escape($marker)+'\r?$')){throw "Missing original Setup marker: $marker"}
}
function Hash([string]$path){(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash}
$checks=@(
 @('WINDOWS/WININIT.EXE',"$source/main/files/wininit.exe"),
 @('WINDOWS/SYSTEM/KRNL386.EXE',"$source/main/files/krnl386.exe"),
 @('WINDOWS/SYSTEM/MOUSE.DRV',$mousePath),
 @('COMMAND.COM',$Command),
 @('WINDOWS/COMMAND.COM',$Command))
foreach($pair in $checks){
 if((Hash "$drive/$($pair[0])") -ne (Hash $pair[1])){throw "Installed/source identity mismatch: $($pair[0])"}
}
if($RequirePreparedTarget){
 if($log -notmatch '(?m)^Restart=Passed\r?$'){throw 'Original Setup did not complete restart preparation'}
 $observer=Get-Content "$case/observer.txt" -Raw
 if($observer -notmatch '(?m)^result=exited\r?$' -or $observer -notmatch '(?m)^exit=0x00000000\r?$'){throw 'Source SETUP.CMD did not complete successfully'}
 $expectedRoot='C:\WINDOWS'
 if(Test-Path "$case/setup-host-drive.txt"){$expectedRoot=(Get-Content "$case/setup-host-drive.txt" -Raw).Trim()+'\WINDOWS'}
 if(([IO.File]::ReadAllText("$drive/WINDOWS/PATCH/ROOT.DOS")).Trim() -cne $expectedRoot){throw 'Target guest root mismatch'}
 foreach($name in 'WIN.CMD','DRVCFG.CMD','PIF.EXE','INI.EXE','MOUSE.DRV','KRNLEXEC.SYS','compat95.sys','lfncmp95.386','LFNCMP95.DLL','INSIGNIA.386','NTVDM64.386','rmmcmp95.386','ioscmp95.386','pdbcmp95.386','FATADD.SYS','FATADD.DLL'){
  if((Hash "$drive/WINDOWS/PATCH/$name") -ne (Hash "$drive/SETUPIN/PATCH/$name")){throw "Automatic deployment mismatch: $name"}
 }
 if(Test-Path "$drive/SETUPIN/PATCH/FINISH.CMD"){throw 'Unexpected separate FINISH entry'}
}
$identities=@('IO.SYS','MSDOS.SYS','COMMAND.COM','WINDOWS/WIN.COM','WINDOWS/WININIT.INI',
 'WINDOWS/WININIT.EXE','WINDOWS/SYSTEM/KRNL386.EXE','WINDOWS/SYSTEM/MOUSE.DRV',
 'WINDOWS/SYSTEM/VMM32.VXD','WINDOWS/SYSTEM/KOMMCTRL.DLL')|ForEach-Object {
 $path=Join-Path $drive $_
 @{path=$_;bytes=(Get-Item -LiteralPath $path -Force).Length;sha256=(Hash $path)}
}
@{passed=$true;case=$case;automaticTargetDeployment=[bool]$RequirePreparedTarget;identities=@($identities);windowsFiles=@(Get-ChildItem "$drive/WINDOWS" -File -Recurse -Force).Count;
 scope='Original file-copy and detection completion; required installed files, original initializer/kernel and replacement mouse identities; not second-stage or normal guest exit'}|
 ConvertTo-Json -Depth 5|Set-Content "$case/verified-stage1.json" -Encoding utf8
