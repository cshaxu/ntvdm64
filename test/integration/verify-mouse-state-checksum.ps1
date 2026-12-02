[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$PackageRoot,
    [Parameter(Mandatory)][string]$Observer,
    [Parameter(Mandatory)][string]$OutputRoot,
    [ValidateSet('State','VisibilityCount','GraphicsVisibility')][string]$Case='State'
)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$out=[IO.Path]::GetFullPath($OutputRoot,$repo)
if(!$out.StartsWith((Join-Path $repo 'build')+'\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $out)) {
    throw 'Require a fresh repository-build evidence directory'
}
$observerPath=(Resolve-Path $Observer).Path
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
New-Item -ItemType Directory -Path $out | Out-Null
Assert-TestEnvironment $observerPath @('private-desktop') "$out/environment.txt"
& "$repo/tools/build-fixtures.cmd" x86 guest-api *> "$out/build.log"
if($LASTEXITCODE){throw 'Mouse probe assembly failed'}
$test = switch ($Case) {
    State { @{ Image='MSTATE.COM'; Marker='MOUSE-STATE-PASS'; Detail='state save/restore, invalid checksum and invalid cookie' } }
    VisibilityCount { @{ Image='MCCOUNT.COM'; Marker='CURSOR-COUNT-PASS'; Detail='visibility count after show, hide and reset' } }
    GraphicsVisibility { @{ Image='MCVIDEO.COM'; Marker='CURSOR-VIDEO-PASS'; Detail='graphics cursor draws and restores VGA pixels' } }
}
$probe=Join-Path "$repo/build/.ninja/fixtures-x86/guest-probes/api" $test.Image
$runtime=$null;$scope=$null;$process=$null
try {
    $runtime=New-PhysicalRuntimeStage $PackageRoot -FreshPackageIdentity -TestFiles @($probe)
    $scope=New-IsolatedPackageScope $runtime
    Save-IsolatedPackageManifest $runtime "$out/manifest.json"
    $binary=Get-PackageBinaryRoot $runtime
    $stagedProbe=Join-Path "$runtime/tests" $test.Image
    Get-FileHash -LiteralPath $probe,$stagedProbe | ConvertTo-Json | Set-Content "$out/probe-inputs.json"
    $start=[Diagnostics.ProcessStartInfo]::new($observerPath)
    $start.UseShellExecute=$false
    $start.CreateNoWindow=$true
    $start.WorkingDirectory=$runtime
    $start.Environment['PATH']=$binary+';'+(Join-Path $env:SystemRoot 'System32')
    $start.Environment['MVDM_OBSERVER_PRIVATE_DESKTOP']='1'
    $start.Environment['MVDM_OBSERVER_INITIAL_GEOMETRY']='80,30'
    $start.Environment['MVDM_OBSERVER_OWN_JOB']='1'
    foreach($arg in @((Join-Path $binary 'run16.exe'),$runtime,"$out/report.txt",$stagedProbe,'--observation-timeout-ms','60000')){
        $start.ArgumentList.Add($arg)
    }
    $process=[Diagnostics.Process]::Start($start)
    if(!$process.WaitForExit(75000)){throw 'Observer timeout'}
    $report=Get-Content "$out/report.txt" -Raw
    $screen=Get-Content "$out/report.txt.console.txt" -Raw
    if($process.ExitCode -ne 0 -or $report -notmatch '(?m)^result=exited\r?$' -or $report -notmatch '(?m)^exit=0x00000000\r?$' -or
       !$screen.Contains($test.Marker)) { throw "Guest INT33 $Case witness failed" }
    if($Case -eq 'State') {
        $checksum=[regex]::Match($screen,'SUM=([0-9A-F]{2}) SAVED=([0-9A-F]{2})')
        if(!$checksum.Success -or $checksum.Groups[1].Value -ne $checksum.Groups[2].Value) {throw 'Mouse saved state checksum differs'}
    }
    "PASS actual INT33 $($test.Detail)" | Set-Content "$out/result.txt"
    Get-Content "$out/result.txt"
} finally {
    if($process){if(!$process.HasExited){$process.Kill();$null=$process.WaitForExit(5000)};$process.Dispose()}
    if($scope){Stop-IsolatedPackageScope $scope}
    if($runtime){Remove-PhysicalRuntimeStage $runtime}
}
