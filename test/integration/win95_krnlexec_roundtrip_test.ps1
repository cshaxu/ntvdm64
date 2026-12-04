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
$backupBefore=@{}
foreach($file in Get-ChildItem $root -Recurse -File -Filter '*.BAK'){
 $backupBefore[$file.FullName]=(Get-FileHash $file.FullName).Hash
}
$oldPath=$env:PATH;$oldDesktop=$env:MVDM_OBSERVER_PRIVATE_DESKTOP
try {
 $env:PATH="$RuntimeRoot/system32;$env:SystemRoot/system32"
 $env:MVDM_OBSERVER_PRIVATE_DESKTOP='1'
 [IO.File]::WriteAllText("$out/input.txt","$root`r`n")
 foreach($step in 'INSTALL','REAPPLY','REMOVE','FINALAPPLY') {
  $action=if($step -eq 'REMOVE'){'REMOVE'}else{'INSTALL'}
  [IO.File]::WriteAllText("$out/$step.cmd","@echo off`r`ncall `"$PackageRoot\tools\win95-setup\$action.CMD`" < `"$out\input.txt`"`r`nexit /b %errorlevel%`r`n")
  & $Observer $env:COMSPEC $RuntimeRoot "$out/$step.txt" /d /c "$out/$step.cmd" --observation-timeout-ms 60000
  if($LASTEXITCODE -or [IO.File]::ReadAllText("$out/$step.txt") -notmatch 'exit=0x00000000'){throw "$step failed"}
  foreach($name in $names){if((Get-FileHash "$root/$name").Hash -ne $before[$name]){throw "$step modified $name"}}
  $backups=@(Get-ChildItem $root -Recurse -File -Filter '*.BAK')
  if($backups.Count -ne $backupBefore.Count){throw "$step added or removed backups"}
  foreach($file in $backups){
   if(!$backupBefore.ContainsKey($file.FullName) -or (Get-FileHash $file.FullName).Hash -ne $backupBefore[$file.FullName]){throw "$step changed an existing backup"}
  }
  $vmm=(Get-FileHash "$root/SYSTEM/VMM32.VXD").Hash
  if($step -eq 'INSTALL'){$originalVmm=$vmm}else{if($vmm -ne $originalVmm){throw "$step changed untouched VMM32"}}
  $ini=[IO.File]::ReadAllText("$root/SYSTEM.INI")
  if($step -eq 'REMOVE') {
   if($ini -notmatch '(?im)^mouse.drv=MOUSE.DRV\s*$' -or $ini -match '(?im)^device=.*pdbcmp95\.386'){throw 'Incomplete unapply'}
   if(Test-Path "$root/PATCH/PDBCMP95.386"){throw 'Driver remains'}
  } else {
   if(Test-Path "$root/PATCH/SETVER.EXE"){throw 'Obsolete private SETVER retained'}
   foreach($name in 'PDBCMP95.386','KRNLEXEC.SYS','rmmcmp95.386','ioscmp95.386','MOUSE.DRV') {
    if((Get-FileHash "$root/PATCH/$name").Hash -ne (Get-FileHash "$PackageRoot/assets/release/$name").Hash){throw "Wrong $name"}
   }
   if($ini -notmatch '(?im)^device=.*pdbcmp95\.386' -or $ini -notmatch '(?im)^mouse.drv=.*PATCH\\MOUSE.DRV'){throw 'External bindings missing'}
  }
 }
 @{result='pass';vmm32=$originalVmm;preserved=$before;backupFiles=$backupBefore.Count;preservedBackups=$backupBefore;steps=@('INSTALL','REAPPLY','REMOVE','FINALAPPLY')}|ConvertTo-Json -Depth 4|Set-Content "$out/result.json"
 'PASS repeated APPLY without SETVER; UNAPPLY; original files and existing backups preserved; no new backups'
} finally {$env:PATH=$oldPath;$env:MVDM_OBSERVER_PRIVATE_DESKTOP=$oldDesktop}
exit 0
