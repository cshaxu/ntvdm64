[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Observer,
    [Parameter(Mandatory)][string]$PackageRoot,
    [Parameter(Mandatory)][string]$LogRoot,
    [Parameter(Mandatory)][string]$LogPrefix,
    [ValidateRange(1,100)][int]$Iterations=4
)
$ErrorActionPreference='Stop'
if($LogPrefix -notmatch '^[a-z0-9-]+$'){throw 'Invalid log prefix'}
$PackageRoot=(Resolve-Path -LiteralPath $PackageRoot).Path
$Observer=(Resolve-Path -LiteralPath $Observer).Path
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
$log=[IO.Path]::GetFullPath($LogRoot)
if(!$log.StartsWith((Join-Path $repo 'build')+'\',[StringComparison]::OrdinalIgnoreCase) -or
   (Test-Path -LiteralPath $log)){throw 'Use a fresh build-owned log root'}
New-Item -ItemType Directory -Path $log|Out-Null
Assert-TestEnvironment $Observer @('private-desktop') "$log/environment.txt"
$oldPrivate=$env:MVDM_OBSERVER_PRIVATE_DESKTOP
try {
    $env:MVDM_OBSERVER_PRIVATE_DESKTOP='1'
    for($iteration=1;$iteration -le $Iterations;$iteration++){
        foreach($case in @('direct-mem','mem','native-zero')){
            # A new broker, frontend and worker for every case. Warm successes
            # cannot stand in for startup coverage. The observer captures live
            # child stacks on timeout before this exact-package cleanup.
            $stage=$null;$scope=$null
            try {
                $stage=New-PhysicalRuntimeStage $PackageRoot -FreshPackageIdentity
                $scope=New-IsolatedPackageScope $stage
                Save-IsolatedPackageManifest $stage "$log/$LogPrefix-$iteration-$case.manifest.json"
                & "$repo/tools/audit/Verify-CommandExitStatus.ps1" `
                    -Observer $Observer -PackageRoot $stage -LogRoot $log -OrdinaryFrontend `
                    -LogPrefix "$LogPrefix-$iteration-$case" -Cases $case
            } finally {
                try {if($scope){Stop-IsolatedPackageScope $scope}}
                finally {if($stage){Remove-PhysicalRuntimeStage $stage}}
            }
        }
    }
    Write-Output "PASS $($Iterations*3) isolated cold starts"
} finally {$env:MVDM_OBSERVER_PRIVATE_DESKTOP=$oldPrivate}
