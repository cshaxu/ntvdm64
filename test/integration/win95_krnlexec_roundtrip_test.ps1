param([Parameter(Mandatory)][string]$InstallRoot,[Parameter(Mandatory)][string]$PackageRoot,[Parameter(Mandatory)][string]$RuntimeRoot,[Parameter(Mandatory)][string]$Observer,[Parameter(Mandatory)][string]$OutputRoot)
$ErrorActionPreference='Stop'
$root=(Resolve-Path $InstallRoot).Path
if(!$root.StartsWith('O:\tmp\',[StringComparison]::OrdinalIgnoreCase) -or !(Test-Path "$root/.ntvdm64-guest-owner")){throw 'Owned isolated installation required'}
if(Test-Path $OutputRoot){throw 'Fresh evidence directory required'}
New-Item -ItemType Directory $OutputRoot|Out-Null
$out=(Resolve-Path $OutputRoot).Path
$before=@{}
$names=@('WIN.COM','SYSTEM/VMM32.VXD','SYSTEM/KRNL386.EXE','SYSTEM/MOUSE.DRV','SYSTEM/IOSUBSYS/RMM.PDR')
foreach($name in $names){$before[$name]=(Get-FileHash "$root/$name").Hash}
if(Get-ChildItem $root -Recurse -File -Filter '*.BAK'){throw 'Fixture contains backups'}
$oldPath=$env:PATH;$oldDesktop=$env:MVDM_OBSERVER_PRIVATE_DESKTOP
try {
 $env:PATH="$RuntimeRoot/system32;$env:SystemRoot/system32"
 $env:MVDM_OBSERVER_PRIVATE_DESKTOP='1'
 [IO.File]::WriteAllText("$out/input.txt","$root`r`n")
 foreach($step in 'APPLY','REAPPLY','UNAPPLY','FINALAPPLY') {
  $action=if($step -eq 'UNAPPLY'){'UNAPPLY'}else{'APPLY'}
  [IO.File]::WriteAllText("$out/$step.cmd","@echo off`r`ncall `"$PackageRoot\tools\win95-launch\$action.CMD`" < `"$out\input.txt`"`r`nexit /b %errorlevel%`r`n")
  & $Observer $env:COMSPEC $RuntimeRoot "$out/$step.txt" /d /c "$out/$step.cmd" --observation-timeout-ms 60000
  if($LASTEXITCODE -or [IO.File]::ReadAllText("$out/$step.txt") -notmatch 'exit=0x00000000'){throw "$step failed"}
  foreach($name in $names){if((Get-FileHash "$root/$name").Hash -ne $before[$name]){throw "$step modified $name"}}
  if(Get-ChildItem $root -Recurse -File -Filter '*.BAK'){throw "$step created backups"}
  $vmm=(Get-FileHash "$root/SYSTEM/VMM32.VXD").Hash
  if($step -eq 'APPLY'){$originalVmm=$vmm}else{if($vmm -ne $originalVmm){throw "$step changed untouched VMM32"}}
  $ini=[IO.File]::ReadAllText("$root/SYSTEM.INI")
  if($step -eq 'UNAPPLY') {
   if($ini -notmatch '(?im)^mouse.drv=MOUSE.DRV\s*$' -or $ini -match '(?im)^device=.*pdbcmp95\.386'){throw 'Incomplete unapply'}
   if(Test-Path "$root/PATCH/PDBCMP95.386"){throw 'Driver remains'}
  } else {
   foreach($name in 'PDBCMP95.386','KRNLEXEC.SYS','rmmcmp95.386','ioscmp95.386','ioscmp95.sys','MOUSE.DRV') {
    if((Get-FileHash "$root/PATCH/$name").Hash -ne (Get-FileHash "$PackageRoot/assets/release/$name").Hash){throw "Wrong $name"}
   }
   if($ini -notmatch '(?im)^device=.*pdbcmp95\.386' -or $ini -notmatch '(?im)^mouse.drv=.*PATCH\\MOUSE.DRV'){throw 'External bindings missing'}
  }
 }
 @{result='pass';vmm32=$originalVmm;preserved=$before;backupFiles=0;steps=@('APPLY','REAPPLY','UNAPPLY','FINALAPPLY')}|ConvertTo-Json -Depth 4|Set-Content "$out/result.json"
 'PASS real SETVER CLI; repeated APPLY; UNAPPLY; original files preserved; no backups'
} finally {$env:PATH=$oldPath;$env:MVDM_OBSERVER_PRIVATE_DESKTOP=$oldDesktop}
exit 0
