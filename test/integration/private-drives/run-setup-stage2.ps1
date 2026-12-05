param([Parameter(Mandatory)][string]$InstalledRoot,
      [Parameter(Mandatory)][string]$PackageRoot,
      [string]$CompatDriver='',
      [string]$WitnessExe='', [string]$ExtraVxd='', [string]$ExtraVdd='', [string[]]$DisabledVxd=@(), [switch]$EarlyCompat,
      [string]$OutputRoot='', [switch]$IgnoreSerialWarnings, [switch]$ManualWitness,
      [switch]$PackageProfile,
      [switch]$SourcePackage,
      [ValidateSet('0','1')][string]$DosMode='0',
      [switch]$Relaunch,[switch]$SetverControl,[ValidateRange(60000,3600000)][int]$TimeoutMs=900000)
$ErrorActionPreference='Stop'
if($Relaunch -and $SetverControl){throw 'Select relaunch or SETVER control, not both'}
if($PackageProfile -and (!$CompatDriver -or $SetverControl)){throw 'Package profile requires the unified COMPAT95'}
if($SourcePackage -and !$PackageProfile){throw 'Source package requires PackageProfile'}
$repo=(Resolve-Path "$PSScriptRoot/../../..").Path
$inputRoot=(Resolve-Path $InstalledRoot).Path
if(!(Test-Path "$inputRoot/WINDOWS/WIN.COM")){throw 'Requires a retained C drive with WINDOWS installed'}
. "$repo/test/observation/isolated_package_cleanup.ps1"
$out=if($OutputRoot){[IO.Path]::GetFullPath($OutputRoot)}else{Join-Path $repo ('build/private-drives/stage2-'+[guid]::NewGuid().ToString('N'))}
if(!$out.StartsWith([IO.Path]::GetFullPath("$repo/build/"),[StringComparison]::OrdinalIgnoreCase)){throw 'Output must be below this worktree build root'}
New-Item -ItemType Directory $out|Out-Null
if(!$OutputRoot){$out|Set-Content "$repo/build/private-drives/latest-stage2.txt"}
$bin="$repo/build/private-drives/setup-addon"
$probe=if($SetverControl){'SETTEST.COM'}elseif($Relaunch){'AGAIN95.COM'}elseif($CompatDriver){'DIRECT.COM'}else{'BOOT95.COM'}
foreach($name in @($probe,'DESKTOP.EXE')){
 if((Get-Item -LiteralPath "$bin/$name").Length -eq 0){throw "Empty build input: $name"}
}
$stage=New-PhysicalRuntimeStage $PackageRoot -FreshPackageIdentity -TestFiles @("$bin/$probe")
$scope=New-IsolatedPackageScope $stage
$child=$null;$c=$null
$saved=@{}
foreach($name in 'PATH','MVDM_OBSERVER_PRIVATE_DESKTOP','MVDM_OBSERVER_SERIAL_NTVDM'){
 $saved[$name]=[Environment]::GetEnvironmentVariable($name)
}
try {
 $stage|Set-Content "$out/stage.txt"
 Save-IsolatedPackageManifest $stage "$out/components.json"
 $c=Join-Path $stage 'drivec';$empty=Join-Path $stage 'empty';$runtime=Join-Path $stage 'driveroot'
 New-Item -ItemType Directory $c,$empty,$runtime|Out-Null
 & python "$repo/test/observation/copy_guest_metadata.py" capture $inputRoot "$out/input-metadata.json"
 if($LASTEXITCODE){throw 'Input file-metadata capture failed'}
 Get-ChildItem -LiteralPath $inputRoot -Force|Copy-Item -Destination $c -Recurse
 & python "$repo/test/observation/copy_guest_metadata.py" restore $c "$out/input-metadata.json"
 if($LASTEXITCODE){throw 'Input file-metadata restoration failed'}
 $patch=Join-Path $c 'WINDOWS\PATCH'
 New-Item -ItemType Directory "$patch/TEMP" -Force|Out-Null
 $release="$repo/assets/release"
 $names=@('KRNLEXEC.SYS','SETVER.EXE','compat95.sys','INSIGNIA.386','NTVDM64.386','rmmcmp95.386','ioscmp95.386','pdbcmp95.386','MOUSE.DRV')
 if($PackageProfile -and !$SourcePackage){$names+=@('lfncmp95.386','LFNCMP95.DLL')}
 if($SourcePackage){
  foreach($name in 'WIN.CMD','ROOT.DOS','FATADD.SYS','FATADD.DLL','INI.EXE','PIF.EXE','DRVCFG.CMD','compat95.sys'){
   if(!(Test-Path "$patch/$name")){throw "First-stage target deployment missing: $name"}
  }
  Get-ChildItem -LiteralPath $patch -File|Get-FileHash|ConvertTo-Json|Set-Content "$out/first-stage-patch.json"
 }else{foreach($name in $names){Copy-Item "$release/$name" "$patch/$name" -Force}}
 if($CompatDriver){
  if($SourcePackage){
   if((Get-FileHash "$patch/compat95.sys").Hash -ne (Get-FileHash $CompatDriver).Hash){throw 'First-stage COMPAT95 does not match selected package'}
  }else{Copy-Item -LiteralPath (Resolve-Path $CompatDriver).Path -Destination "$patch/compat95.sys" -Force}
  foreach($name in 'INIT95.COM','SETVER.EXE'){if(Test-Path "$patch/$name"){Remove-Item -LiteralPath "$patch/$name"}}
  $names=@($names|Where-Object {$_ -ne 'SETVER.EXE'})
 }else{
  Copy-Item "$bin/INIT95.COM" "$patch/INIT95.COM"
  $names+='INIT95.COM'
 }
 Copy-Item "$bin/$probe" "$patch/$probe"
 $names+@($probe)|ForEach-Object {@{name=$_;sha256=(Get-IsolatedFileSha256 "$patch/$_")}}|
  ConvertTo-Json|Set-Content "$out/addons.json"
 # Configure the original SETVER utility before enabling guest drive mappings.
 # These commands write only the copied SETVER.EXE in the owned stage.
 $env:MVDM_OBSERVER_PRIVATE_DESKTOP='1'
 $observer="$repo/build/.ninja/fixtures-x64/console-startup-observer.exe"
 $versionNames=@()
 if(!$CompatDriver){$versionNames=@('WIN.COM','VMM32.VXD');if($SetverControl){$versionNames+=@('WININIT.EXE','SETTEST.COM')}}
 foreach($name in $versionNames){
  $args=@("$stage\system32\run16.exe",$stage,"$out/setver-$name.txt",'--wait',"$patch\SETVER.EXE",$patch,$name,'7.0','--observation-timeout-ms','20000')
  $p=Start-Process $observer -ArgumentList $args -WindowStyle Hidden -PassThru -RedirectStandardOutput "$out/setver-$name.log" -RedirectStandardError "$out/setver-$name.err"
  try {if(!$p.WaitForExit(30000)){$p.Kill();throw 'SETVER preparation deadline'};$p.WaitForExit();if($p.ExitCode){throw 'SETVER preparation failed'}} finally {$p.Dispose()}
  if((Get-Content "$out/setver-$name.txt" -Raw) -notmatch '(?m)^exit=0x00000000\r?$'){throw 'SETVER did not report guest exit zero'}
 }
 if(!$CompatDriver){Get-FileHash "$patch/SETVER.EXE"|ConvertTo-Json|Set-Content "$out/setver-configured.json"}
 # Preparation started a broker before the mappings and FAT environment existed.
 # Retire that exact isolated scope before launching the configured installation.
 Stop-IsolatedPackageScope $scope
 $scope=New-IsolatedPackageScope $stage
 if(!$SourcePackage){
 $configure='@call "{0}" "{1}" "{2}" "{3}" install "C:\WINDOWS" "on=INSIGNIA.386;on=NTVDM64.386;on=rmmcmp95.386;on=ioscmp95.386;on=pdbcmp95.386"' -f "$repo/tools/common/drvcfg.cmd","$c/WINDOWS/SYSTEM.INI","$out/system.ini","$release/INI.EXE"
 [IO.File]::WriteAllText("$out/configure-drivers.cmd",$configure+"`r`n",[Text.Encoding]::ASCII)
 & $env:ComSpec /d /c "$out/configure-drivers.cmd"
 if($LASTEXITCODE){throw 'Driver configuration failed'}
 Copy-Item "$out/system.ini" "$c/WINDOWS/SYSTEM.INI" -Force
 }
 # SourcePackage can be installed on a drive other than C. Start the witness
 # through that installation drive rather than an extra harness alias.
 $witnessDrive=if($SourcePackage){
  $root=([IO.File]::ReadAllText("$patch/ROOT.DOS")).Trim()
  if($root -notmatch '^[A-Z]:\\WINDOWS$'){throw 'Unsupported retained installation root'}
  $root.Substring(0,2)
 }else{'C:'}
 $witnessRun=if($WitnessExe){"$witnessDrive\WITNESS.EXE"}else{"$witnessDrive\DESKTOP.EXE"}
 if($ManualWitness){$witnessRun=''}
 & "$release/INI.EXE" "$c/WINDOWS/WIN.INI" "$out/win.ini" set windows run $witnessRun
 if($LASTEXITCODE){throw 'Desktop witness configuration failed'}
 Copy-Item "$out/win.ini" "$c/WINDOWS/WIN.INI" -Force
 $bytes=[IO.File]::ReadAllBytes("$bin/DESKTOP.EXE")
 foreach($pair in @(@('@W31_BOOT_PATH@','C:\DESKBOOT.BIN'),@('@W31_READY_PATH@','C:\DESKRDY.BIN'))){
  $at=[Text.Encoding]::ASCII.GetString($bytes).IndexOf($pair[0]);if($at -lt 0){throw 'Missing witness placeholder'}
  [Array]::Clear($bytes,$at,128);[Text.Encoding]::ASCII.GetBytes($pair[1]).CopyTo($bytes,$at)
 }
 [IO.File]::WriteAllBytes("$c/DESKTOP.EXE",$bytes)
 foreach($name in 'DESKBOOT.BIN','DESKRDY.BIN','DESKREADY.BIN','DESKREAD.BIN','INITBEG.BIN','INITRET.BIN','INITCHEC.BIN'){
  if(Test-Path "$c/$name"){Remove-Item -LiteralPath "$c/$name"}
 }
 foreach($name in 'WININIT.INI','SYSTEM/VMM32.VXD','SYSTEM/KOMMCTRL.DLL','SYSTEM/COMMCTRL.DLL'){
  if(Test-Path "$c/WINDOWS/$name"){Copy-Item "$c/WINDOWS/$name" "$out/before-$([IO.Path]::GetFileName($name))"}
 }
 $config="dos=high, umb`r`ndevice=%SystemRoot%\system32\himem.sys`r`ndevice=C:\WINDOWS\PATCH\KRNLEXEC.SYS`r`ndevice=C:\WINDOWS\PATCH\SETVER.EXE`r`nfiles=128`r`ndevice=C:\WINDOWS\IFSHLP.SYS`r`ndevice=C:\WINDOWS\PATCH\compat95.sys /ROOT=C:\WINDOWS`r`ndevice=C:\FATADD.SYS`r`n"
 if($CompatDriver){$config=$config.Replace("device=C:\WINDOWS\PATCH\SETVER.EXE`r`n",'')}
 if($DosMode -eq '1'){$config+="dosonly"+[Environment]::NewLine}
 $auto="@echo off`r`n"
 foreach($name in (Get-ChildItem Env:).Name){
  if($name -match '^[a-zA-Z_][a-zA-Z_0-9()]*$' -and $name -notin @('COMSPEC','SYSTEMROOT','BLASTER','SOUND')){$auto+="SET $name=`r`n"}
 }
 $auto+="SET PROMPT=`$P`$G`r`nSET windir=C:\WINDOWS`r`nSET winbootdir=C:\WINDOWS`r`nSET TEMP=C:\WINDOWS\PATCH\TEMP`r`nSET TMP=C:\WINDOWS\PATCH\TEMP`r`nSET PATH=C:\WINDOWS;C:\WINDOWS\SYSTEM;%SystemRoot%\system32`r`n"
 [IO.File]::WriteAllText("$stage/system32/CONFIG.NT",$config,[Text.Encoding]::ASCII)
 [IO.File]::WriteAllText("$stage/system32/AUTOEXEC.NT",$auto,[Text.Encoding]::ASCII)
 Copy-Item "$stage/system32/CONFIG.NT","$stage/system32/AUTOEXEC.NT" $out
 Copy-Item "$repo/assets/release/FATADD.SYS" "$c/FATADD.SYS" -Force
 if(!$PackageProfile){Copy-Item "$repo/assets/release/FATADD.DLL" "$stage/system32/FATADD.DLL"}
 @("$repo/assets/release/FATADD.SYS","$repo/assets/release/FATADD.DLL","$c/DESKTOP.EXE")|ForEach-Object {
  @{path=$_;sha256=(Get-IsolatedFileSha256 $_)}
 }|ConvertTo-Json|Set-Content "$out/extra-inputs.json"
 if($PackageProfile){
  if($SourcePackage){
   $payload=Get-Item -LiteralPath "$c/SETUPIN/PATCH"
   foreach($name in 'SETUP.CMD','WIN.CMD','DRVCFG.CMD','FATADD.SYS','FATADD.DLL','compat95.sys'){
    if(!(Test-Path "$payload/$name")){throw "Missing installed source package input: $name"}
   }
   Get-ChildItem -LiteralPath $payload.FullName -File|Get-FileHash|ConvertTo-Json|Set-Content "$out/source-package-inputs.json"
  }else{
  $payload=New-Item -ItemType Directory "$stage/setup-package"
  foreach($name in $names){Copy-Item "$patch/$name" $payload.FullName}
  foreach($name in 'PIF.EXE','INI.EXE'){Copy-Item "$release/$name" $payload.FullName -Force}
  Copy-Item "$repo/tools/win95-setup/SETUP.CMD" "$payload/SETUP.CMD"
  Copy-Item "$repo/tools/win95-setup/WIN.CMD","$repo/tools/common/drvcfg.cmd","$repo/assets/release/FATADD.SYS","$repo/assets/release/FATADD.DLL" $payload.FullName
  }
  if($SourcePackage){
   foreach($name in 'WIN.CMD','ROOT.DOS','FATADD.SYS','FATADD.DLL'){
    if(!(Test-Path "$patch/$name")){throw "First stage did not deploy target PATCH/$name"}
   }
  }else{
   # A retained input may have another fixture's mouse path. This preparation
   # installs the copied original system driver before applying the current entry.
   & "$release/INI.EXE" "$c/WINDOWS/SYSTEM.INI" "$out/mouse.ini" set boot mouse.drv mouse.drv
   if($LASTEXITCODE){throw 'Cannot prepare copied mouse binding'}
   Move-Item "$out/mouse.ini" "$c/WINDOWS/SYSTEM.INI" -Force
   & $env:ComSpec /d /c "call `"$payload/SETUP.CMD`" --install `"$c/WINDOWS`" `"$payload`" `"$payload\DRVCFG.CMD`"" > "$out/install.log" 2> "$out/install.err"
   if($LASTEXITCODE){throw 'Package installation preparation failed'}
   foreach($name in 'FATADD.SYS','FATADD.DLL'){Copy-Item "$payload/$name" "$patch/$name" -Force}
   # This harness deliberately runs C: in isolation. Rebase its copied config,
   # rather than asking the product's host-path installer to support mappings.
   & "$release/WINPATH.EXE" replace-text "$c/WINDOWS/SYSTEM.INI" "$out/mapped-system.ini" "$c\WINDOWS" 'C:\WINDOWS'
   if($LASTEXITCODE){throw 'Cannot rebase isolated driver configuration'}
   Move-Item "$out/mapped-system.ini" "$c/WINDOWS/SYSTEM.INI" -Force
   [IO.File]::WriteAllText("$patch/ROOT.DOS","C:\WINDOWS`r`n",[Text.Encoding]::ASCII)
  }

 }
 $guestRoot=Join-Path $runtime $stage.Substring(3)
 New-Item -ItemType Directory $guestRoot -Force|Out-Null
 foreach($name in 'system32','system','softpc','SYSTEM.INI','tests'){
  if(Test-Path "$stage/$name"){Copy-Item -LiteralPath "$stage/$name" -Destination $guestRoot -Recurse}
 }
 $ini="[Drives]`r`n"
 $installedDrive='C'
 if($SourcePackage){
  $installedRoot=([IO.File]::ReadAllText("$patch/ROOT.DOS")).Trim()
  if($installedRoot -notmatch '^[A-Z]:\\WINDOWS$'){throw 'Unsupported retained installation root'}
  $installedDrive=$installedRoot.Substring(0,1)
  if($installedDrive -eq $stage.Substring(0,1)){throw 'Installed drive conflicts with isolated runtime drive'}
 }
 foreach($code in 65..90){$letter=[char]$code;$target=$empty
  if($letter -eq 'C' -or "$letter" -eq $installedDrive){$target=$c};if($letter -eq $stage[0]){$target=$runtime}
  $ini+="$letter=$target`r`n"
 }
 [IO.File]::WriteAllText("$stage/ntvdm64.ini",$ini,[Text.Encoding]::ASCII)
 Copy-Item "$stage/ntvdm64.ini" $out
 [IO.File]::WriteAllText("$c/MARKER.TXT",'C',[Text.Encoding]::ASCII)
 $env:PATH="$stage/system32;$env:SystemRoot/System32";$env:MVDM_OBSERVER_PRIVATE_DESKTOP='1'
 if(!$PackageProfile){
  & "$release/PIF.EXE" create "$stage/tests/BOOT95.PIF" --title 'Win95 Setup' --program "C:\WINDOWS\PATCH\$probe" --directory 'C:\WINDOWS' --arguments ' ' --config "$stage/system32/CONFIG.NT" --autoexec "$stage/system32/AUTOEXEC.NT" --close-on-exit --w386-max-xms 65535 --w386-flags 0x1003 --nt31-flags 1
  if($LASTEXITCODE){throw 'PIF generation failed'}
  Copy-Item "$stage/tests/BOOT95.PIF" "$guestRoot/tests/BOOT95.PIF"
  Copy-Item "$stage/tests/BOOT95.PIF" $out
 }
 $observer="$repo/build/.ninja/fixtures-x64/console-startup-observer.exe"
 $arguments=@("$stage\system32\run16.exe",$stage,"$out/observer.txt",'--wait',"$stage/tests/BOOT95.PIF",'--observation-timeout-ms',"$TimeoutMs")
 if($PackageProfile){
  $arguments=@($env:ComSpec,$stage,"$out/observer.txt",'/d','/c',"$patch\WIN.CMD",'--observation-timeout-ms',"$TimeoutMs",
    '--observe-console-input-marker','"DOSONLY"','--observe-console-input-escaped',($DosMode+'\r'),
    '--observe-console-input-next-marker','"Enable NTVDM64.386"','--observe-console-input-next-escaped','0\r')
 }
 if($ExtraVdd){
  Copy-Item -LiteralPath $ExtraVdd -Destination (Join-Path $patch ([IO.Path]::GetFileName($ExtraVdd)))
  $env:PATH="$patch;$env:PATH"
 }
 if($WitnessExe){Copy-Item -LiteralPath $WitnessExe -Destination "$c/WITNESS.EXE"}
 if($ExtraVxd){
  $extraName=[IO.Path]::GetFileName($ExtraVxd)
  if($extraName -notmatch '^[a-zA-Z0-9_]{1,8}\.386$'){throw 'VxD needs an 8.3 name'}
  Copy-Item -LiteralPath $ExtraVxd -Destination "$patch/$extraName"
  $sys=[IO.File]::ReadAllText("$c/WINDOWS/SYSTEM.INI",[Text.Encoding]::GetEncoding(1252))
  if($sys -notmatch '(?im)^\[386Enh\]'){throw 'Missing 386Enh section'}
  $entry='device=C:\WINDOWS\PATCH\'+$extraName
  if($sys -notmatch ('(?im)^'+[regex]::Escape($entry)+'\s*$')){
   $sys=$sys -replace '(?im)^\[386Enh\]',("[386Enh]`r`n"+$entry)
  }
  [IO.File]::WriteAllText("$c/WINDOWS/SYSTEM.INI",$sys,[Text.Encoding]::GetEncoding(1252))
 }
 foreach($disabled in $DisabledVxd){
  if($disabled -notmatch '^[a-zA-Z0-9_]{1,8}\.386$'){throw 'Disabled VxD needs an 8.3 name'}
  $sys=[IO.File]::ReadAllText("$c/WINDOWS/SYSTEM.INI",[Text.Encoding]::GetEncoding(1252))
  $pattern='(?im)^device\s*=\s*(?:[^\r\n]*[\\/])?'+[regex]::Escape($disabled)+'\s*\r?\n'
  $matches=[regex]::Matches($sys,$pattern)
  if($matches.Count -ne 1){throw 'Disabled VxD control requires exactly one existing entry'}
  if($PackageProfile){
   # WIN.CMD regenerates SYSTEM.INI; disable the same entry in its owned copy.
   $launcher=[IO.File]::ReadAllText("$patch/WIN.CMD",[Text.Encoding]::ASCII)
   $setting='(?i)\bon='+[regex]::Escape($disabled)+'(?=[;"])'
   if([regex]::Matches($launcher,$setting).Count -ne 1){throw 'Disabled VxD requires exactly one launcher setting'}
   [IO.File]::WriteAllText("$patch/WIN.CMD",([regex]::Replace($launcher,$setting,('off='+$disabled))),[Text.Encoding]::ASCII)
  }
  [IO.File]::WriteAllText("$c/WINDOWS/SYSTEM.INI",([regex]::Replace($sys,$pattern,'')),[Text.Encoding]::GetEncoding(1252))
 }
 if($DisabledVxd.Count){$DisabledVxd|ConvertTo-Json|Set-Content "$out/disabled-vxd.json"}
 if($EarlyCompat){
  if(!$PackageProfile){throw 'Early COMPAT requires package profile'}
  $wc=[IO.File]::ReadAllText("$patch/WIN.CMD",[Text.Encoding]::ASCII)
  $first='>>"%WORK%\CONFIG.NT" echo device=%DOSROOT%\IFSHLP.SYS'
  $second='>>"%WORK%\CONFIG.NT" echo device=%DOSPATCH%compat95.sys /ROOT=%DOSROOT%%LOGO_OPTION%'
  $wc=$wc.Replace("`r`n","`n")
  if(!$wc.Contains($first+"`n"+$second)){throw 'Unexpected CONFIG order'}
  $wc=$wc.Replace($first+"`n"+$second,$second+"`n"+$first)
  [IO.File]::WriteAllText("$patch/WIN.CMD",$wc.Replace("`n","`r`n"),[Text.Encoding]::ASCII)
 }
 @($CompatDriver,$WitnessExe,$ExtraVxd,$ExtraVdd)|Where-Object {$_}|Get-FileHash|ConvertTo-Json|Set-Content "$out/selected-prototype-inputs.json"
 if($IgnoreSerialWarnings){$env:MVDM_OBSERVER_SERIAL_NTVDM=[IO.Path]::GetFullPath("$stage/system32/ntvdm.exe")}
 $child=Start-Process $observer -ArgumentList $arguments -WindowStyle Hidden -PassThru -RedirectStandardOutput "$out/observer.log" -RedirectStandardError "$out/observer.err"
 @{pid=$child.Id;start=$child.StartTime;arguments=$arguments;relaunch=[bool]$Relaunch;setverControl=[bool]$SetverControl;compatVersion=[bool]$CompatDriver;packageProfile=[bool]$PackageProfile;sourcePackage=[bool]$SourcePackage;dosMode=$DosMode;manualWitness=[bool]$ManualWitness}|ConvertTo-Json|Set-Content "$out/run.json"
 if(!$child.WaitForExit($TimeoutMs+15000)){throw 'Owned stage2 observer deadline'}
 $child.WaitForExit()
 if($PackageProfile){foreach($name in 'CONFIG.NT','AUTOEXEC.NT','WIN.PIF'){if(Test-Path "$patch/$name"){Copy-Item "$patch/$name" $out -Force}}}
} finally {
 if($child){if(!$child.HasExited){$child.Kill();$null=$child.WaitForExit(5000)};$child.Dispose()}
 foreach($name in $saved.Keys){[Environment]::SetEnvironmentVariable($name,$saved[$name])}
 Stop-IsolatedPackageScope $scope
 try {if($c -and (Test-Path $c)){
  & python "$repo/test/observation/copy_guest_metadata.py" capture $c "$out/file-metadata.json"
  if($LASTEXITCODE){throw 'Retained file-metadata capture failed'}
  Copy-Item -LiteralPath $c -Destination "$out/retained-drivec" -Recurse
  & python "$repo/test/observation/copy_guest_metadata.py" restore "$out/retained-drivec" "$out/file-metadata.json"
  if($LASTEXITCODE){throw 'Retained file-metadata restoration failed'}
 }}
 finally {Remove-PhysicalRuntimeStage $stage}
 @{stageRemoved=(!(Test-Path $stage));scopeStopped=$true;completionNotInferred=$true}|ConvertTo-Json|Set-Content "$out/cleanup.json"
}
