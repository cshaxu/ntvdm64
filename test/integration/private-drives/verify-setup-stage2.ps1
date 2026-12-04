param([Parameter(Mandatory)][string]$CaseRoot,
      [ValidateSet('DESKRDY.BIN','DESKREAD.BIN')][string]$ReadyFile='DESKRDY.BIN')
$ErrorActionPreference='Stop'
$case=(Resolve-Path -LiteralPath $CaseRoot).Path
$drive=Join-Path $case 'retained-drivec'
$run=Get-Content -LiteralPath "$case/run.json" -Raw | ConvertFrom-Json
$cleanup=Get-Content -LiteralPath "$case/cleanup.json" -Raw | ConvertFrom-Json
if(!$cleanup.scopeStopped -or !$cleanup.stageRemoved){throw 'Requires a stopped, retained case'}
function Hash([string]$path){(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash}
function Require([bool]$condition,[string]$message){if(!$condition){throw $message}}
$init=$null
if(!$run.packageProfile){
$init=[IO.File]::ReadAllBytes("$drive/INITRET.BIN")
Require ($init.Length -eq 18) 'Invalid initializer receipt length'
Require ([Text.Encoding]::ASCII.GetString($init,0,4) -ceq 'INI1') 'Invalid initializer receipt signature'
Require ([BitConverter]::ToUInt16($init,10) -eq 0) 'Initializer child failed'
Require ([BitConverter]::ToUInt16($init,4) -eq [BitConverter]::ToUInt16($init,12)) 'DOS version was not restored'
Require ([BitConverter]::ToUInt32($init,6) -eq [BitConverter]::ToUInt32($init,14)) 'INT21 vector was not restored'
}
$log=[Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes("$drive/SETUPLOG.TXT"))
Require ($log -match '(?m)^FileCopy=Passed\r?$') 'Original file copy did not pass'
Require ($log -match '(?s)\[DMFirstTimeSetup\].*?Sending DIF_FIRSTTIMESETUP.*?\r?\nCOMPLETE\r?\n') 'Original second-stage setup completion is missing'
Require (Test-Path -LiteralPath "$drive/DESKBOOT.BIN") 'Win16 witness did not initialize'
$ready=[IO.File]::ReadAllBytes("$drive/$ReadyFile")
Require ($ready.Length -eq 10) 'Invalid desktop witness length'
Require ([Text.Encoding]::ASCII.GetString($ready,0,4) -ceq 'W31C') 'Invalid desktop witness signature'
Require ([BitConverter]::ToUInt16($ready,8) -ne 0) 'Win16 USER desktop handle is missing'
if(!$run.relaunch){
 Require (!(Test-Path -LiteralPath "$drive/WINDOWS/WININIT.INI")) 'WININIT work remains pending'
 Require ((Hash "$case/before-WININIT.INI") -eq (Hash "$drive/WINDOWS/WININIT.BAK")) 'WININIT INI/BAK identity mismatch'
 Require ((Hash "$case/before-KOMMCTRL.DLL") -eq (Hash "$drive/WINDOWS/SYSTEM/COMMCTRL.DLL")) 'COMMCTRL rename identity mismatch'
 Require ((Hash "$case/before-VMM32.VXD") -ne (Hash "$drive/WINDOWS/SYSTEM/VMM32.VXD")) 'VMM32 was not combined'
}
$files=@('DESKBOOT.BIN',$ReadyFile,'SETUPLOG.TXT',
 'WINDOWS/WININIT.BAK','WINDOWS/SYSTEM/COMMCTRL.DLL','WINDOWS/SYSTEM/VMM32.VXD')
if(!$run.packageProfile){$files+='INITRET.BIN'}
$identities=@($files | ForEach-Object {@{path=$_;sha256=(Hash "$drive/$_");bytes=(Get-Item -LiteralPath "$drive/$_" -Force).Length}})
@{passed=$true;relaunch=[bool]$run.relaunch;case=$case;readyFile=$ReadyFile;
 packageProfile=[bool]$run.packageProfile;initReceipt=$(if($init){[BitConverter]::ToString($init)}else{$null});desktopReceipt=[BitConverter]::ToString($ready);
 files=$identities;scope='Original setup completion plus fresh Win16 USER desktop witness; requires separate visible shell observation; excludes BIOS boot and normal guest exit'} |
 ConvertTo-Json -Depth 5 | Set-Content -LiteralPath "$case/verified-stage2.json" -Encoding utf8
