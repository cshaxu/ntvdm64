[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Observer,
    [Parameter(Mandatory)][string]$BuildRoot,
    [Parameter(Mandatory)][string]$Prefix,
    [Parameter(Mandatory)][string]$PackageRoot,
    [string]$FixtureRoot,
    [switch]$NativeBatch
)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../..')).Path
$build=[IO.Path]::GetFullPath($BuildRoot)
if(!$build.StartsWith((Join-Path $repo 'build')+'\',[StringComparison]::OrdinalIgnoreCase) -or
   (Test-Path -LiteralPath $build)){throw 'Use fresh repository-build evidence'}
if($Prefix -notmatch '^[a-z0-9-]+$'){throw 'Invalid evidence prefix'}
$Observer=(Resolve-Path -LiteralPath $Observer).Path
if(!$FixtureRoot){$FixtureRoot=Join-Path $repo 'build/.ninja/fixtures-x86/guest-probes/command'}
$batchName=if($NativeBatch){'S2NN.BAT'}else{'S2NZ.BAT'}
$inputs=@(Join-Path $FixtureRoot 'S2EXIT7.COM'; Join-Path $FixtureRoot $batchName)
foreach($inputFile in $inputs){
    if(!(Test-Path -LiteralPath $inputFile -PathType Leaf)){
        throw "Missing COMMAND fixture $inputFile; run tools\build-fixtures.cmd x86 guest-command"
    }
}
$report=Join-Path $build "$Prefix.txt"
$batch="tests\$batchName"
$priorDesktop=$env:MVDM_OBSERVER_PRIVATE_DESKTOP
$priorPath=$env:PATH
$stage=$null;$scope=$null
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
try {
    $stage=New-PhysicalRuntimeStage $PackageRoot -FreshPackageIdentity -TestFiles $inputs
    $scope=New-IsolatedPackageScope $stage
    $binary=Get-PackageBinaryRoot $stage
    $null=New-Item -ItemType Directory -Path $build
    Save-IsolatedPackageManifest $stage (Join-Path $build 'stage-manifest.json')
    $env:PATH=$binary+';'+(Join-Path $env:SystemRoot 'System32')
    $env:MVDM_OBSERVER_PRIVATE_DESKTOP='1'
    $argsList=@((Join-Path $binary 'run16.exe'),$stage,$report,(Join-Path $binary 'COMMAND.COM'),
        '--observation-timeout-ms','40000')
    if($NativeBatch){
        # Interactive COMMAND sends the BAT to native CMD. The BAT uses
        # Run16 explicitly for each DOS COM and MEM, then COMMAND resumes.
        $argsList+=@('--observe-console-input-text',($batch+[char]13+'exit'+[char]13))
        $expected='00000001'
    } else {
        # COMMAND /c owns both DOS EXEC operations and interprets ERRORLEVEL.
        $argsList+=@('/c',$batch)
        $expected='00000000'
    }
    & $Observer @argsList
    if($LASTEXITCODE){throw 'Observer failed'}
    $result=Get-Content -LiteralPath $report -Raw
    if($result -notmatch '(?m)^result=exited\r?$' -or $result -notmatch "(?m)^exit=0x$expected\r?$"){
        throw "COMMAND did not finish with expected code $expected"
    }
    if($NativeBatch -and $result -notmatch '(?m)^scripted-console-input=delivered\r?$'){
        throw 'Interactive COMMAND did not receive the scripted batch and exit'
    }
    $screen=Get-Content -LiteralPath ($report+'.console.txt') -Raw
    $next=0
    foreach($marker in @('S38_EXEC_CHILD_TAIL_OK','S2-DOS-EXIT-7-RETAINED',
        'S38_FAIL_EXEC_CHILD_TAIL','S2-DOS-EXIT-99-RETAINED',
        'bytes total conventional memory','S2-DOS-AFTER-NONZERO')){
        $index=$screen.IndexOf($marker,$next,[StringComparison]::Ordinal)
        if($index -lt 0){throw "Missing or out-of-order guest output: $marker"}
        $next=$index+$marker.Length
    }
    if($screen.Contains('S2-DOS-NONZERO-FAILED')){throw 'Guest errorlevel assertion failed'}
    "PASS: DOS exits 7 and 99 retain errorlevel; subsequent MEM runs; COMMAND returns $expected"
} finally {
    try {if($scope){Stop-IsolatedPackageScope $scope}}
    finally {
        $env:PATH=$priorPath
        $env:MVDM_OBSERVER_PRIVATE_DESKTOP=$priorDesktop
        if($stage){Remove-PhysicalRuntimeStage $stage}
    }
}
