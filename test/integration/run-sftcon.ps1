[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidateSet('SFTTEST','NODRIVER','WINSTD','WIN386')][string]$Case,
    [Parameter(Mandatory)][string]$PackageRoot,
    [Parameter(Mandatory)][string]$Observer,
    [Parameter(Mandatory)][string]$OutputRoot,
    [string]$InstallSource,
    [string]$ProbeInstallRoot
)

$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$out=[IO.Path]::GetFullPath($OutputRoot)
$package=(Resolve-Path -LiteralPath $PackageRoot).Path
$observerPath=(Resolve-Path -LiteralPath $Observer).Path
if(!$out.StartsWith($repo+'\build\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path -LiteralPath $out)){
    throw 'Fresh repository build output required'
}
if($Case -in 'WINSTD','WIN386'){
    if(!$InstallSource){throw 'Supply the installed Win31 source for Windows cases'}
    $desktopCase=if($Case -eq 'WINSTD'){'win31-standard'}else{'win31-enhanced'}
    $arguments=@{Case=$desktopCase;InstallSource=$InstallSource;PackageRoot=$package;Observer=$observerPath;OutputRoot=$out}
    if($ProbeInstallRoot){$arguments.ProbeInstallRoot=$ProbeInstallRoot}
    & "$PSScriptRoot/verify-guest-desktop-startup.ps1" @arguments
    return
}

# Keep the existing aliases while the Windows desktop integration gate is migrated.
& node "$PSScriptRoot/verify-sftcon.mjs" --case $Case --package-root $package `
    --observer $observerPath --output-root $out
exit $LASTEXITCODE
