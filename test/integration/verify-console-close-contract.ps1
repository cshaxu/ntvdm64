[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Observer,
    [Parameter(Mandatory)][string]$BuildRoot,
    [Parameter(Mandatory)][string]$PackageRoot,
    [Parameter(Mandatory)][string]$LogRoot,
    [Parameter(Mandatory)][string]$Prefix
)
$ErrorActionPreference='Stop'
if($Prefix -notmatch '^[a-z0-9-]+$'){throw 'Invalid prefix'}
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$logs=[IO.Path]::GetFullPath($LogRoot)
if(!$logs.StartsWith($repo+'\build\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $logs)){
    throw 'Require a fresh build-owned evidence directory'
}
$Observer=(Resolve-Path -LiteralPath $Observer).Path
$BuildRoot=(Resolve-Path -LiteralPath $BuildRoot).Path
$null=New-Item -ItemType Directory -Path $logs
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
Assert-TestEnvironment $Observer @('private-desktop') (Join-Path $logs 'environment.txt')
$stage=$null;$scope=$null
$desktop=$env:MVDM_OBSERVER_PRIVATE_DESKTOP
$job=$env:MVDM_OBSERVER_OWN_JOB
function Check([string]$file,[string]$name,[string]$mode,[string]$expected){
    $report=Join-Path $logs "$Prefix-$name.txt"
    if(Test-Path -LiteralPath $report){throw 'Use a fresh report prefix'}
    $extra=@();if($mode){$extra=@($mode)}
    & $Observer (Join-Path $BuildRoot $file) $stage $report --observation-timeout-ms 20000 @extra
    if($LASTEXITCODE){throw "Observer failed $name; see $report"}
    $observation=Get-Content -LiteralPath $report -Raw
    if($observation -notmatch '(?m)^result=exited\r?$' -or $observation -notmatch "(?m)^exit=0x$expected\s*$"){
        throw "Failed $name; see $report and its .console.txt"
    }
    if((Get-Content -LiteralPath ($report+'.console.txt') -Raw) -notmatch 'PASS'){
        throw "Missing test assertion output: $name"
    }
    Write-Output "PASS $name"
}
try {
    $stage=New-PhysicalRuntimeStage $PackageRoot -FreshPackageIdentity
    $scope=New-IsolatedPackageScope $stage
    $env:MVDM_OBSERVER_PRIVATE_DESKTOP='1'
    $env:MVDM_OBSERVER_OWN_JOB='1'
    # The callback is a test substitute; real guest closure is tested separately.
    Check console-client-test.exe callback '' 00000049
    Check console-client-test.exe hung-callback --close-hang c000013a
    Check console-client-test.exe pipe-error --broken-pipe 00000000
    $source=Get-Content (Join-Path $PSScriptRoot '..\adapter-basesrv\base_service_reservation_test.c') -Raw
    $block=[regex]::Match($source,'static const char \*modes\[\]=\{([\s\S]*?)\};').Groups[1].Value
    if(!$block){throw 'Missing service fixture mode catalogue'}
    $modes=@('')+@([regex]::Matches($block,'"(--[a-z-]+)"') |
        ForEach-Object {$_.Groups[1].Value} | Where-Object {$_ -ne '--reservation-child'})
    foreach($mode in $modes){
        $name=if($mode){$mode.TrimStart('-')}else{'default'}
        Check basesrv-service-reservation-test.exe "service-$name" $mode 00000000
    }
}finally{
    $env:MVDM_OBSERVER_PRIVATE_DESKTOP=$desktop
    $env:MVDM_OBSERVER_OWN_JOB=$job
    if($scope){Stop-IsolatedPackageScope $scope}
    if($stage){Remove-PhysicalRuntimeStage $stage}
}
