param([Parameter(Mandatory)][string]$OriginalMedia,[Parameter(Mandatory)][string]$BuildRoot)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$root=[IO.Path]::GetFullPath((Join-Path $repo $BuildRoot))
if(!$root.StartsWith("$repo\build\",[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $root)){throw 'Fresh build fixture required'}
New-Item -ItemType Directory $root|Out-Null
$version=31
$names=@('SETUP.EXE','DOSX.EX_','KRNL286.EX_','KRNL386.EX_','WIN386.EX_','MOUSE.DR_')
$mouse='MOUSE.DR_'
$before=@{}
foreach($name in $names){Copy-Item "$OriginalMedia/$name" "$root/$name";$before[$name]=(Get-FileHash "$root/$name").Hash}
$kernels=@($names|Where-Object {$_ -match '^(KERNEL|KRNL|WIN386)'})
foreach($name in $kernels){[IO.File]::WriteAllText("$root/$name.BAK",'unrelated-backup')}
New-Item -ItemType Directory "$root/PATCH"|Out-Null
[IO.File]::WriteAllText("$root/PATCH/KEEP.TXT",'owner content')
$old=$env:NTVDM_SETUP_TEST_NO_PAUSE
try {
 $env:NTVDM_SETUP_TEST_NO_PAUSE='1'
 $root|& cmd.exe /d /c "$repo/tools/win$version-setup/APPLY.CMD"
 if($LASTEXITCODE){throw 'APPLY failed'}
 foreach($name in $names|Where-Object {$_ -ne $mouse}){
  if((Get-FileHash "$root/$name").Hash -ne $before[$name]){throw "Original media changed: $name"}
 }
 foreach($name in 'KRNLEXEC.SYS','SFTCON.SYS'){
  if((Get-FileHash "$root/PATCH/$name").Hash -ne (Get-FileHash "$repo/assets/release/$name").Hash){throw "Wrong driver: $name"}
 }
 if((Get-FileHash "$root/$mouse.BAK").Hash -ne $before[$mouse]){throw 'Original mouse backup missing'}
 & expand.exe "$root/$mouse" "$root/mouse-check.bin"|Out-Null
 if($LASTEXITCODE -or (Get-FileHash "$root/mouse-check.bin").Hash -ne (Get-FileHash "$repo/assets/release/MOUSE.DRV").Hash){throw 'Mouse replacement mismatch'}
 $root|& cmd.exe /d /c "$repo/tools/win$version-setup/APPLY.CMD"
 if($version -eq 30 -and !$LASTEXITCODE){throw 'Existing package overwritten'}
 if($version -eq 31 -and $LASTEXITCODE){throw 'Repeat apply failed'}
 # Verify permitted preexisting owner content survived both APPLY calls.
 if((Get-Content "$root/PATCH/KEEP.TXT" -Raw) -cne 'owner content'){throw 'APPLY changed preexisting owner file'}
 New-Item -ItemType Directory "$root/PATCH/TEMP" -Force|Out-Null
 [IO.File]::WriteAllText("$root/PATCH/TEMP/KEEP.TXT",'nested owner')
 $root|& cmd.exe /d /c "$repo/tools/win$version-setup/UNAPPLY.CMD"
 if($LASTEXITCODE){throw 'UNAPPLY failed'}
 foreach($name in $names){if((Get-FileHash "$root/$name").Hash -ne $before[$name]){throw "Recovery changed $name"}}
 foreach($name in $kernels){if([IO.File]::ReadAllText("$root/$name.BAK") -ne 'unrelated-backup'){throw 'Kernel backup touched'}}
 if(Test-Path "$root/$mouse.BAK"){throw 'Consumed backup retained'}
 foreach($name in 'SETUP.CMD','WIN.CMD','DRVCFG.CMD','PIF.EXE','INI.EXE','HASH.EXE','INSIGNIA.386','NTVDM64.386','KRNLEXEC.SYS','SFTCON.SYS','WIN30-PACKAGE.ID'){
  if(Test-Path "$root/PATCH/$name"){throw "Package payload retained: $name"}
 }
 if((Get-Content "$root/PATCH/KEEP.TXT" -Raw) -cne 'owner content' -or
    (Get-Content "$root/PATCH/TEMP/KEEP.TXT" -Raw) -cne 'nested owner'){throw 'Owner file removed'}
 $root|& cmd.exe /d /c "$repo/tools/win$version-setup/UNAPPLY.CMD"
 if($LASTEXITCODE -ne 2 -or (Get-FileHash "$root/$mouse").Hash -ne $before[$mouse]){throw 'Repeated uninstall changed original media'}
 "PASS Win$version original kernel/media preservation, two drivers, mouse replacement and exact recovery"
} finally {$env:NTVDM_SETUP_TEST_NO_PAUSE=$old}

exit 0
