[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Observer,
    [Parameter(Mandatory)][string]$PackageRoot,
    [Parameter(Mandatory)][string]$LogRoot
)
$ErrorActionPreference='Stop'
$Observer=(Resolve-Path -LiteralPath $Observer).Path
$out=[IO.Path]::GetFullPath($LogRoot)
$build=(Resolve-Path "$PSScriptRoot/../../build").Path+'\'
if(!$out.StartsWith($build,[StringComparison]::OrdinalIgnoreCase) -or (Test-Path -LiteralPath $out)){
    throw 'Require a fresh build-owned evidence directory'
}
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
$guestNode=(Get-Command node -CommandType Application -ErrorAction Stop).Source
$guestArchive="$PSScriptRoot/../observation/guest-archive.mjs"
$null=New-Item -ItemType Directory $out
Assert-TestEnvironment $Observer @('private-desktop') "$out/environment.txt"
Get-FileHash -LiteralPath $Observer,$PSCommandPath|ConvertTo-Json|Set-Content "$out/inputs.json"
foreach($control in @('c','break')){
    $report=Join-Path $out "$control.txt"
    $stage=$null;$scope=$null;$process=$null
    try {
        $stage=New-PhysicalRuntimeStage $PackageRoot -FreshPackageIdentity
        $scope=New-IsolatedPackageScope $stage
        $binary=Get-PackageBinaryRoot $stage
        Save-IsolatedPackageManifest $stage "$out/$control-manifest.json"
        $command=Join-Path $binary 'COMMAND.COM'
        $banner=& $guestNode $guestArchive banner $command 1
        if($LASTEXITCODE){throw 'COMMAND identity verification failed'}
        $start=[Diagnostics.ProcessStartInfo]::new($Observer)
        $start.UseShellExecute=$false;$start.CreateNoWindow=$true
        $start.WorkingDirectory=$stage
        $start.Environment['PATH']=$binary+';'+(Join-Path $env:SystemRoot 'System32')
        $start.Environment['MVDM_OBSERVER_PRIVATE_DESKTOP']='1'
        $start.Environment['MVDM_OBSERVER_OWN_JOB']='1'
        $start.Environment['MVDM_OBSERVER_SEND_CONTROL']=$control
        foreach($arg in @((Join-Path $binary 'run16.exe'),$stage,$report,$command,
            '--observation-timeout-ms','20000','--observe-console-input-text',"ver`rmem`rexit`r")){
            $start.ArgumentList.Add($arg)
        }
        $process=[Diagnostics.Process]::Start($start)
        if(!$process.WaitForExit(30000)){throw "Observer timeout: $control"}
        if($process.ExitCode){throw "Observer failed: $($process.ExitCode)"}
        $record=Get-Content -LiteralPath $report -Raw
        $screen=Get-Content -LiteralPath ($report+'.console.txt') -Raw
        $event=Get-Content -LiteralPath ($report+'.generated-control.txt') -Raw
        $expected=if($control -eq 'c'){0}else{1}
        if($event.Trim() -ne "generated-control=$expected"){throw 'No real control event witness'}
        if($record -notmatch '(?m)^result=exited\r?$' -or
            $record -notmatch '(?m)^exit=0x00000001\r?$' -or
            $record -notmatch '(?m)^scripted-console-input=delivered\r?$' -or
            $record -notmatch '(?m)^scripted-console-input-remaining=0\r?$'){
            throw 'COMMAND failed to consume commands and return original exit 1'
        }
        $compact=$screen -replace '\s',''
        if(!$screen.Contains($banner) -or $compact -notmatch 'MicrosoftWindows\[Version' -or
            $compact -notmatch 'bytesavailableXMSmemory' -or
            $compact -match 'Badcommandorfilename|illegalinstruction'){
            throw 'Missing successful XP COMMAND VER/MEM output after control event'
        }
        "PASS DOS ${control}: real event, VER/MEM output, original exit 1" | Tee-Object -FilePath "$out/$control-result.txt"
    } finally {
        if($process){if(!$process.HasExited){$process.Kill();$null=$process.WaitForExit(5000)};$process.Dispose()}
        try{if($scope){Stop-IsolatedPackageScope $scope}}finally{if($stage){Remove-PhysicalRuntimeStage $stage}}
    }
}
