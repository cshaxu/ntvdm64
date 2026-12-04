param([Parameter(Mandatory)][string]$BuildRoot,[string]$AddonRoot,[string]$GuestRoot)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
if(!$AddonRoot){$AddonRoot=Join-Path $repo 'assets/release'}
$root=[IO.Path]::GetFullPath((Join-Path $repo $BuildRoot))
if(!$root.StartsWith((Join-Path $repo 'build')+'\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $root)){throw 'Fresh build fixture required'}
$bin=Join-Path $root 'bin'
# PIF path fields are bounded; keep the fake installed tree on a short owned path.
$install=Join-Path 'O:\tmp' ('w95p-'+[guid]::NewGuid().ToString('N').Substring(0,8))
if(Test-Path -LiteralPath $install){throw 'Installation fixture must be new'}
$patch=Join-Path $install 'PATCH'
New-Item -ItemType Directory -Path $patch,$bin,(Join-Path $install 'SYSTEM'),(Join-Path $install 'Start Menu')|Out-Null
$install|Set-Content "$root/installation.txt"
$guest=if($GuestRoot){$GuestRoot}else{$install}
if($GuestRoot){[IO.File]::WriteAllText("$patch/ROOT.DOS",$GuestRoot+"`r`n")}
Copy-Item "$repo/tools/win95-setup/WIN.CMD" "$patch/WIN.CMD"
Copy-Item "$repo/tools/common/drvcfg.cmd" "$patch/DRVCFG.CMD"
foreach($n in 'PIF.EXE','INI.EXE','INSIGNIA.386','NTVDM64.386','rmmcmp95.386','ioscmp95.386','pdbcmp95.386','KRNLEXEC.SYS','compat95.sys'){Copy-Item "$AddonRoot/$n" "$patch/$n"}
[IO.File]::WriteAllText("$bin/run16.cmd","@echo off`r`necho %*>>`"$root/launched.txt`"`r`nexit /b 0`r`n")
$before=@{}
foreach($name in 'WIN.COM','SYSTEM/VMM32.VXD','SYSTEM/KRNL386.EXE','SYSTEM/MOUSE.DRV',
    'DOSPRMPT.PIF','Start Menu/MS-DOS Prompt.PIF'){
 $f=Join-Path $install $name;[IO.File]::WriteAllText($f,"fixture $name");$before[$f]=(Get-FileHash $f).Hash
}
$ini="[boot]`r`nmouse.drv=mouse.drv`r`n`r`n[386Enh]`r`ndevice=*vmd`r`n; unrelated comment`r`ndevice=other.386`r`n[other]`r`nkeep=value`r`n"
[IO.File]::WriteAllText("$install/SYSTEM.INI",$ini)
$oldPrompt=$env:PROMPT;$env:PROMPT='$P$G custom'
$oldPath=$env:PATH;$oldPause=$env:NTVDM_SETUP_TEST_NO_PAUSE
function Invoke-CmdFile($script,$inputText){
 [IO.File]::WriteAllText("$root/input.txt",$inputText)
 $log=(& cmd.exe /d /c "`"$script`" < `"$root/input.txt`"" 2>&1|Out-String)
 if($LASTEXITCODE){throw "CMD failed $LASTEXITCODE : $log"}
}
try {
 $env:PATH="$bin;$oldPath";$env:NTVDM_SETUP_TEST_NO_PAUSE='1'
 & cmd.exe /d /c "`"$patch/WIN.CMD`" --install"
 if($LASTEXITCODE){throw 'Initial driver configuration failed'}
 $dest="$install/PATCH"
 foreach($n in 'INSIGNIA.386','NTVDM64.386','rmmcmp95.386','ioscmp95.386','pdbcmp95.386'){
  if((Get-FileHash "$dest/$n").Hash -ne (Get-FileHash "$patch/$n").Hash){throw 'Driver copy differs'}
 }
 if(Test-Path "$dest/WIN.PIF"){throw 'Install should not generate a selected PIF'}
 foreach($row in @(@(0,0),@(0,1),@(1,0),@(1,1),@(0,0))){
  $dos,$drivers=$row
  $inputText="$dos`r`n$([int](!$drivers))`r`n"
  Invoke-CmdFile "$dest/WIN.CMD" $inputText
  $text=(& "$patch/PIF.EXE" show "$dest/WIN.PIF"|Out-String)
  if($LASTEXITCODE){throw 'Invalid PIF'}
  foreach($v in @("PROGRAM=$guest\WIN.COM","DIRECTORY=$guest","ARGUMENTS=","CONFIG=$install\PATCH\CONFIG.NT","AUTOEXEC=$install\PATCH\AUTOEXEC.NT",'W386.FLAGS=0x00001003','NT31.FLAGS=0x00000001')){if(!$text.Contains($v)){throw "Missing PIF field $v"}}
  if(((Get-Content "$dest/CONFIG.NT" -Raw) -match '(?im)^dosonly\s*$') -ne ($dos -eq 1)){throw 'DOSONLY mismatch'}
  $auto=Get-Content "$dest/AUTOEXEC.NT" -Raw
  if($auto -match '(?im)^SET PROMPT='){throw 'Custom PROMPT cleared or replaced'}
  $config=Get-Content "$dest/CONFIG.NT" -Raw
  $krnl=$config.IndexOf("device=$guest\PATCH\KRNLEXEC.SYS")
  if($krnl -lt 0 -or $krnl -gt $config.IndexOf("device=$guest\PATCH\compat95.sys") -or $config -match '(?i)setver'){throw 'Missing or misordered KRNLEXEC, or stale SETVER'}
  $provider=$config.IndexOf("device=$guest\PATCH\compat95.sys")
  if($provider -lt 0 -or $config -match '(?i)ioscmp95\.sys'){throw 'Expected unified COMPAT95 only'}
  $actual=[IO.File]::ReadAllText("$install/SYSTEM.INI")
  foreach($n in 'INSIGNIA.386','NTVDM64.386','rmmcmp95.386','ioscmp95.386','pdbcmp95.386'){
   $prefix=if($n -ne 'NTVDM64.386' -or $drivers){''}else{';'}
   if(@([regex]::Matches($actual,[regex]::Escape($n))).Count -ne 1 -or ![regex]::IsMatch($actual,'(?m)^'+[regex]::Escape("${prefix}device=$guest\PATCH\$n")+'\r?$')){throw "Duplicate/wrong driver state $n"}
  }
  $unrelated=[regex]::Replace($actual,'(?im)^;?device=.*(?:INSIGNIA|NTVDM64|rmmcmp95|ioscmp95|pdbcmp95)\.386\r?\n','')
  if($unrelated.Replace("`r`n","`n") -cne $ini.Replace("`r`n","`n")){throw 'Unrelated INI changed'}
  if(Test-Path "$dest/WINCFG"){throw 'Staging retained'}
 }
 # Optional FATADD must be complete before a profile can launch.
 Copy-Item "$AddonRoot/FATADD.SYS" "$patch/FATADD.SYS"
 $count=@(Get-Content "$root/launched.txt").Count
 [IO.File]::WriteAllText("$root/input.txt","1`r`n0`r`n")
 & cmd.exe /d /c "`"$dest/WIN.CMD`" < `"$root/input.txt`"" | Out-Null
 if($LASTEXITCODE -ne 5 -or @(Get-Content "$root/launched.txt").Count -ne $count){throw 'Incomplete FATADD launched'}
 Copy-Item "$AddonRoot/FATADD.DLL" "$patch/FATADD.DLL"
 & cmd.exe /d /c "`"$dest/WIN.CMD`" < `"$root/input.txt`"" | Out-Null
 if($LASTEXITCODE -ne 5 -or @(Get-Content "$root/launched.txt").Count -ne $count){throw 'FATADD without configuration launched'}
 [IO.File]::WriteAllText("$patch/FATADD.INI","[Storage]`r`nDirectory=$root\state`r`n[Volumes]`r`nC=$root\volume`r`n")
 [IO.File]::WriteAllText("$bin/run16.cmd","@echo off`r`necho %NTVDM_FAT_CONFIG%>`"$root/fat-config.txt`"`r`necho %PATH%>`"$root/fat-path.txt`"`r`nexit /b 0`r`n")
 Invoke-CmdFile "$dest/WIN.CMD" "1`r`n0`r`n"
 if((Get-Content "$root/fat-config.txt") -ne "$patch\FATADD.INI"){throw 'Wrong FATADD configuration environment'}
 if(!(Get-Content "$root/fat-path.txt").StartsWith("$patch\;",[StringComparison]::OrdinalIgnoreCase)){throw 'FATADD DLL directory missing from child PATH'}
 if((Get-Content "$dest/CONFIG.NT" -Raw) -notmatch [regex]::Escape("device=$guest\PATCH\FATADD.SYS")){throw 'FATADD device missing'}
 if($env:PATH -ne "$bin;$oldPath"){throw 'Launcher changed parent PATH'}
 # Valid choices preserve the selected child's exit status.
 [IO.File]::WriteAllText("$bin/run16.cmd","@echo off`r`nexit /b 37`r`n")
 [IO.File]::WriteAllText("$root/input.txt","1`r`n0`r`n")
 & cmd.exe /d /c "`"$dest/WIN.CMD`" < `"$root/input.txt`"" | Out-Null
 if($LASTEXITCODE -ne 37){throw 'Launcher lost child exit code'}
 [IO.File]::WriteAllText("$bin/run16.cmd","@echo off`r`necho launch>>`"$root/launched.txt`"`r`nexit /b 0`r`n")
 $count=@(Get-Content "$root/launched.txt").Count
 [IO.File]::WriteAllText("$root/input.txt","9`r`n")
 & cmd.exe /d /c "`"$dest/WIN.CMD`" < `"$root/input.txt`"" | Out-Null
 if($LASTEXITCODE -ne 4 -or @(Get-Content "$root/launched.txt").Count -ne $count){throw 'Invalid choice launched Windows'}
 & cmd.exe /d /c "`"$dest/WIN.CMD`" --remove" | Out-Null
 if($LASTEXITCODE){throw 'Dynamic driver removal failed'}
 $removed=[IO.File]::ReadAllText("$install/SYSTEM.INI")
 if($removed.Replace("`r`n","`n") -cne $ini.Replace("`r`n","`n")){throw 'Driver removal changed unrelated INI'}
 [IO.File]::WriteAllText("$install/SYSTEM.INI","[boot]`r`nkeep=value`r`n")
 [IO.File]::WriteAllText("$root/input.txt","1`r`n0`r`n")
 & cmd.exe /d /c "`"$dest/WIN.CMD`" < `"$root/input.txt`"" | Out-Null
 if($LASTEXITCODE -ne 5 -or @(Get-Content "$root/launched.txt").Count -ne $count){throw 'Invalid INI launched stale profile'}
 foreach($f in $before.Keys){if((Get-FileHash $f).Hash -ne $before[$f]){throw "Guest changed: $f"}}
 foreach($n in 'WINSTD.CMD','WIN386.CMD','WINSTD.PIF','WIN386.PIF','MULTITASK.CMD','MULTITASK.HASH','MULTITASK.INI.NEW','MULTITASK.INI.BAK','WINCFG'){if(Test-Path "$dest/$n"){throw "Unexpected output $n"}}
 # Existing UNAPPLY contract: external adapters only, never restore old core backups.
 [IO.File]::WriteAllText("$install/SYSTEM.INI",$ini)
 New-Item -ItemType Directory "$install/SYSTEM/IOSUBSYS","$patch/TEMP" -Force|Out-Null
 foreach($name in 'SYSTEM/IOSUBSYS/RMM.PDR','SYSTEM/IOSUBSYS/RMM.PDR.BAK','SYSTEM/VMM32.VXD.BAK','SYSTEM/MOUSE.DRV.BAK'){
  $f=Join-Path $install $name;[IO.File]::WriteAllText($f,"preserve $name");$before[$f]=(Get-FileHash $f).Hash
 }
 # Current APPLY preflight failure must leave the installation untouched.
 Move-Item "$install/WIN.COM" "$root/WIN.COM.saved"
 $failureIni=(Get-FileHash "$install/SYSTEM.INI").Hash
 [IO.File]::WriteAllText("$root/input.txt","$install`r`n")
 & cmd.exe /d /c "`"$repo/tools/win95-setup/INSTALL.CMD`" < `"$root/input.txt`"" | Out-Null
 if($LASTEXITCODE -ne 2 -or (Get-FileHash "$install/SYSTEM.INI").Hash -ne $failureIni){throw 'Missing core preflight mutated installation'}
 Move-Item "$root/WIN.COM.saved" "$install/WIN.COM"
 foreach($f in $before.Keys){if((Get-FileHash $f).Hash -ne $before[$f]){throw 'Failed APPLY changed core or backup'}}
 [IO.File]::WriteAllText("$patch/MOUSE.REF",'mouse.drv')
 [IO.File]::WriteAllText("$patch/KEEP.TXT",'owner content')
 [IO.File]::WriteAllText("$patch/TEMP/KEEP.TXT",'nested owner')
 & "$patch/INI.EXE" "$install/SYSTEM.INI" "$root/mouse.ini" set boot mouse.drv "$guest\PATCH\MOUSE.DRV"
 if($LASTEXITCODE){throw 'Cannot prepare installed mouse reference'}
 Move-Item "$root/mouse.ini" "$install/SYSTEM.INI" -Force
 Invoke-CmdFile "$repo/tools/win95-setup/REMOVE.CMD" "$install`r`n"
 foreach($f in $before.Keys){if((Get-FileHash $f).Hash -ne $before[$f]){throw "Uninstall changed original or old backup: $f"}}
 if(([IO.File]::ReadAllText("$install/SYSTEM.INI")).Replace("`r`n","`n") -cne $ini.Replace("`r`n","`n")){throw 'Uninstall did not restore mouse selection'}
 foreach($name in 'INI.EXE','WIN.CMD','DRVCFG.CMD','MOUSE.REF','PIF.EXE','INSIGNIA.386','NTVDM64.386','CONFIG.NT','AUTOEXEC.NT','WIN.PIF'){
  if(Test-Path "$patch/$name"){throw "Uninstall retained payload: $name"}
 }
 if((Get-Content "$patch/KEEP.TXT" -Raw) -cne 'owner content' -or (Get-Content "$patch/TEMP/KEEP.TXT" -Raw) -cne 'nested owner'){throw 'Uninstall removed unrelated content'}
 [IO.File]::WriteAllText("$root/input.txt","$install`r`n")
 & cmd.exe /d /c "`"$repo/tools/win95-setup/REMOVE.CMD`" < `"$root/input.txt`"" | Out-Null
 if($LASTEXITCODE -ne 5){throw 'Missing uninstall metadata not rejected'}
 foreach($f in $before.Keys){if((Get-FileHash $f).Hash -ne $before[$f]){throw 'Repeated uninstall changed core'}}
 'PASS dynamic four-profile selection, repeated driver toggle, generated PIF/NT files, preserved INI/guest and failure without launch; run16 is a shim'
} finally {$env:PROMPT=$oldPrompt;$env:PATH=$oldPath;$env:NTVDM_SETUP_TEST_NO_PAUSE=$oldPause}
exit 0
