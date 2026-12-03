param([Parameter(Mandatory)][string]$SourceRoot,[Parameter(Mandatory)][string]$BuildRoot)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$root=[IO.Path]::GetFullPath((Join-Path $repo $BuildRoot))
if(!$root.StartsWith("$repo\build\",[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $root)){throw 'Fresh build fixture required'}
New-Item -ItemType Directory "$root/SYSTEM/IOSUBSYS"|Out-Null
New-Item -ItemType Directory "$root/Start Menu"|Out-Null
$names=@('WIN.COM','SYSTEM/VMM32.VXD','SYSTEM/KRNL386.EXE','SYSTEM/MOUSE.DRV','SYSTEM/IOSUBSYS/RMM.PDR')
$before=@{}
foreach($name in $names){Copy-Item "$SourceRoot/$name" "$root/$name";$before[$name]=(Get-FileHash "$root/$name").Hash}
$promptPifs=@('DOSPRMPT.PIF','Start Menu/MS-DOS Prompt.PIF')
foreach($name in $promptPifs){
 [IO.File]::WriteAllText("$root/$name","preserve $name")
 $before[$name]=(Get-FileHash "$root/$name").Hash
}
[IO.File]::WriteAllText("$root/SYSTEM.INI","[boot]`r`nmouse.drv=MOUSE.DRV`r`n[386Enh]`r`nkeep=yes`r`n")
[IO.File]::WriteAllText("$root/SYSTEM/KRNL386.EXE.BAK",'unrelated kernel backup')
[IO.File]::WriteAllText("$root/SYSTEM/IOSUBSYS/RMM.PDR.BAK",'unrelated RMM backup')
$oldPath=$env:PATH
try {
 $env:PATH="$repo/assets/release;$oldPath"
 $root|& cmd.exe /d /c "$repo/tools/win95-launch/APPLY.CMD"
 if($LASTEXITCODE){throw 'Win95 APPLY failed'}
 if((Get-FileHash "$root/SYSTEM/KRNL386.EXE").Hash -ne $before['SYSTEM/KRNL386.EXE']){throw 'Kernel modified'}
 if((Get-FileHash "$root/SYSTEM/IOSUBSYS/RMM.PDR").Hash -ne $before['SYSTEM/IOSUBSYS/RMM.PDR']){throw 'RMM modified'}
 if(!(Test-Path "$root/PATCH/rmmcmp95.386")){throw 'RMM adapter missing'}
 foreach($name in $promptPifs){if((Get-FileHash "$root/$name").Hash -ne $before[$name]){throw "Prompt PIF modified: $name"}}
 if((Get-FileHash "$root/PATCH/KRNLEXEC.SYS").Hash -ne (Get-FileHash "$repo/assets/release/KRNLEXEC.SYS").Hash){throw 'Driver not installed'}
 $root|& cmd.exe /d /c "$repo/tools/win95-launch/UNAPPLY.CMD"
 if($LASTEXITCODE){throw 'Win95 UNAPPLY failed'}
 foreach($name in $names+$promptPifs){if((Get-FileHash "$root/$name").Hash -ne $before[$name]){throw "Not restored: $name"}}
 if([IO.File]::ReadAllText("$root/SYSTEM/KRNL386.EXE.BAK") -ne 'unrelated kernel backup'){throw 'Kernel backup modified'}
 if([IO.File]::ReadAllText("$root/SYSTEM/IOSUBSYS/RMM.PDR.BAK") -ne 'unrelated RMM backup'){throw 'RMM backup modified'}
 if(Test-Path "$root/PATCH"){throw 'Incomplete removal'}
 'PASS Win95 APPLY/UNAPPLY preserves original RMM, kernel, prompt PIFs and unrelated backup; other replacements restore exactly'
} finally {$env:PATH=$oldPath}
