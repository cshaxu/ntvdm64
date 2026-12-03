param(
    [Parameter(Mandatory)][string]$GuestProbe,
    [Parameter(Mandatory)][string]$Observer,
    [Parameter(Mandatory)][string]$PackageRoot,
    [Parameter(Mandatory)][string]$LogRoot,
    [string]$Receiver
)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
$build=(Join-Path $repo 'build')+'\'
$source=(Resolve-Path -LiteralPath $PackageRoot).Path
$Observer=(Resolve-Path -LiteralPath $Observer).Path
$GuestProbe=(Resolve-Path -LiteralPath $GuestProbe).Path
$log=[IO.Path]::GetFullPath($LogRoot)
if(!$source.StartsWith($build,[StringComparison]::OrdinalIgnoreCase) -or
   !$GuestProbe.StartsWith($build,[StringComparison]::OrdinalIgnoreCase) -or
   !$log.StartsWith($build,[StringComparison]::OrdinalIgnoreCase) -or
   (Test-Path -LiteralPath $log)){throw 'Require build-owned package, probe and fresh evidence'}
$null=New-Item -ItemType Directory -Path $log
Assert-TestEnvironment $Observer @('private-desktop') "$log/environment.txt"
$sourceId=Get-IsolatedManifestIdentity $source
Save-IsolatedPackageManifest $source "$log/source-manifest.json"
$inputs=@($Observer,$GuestProbe)
if($Receiver){
    $Receiver=(Resolve-Path -LiteralPath $Receiver).Path
    if(!$Receiver.StartsWith($build,[StringComparison]::OrdinalIgnoreCase)){throw 'Require a build-owned receiver fixture'}
    $inputs+=$Receiver
    # Derive only a test copy. Bind the observed NTCON image to the same
    # fresh package identity as the unmodified sibling components at staging.
    $candidate=Join-Path $log 'receiver-package'
    Copy-Item -LiteralPath $source -Destination $candidate -Recurse
    $target=Join-Path (Get-PackageBinaryRoot $candidate) 'ntcon.exe'
    Copy-Item -LiteralPath $Receiver -Destination $target -Force
    $manifest=Join-Path $candidate 'product-system32-manifest.json'
    $rows=Get-Content -LiteralPath $manifest -Raw|ConvertFrom-Json
    $receiverRow=$rows|Where-Object Name -eq 'ntcon.exe'
    $receiverRow.Sha256=Get-IsolatedFileSha256 $target
    $receiverRow.InputSha256=$receiverRow.Sha256
    $image=[IO.File]::ReadAllBytes($target)
    $receiverRow.Machine=[BitConverter]::ToUInt16($image,[BitConverter]::ToInt32($image,60)+4)
    $rows|ConvertTo-Json|Set-Content -LiteralPath $manifest
    $source=$candidate
}
Get-FileHash -LiteralPath $inputs|Select-Object Path,Hash|ConvertTo-Json|Set-Content "$log/inputs.json"

$stage=$null;$scope=$null;$process=$null
try {
    $stage=New-PhysicalRuntimeStage $source -FreshPackageIdentity -TestFiles @($GuestProbe) -TestSubdirectory FRAME
    $scope=New-IsolatedPackageScope $stage
    $binary=Get-PackageBinaryRoot $stage
    Save-IsolatedPackageManifest $stage "$log/stage-manifest.json"
    $probe=Join-Path $stage ('tests\FRAME\'+(Split-Path -Leaf $GuestProbe))
    $report=Join-Path $log 'observer.txt'
    $frames=Join-Path $log 'frames.txt'
    $start=[Diagnostics.ProcessStartInfo]::new($Observer)
    $start.UseShellExecute=$false;$start.CreateNoWindow=$true
    $start.Environment['MVDM_OBSERVER_PRIVATE_DESKTOP']='1'
    $start.Environment['PATH']=$binary+';'+(Join-Path $env:SystemRoot 'System32')
    $null=$start.Environment.Remove('MVDM_TEST_FRAME_REPORT')
    if($Receiver){$start.Environment['MVDM_TEST_FRAME_REPORT']=$frames}
    foreach($argument in @((Join-Path $binary 'run16.exe'),$stage,$report,$probe,'--observation-timeout-ms','20000')){
        $start.ArgumentList.Add($argument)
    }
    $process=[Diagnostics.Process]::Start($start)
    if(!$process.WaitForExit(30000)){throw 'Owned observer did not exit'}
    $record=Get-Content -LiteralPath $report -Raw
    $screen=Get-Content -LiteralPath "$report.console.txt" -Raw
    if($process.ExitCode -or $record -notmatch '(?m)^result=exited\r?$' -or
        $record -notmatch '(?m)^exit=0x00000000\r?$' -or !$screen.Contains('GRAPHICS_FRAME_RETURN_OK')){
        throw 'Guest did not complete graphics-to-text and return 0'
    }
    if($Receiver){
        $launcherId=[regex]::Match($record,'(?m)^pid=(\d+)').Groups[1].Value
        $frameSerial=$null;$receiverPid=$null;$text=$false
        foreach($line in (Get-Content -LiteralPath $frames)){
            if($line -match '^RECEIVER pid=(\d+)$'){$receiverPid=$Matches[1]}
            if($line -match '^FRAME serial=(\d+) width=(\d+) height=(\d+) depth=8 a=(\d+) b=(\d+) other=0 paletteA=([0-9a-f]+) paletteB=([0-9a-f]+) pid=(\d+)$'){
                $half=([long]$Matches[2]*[long]$Matches[3])/2
                if($receiverPid -and $launcherId -and $Matches[8] -eq $receiverPid -and $receiverPid -ne $launcherId -and
                   [long]$Matches[4] -eq $half -and [long]$Matches[5] -eq $half -and $Matches[6] -ne $Matches[7]){
                    $frameSerial=[long]$Matches[1]
                }
            }
            if($null -ne $frameSerial -and $line -match '^TEXT serial=(\d+) result=0$' -and [long]$Matches[1] -gt $frameSerial){
                $text=$true;break
            }
        }
        if(!$text){throw 'Independent receiver did not report the known pixels, distinct palette and later TEXT'}
        'PASS test-only receiver copied guest pixels and palette, then retired graphics on TEXT; guest exited 0'
    }else{
        'PASS product package guest graphics-to-text return marker and exit 0'
    }
    [ordered]@{SourcePackageId=$sourceId;Stage=$stage;InstrumentedReceiver=[bool]$Receiver;GuestExit=0}|
        ConvertTo-Json|Set-Content "$log/result.json"
} finally {
    if($process){if(!$process.HasExited){$process.Kill();$null=$process.WaitForExit(5000)};$process.Dispose()}
    try{if($scope){Stop-IsolatedPackageScope $scope}}finally{if($stage){Remove-PhysicalRuntimeStage $stage}}
}
