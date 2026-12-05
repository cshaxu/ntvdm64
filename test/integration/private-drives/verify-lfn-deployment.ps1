param([Parameter(Mandatory)][string]$Output,
      [string]$Scripts='', [string]$Payload='')
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../../..").Path
if(!$Scripts){$Scripts="$repo/tools/win95-setup"}
if(!$Payload){$Payload="$repo/assets/release"}
$Scripts=(Resolve-Path $Scripts).Path
$Payload=(Resolve-Path $Payload).Path
$driver=(Get-Item "$repo/tools/common/DRVCFG.CMD").FullName
if(Test-Path $Output){throw 'Output must be new'}
$out=(New-Item -ItemType Directory $Output).FullName
$stage=Join-Path 'O:\tmp' ('l'+[guid]::NewGuid().ToString('N').Substring(0,6))
if(Test-Path $stage){throw 'Stage must be new'}
$target=(New-Item -ItemType Directory "$stage/WINDOWS" -Force).FullName
$stage|Set-Content "$out/stage.txt"
$system=New-Item -ItemType Directory "$target/SYSTEM"
$bin=New-Item -ItemType Directory "$out/bin"
[IO.File]::WriteAllText("$target/WIN.COM",'not executed')
[IO.File]::WriteAllText("$system/MOUSE.DRV",'original mouse')
[IO.File]::WriteAllText("$target/SYSTEM.INI","[boot]`r`nmouse.drv=mouse.drv`r`n[386Enh]`r`ndevice=USERKEEP.386`r`n")
$original=(Get-FileHash "$system/MOUSE.DRV").Hash
$patch=Join-Path $target 'PATCH'
function Run([string]$name,[string]$line,[int]$expected=0){
 & $env:ComSpec /d /c $line > "$out/$name.log" 2> "$out/$name.err"
 if($LASTEXITCODE -ne $expected){throw "$name returned $LASTEXITCODE, expected $expected"}
}
$install="call `"$Scripts\SETUP.CMD`" --install `"$target`" `"$Payload`" `"$driver`""
# Missing one member must reject before creating PATCH or modifying INI.
$incomplete=New-Item -ItemType Directory "$out/incomplete"
Get-ChildItem $Payload -File | Where-Object Name -ne 'LFNCMP95.DLL' | Copy-Item -Destination $incomplete
$before=(Get-FileHash "$target/SYSTEM.INI").Hash
Run 'missing-member' ($install.Replace($Payload,$incomplete.FullName)) 3
if((Test-Path $patch) -or (Get-FileHash "$target/SYSTEM.INI").Hash -ne $before){throw 'Partial install on missing payload'}
Run 'install' $install
Run 'reinstall' $install
foreach($name in 'compat95.sys','lfncmp95.386','LFNCMP95.DLL'){
 if((Get-FileHash "$patch/$name").Hash -ne (Get-FileHash "$Payload/$name").Hash){throw "Trio mismatch: $name"}
}
$ini=Get-Content "$target/SYSTEM.INI" -Raw
if(@([regex]::Matches($ini,'(?im)^device=.*\\lfncmp95\.386\s*$')).Count -ne 1){throw 'LFN registration not unique'}
if($ini.IndexOf('\lfncmp95.386',[StringComparison]::OrdinalIgnoreCase) -gt $ini.IndexOf('\INSIGNIA.386',[StringComparison]::OrdinalIgnoreCase)){throw 'Qualified driver order changed'}
# No FATADD here: the LFN DLL must still be discoverable by the launched host.
[IO.File]::WriteAllText("$bin/run16.cmd","@echo off`r`necho %PATH%> `"$out/child-path.txt`"`r`nexit /b 0`r`n")
$old=$env:PATH
try {
 $env:PATH="$bin;$old"
 foreach($dos in 0,1){foreach($multi in 0,1){
  [IO.File]::WriteAllText("$out/choices.txt","$dos`r`n$multi`r`n")
  Run "launch-$dos-$multi" "call `"$patch/WIN.CMD`" < `"$out/choices.txt`""
  $ini=Get-Content "$target/SYSTEM.INI" -Raw
  if(@([regex]::Matches($ini,'(?im)^device=.*\\lfncmp95\.386\s*$')).Count -ne 1){throw 'LFN disabled by launch choice'}
  $first=((Get-Content "$out/child-path.txt" -Raw) -split ';')[0].TrimEnd('\')
  if($first -ine $patch){throw 'Missing DLL search directory'}
  $config=Get-Content "$patch/CONFIG.NT" -Raw
  if(!$config.Contains("device=$patch\compat95.sys /ROOT=$target")){throw 'Missing COMPAT95'}
  if(($config -match '(?m)^dosonly\s*$') -ne ($dos -eq 1)){throw 'Wrong DOSONLY profile'}
  $active=$ini -match '(?im)^device=.*\\NTVDM64\.386\s*$'
  if($active -ne ($multi -eq 0)){throw 'Wrong multitask profile'}
 }}
 # Reject incomplete launch without overwriting an existing generated profile.
 $before=(Get-FileHash "$patch/WIN.PIF").Hash
 Remove-Item "$patch/LFNCMP95.DLL"
 Run 'missing-launch' "call `"$patch/WIN.CMD`"" 2
 if((Get-FileHash "$patch/WIN.PIF").Hash -ne $before){throw 'Missing payload changed profile'}
} finally {$env:PATH=$old}
# Removal needs the INI tools, not the missing runtime members.
Remove-Item "$patch/lfncmp95.386","$patch/compat95.sys"
[IO.File]::WriteAllText("$patch/USER.TXT",'keep')
[IO.File]::WriteAllText("$out/remove.txt","$target`r`n")
Run 'remove' "call `"$Scripts/REMOVE.CMD`" < `"$out/remove.txt`""
$ini=Get-Content "$target/SYSTEM.INI" -Raw
if($ini -match '(?i)lfncmp95|compat95|PATCH\\MOUSE' -or !$ini.Contains('device=USERKEEP.386') -or !$ini.Contains('mouse.drv=mouse.drv')){throw 'Uninstall configuration mismatch'}
if((Get-FileHash "$system/MOUSE.DRV").Hash -ne $original){throw 'Original mouse changed'}
if((Get-Content "$patch/USER.TXT" -Raw) -cne 'keep'){throw 'User content removed'}
if(@(Get-ChildItem $patch -File).Count -ne 1){throw 'Owned payload remains'}
@{passed=$true;scope='Real deployment/INI/PIF with launcher stub; no guest execution';cases=@('missing-member','install','reinstall','four-profiles','missing-launch','remove-missing-trio','preserve-user-original')} |
 ConvertTo-Json | Set-Content "$out/result.json"
