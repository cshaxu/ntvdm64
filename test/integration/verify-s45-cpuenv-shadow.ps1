[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$BuildRoot,
    [Parameter(Mandatory)][string]$RuntimeRoot,
    [Parameter(Mandatory)][string]$Observer,
    [string]$FixturePath = "$PSScriptRoot/../mvdm-host/fixtures/S45-CPUENV-NTVDM.REG",
    [string]$ExpectedTraceCsv = 'LOAD_OK,NT_OPEN_OK,NT_ENUM_OK,NT_ENUM_END,NT_CLOSE',
    [switch]$NoShadow,
    [string[]]$GuestArguments = @('MEM.EXE')
)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$build=[IO.Path]::GetFullPath($BuildRoot)
if(!$build.StartsWith($repo+'\build\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $build)){
    throw 'Require fresh build-owned evidence'
}
$Observer=(Resolve-Path -LiteralPath $Observer).Path
$fixture=if(!$NoShadow){(Resolve-Path -LiteralPath $FixturePath).Path}
New-Item -ItemType Directory $build|Out-Null
. "$repo/test/observation/isolated_package_cleanup.ps1"
Assert-TestEnvironment $Observer @('private-desktop') "$build/environment.txt"
$stage=$null
$scope=$null
$process=$null
try {
    $stage=New-PhysicalRuntimeStage $RuntimeRoot -FreshPackageIdentity
    $scope=New-IsolatedPackageScope $stage
    Save-IsolatedPackageManifest $stage "$build/manifest.json"
    $bin=Get-PackageBinaryRoot $stage
    $shadow=Join-Path $bin 'NTVDM.REG'
    if($fixture){
        Copy-Item -LiteralPath $fixture -Destination $shadow -Force
        if((Get-FileHash -LiteralPath $fixture).Hash -ne (Get-FileHash -LiteralPath $shadow).Hash){
            throw 'Shadow registry input changed during staging'
        }
    } elseif(Test-Path -LiteralPath $shadow){Remove-Item -LiteralPath $shadow}
    $report=Join-Path $build 'observer.txt'
    $trace=Join-Path $build 'registry.log'
    $start=[Diagnostics.ProcessStartInfo]::new($Observer)
    $start.UseShellExecute=$false
    $start.CreateNoWindow=$true
    $start.WorkingDirectory=$bin
    $start.Environment['PATH']="$bin;$env:SystemRoot\system32"
    $start.Environment['MVDM_OBSERVER_PRIVATE_DESKTOP']='1'
    $start.Environment['MVDM_OBSERVER_OWN_JOB']='1'
    $start.Environment['NTVDM_SHADOW_REGISTRY_TRACE']=$trace
    foreach($arg in @("$bin/run16.exe",$bin,$report,'--observation-timeout-ms','30000')+$GuestArguments){
        $start.ArgumentList.Add($arg)
    }
    $process=[Diagnostics.Process]::Start($start)
    if(!$process.WaitForExit(40000)){throw 'Observer timeout'}
    $result=Get-Content -LiteralPath $report -Raw
    if($process.ExitCode -or $result -notmatch '(?m)^result=exited\r?$' -or
       $result -notmatch '(?m)^exit=0x00000000\r?$'){throw 'MEM did not complete normally'}
    $text=Get-Content -LiteralPath "$report.console.txt" -Raw
    if($text -notmatch 'bytes total conventional memory' -or $text -match 'Bad command or filename'){
        throw 'MEM did not produce its established successful guest output'
    }
    $actual=@(Get-Content -LiteralPath $trace)
    $missing=@($ExpectedTraceCsv.Split(',').Trim() | Where-Object {$_ -and $_ -notin $actual})
    if($missing.Count){throw "Original-reader trace lacks: $($missing -join ', ')"}
    'S45_SHADOW_REGISTRY_REAL_WORKER_OK'
} finally {
    if($process){
        if(!$process.HasExited){$process.Kill();$null=$process.WaitForExit(5000)}
        $process.Dispose()
    }
    try {if($scope){Stop-IsolatedPackageScope $scope}}
    finally {if($stage){Remove-PhysicalRuntimeStage $stage}}
}
