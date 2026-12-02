param(
    [Parameter(Mandatory)][string]$Observer,
    [string]$Fixture,
    [Parameter(Mandatory)][string]$Report
)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
$observerPath=(Resolve-Path $Observer).Path
if(!$Fixture){$Fixture=Join-Path $repo 'build/.ninja/msvc-x64-release/frontend/console-frame-failure-test.exe'}
$image=(Resolve-Path $Fixture).Path
$Report=[IO.Path]::GetFullPath($Report)
$build=(Join-Path $repo 'build')+'\'
if(!$image.StartsWith($build,[StringComparison]::OrdinalIgnoreCase) -or
   !$Report.StartsWith($build,[StringComparison]::OrdinalIgnoreCase) -or
   @(@($Report,"$Report.console.txt","$Report.environment.txt","$Report.inputs.json")|Where-Object {Test-Path -LiteralPath $_}).Count){
    throw 'Require a build fixture and fresh build-owned evidence files'
}
Assert-TestEnvironment $observerPath @('private-desktop') "$Report.environment.txt"
Get-FileHash -LiteralPath $observerPath,$image | Select-Object Path,Hash|ConvertTo-Json|Set-Content "$Report.inputs.json"
$start=[Diagnostics.ProcessStartInfo]::new($observerPath)
$start.UseShellExecute=$false;$start.CreateNoWindow=$true
$start.Environment['MVDM_OBSERVER_PRIVATE_DESKTOP']='1'
foreach($arg in @($image,[IO.Path]::GetDirectoryName($image),$Report,
    '--observation-timeout-ms','30000','--restore-failures')){$start.ArgumentList.Add($arg)}
$child=[Diagnostics.Process]::Start($start)
try {
    if(!$child.WaitForExit(40000)){throw "Owned restoration observer still active: $($child.Id)"}
    $record=Get-Content -LiteralPath $Report -Raw
    if($child.ExitCode -or $record -notmatch '(?m)^result=exited\r?$' -or
        $record -notmatch '(?m)^exit=0x00000000\r?$' -or
        (Get-Content "$Report.console.txt" -Raw) -notmatch 'PASS restoration API faults'){
        throw 'Frontend restoration assertions failed'
    }
    'PASS frontend restoration independent API failure matrix'
}finally{
    if(!$child.HasExited){$child.Kill();$null=$child.WaitForExit(5000)}
    $child.Dispose()
}
