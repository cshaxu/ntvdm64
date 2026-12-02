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
    $batchSource="$PSScriptRoot/../observation/dpmi_debug_lifetime.bat"
    $batch=Join-Path $out 'DBGLIFE.BAT'
    $releaseBatch=Join-Path $out 'DBGFREE.BAT'
    $commands=(Get-Content -LiteralPath $batchSource -Raw) -replace '\r?\n', "`r`n"
    [IO.File]::WriteAllText($batch, $commands, [Text.Encoding]::ASCII)
    [IO.File]::WriteAllText($releaseBatch, $commands.Replace('LIFE.COM','LIFEFREE.COM'), [Text.Encoding]::ASCII)
    $inputs=@("$cache/WATCH.COM","$cache/LIFE.COM","$cache/LIFEFREE.COM",$batch,$releaseBatch)
    $runtime=New-PhysicalRuntimeStage $package -FreshPackageIdentity -TestFiles $inputs
    Get-FileHash -LiteralPath (@($batchSource)+$inputs) |
        Export-Csv -LiteralPath "$out/inputs.csv" -NoTypeInformation
    Save-IsolatedPackageManifest $runtime "$out/manifest.json"
    $scope=New-IsolatedPackageScope $runtime
    $cases=@(
        @{name='WATCH.COM';marker='S38_DEBUG_SCALAR_RMW_STRING_STACK_CODE_OK';exit='00000000'},
        @{name='DBGFREE.BAT';marker='S38_DEBUG_EXIT_OBSERVATION_END';exit='00000000';handles='00000'},
        # The original implicit-exit boundary leaves four slots allocated.
        @{name='DBGLIFE.BAT';marker='S38_DEBUG_EXIT_OBSERVATION_END';exit='00000001';handles='0123';implicit=$true}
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
        foreach($arg in @("$runtime\system32\run16.exe",$runtime,$report,'COMMAND.COM','/c',"$runtime\tests\$($case.name)",'--observation-timeout-ms','25000')) {
            $start.ArgumentList.Add($arg)
        }
        try {
            $process=[Diagnostics.Process]::Start($start)
            if(!$process.WaitForExit(35000)){throw 'Observer timeout'}
            $status=Get-Content $report -Raw
            if($process.ExitCode -or $status -notmatch '(?m)^result=exited\r?$' -or $status -notmatch "(?m)^exit=0x$($case.exit)\r?$") {
                throw "Expected natural guest exit $($case.exit)"
            }
            $screen=Get-Content "$report.console.txt" -Raw
            if($screen -notmatch [regex]::Escape($case.marker) -or $screen -match 'S38_FAIL') {
                throw "Expected guest marker $($case.marker)"
            }
            if($case.handles) {
                $handles=([regex]::Matches($screen,'S38_DEBUG_EXIT_HANDLE=(\d)')|ForEach-Object {$_.Groups[1].Value}) -join ''
                if($handles -ne $case.handles){throw "Unexpected debug handles: $handles"}
            }
            if($case.implicit) {
                if($screen -notmatch '(?m)^\[\d+\] S38_DEBUG_EXIT_ALLOCATION_FAILED stage=A\r?$'){
                    throw 'The fifth implicit-exit client must report the archived no-slot boundary'
                }
            } elseif($screen -match 'ALLOCATION_FAILED'){throw 'Positive debug control exhausted its slots'}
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
    'PASS watchpoint delivery, five explicit releases/reuses, and exact archived implicit-release exhaustion witness' |
        Set-Content "$out/result.txt"
} finally {
    if($process){if(!$process.HasExited){$process.Kill();$null=$process.WaitForExit(5000)};$process.Dispose()}
    if($scope){Stop-IsolatedPackageScope $scope}
    if($runtime){Remove-PhysicalRuntimeStage $runtime}
}
