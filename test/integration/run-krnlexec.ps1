[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$PackageRoot,
    [Parameter(Mandatory)][string]$Observer,
    [Parameter(Mandatory)][string]$OutputRoot,
    [switch]$NoDriver
)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$out=[IO.Path]::GetFullPath($OutputRoot)
if(!$out.StartsWith($repo+'\build\',[StringComparison]::OrdinalIgnoreCase) -or
   (Test-Path -LiteralPath $out)){throw 'Fresh repository build output required'}
$Observer=(Resolve-Path -LiteralPath $Observer).Path
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
$cache=Join-Path $repo 'build/.ninja/fixtures-x86/guest-probes/api'
$inputs=@((Join-Path $cache 'KRNTEST.EXE'),(Join-Path $cache 'KRNPROBE.COM'))
foreach($file in $inputs){
    if(!(Test-Path -LiteralPath $file -PathType Leaf)){throw 'Build x86 guest-api with tools\build-fixtures.cmd'}
}
$release=Join-Path $repo 'assets/release'
$driver=Join-Path $release 'KRNLEXEC.SYS'
$manifest=Get-Content -LiteralPath (Join-Path $release 'addon-manifest.json') -Raw | ConvertFrom-Json
$records=@($manifest.drivers | Where-Object file -eq 'KRNLEXEC.SYS')
if($records.Count -ne 1 -or (Get-IsolatedFileSha256 $driver) -ne $records[0].sha256){
    throw 'Released KRNLEXEC.SYS identity mismatch'
}

$null=New-Item -ItemType Directory $out
Assert-TestEnvironment $Observer @('private-desktop') "$out/environment.txt"
$stage=$null;$scope=$null;$process=$null
try {
    # Fixture attachments must be build-owned. The negative control has no driver.
    if(!$NoDriver){
        $copy=Join-Path $out 'KRNLEXEC.SYS'
        [IO.File]::Copy($driver,$copy)
        if((Get-IsolatedFileSha256 $copy) -ne $records[0].sha256){throw 'Driver copy differs'}
        $inputs+=$copy
    }
    Get-FileHash -LiteralPath $inputs | Export-Csv -NoTypeInformation "$out/inputs.csv"
    $stage=New-PhysicalRuntimeStage $PackageRoot -FreshPackageIdentity -TestSubdirectory KRNEXEC -TestFiles $inputs
    $scope=New-IsolatedPackageScope $stage
    Save-IsolatedPackageManifest $stage "$out/runtime-manifest.json"
    $binary=Get-PackageBinaryRoot $stage
    $guest=Join-Path $stage 'tests/KRNEXEC'
    $config=Join-Path $guest 'CONFIG.NT'
    $autoexec=Join-Path $guest 'AUTOEXEC.NT'
    $pif=Join-Path $guest 'KRN.PIF'
    $devices=@('dos=high, umb','device=%SystemRoot%\system32\himem.sys','files=128')
    if(!$NoDriver){$devices+="device=$guest\KRNLEXEC.SYS"}
    [IO.File]::WriteAllText($config,($devices -join "`r`n")+"`r`n",[Text.Encoding]::ASCII)
    [IO.File]::WriteAllText($autoexec,"@echo off`r`n",[Text.Encoding]::ASCII)
    Copy-Item -LiteralPath $config -Destination "$out/CONFIG.NT"
    $pifArgs=@('create',$pif,'--title','KRNLEXEC probe','--program',(Join-Path $guest 'KRNPROBE.COM'),
        '--directory',$guest,'--arguments','','--config',$config,'--autoexec',$autoexec,'--close-on-exit',
        '--w386-max-xms','65535','--w386-flags','0x1003','--nt31-flags','1')
    & "$release/PIF.EXE" @pifArgs *> "$out/pif.log"
    if($LASTEXITCODE){throw 'KRNLEXEC PIF creation failed'}

    $report=Join-Path $out 'observer.txt'
    $start=[Diagnostics.ProcessStartInfo]::new($Observer)
    $start.UseShellExecute=$false;$start.CreateNoWindow=$true;$start.WorkingDirectory=$guest
    foreach($key in @($start.Environment.Keys)){
        if($key.StartsWith('MVDM_OBSERVER_')){$null=$start.Environment.Remove($key)}
    }
    $start.Environment['PATH']=$binary+';'+(Join-Path $env:SystemRoot 'System32')
    $start.Environment['MVDM_OBSERVER_PRIVATE_DESKTOP']='1'
    $start.Environment['MVDM_OBSERVER_OWN_JOB']='1'
    foreach($arg in @((Join-Path $binary 'run16.exe'),$guest,$report,'--wait',$pif,'--observation-timeout-ms','30000')){
        $start.ArgumentList.Add($arg)
    }
    $process=[Diagnostics.Process]::Start($start)
    [ordered]@{pid=$process.Id;arguments=@($start.ArgumentList);timeoutSeconds=50} |
        ConvertTo-Json | Set-Content "$out/observer-process.json"
    if(!$process.WaitForExit(50000)){throw 'KRNLEXEC observer timed out'}
    $record=Get-Content -LiteralPath $report -Raw
    $expectedExit=if($NoDriver){1}else{0}
    if($process.ExitCode -or $record -notmatch '(?m)^result=exited\r?$' -or
       $record -notmatch ('(?m)^exit=0x{0:x8}\r?$' -f $expectedExit)){
        throw 'KRNLEXEC did not finish with the expected direct exit receipt'
    }
    $expected=if($NoDriver){'KRN.BAD'}else{'KRN.OK'}
    $unexpected=if($NoDriver){'KRN.OK'}else{'KRN.BAD'}
    $witness=Join-Path $guest $expected
    if(!(Test-Path -LiteralPath $witness -PathType Leaf) -or
       (Test-Path -LiteralPath (Join-Path $guest $unexpected))){throw 'Wrong KRNLEXEC marker'}
    Copy-Item -LiteralPath $witness -Destination $out
    [ordered]@{noDriver=[bool]$NoDriver;releaseDriverSha256=$records[0].sha256;
        marker=$expected;exit=$expectedExit;passed=$true} | ConvertTo-Json | Set-Content "$out/result.json"
    "PASS real NTDOS KRNLEXEC: $expected, exit $expectedExit"
} finally {
    if($process){
        if(!$process.HasExited){$process.Kill($true);$process.WaitForExit()}
        $process.Dispose()
    }
    try {if($scope){Stop-IsolatedPackageScope $scope}}
    finally {if($stage){Remove-PhysicalRuntimeStage $stage}}
}
