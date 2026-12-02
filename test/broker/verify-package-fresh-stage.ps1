[CmdletBinding()]
param([Parameter(Mandatory)][string]$PackageRoot,
      [Parameter(Mandatory)][string]$RpcProbe,
      [Parameter(Mandatory)][string]$Observer,
      [Parameter(Mandatory)][string]$OutputRoot,
      [Parameter(Mandatory)][string]$TempRoot)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
. "$repo/test/observation/isolated_package_cleanup.ps1"
$output=[IO.Path]::GetFullPath($OutputRoot)
$build=[IO.Path]::GetFullPath((Join-Path $repo 'build'))+'\'
if(!$output.StartsWith($build,[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $output)) {
    throw 'Use a fresh repository-build evidence directory'
}
New-Item -ItemType Directory -Path $output | Out-Null
$probe=Join-Path $output 'rpc-probe.exe'
Copy-Item -LiteralPath $RpcProbe -Destination $probe
$stages=@();$scopes=@()
try {
    foreach($i in 0..1) {
        $stage=New-PhysicalRuntimeStage $PackageRoot -FreshPackageIdentity -TestFiles @($probe) -BindTestIdentity
        $stages+=,$stage
        $scopes+=,(New-IsolatedPackageScope $stage)
    }
    & "$PSScriptRoot/verify-package-isolation.ps1" -PackageA $stages[0] -PackageB $stages[1] -OutputRoot (Join-Path $output 'rpc')
    & "$PSScriptRoot/verify-package-session-isolation.ps1" -PackageA $stages[0] -PackageB $stages[1] `
        -Observer $Observer -OutputRoot (Join-Path $output 'dos') -TempRoot $TempRoot -Kind dos
    'PASS independently identified test stages from one baseline'
} finally {
    foreach($scope in $scopes){Stop-IsolatedPackageScope $scope}
    foreach($stage in $stages){Remove-PhysicalRuntimeStage $stage}
}
