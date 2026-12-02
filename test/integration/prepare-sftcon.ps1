param(
 [string]$SourceRoot='O:\W31',
 [string]$Destination='O:\winnt\tests\SFT31'
)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$build=Join-Path $repo 'build/.ninja/addon/sftcon'
$dest=[IO.Path]::GetFullPath($Destination).TrimEnd('\')
if(!$dest.StartsWith('O:\winnt\tests\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $dest)) {throw 'A fresh directory under O:\winnt\tests is required'}
$source=(Resolve-Path $SourceRoot).Path.TrimEnd('\')
$expected=@{
 'KRNL386.EXE'='75E931AE000FB7C70CF686DA6F7D3FCB032FDC0E0A4E3187ED68179B85E2CD4A'
 'WIN386.EXE'='C67E667E25E91C65EFB5ACDDEC437DA8B586037DA7DE502228CA8FBD806CF3F8'
}
foreach($name in $expected.Keys) {
 if((Get-FileHash "$source/SYSTEM/$name").Hash -ne $expected[$name]) {throw "Unrecognized source $name"}
}
New-Item -ItemType Directory -Force $build | Out-Null
& "$repo/src/addon/sftcon-sys/build.cmd"
if($LASTEXITCODE){throw 'Driver assembly failed'}
& nasm -f bin "$repo/test/integration/sftcon_probe.asm" -o "$build/SFTTEST.COM"
if($LASTEXITCODE){throw 'Probe assembly failed'}
Copy-Item -LiteralPath $source -Destination $dest -Recurse
$enc=[Text.Encoding]::GetEncoding(28591)
foreach($file in Get-ChildItem $dest -Recurse -File | Where-Object Extension -in '.INI','.NT','.CMD') {
 $text=[IO.File]::ReadAllText($file.FullName,$enc)
 $text=$text.Replace($source,$dest,[StringComparison]::OrdinalIgnoreCase)
 [IO.File]::WriteAllText($file.FullName,$text,$enc)
}
$pif="$dest/PATCH/PIF.EXE"
foreach($file in Get-ChildItem $dest -Recurse -Filter '*.PIF') {
 & $pif replace-root $file.FullName --from $source --to $dest
 if($LASTEXITCODE){throw 'PIF path rebase failed'}
}
foreach($file in Get-ChildItem $dest -Filter '*.GRP') {
 & "$repo/assets/release/GRP.EXE" replace-root $file.FullName --root $dest
 if($LASTEXITCODE){throw 'Program group rebase failed'}
}
# Restore only SFT probe instructions. Retain the existing DOS classification
# byte at KRNL386+3Dh. Verify the reconstructed retail identities before write.
$krnl=[IO.File]::ReadAllBytes("$dest/SYSTEM/KRNL386.EXE")
$original=[byte[]](0x33,0xdb,0x3c,0x0a,0x73,0x22,0x3c,0x03,0x77,0x12,0xbb,0x38,0,0x80,0xfc,0,0x74,0x16,0xbb,0x35,0,0x80,0xfc,0x1f,0x76,0x0e,0xeb,0,0x50,0xe8,0x23,0,0x8b,0xd8,0x58,0x83,0xfb,0xff,0x74,0x0b)
[Array]::Copy($original,0,$krnl,0xcfed,$original.Length)
$krnl[0x3d]=4
function Hash([byte[]]$bytes){[Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($bytes))}
if((Hash $krnl) -ne 'FBEAF672EE9E917318CE8FCD1D560DB805DBFADF4777039ABBAAFF1A9C75B980'){throw 'Retail kernel restoration mismatch'}
$krnl[0x3d]=0
[IO.File]::WriteAllBytes("$dest/SYSTEM/KRNL386.EXE",$krnl)
$win=[IO.File]::ReadAllBytes("$dest/SYSTEM/WIN386.EXE")
[Array]::Copy([byte[]](0x6a,0,0x6a,4,0xcd,0x20,0xa9,0,1,0),0,$win,407661,10)
if((Hash $win) -ne '6006860AE1003114583D70A1C6447247E1280A99633202912092A5F06A0C22A5'){throw 'Retail WIN386 restoration mismatch'}
[IO.File]::WriteAllBytes("$dest/SYSTEM/WIN386.EXE",$win)
$patch="$dest\PATCH"
Copy-Item "$build/SFTCON.SYS","$build/SFTTEST.COM" $patch
$config="dos=high, umb`r`ndevice=%SystemRoot%\system32\himem.sys`r`nfiles=128`r`ndevice=$patch\SFTCON.SYS`r`n"
[IO.File]::WriteAllText("$patch/CONFIG.NT",$config,$enc)
[IO.File]::WriteAllText("$patch/NODRV.NT",$config.Replace("device=$patch\SFTCON.SYS`r`n",''),$enc)
$auto="@echo off`r`nSET TEMP=$patch\TEMP`r`nSET TMP=$patch\TEMP`r`nSET PATH=$dest;$dest\SYSTEM;%SystemRoot%\system32`r`n"
[IO.File]::WriteAllText("$patch/AUTOEXEC.NT",$auto,$enc)
New-Item -ItemType Directory -Force "$patch/TEMP" | Out-Null
foreach($case in @(@('WIN386','WIN.COM','/3','CONFIG.NT'),@('WINSTD','WIN.COM','/S','CONFIG.NT'),@('SFTTEST','PATCH\SFTTEST.COM','','CONFIG.NT'),@('NODRIVER','PATCH\SFTTEST.COM','','NODRV.NT'))) {
 & $pif create "$patch/$($case[0]).PIF" --title "SFTCON $($case[0])" --program "$dest\$($case[1])" --directory $dest --arguments $case[2] --config "$patch\$($case[3])" --autoexec "$patch\AUTOEXEC.NT" --close-on-exit --w386-max-xms 65535 --w386-flags 0x1003 --nt31-flags 1
 if($LASTEXITCODE){throw 'PIF creation failed'}
}
$launcher=@'
@echo off
setlocal
set "TEMP=%~dp0TEMP"
set "TMP=%TEMP%"
set "MODE=WIN386"
if /i "%~1"=="/S" set "MODE=WINSTD"
if /i "%~1"=="/TEST" set "MODE=SFTTEST"
pushd "%~dp0.." || exit /b 2
call O:\winnt\system32\run16.exe "%~dp0%MODE%.PIF"
set "RESULT=%errorlevel%"
popd
exit /b %RESULT%
'@
# Replace the copied profile generator so it cannot remove the test driver.
[IO.File]::WriteAllText("$patch/WIN.CMD",$launcher.Replace("`n","`r`n"),$enc)
$receipt=[ordered]@{source=$source;destination=$dest;sourceUnchanged=$true;dosonly=0;kernelSftPatch=$false;win386SftPatch=$false;kernelClassificationByteRetained=$true;files=@()}
foreach($path in @("$dest/SYSTEM/KRNL386.EXE","$dest/SYSTEM/WIN386.EXE","$patch/SFTCON.SYS","$patch/SFTTEST.COM")) {
 $receipt.files+=@{path=$path;sha256=(Get-FileHash $path).Hash;length=(Get-Item $path).Length}
}
foreach($name in $expected.Keys){if((Get-FileHash "$source/SYSTEM/$name").Hash -ne $expected[$name]){throw 'Source installation changed'}}
$receipt | ConvertTo-Json -Depth 5 | Set-Content "$build/preparation.json"
$receipt | ConvertTo-Json -Depth 5
