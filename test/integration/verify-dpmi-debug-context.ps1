[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$PackageRoot,
    [Parameter(Mandatory)][string]$Observer,
    [Parameter(Mandatory)][string]$BuildRoot
)
$ErrorActionPreference='Stop'
$repo=[IO.Path]::GetFullPath("$PSScriptRoot/../..")
$out=[IO.Path]::GetFullPath($BuildRoot)
if(!$out.StartsWith($repo+'\build\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $out)) {
    throw 'Fresh build-owned evidence directory required'
}
$package=(Resolve-Path $PackageRoot).Path
$observer=(Resolve-Path $Observer).Path
New-Item -ItemType Directory $out | Out-Null
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
Assert-TestEnvironment $observer @('private-desktop') "$out/environment.txt"
$runtime=$null;$scope=$null;$process=$null
try {
    & "$repo/tools/build-fixtures.cmd" x86 guest-profiles
    if($LASTEXITCODE){throw 'DPMI debug probe build failed'}
    # Original DOSX status-query inversion is an immutable guest boundary.
    # Exercise delivery/removal; do not claim 0B02/0B03 status acceptance.
    $cache="$repo/build/.ninja/fixtures-x86/guest-probes/profiles"
    $runtime=New-PhysicalRuntimeStage $package -FreshPackageIdentity -TestFiles @("$cache/WATCH.COM","$cache/LIFE.COM")
    Save-IsolatedPackageManifest $runtime "$out/manifest.json"
    $scope=New-IsolatedPackageScope $runtime
    $cases=@(
        @{name='WATCH';marker='S38_DEBUG_SCALAR_RMW_STRING_STACK_CODE_OK'},
        @{name='LIFE';marker='S38_DEBUG_EXIT_HANDLE='},
        @{name='LIFE';marker='S38_DEBUG_EXIT_HANDLE='}
    )
    $failed=[Collections.Generic.List[string]]::new()
    for($i=0;$i -lt $cases.Count;$i++) {
        $case=$cases[$i];$report="$out/case-$i.txt"
        $start=[Diagnostics.ProcessStartInfo]::new($observer)
        $start.UseShellExecute=$false;$start.CreateNoWindow=$true
        $start.WorkingDirectory=$runtime
        $start.EnvironmentVariables['PATH']="$runtime\system32;"+$env:SystemRoot+'\System32'
        $start.EnvironmentVariables['MVDM_OBSERVER_PRIVATE_DESKTOP']='1'
        $start.EnvironmentVariables['MVDM_OBSERVER_OWN_JOB']='1'
        $start.EnvironmentVariables['MVDM_OBSERVER_MILESTONE_INPUT']='1'
        foreach($arg in @("$runtime\system32\run16.exe",$runtime,$report,'COMMAND.COM','/c',"$runtime\tests\$($case.name).COM",'--observation-timeout-ms','25000')) {
            $start.ArgumentList.Add($arg)
        }
        try {
            $process=[Diagnostics.Process]::Start($start)
            if(!$process.WaitForExit(35000)){throw 'Observer timeout'}
            $status=Get-Content $report -Raw
            if($process.ExitCode -or $status -notmatch '(?m)^result=exited\r?$' -or $status -notmatch '(?m)^exit=0x00000000\r?$') {
                throw 'Guest launcher did not exit zero'
            }
            $screen=Get-Content "$report.console.txt" -Raw
            if($screen -notmatch [regex]::Escape($case.marker) -or $screen -match 'S38_FAIL|ALLOCATION_FAILED') {
                throw "Expected guest marker $($case.marker)"
            }
            "PASS $($case.name) case-$i"
        }catch{
            $failed.Add("$($case.name) case-${i}: $($_.Exception.Message)")
        }finally{
            if($process){
                if(!$process.HasExited){$process.Kill();$null=$process.WaitForExit(5000)}
                $process.Dispose();$process=$null
            }
            Stop-IsolatedPackageScope $scope
        }
    }
    if($failed.Count){$failed|Set-Content "$out/failures.txt";throw ($failed -join '; ')}
    'PASS real DPMI watchpoint delivery/removal groups and two normal debug-handle exits; status-query contract not covered' | Set-Content "$out/result.txt"
} finally {
    if($process){if(!$process.HasExited){$process.Kill();$null=$process.WaitForExit(5000)};$process.Dispose()}
    if($scope){Stop-IsolatedPackageScope $scope}
    if($runtime){Remove-PhysicalRuntimeStage $runtime}
}
