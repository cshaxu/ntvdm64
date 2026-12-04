[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Observer,
    [Parameter(Mandatory)][string]$PackageRoot,
    [Parameter(Mandatory)][string]$BuildRoot,
    [switch]$TraceHandoff
)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$build=[IO.Path]::GetFullPath($BuildRoot)
if(!$build.StartsWith($repo+'\build\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $build)){
    throw 'Require a fresh build-owned evidence root'
}
$observerPath=(Resolve-Path $Observer).Path
New-Item -ItemType Directory $build|Out-Null
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
Assert-TestEnvironment $observerPath @('private-desktop') "$build/environment.txt"
& "$repo/tools/build-fixtures.cmd" x86 native-guest-output *> "$build/build.log"
if($LASTEXITCODE){throw 'Native output fixture compile failed'}
& "$repo/tools/test/prepare-test-inputs.cmd" $build "$repo/build/.ninja/fixtures-x86/native-guest-output.exe" CG.EXE "$repo/build/.ninja/fixtures-x86/native-guest-output.bat" CG.BAT
if($LASTEXITCODE){throw 'Native output input preparation failed'}
$stage=$null;$scope=$null;$process=$null
try {
    $stage=New-PhysicalRuntimeStage $PackageRoot -FreshPackageIdentity -TestInBinary -TestFiles @("$build/CG.EXE","$build/CG.BAT")
    $binary=Get-PackageBinaryRoot $stage
    $tests=Join-Path $binary 'tests'
    $scope=New-IsolatedPackageScope $stage
    Save-IsolatedPackageManifest $stage "$build/manifest.json"
    Get-FileHash -LiteralPath "$build/CG.EXE","$build/CG.BAT","$tests/CG.EXE","$tests/CG.BAT" |
        ConvertTo-Json | Set-Content "$build/probe-inputs.json"
    $report=Join-Path $build 'observer.txt'
    $start=[Diagnostics.ProcessStartInfo]::new($observerPath)
    $start.UseShellExecute=$false
    $start.CreateNoWindow=$true
    $start.WorkingDirectory=$binary
    $start.Environment['PATH']="$binary;$env:SystemRoot\System32;$env:SystemRoot"
    $start.Environment['MVDM_OBSERVER_PRIVATE_DESKTOP']='1'
    $start.Environment['MVDM_OBSERVER_OWN_JOB']='1'
    $null=$start.Environment.Remove('MVDM_S34_TRACE_PATH')
    if($TraceHandoff){$start.Environment['MVDM_S34_TRACE_PATH']="$build/handoff.txt"}
    foreach($arg in @("$binary/run16.exe",$binary,$report,'--observation-timeout-ms','60000',"$tests/CG.EXE","$build/native.txt")){
        $start.ArgumentList.Add($arg)
    }
    $process=[Diagnostics.Process]::Start($start)
    if(!$process.WaitForExit(75000)){throw 'Observer timeout'}
    if($process.ExitCode){throw 'Observer failed'}
    $record=Get-Content $report -Raw
    $screen=Get-Content "$report.console.txt" -Raw
    if($record -notmatch '(?m)^result=exited\r?$' -or $record -notmatch '(?m)^exit=0x00000025\r?$'){
        throw 'Native/guest completion failed'
    }
    $text=($screen -replace '(?m)^\[\d+\] ','') -replace '\s',''
    # The ready/done gates establish when the write happens. Buffered DOS and
    # native output may occupy the final screen in different orders.
    foreach($marker in 'NATIVE-BASE','DOS-INTERVAL','NATIVE-DURING-DOS','DOS-RESUMED','NATIVE-AFTER-DOS','PASSREAL-GUEST-CONCURRENTresult=0'){
        if(!$text.Contains($marker)){throw "Missing actual visible output: $marker"}
    }
    'PASS real COMMAND batch plus concurrent native output; DOS=0 native=37'|Set-Content "$build/result.txt"
} finally {
    if($process){if(!$process.HasExited){$process.Kill();$null=$process.WaitForExit(5000)};$process.Dispose()}
    try {if($scope){Stop-IsolatedPackageScope $scope}} finally {
        if($stage){
            foreach($name in 'CGREADY','CGDONE'){
                $path=Join-Path $tests $name
                if(Test-Path $path){Copy-Item $path (Join-Path $build $name)}
            }
            Remove-PhysicalRuntimeStage $stage
        }
    }
}
