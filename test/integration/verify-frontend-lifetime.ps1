[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Observer,
    [Parameter(Mandatory)][string]$PackageRoot,
    [string]$FixtureRoot,
    [Parameter(Mandatory)][string]$EvidenceRoot,
    [Parameter(Mandatory)][string]$LogPrefix,
    [switch]$ExpandedFaults,
    [switch]$Window,
    [ValidateSet('normal','frontend','launcher','worker')][string[]]$Cases
)
$ErrorActionPreference='Stop'
if($LogPrefix -notmatch '^[a-z0-9-]+$'){throw 'Invalid log prefix'}
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
$Observer=(Resolve-Path $Observer).Path
$PackageRoot=(Resolve-Path $PackageRoot).Path
$EvidenceRoot=[IO.Path]::GetFullPath($EvidenceRoot)
$build=(Join-Path $repo 'build')+'\'
if(!$EvidenceRoot.StartsWith($build,[StringComparison]::OrdinalIgnoreCase)){
    throw 'Use a build-owned evidence directory'
}
if(Test-Path $EvidenceRoot){throw 'Use fresh evidence'}
$fixtureRoot=if($FixtureRoot){(Resolve-Path $FixtureRoot).Path}else{Join-Path $build '.ninja\fixtures-x64'}
$inputs=@((Join-Path $fixtureRoot 'NOIOLIFE.EXE'),(Join-Path $fixtureRoot 'guest-probes\frontend-lifetime\NOIO.COM'))
foreach($path in $inputs){
    if(!(Test-Path -LiteralPath $path -PathType Leaf)){throw "Missing $path; run tools\build-fixtures.cmd x64 frontend-lifetime"}
}
$markers=@('NIOREADY','NIOGO','NIODONE','NIOPID','NIOROOT','NIOMEM')
$null=New-Item -ItemType Directory -Path $EvidenceRoot
Assert-TestEnvironment $Observer @('private-desktop') "$EvidenceRoot/environment.txt"
$inputs | Get-FileHash | Select-Object Path,Hash|ConvertTo-Json|Set-Content "$EvidenceRoot/inputs.json"
$oldPrivate=$env:MVDM_OBSERVER_PRIVATE_DESKTOP
$oldWindow=$env:MVDM_LIFETIME_WINDOW
$oldResult=$env:MVDM_LIFETIME_RESULT
try {
    $env:MVDM_OBSERVER_PRIVATE_DESKTOP='1'
    if($Window){$env:MVDM_LIFETIME_WINDOW='1'}else{Remove-Item Env:MVDM_LIFETIME_WINDOW -ErrorAction SilentlyContinue}
    $selected=@('normal','frontend','launcher','worker')
    # Expanded coverage adds an independent session to every case. The retired
    # ConPTY-host fault is not an NTVWM-worker fault and is not counted as passed.
    if($Cases){$selected=@($selected | Where-Object {$_ -in $Cases})}
    if(!$selected.Count){throw 'No selected cases'}
    foreach($case in $selected){
        $report=Join-Path $EvidenceRoot "$LogPrefix-$case.txt"
        $stage=$null;$scope=$null;$gateRoot=$null
        try {
            $assertions="$report.assertions.txt"
            $env:MVDM_LIFETIME_RESULT=$assertions
            $stage=New-PhysicalRuntimeStage $PackageRoot -FreshPackageIdentity -TestFiles $inputs
            $scope=New-IsolatedPackageScope $stage
            Save-IsolatedPackageManifest $stage "$report.manifest.json"
            $gateRoot=Join-Path $stage 'logs'
            $null=New-Item -ItemType Directory -Path $gateRoot
            $fixture=Join-Path $stage 'tests\NOIOLIFE.EXE'
            $scope.Paths+=$fixture
            $arguments=@($fixture,$stage,$report,
                '--observation-timeout-ms',$(if($ExpandedFaults){'45000'}else{'30000'}))
            if($case -ne 'frontend' -or $ExpandedFaults){$arguments+= $(if($case -eq 'normal'){'--normal'}else{"--$case-loss"})}
            if($ExpandedFaults){$arguments+='--isolation'}
            & $Observer @arguments
            if($LASTEXITCODE){throw "Observer failed for $case"}
            $record=Get-Content $report -Raw
            $facts=if(Test-Path -LiteralPath $assertions){Get-Content -LiteralPath $assertions -Raw}else{''}
            if($record -notmatch '(?m)^result=exited\r?$' -or
               $record -notmatch '(?m)^exit=0x00000000\r?$' -or
               $facts -notmatch '(?m)^PASS '){
                throw "Lifetime assertion failed for $case; inspect $report"
            }
            if($Window -and !$facts.Contains('tested frontend has actual visible Window before lifecycle transition')){
                throw "Missing actual Window before fault: $case"
            }
            if($ExpandedFaults -and !$facts.Contains('distinct unrelated character frontend and native target survive')){
                throw "Missing unrelated-session survival assertion: $case"
            }
            Write-Output "PASS frontend lifetime $case (real fixture assertions and output)"
        } finally {
            try {
                if($scope){Stop-IsolatedPackageScope $scope}
                if($gateRoot){foreach($name in $markers){
                    $source=Join-Path $gateRoot $name
                    if(Test-Path -LiteralPath $source){Copy-Item -LiteralPath $source -Destination (Join-Path $EvidenceRoot "$case-$name")}
                }}
            } finally {if($stage){Remove-PhysicalRuntimeStage $stage}}
        }
    }
} finally {
    $env:MVDM_OBSERVER_PRIVATE_DESKTOP=$oldPrivate
    $env:MVDM_LIFETIME_WINDOW=$oldWindow
    $env:MVDM_LIFETIME_RESULT=$oldResult
}
