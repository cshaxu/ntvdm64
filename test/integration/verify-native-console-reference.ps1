[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Observer,
    [Parameter(Mandatory)][string]$OutputRoot,
    [ValidateSet('All','Prepend','Inheritance','WowHidden')][string]$Case='All'
)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../..')).Path
$build=Join-Path $repo 'build'
$output=[IO.Path]::GetFullPath($OutputRoot)
if(!$output.StartsWith($build+'\',[StringComparison]::OrdinalIgnoreCase) -or
   (Test-Path -LiteralPath $output)){throw 'Require fresh repository-build evidence'}
$Observer=(Resolve-Path -LiteralPath $Observer).Path
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
$fixtures=Join-Path $build '.ninja/fixtures-x86'
$cases=@(
    @{Name='Prepend';Image='console-prepend-native.exe';Timeout=10000;Witnesses=@(
        'order=0041 0042 0043',
        'PASS: native historical VDM input prepends')},
    @{Name='Inheritance';Image='frontend-capability-inheritance.exe';Timeout=45000;Witnesses=@(
        'PASS direct inheritance, restricted rights, completion=37',
        'PASS CMD inheritance, restricted rights, completion=37',
        'PASS nested CMD inheritance, restricted rights, completion=37',
        'PASS inherited visible membership -> hidden helper -> CMD child',
        'PASS helper death=99, native child survives with hidden Console')},
    @{Name='WowHidden';Image='wow-console-native.exe';Timeout=20000;Witnesses=@(
        'PASS: no-window Console I/O and independent GUI visibility (0)')}
) | Where-Object {$Case -eq 'All' -or $_.Name -eq $Case}
foreach($probe in $cases){
    if(!(Test-Path -LiteralPath (Join-Path $fixtures $probe.Image) -PathType Leaf)){
        throw 'Build the native references with tools\build-fixtures.cmd x86 native-payload-probes'
    }
}
$null=New-Item -ItemType Directory -Path $output
Assert-TestEnvironment $Observer @('private-desktop') (Join-Path $output 'environment.txt')
$unavailable=$false
foreach($probe in $cases){
    $report=Join-Path $output ($probe.Name+'.txt')
    $image=Join-Path $fixtures $probe.Image
    Get-FileHash -LiteralPath $image | ConvertTo-Json | Set-Content ($report+'.input.json')
    $start=[Diagnostics.ProcessStartInfo]::new($Observer)
    $start.UseShellExecute=$false
    $start.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden
    foreach($key in @($start.Environment.Keys)){
        if($key.StartsWith('MVDM_OBSERVER_')){$null=$start.Environment.Remove($key)}
    }
    $start.Environment['MVDM_OBSERVER_PRIVATE_DESKTOP']='1'
    $start.Environment['MVDM_OBSERVER_OWN_JOB']='1'
    $start.Environment['COMSPEC']=Join-Path $env:SystemRoot 'System32/cmd.exe'
    foreach($arg in @($image,$output,$report,'--observation-timeout-ms',[string]$probe.Timeout)){
        $start.ArgumentList.Add($arg)
    }
    $process=[Diagnostics.Process]::Start($start)
    try {
        if(!$process.WaitForExit($probe.Timeout+15000)){throw "Native Console observer timed out: $report"}
        if($process.ExitCode){throw "Native Console observer failed: $report"}
    } finally {
        if(!$process.HasExited){$process.Kill();$null=$process.WaitForExit(5000)}
        $process.Dispose()
    }
    $record=Get-Content -LiteralPath $report -Raw
    $screen=Get-Content -LiteralPath ($report+'.console.txt') -Raw
    if($record -notmatch '(?m)^result=exited\r?$'){throw "Native reference did not exit: $report"}
    if($probe.Name -eq 'Prepend' -and $record -match '(?m)^exit=0x00000002\r?$'){
        if($screen -notmatch 'UNAVAILABLE: WriteConsoleInputVDMW' -and
           ($screen -notmatch 'UNAVAILABLE: original prepend rejected' -or
            $screen -notmatch 'order=0042 0043')){
            throw "No valid host-unavailable witness: $report"
        }
        Write-Output "UNAVAILABLE: historical Console prepend on this host. See $report"
        $unavailable=$true
        continue
    }
    if($record -notmatch '(?m)^exit=0x00000000\r?$'){throw "Native reference failed: $report"}
    foreach($witness in $probe.Witnesses){
        if(!$screen.Contains($witness)){throw "Missing native witness '$witness' in $report"}
    }
    Write-Output "PASS $($probe.Name): actual native Console reference"
}
if($unavailable){exit 2}
