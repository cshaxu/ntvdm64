[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidateSet('SFTTEST','NODRIVER','WINSTD','WIN386')][string]$Case,
    [Parameter(Mandatory)][string]$PackageRoot,
    [Parameter(Mandatory)][string]$Observer,
    [Parameter(Mandatory)][string]$OutputRoot,
    [string]$InstallSource,
    [string]$ProbeInstallRoot
)

$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$out=[IO.Path]::GetFullPath($OutputRoot)
$package=(Resolve-Path -LiteralPath $PackageRoot).Path
$observerPath=(Resolve-Path -LiteralPath $Observer).Path
if(!$out.StartsWith($repo+'\build\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path -LiteralPath $out)){
    throw 'Fresh repository build output required'
}
if($Case -in 'WINSTD','WIN386'){
    if(!$InstallSource){throw 'Supply the installed Win31 source for Windows cases'}
    $desktopCase=if($Case -eq 'WINSTD'){'win31-standard'}else{'win31-enhanced'}
    $arguments=@{Case=$desktopCase;InstallSource=$InstallSource;PackageRoot=$package;Observer=$observerPath;OutputRoot=$out}
    if($ProbeInstallRoot){$arguments.ProbeInstallRoot=$ProbeInstallRoot}
    & "$PSScriptRoot/verify-guest-desktop-startup.ps1" @arguments
    return
}

. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
New-Item -ItemType Directory $out | Out-Null
Assert-TestEnvironment $observerPath @('private-desktop') "$out/environment.txt"
$inputs=@(& "$PSScriptRoot/prepare-sftcon.ps1" -OutputRoot $out)
$stage=$null
$scope=$null
$process=$null
try {
    $stage=New-PhysicalRuntimeStage $package -FreshPackageIdentity -TestSubdirectory SFTCON -TestFiles $inputs
    $scope=New-IsolatedPackageScope $stage
    Save-IsolatedPackageManifest $stage "$out/runtime-manifest.json"
    $binary=Get-PackageBinaryRoot $stage
    $guest=Join-Path $stage 'tests/SFTCON'
    $config=Join-Path $guest 'CONFIG.NT'
    $autoexec=Join-Path $guest 'AUTOEXEC.NT'
    $pif=Join-Path $guest 'SFT.PIF'
    $probe=Join-Path $guest 'SFTTEST.COM'
    $devices=@('dos=high, umb','device=%SystemRoot%\system32\himem.sys','files=128',"device=$guest\KRNLEXEC.SYS")
    if($Case -eq 'SFTTEST'){$devices+="device=$guest\SFTCON.SYS"}
    [IO.File]::WriteAllText($config,($devices -join "`r`n")+"`r`n",[Text.Encoding]::ASCII)
    [IO.File]::WriteAllText($autoexec,"@echo off`r`n",[Text.Encoding]::ASCII)
    Copy-Item -LiteralPath $config -Destination "$out/CONFIG.NT"
    $pifArguments=@('create',$pif,'--title',"SFTCON $Case",'--program',$probe,'--directory',$guest,
        '--arguments','','--config',$config,'--autoexec',$autoexec,'--close-on-exit',
        '--w386-max-xms','65535','--w386-flags','0x1003','--nt31-flags','1')
    & "$repo/assets/release/PIF.EXE" @pifArguments *> "$out/pif.log"
    if($LASTEXITCODE){throw 'SFTCON PIF creation failed'}

    $report=Join-Path $out 'observer.txt'
    $start=[Diagnostics.ProcessStartInfo]::new($observerPath)
    $start.UseShellExecute=$false
    $start.CreateNoWindow=$true
    $start.WorkingDirectory=$guest
    $start.Environment['PATH']=$binary+';'+(Join-Path $env:SystemRoot 'System32')
    $start.Environment['MVDM_OBSERVER_PRIVATE_DESKTOP']='1'
    $start.Environment['MVDM_OBSERVER_OWN_JOB']='1'
    foreach($arg in @((Join-Path $binary 'run16.exe'),$guest,$report,'--wait',$pif,'--observation-timeout-ms','20000')){
        $start.ArgumentList.Add($arg)
    }
    $process=[Diagnostics.Process]::Start($start)
    [ordered]@{pid=$process.Id;startUtc=$process.StartTime.ToUniversalTime().ToString('o');arguments=@($start.ArgumentList);timeoutSeconds=30} |
        ConvertTo-Json | Set-Content "$out/observer-process.json"
    if(!$process.WaitForExit(30000)){throw 'SFTCON observer timed out'}
    $observation=Get-Content -LiteralPath $report -Raw
    if($process.ExitCode -or $observation -notmatch '(?m)^result=exited\r?$' -or
        $observation -notmatch '(?m)^exit=0x00000000\r?$'){
        throw 'SFTCON probe did not finish with a normal direct receipt'
    }

    $positive=$Case -eq 'SFTTEST'
    $expected=if($positive){'SFT.OK'}else{'SFT.BAD'}
    $unexpected=if($positive){'SFT.BAD'}else{'SFT.OK'}
    $expectedStage=if($positive){6}else{1}
    $witness=Join-Path $guest $expected
    if(!(Test-Path -LiteralPath $witness) -or (Test-Path -LiteralPath (Join-Path $guest $unexpected))){
        throw "Wrong SFTCON result marker for $Case"
    }
    $bytes=[IO.File]::ReadAllBytes($witness)
    if($bytes.Length -ne 1 -or $bytes[0] -ne $expectedStage){throw "Wrong SFTCON witness phase for $Case"}
    Copy-Item -LiteralPath $witness -Destination $out
    [ordered]@{case=$Case;marker=$expected;phase=$expectedStage;exit=0;passed=$true} |
        ConvertTo-Json | Set-Content "$out/result.json"
    "PASS SFTCON $Case, marker $expected phase $expectedStage, normal exit"
} finally {
    if($process){
        if(!$process.HasExited){$process.Kill($true);$process.WaitForExit()}
        $process.Dispose()
    }
    try {if($scope){Stop-IsolatedPackageScope $scope}}
    finally {if($stage){Remove-PhysicalRuntimeStage $stage}}
}
