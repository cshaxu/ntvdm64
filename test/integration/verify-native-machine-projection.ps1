[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$RuntimeRoot,
    [Parameter(Mandatory)][string]$Observer,
    [Parameter(Mandatory)][string]$MonitorClient,
    [Parameter(Mandatory)][string]$LogRoot,
    [ValidateSet('I386','AMD64')][string]$NativeMachine='AMD64',
    [ValidateSet('I386','AMD64')][string]$WorkerMachine,
    [string]$GuiTarget,
    [switch]$Reentry
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
$observerPath=(Resolve-Path -LiteralPath $Observer).Path
$monitorSource=(Resolve-Path -LiteralPath $MonitorClient).Path
$log=[IO.Path]::GetFullPath($LogRoot)
$build=(Resolve-Path "$PSScriptRoot/../../build").Path+'\'
if(!$log.StartsWith($build,[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $log)){throw 'Require fresh build-only evidence'}
if($Reentry -and $GuiTarget){throw 'Select GUI projection or native reentry, not both'}
$testFiles=@($monitorSource)
$expectedMachine=if($NativeMachine -eq 'AMD64'){0x8664}else{0x14c}
$expectedKind=if($NativeMachine -eq 'AMD64'){3}else{2}
if($GuiTarget){
    $gui=(Resolve-Path -LiteralPath $GuiTarget).Path
    if(!$gui.StartsWith($build,[StringComparison]::OrdinalIgnoreCase)){throw 'GUI fixture must be build-only'}
    $bytes=[IO.File]::ReadAllBytes($gui);$pe=[BitConverter]::ToInt32($bytes,60)
    if([BitConverter]::ToUInt16($bytes,$pe+4) -ne $expectedMachine -or
       [BitConverter]::ToUInt16($bytes,$pe+24+68) -ne 2){throw 'GUI fixture machine/subsystem mismatch'}
    $testFiles+=@($gui)
}
$null=New-Item -ItemType Directory -Path $log
$report=Join-Path $log 'direct.txt'
Assert-TestEnvironment $observerPath @('private-desktop') (Join-Path $log 'environment.txt')
Get-FileHash -LiteralPath (@($PSCommandPath,$observerPath)+$testFiles) | ConvertTo-Json | Set-Content (Join-Path $log 'inputs.json')
function Get-PeMachine([string]$Path) {
    $bytes=[IO.File]::ReadAllBytes($Path)
    return [BitConverter]::ToUInt16($bytes,[BitConverter]::ToInt32($bytes,60)+4)
}
function Get-TargetCmd([bool]$Amd64,[uint16]$LauncherMachine) {
    $native=Join-Path $env:SystemRoot $(if($Amd64){'System32\cmd.exe'}else{'SysWOW64\cmd.exe'})
    if((Get-PeMachine $native) -ne $(if($Amd64){0x8664}else{0x14c})){throw 'CMD image machine mismatch'}
    if($Amd64 -and $LauncherMachine -eq 0x14c){return (Join-Path $env:SystemRoot 'Sysnative\cmd.exe')}
    return $native
}
$process=$null;$stage=$null;$scope=$null;$guiProcess=$null;$ready=$null;$release=$null
try {
    $stage=New-PhysicalRuntimeStage $RuntimeRoot -FreshPackageIdentity -TestFiles $testFiles -BindTestIdentity -ReplaceTestFiles
    $scope=New-IsolatedPackageScope $stage
    $binary=Get-PackageBinaryRoot $stage
    $launcher=Join-Path $binary 'run16.exe'
    $monitor=Join-Path $binary (Split-Path -Leaf $monitorSource)
    $scope.Paths+=@($monitor)
    Save-IsolatedPackageManifest $stage (Join-Path $log 'stage-manifest.json')
    $launchMachine=Get-PeMachine $launcher
    $cmd=Get-TargetCmd ($NativeMachine -eq 'AMD64') $launchMachine
    $expectedImage='cmd.exe'
    # Ping only holds this direct CMD long enough for read-only snapshots;
    # it does not replace native completion or add a production wait.
    $argsList=@($cmd,'/d','/c','echo MACHINE-BEGIN & ping -n 9 127.0.0.1 >nul & echo MACHINE-END')
    $timeout='20000'
    if($Reentry){
        $phasePaths=@((Join-Path $stage 'child.txt'),(Join-Path $stage 'parent.txt'))
        $batch=Join-Path $stage 'reentry.cmd'
        $child=Get-TargetCmd ($NativeMachine -ne 'AMD64') $launchMachine
        $lines=@('@echo off',
            ('"'+$launcher+'" "'+$child+'" /d /c "echo CHILD-PHASE>'+ $phasePaths[0]+' & ping -n 6 127.0.0.1 >nul & echo REENTRY-CHILD-DONE"'),
            'if errorlevel 1 exit /b 81',('echo PARENT-PHASE>'+$phasePaths[1]),
            'ping -n 6 127.0.0.1 >nul','echo REENTRY-PARENT-DONE','exit /b 23')
        [IO.File]::WriteAllLines($batch,$lines,[Text.Encoding]::ASCII)
        Copy-Item -LiteralPath $batch -Destination $log
        $argsList=@($cmd,'/d','/c',$batch)
        $timeout='25000'
    }
    if($GuiTarget){
        $expectedImage=Split-Path -Leaf $gui
        $fixture=Join-Path $binary $expectedImage
        $scope.Paths+=@($fixture)
        $token='native-projection-'+[guid]::NewGuid().ToString('N')
        $ready=[Threading.EventWaitHandle]::new($false,[Threading.EventResetMode]::ManualReset,"Local\$token-ready")
        $release=[Threading.EventWaitHandle]::new($false,[Threading.EventResetMode]::ManualReset,"Local\$token-release")
        $argsList=@($fixture,$token)
    }
    $start=[Diagnostics.ProcessStartInfo]::new($observerPath)
    $start.UseShellExecute=$false;$start.CreateNoWindow=$true
    $start.WorkingDirectory=$stage
    $start.Environment['PATH']=$binary+';'+(Join-Path $env:SystemRoot 'System32')
    $start.Environment['MVDM_OBSERVER_PRIVATE_DESKTOP']='1'
    $start.Environment['MVDM_OBSERVER_SHORT_HISTORY']='1'
    if(!$GuiTarget){$start.Environment['MVDM_OBSERVER_OWN_JOB']='1'}
    foreach($arg in (@($launcher,$stage,$report)+$argsList+@('--observation-timeout-ms',$timeout))){$start.ArgumentList.Add($arg)}
    $process=[Diagnostics.Process]::Start($start)
    if($GuiTarget -and !$ready.WaitOne(12000)){throw 'Native GUI did not acknowledge actual startup'}
    $deadline=[DateTime]::UtcNow.AddSeconds(15)
    $hit=$false;$index=0;$workerPid=0;$seen=@{}
    do {
        $snapshot=(& $monitor --tree-json 2> (Join-Path $log ('snapshot-'+$index+'.err'))) -join "`n"
        $status=$LASTEXITCODE
        $snapshot | Set-Content (Join-Path $log ('snapshot-'+$index+'.json'))
        ++$index
        if(!$status){
            $rows=@($snapshot|ConvertFrom-Json)
            $wanted=$expectedKind;$phase=''
            if($Reentry){
                if(Test-Path $phasePaths[1]){$phase='parent'}
                elseif(Test-Path $phasePaths[0]){$phase='child';$wanted=if($expectedKind -eq 3){2}else{3}}
            }
            $category=if($GuiTarget){4}else{2}
            $selected=@($rows|Where-Object {$_.category -eq $category -and $_.kind -eq $wanted -and
                $_.image -match ('(?i)'+[regex]::Escape($expectedImage)+'$')})
            $hit=$selected.Count -eq 1
            if($hit -and $WorkerMachine -and !$GuiTarget) {
                $carriers=@($rows|Where-Object {$_.category -eq 2 -and $_.kind -in @(2,3)})
                if($carriers.Count -ne 1){throw 'Expected exactly one native carrier'}
                $carrier=[Diagnostics.Process]::GetProcessById($carriers[0].pid)
                try {
                    $null=$carrier.Handle
                    if($carrier.HasExited){throw 'Selected carrier exited before identity check'}
                    $carrierPath=$carrier.MainModule.FileName
                    $expectedCarrier=Join-Path $binary 'ntvwm.exe'
                    if($carrierPath -ine $expectedCarrier){throw 'Snapshot PID is not this package native worker'}
                    $hash=(Get-FileHash $carrierPath).Hash
                    if($hash -ne (Get-FileHash $expectedCarrier).Hash){throw 'Selected worker is not this package image'}
                    $machine=Get-PeMachine $carrierPath
                    if($machine -ne $(if($WorkerMachine -eq 'AMD64'){0x8664}else{0x14c})){throw 'Actual native worker image width mismatch'}
                    [pscustomobject]@{PID=$carrier.Id;Image=$carrierPath;Machine=$machine;Sha256=$hash}|
                        ConvertTo-Json|Set-Content (Join-Path $log ('carrier-'+$index+'.json'))
                }finally{$carrier.Dispose()}
            }
            if($Reentry){
                $workers=@($rows|Where-Object {$_.category -eq 2 -and $_.kind -in @(2,3)})
                if($workers.Count -gt 1){throw 'Bitness-only reentry created another NTVWM worker'}
                if($hit -and $phase){
                    if($workerPid -and $workerPid -ne $selected[0].pid){throw 'Worker changed across actual native reentry'}
                    $workerPid=$selected[0].pid;$seen[$phase]=$wanted
                }
                $hit=$seen.ContainsKey('child') -and $seen.ContainsKey('parent')
            }
        }
        if($hit){break}
        $null=$process.WaitForExit(100)
    }while((!$process.HasExited -or $GuiTarget) -and [DateTime]::UtcNow -lt $deadline)
    if(!$hit){throw 'Actual native direct task machine not projected by authenticated NTSRV snapshot'}
    if(!$process.WaitForExit(25000)){throw 'Direct observer did not finish'}
    if($process.ExitCode){throw 'Direct observer failed'}
    $result=Get-Content $report -Raw
    if($GuiTarget){
        if($result -notmatch '(?m)^result=exited\r?$' -or $result -notmatch '(?m)^exit=0x00000000\r?$'){throw 'GUI startup-only completion failed'}
        $target=$selected[0]
        $guiProcess=[Diagnostics.Process]::GetProcessById($target.pid)
        $null=$guiProcess.Handle
        if($target.actions -ne 0 -or $target.depth -ne 0 -or $guiProcess.HasExited -or $guiProcess.MainModule.FileName -ine $fixture){
            throw 'Expected exact live, detached and read-only GUI target'
        }
        $close=@(& $monitor --close-node 4 ([string]$target.pid) 2>&1)
        $status=$LASTEXITCODE
        $close|Set-Content (Join-Path $log 'gui-close.txt')
        if(!$status -or ($close -join "`n") -notmatch "(?m)^TerminateWorker pid=$($target.pid) error=50\r?$" -or $guiProcess.HasExited){
            throw 'Detached GUI management close must be refused while the pinned target is alive'
        }
        $null=$release.Set()
        if(!$guiProcess.WaitForExit(5000) -or $guiProcess.ExitCode -ne 37){throw 'Detached GUI did not return its own exit 37'}
        "PASS actual $NativeMachine GUI: detached kind=$expectedKind, startup-only result 0, close refuses 50, target exit 37"
        return
    }
    $screen=Get-Content ($report+'.console.txt') -Raw
    if($Reentry){
        if($result -notmatch 'result=exited' -or $result -notmatch 'exit=0x00000017' -or
           $screen.IndexOf('REENTRY-CHILD-DONE') -lt 0 -or
           $screen.IndexOf('REENTRY-PARENT-DONE') -le $screen.IndexOf('REENTRY-CHILD-DONE')){throw 'Native reentry output/real parent receipt failed'}
        "PASS $NativeMachine opposite-width reentry: same NTVWM PID=$workerPid, child kind=$($seen.child), parent kind=$($seen.parent), output order and real exit23"
        return
    }
    if($result -notmatch 'result=exited' -or $result -notmatch 'exit=0x00000000' -or
       $screen.IndexOf('MACHINE-BEGIN') -lt 0 -or $screen.IndexOf('MACHINE-END') -le $screen.IndexOf('MACHINE-BEGIN')){throw 'Direct completion/output order failed'}
    "PASS actual $NativeMachine direct target: authenticated kind=$expectedKind and real completion/output order"
}finally{
    if($process){if(!$process.HasExited){$process.Kill();$null=$process.WaitForExit(5000)};$process.Dispose()}
    if($release){$null=$release.Set();$release.Dispose()}
    if($ready){$ready.Dispose()}
    if($guiProcess){$guiProcess.Dispose()}
    try{if($scope){Stop-IsolatedPackageScope $scope}}finally{if($stage){Remove-PhysicalRuntimeStage $stage}}
}
