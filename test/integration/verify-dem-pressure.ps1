[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$PackageRoot,
    [Parameter(Mandatory)][string]$Observer,
    [Parameter(Mandatory)][string]$OutputRoot,
    [ValidateSet('NoDelete','NoPressure','Deleted')][string]$Case='NoDelete'
)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$out=[IO.Path]::GetFullPath((Join-Path $repo $OutputRoot))
if(!$out.StartsWith((Join-Path $repo 'build')+'\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $out)) {
    throw 'Require a fresh repository-build evidence directory'
}
$observerPath=(Resolve-Path $Observer).Path
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
$probe="$repo/build/.ninja/fixtures-x86/guest-probes/profiles/DEM-$Case.COM"
if(!(Test-Path -LiteralPath $probe -PathType Leaf)){
    throw 'Build the DEM variants with tools\build-fixtures.cmd x86 guest-profiles'
}
New-Item -ItemType Directory -Path $out | Out-Null
$input=Join-Path $out 'DEMRESET.COM'
Copy-Item -LiteralPath $probe -Destination $input
$runtime=$null;$scope=$null;$process=$null
$names=@('PATH','MVDM_OBSERVER_PRIVATE_DESKTOP','MVDM_OBSERVER_INITIAL_GEOMETRY')
$saved=@{};foreach($name in $names){$saved[$name]=[Environment]::GetEnvironmentVariable($name)}
try {
    $runtime=New-PhysicalRuntimeStage $PackageRoot -FreshPackageIdentity -TestFiles @($input)
    $scope=New-IsolatedPackageScope $runtime
    $env:PATH="$runtime/system32;"+(Join-Path $env:SystemRoot 'System32')
    $env:MVDM_OBSERVER_PRIVATE_DESKTOP='1'
    $env:MVDM_OBSERVER_INITIAL_GEOMETRY='80,30'
    $arguments=@("$runtime/system32/run16.exe","$runtime/tests","$out/report.txt","$runtime/tests/DEMRESET.COM",'--observation-timeout-ms','60000')
    $process=Start-Process -FilePath $observerPath -ArgumentList $arguments -WorkingDirectory $runtime -WindowStyle Hidden -PassThru
    if(!$process.WaitForExit(75000)){ $process.Kill();$process.WaitForExit();throw 'Observer timeout' }
    $report=Get-Content "$out/report.txt" -Raw
    $screen=Get-Content "$out/report.txt.console.txt" -Raw
    if($process.ExitCode -ne 0 -or $report -notmatch '(?m)^result=exited\r?$' -or
       $report -notmatch '(?m)^exit=0x00000000\r?$' -or $screen -notmatch 'DEM-RESET-CONTINUED'){
        throw "DOS directory continuation failed: $Case"
    }
    "PASS DOS directory continuation case=$Case" | Tee-Object -FilePath "$out/result.txt"
} finally {
    if($process){if(!$process.HasExited){$process.Kill();$process.WaitForExit()};$process.Dispose()}
    try {if($scope){Stop-IsolatedPackageScope $scope}}
    finally {
        foreach($name in $names){[Environment]::SetEnvironmentVariable($name,$saved[$name])}
        if($runtime){Remove-PhysicalRuntimeStage $runtime}
    }
}
