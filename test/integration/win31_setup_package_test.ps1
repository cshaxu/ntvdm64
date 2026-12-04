param(
    [Parameter(Mandatory)][string]$PackageRoot,
    [Parameter(Mandatory)][string]$InstallRoot,
    [Parameter(Mandatory)][string]$RepositoryRoot
)
$ErrorActionPreference = 'Stop'
$package = (Resolve-Path -LiteralPath $PackageRoot).Path.TrimEnd('\')
$install = (Resolve-Path -LiteralPath $InstallRoot).Path.TrimEnd('\')
$repo = (Resolve-Path -LiteralPath $RepositoryRoot).Path.TrimEnd('\')
$payload = Join-Path $package 'PATCH'
foreach($name in @('SETUP.CMD','PIF.EXE','INI.EXE','DRVCFG.CMD','WIN.CMD','HASH.EXE','INSIGNIA.386','NTVDM64.386')) {
    if(!(Test-Path -LiteralPath (Join-Path $payload $name) -PathType Leaf)) {throw "Missing package payload: $name"}
}
if((Get-FileHash (Join-Path $install 'SYSTEM/MOUSE.DRV')).Hash -ne
   (Get-FileHash (Join-Path $repo 'assets/release/MOUSE.DRV')).Hash){
 throw 'Installed mouse does not match the released addon installed by Setup'
}
foreach($forbidden in @('PATCHSET.EXE','KRNL386-ADAPTED.EXE','WIN386-ADAPTED.EXE','KRNL386-RETAIL.EXE','WIN386-RETAIL.EXE','WORK','TEMP','configure-launch.ps1','run-setup.ps1','WIN31-TEMPLATE.PIF','WIN386-ADAPTATION.JSON','addon-files.json')) {
    if(Test-Path -LiteralPath (Join-Path $payload $forbidden)) {throw "Package retains non-delivery payload: $forbidden"}
}
$runner=Get-Content -LiteralPath (Join-Path $payload 'SETUP.CMD') -Raw
if(!$runner.Contains('call run16 command /c SETUP.EXE')) {throw 'Setup runner does not use the synchronous DOS COMMAND entry'}
if(!(Get-Content (Join-Path $payload 'WIN.CMD') -Raw).Contains('PIF.EXE" create') -or $runner.Contains('PATCHSET.EXE" --win31')) {throw 'Setup runner must generate profiles without repatching installed guests'}
foreach($name in 'WIN.CMD','DRVCFG.CMD','PIF.EXE','INI.EXE','INSIGNIA.386','NTVDM64.386'){
 if((Get-FileHash (Join-Path $install "PATCH/$name")).Hash -ne (Get-FileHash (Join-Path $payload $name)).Hash){throw "Installed payload differs: $name"}
}
foreach($name in 'WINSTD.CMD','WIN386.CMD','MULTITASK.CMD'){if(Test-Path (Join-Path $install "PATCH/$name")){throw "Obsolete installed launcher: $name"}}
$forbiddenRoots = @($package)
# A build-owned installation fixture may deliberately live under the
# repository's build tree.  Its self-contained profiles must name the
# installation root, not be rejected merely because that root shares the
# repository prefix.  For an external installation, retain the repository
# dependency check.
if(!$install.StartsWith($repo + '\',[StringComparison]::OrdinalIgnoreCase)) {
    $forbiddenRoots += $repo
}
foreach($file in @(Get-ChildItem -LiteralPath (Join-Path $install 'PATCH') -File | Where-Object {$_.Extension -in @('.CMD','.NT','.PIF')})) {
    $bytes = [IO.File]::ReadAllBytes($file.FullName)
    $text = [Text.Encoding]::ASCII.GetString($bytes)
    # An installation may be nested under the media directory during a
    # contained test. Its own paths are valid; references to other media
    # paths must still be rejected.
    $text = [regex]::Replace($text, [regex]::Escape($install), '<INSTALL>',
        [Text.RegularExpressions.RegexOptions]::IgnoreCase)
    if(@($forbiddenRoots | Where-Object {$text.Contains($_)}).Count -ne 0 -or $text -match '(?i)\\WORK(?:\\|\z)') {throw "Installed payload depends on package/repository/scratch: $($file.Name)"}
}
'PASS clean package payload and self-contained installed profiles'
