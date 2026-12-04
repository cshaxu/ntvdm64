param([Parameter(Mandatory)][string]$BuildRoot)
$ErrorActionPreference='Stop'
$repo=[IO.Path]::GetFullPath("$PSScriptRoot/../..")
& "$repo/tools/build-addon.cmd" ini
if($LASTEXITCODE){throw 'INI build failed'}
& python "$repo/test/addon/ini/verify.py" --tool "$repo/build/.ninja/addon/ini/ini.exe" --out $BuildRoot
if($LASTEXITCODE){throw 'INI contract or driver policy test failed'}
