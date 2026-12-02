param([Parameter(Mandatory)][string]$OriginalMedia,[Parameter(Mandatory)][string]$BuildRoot)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$root=[IO.Path]::GetFullPath((Join-Path $repo $BuildRoot))
if(!$root.StartsWith("$repo\build\",[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $root)){throw 'Fresh build fixture required'}
New-Item -ItemType Directory $root|Out-Null
$version=30
$names=@('SETUP.EXE','SETUP.INF','KERNEL.EXE','DOSX.EXE','KRNL286.EXE','KRNL386.EXE','WIN386.EXE','MOUSE.DRV')
$mouse='MOUSE.DRV'
$before=@{}
foreach($name in $names){Copy-Item "$OriginalMedia/$name" "$root/$name";$before[$name]=(Get-FileHash "$root/$name").Hash}
$kernels=@($names|Where-Object {$_ -match '^(KERNEL|KRNL|WIN386)'})
foreach($name in $kernels){[IO.File]::WriteAllText("$root/$name.BAK",'unrelated-backup')}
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
 $root|& cmd.exe /d /c "$repo/tools/win$version-setup/UNAPPLY.CMD"
 if($LASTEXITCODE){throw 'UNAPPLY failed'}
 foreach($name in $names){if((Get-FileHash "$root/$name").Hash -ne $before[$name]){throw "Recovery changed $name"}}
 foreach($name in $kernels){if([IO.File]::ReadAllText("$root/$name.BAK") -ne 'unrelated-backup'){throw 'Kernel backup touched'}}
 if((Test-Path "$root/PATCH") -or (Test-Path "$root/$mouse.BAK")){throw 'Incomplete recovery'}
 "PASS Win$version original kernel/media preservation, two drivers, mouse replacement and exact recovery"
} finally {$env:NTVDM_SETUP_TEST_NO_PAUSE=$old}
