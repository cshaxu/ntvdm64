[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Observer,
    [string]$PackageRoot='O:\winnt',
    [string]$LogRoot='O:\winnt\Logs2',
    [Parameter(Mandatory)][string]$LogPrefix,
    [switch]$WorkerLoss,
    [switch]$LauncherLoss,
    [switch]$FrontendLoss,
    [switch]$NestedWorkerLoss,
    [switch]$NestedInteractive,
    [switch]$MiddleLayerLoss,
    [switch]$MiddleLayerInputProbe,
    [switch]$RootTargetLoss,
    [string]$WorkerWindowObserver
)
$ErrorActionPreference='Stop'
if($RootTargetLoss -and (!$NestedWorkerLoss -or $NestedInteractive -or $MiddleLayerLoss -or
    $MiddleLayerInputProbe -or $WorkerLoss -or $FrontendLoss -or
    $LauncherLoss)){
    throw 'RootTargetLoss requires only NestedWorkerLoss'
}
if($MiddleLayerInputProbe -and !$MiddleLayerLoss){throw 'MiddleLayerInputProbe requires MiddleLayerLoss'}
if($MiddleLayerLoss -and (!$NestedWorkerLoss -or !$NestedInteractive -or $FrontendLoss)){
    throw 'Middle-layer test requires NestedWorkerLoss/NestedInteractive and no broker/frontend loss'
}
$Observer=(Resolve-Path -LiteralPath $Observer).Path
$PackageRoot=(Resolve-Path -LiteralPath $PackageRoot).Path
$LogRoot=(Resolve-Path -LiteralPath $LogRoot).Path
if($LogPrefix -notmatch '^[a-z0-9-]+$'){throw 'Invalid log prefix'}
$trace=Join-Path $LogRoot "$LogPrefix.trace"
if(Test-Path -LiteralPath $trace){throw 'Use a fresh log prefix'}
$paths=@('run16.exe','ntsrv.exe','ntvdm.exe','ntcon.exe') | ForEach-Object {Join-Path $PackageRoot $_}
function PackageProcesses {
    @(Get-CimInstance Win32_Process -Filter "Name='run16.exe' OR Name='ntsrv.exe' OR Name='ntvdm.exe' OR Name='ntcon.exe'" | Where-Object {$_.ExecutablePath -in $paths})
}
function ObservedProcesses {
    $shells=@((Join-Path $env:SystemRoot 'System32\cmd.exe'),(Join-Path $env:SystemRoot 'SysWOW64\cmd.exe'))
    @(Get-CimInstance Win32_Process -Filter "Name='run16.exe' OR Name='ntsrv.exe' OR Name='ntvdm.exe' OR Name='ntcon.exe' OR Name='cmd.exe' OR Name='console-startup-observer.exe'" |
        Where-Object {$_.ExecutablePath -in $paths -or $_.ExecutablePath -eq $Observer -or $_.ExecutablePath -in $shells})
}
if((PackageProcesses).Count){throw 'Package already in use'}
$owned=[Collections.Generic.HashSet[int]]::new()
$observers=[Collections.Generic.List[object]]::new()
$results=[Collections.Generic.List[string]]::new()
$previousGate=[Environment]::GetEnvironmentVariable('MVDM_OBSERVER_INPUT_GATE')
$previousPostExit=[Environment]::GetEnvironmentVariable('MVDM_OBSERVER_POST_EXIT_MS')
$inputGate=$null
$postFrontend=@()
function CollectOwned {
    foreach($o in $observers){
        if(Test-Path -LiteralPath $o.Report){
            $m=[regex]::Match((Get-Content -LiteralPath $o.Report -Raw),'(?m)^pid=(\d+)')
            if($m.Success){[void]$owned.Add([int]$m.Groups[1].Value)}
        }
    }
    for($depth=0;$depth -lt 8;++$depth){
        $new=@(ObservedProcesses | Where-Object {$owned.Contains([int]$_.ParentProcessId) -and !$owned.Contains([int]$_.ProcessId)})
        foreach($p in $new){[void]$owned.Add([int]$p.ProcessId)}
        if(!$new.Count){break}
    }
}
function StartObserved([string]$name,[string]$target,[string]$inputText=''){
    $report=Join-Path $LogRoot "$LogPrefix-$name.txt"
    $args=@((Join-Path $PackageRoot 'run16.exe'),$PackageRoot,$report,$target,'--observation-timeout-ms','20000')
    if($inputText){$args+=@('--observe-console-input-text',('"'+$inputText+'"'))}
    $start=[Diagnostics.ProcessStartInfo]::new($Observer,($args -join ' '))
    $start.UseShellExecute=$false
    $start.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden
    $start.WorkingDirectory=$PackageRoot
    foreach($key in @('MVDM_OBSERVER_PRIVATE_DESKTOP','MVDM_OBSERVER_INPUT_GATE')){
        $value=[Environment]::GetEnvironmentVariable($key)
        if($value){$start.EnvironmentVariables[$key]=$value}
    }
    $p=[Diagnostics.Process]::Start($start)
    [void]$owned.Add($p.Id)
    $o=[pscustomobject]@{Process=$p;Report=$report;Name=$name}
    $observers.Add($o)
    return $o
}
function FinishObserved($o,[long]$expected){
    if(!$o.Process.WaitForExit(55000)){throw "Observer timeout: $($o.Name)"}
    if($o.Process.ExitCode -ne 0){throw "Observer failed before final report: $($o.Name) exit=$($o.Process.ExitCode)"}
    CollectOwned
    $record=Get-Content -LiteralPath $o.Report -Raw
    $match=[regex]::Match($record,'(?m)^exit=0x([0-9a-f]+)')
    if($record -notmatch '(?m)^result=exited' -or !$match.Success){throw "No exit: $($o.Name)"}
    $actual=[Convert]::ToUInt32($match.Groups[1].Value,16)
    if($actual -ne $expected){throw "$($o.Name): $actual expected $expected"}
    $results.Add("PASS $($o.Name): $actual")
}
try {
    # Retain the native Console after root death: observer teardown must not
    # deliver CTRL_CLOSE_EVENT and masquerade as launcher-driven termination.
    if($FrontendLoss -or $LauncherLoss -or $RootTargetLoss -or $MiddleLayerInputProbe){$env:MVDM_OBSERVER_POST_EXIT_MS='5000'}
    if($NestedWorkerLoss){
        if(($FrontendLoss) -and $NestedInteractive){throw 'Interactive recovery selects worker or inner launcher loss only'}
        $failureCode=1067
        $inputGate=[Threading.EventWaitHandle]::new($false,[Threading.EventResetMode]::ManualReset,('Local\MvdmNestedLoss-'+$PID))
        [Environment]::SetEnvironmentVariable('MVDM_OBSERVER_INPUT_GATE',('Local\MvdmNestedLoss-'+$PID))
        $target=if($NestedInteractive){'cmd.exe /d /k run16.exe cmd.exe /d /c run16.exe COMMAND.COM'}else{'cmd.exe /d /c run16.exe cmd.exe /d /c run16.exe COMMAND.COM'}
        $inputText=if($NestedInteractive){"echo NESTED-RECOVERED`rexit /b 23`r"}else{"exit`r"}
        $loss=StartObserved 'nested-worker-loss' $target $inputText
        $screen=$loss.Report+'.pre-input-console.txt.console.txt'
        $deadline=[DateTime]::UtcNow.AddSeconds(15)
        do {
            if((Test-Path -LiteralPath $screen) -and ((Get-Content -LiteralPath $screen -Raw) -match '(?i)[a-z]:\\[^\r\n]*>')){break}
            Start-Sleep -Milliseconds 50
        } while([DateTime]::UtcNow -lt $deadline)
        if(!(Test-Path -LiteralPath $screen) -or ((Get-Content -LiteralPath $screen -Raw) -notmatch '(?i)[a-z]:\\[^\r\n]*>')){throw 'Nested COMMAND never reached real prompt'}
        CollectOwned
        $chain=@(ObservedProcesses | Where-Object {$owned.Contains([int]$_.ProcessId)})
        $launchers=@($chain | Where-Object {$_.Name -eq 'run16.exe'})
        $shells=@($chain | Where-Object {$_.Name -eq 'cmd.exe'})
        $workers=@($chain | Where-Object {$_.Name -eq 'ntvdm.exe'})
        $servers=@($chain | Where-Object {$_.Name -eq 'ntsrv.exe'})
        $chain | Select-Object ProcessId,ParentProcessId,Name,ExecutablePath,CommandLine |
            ConvertTo-Json -Depth 3 | Set-Content -LiteralPath (Join-Path $LogRoot "$LogPrefix-chain.json") -Encoding utf8
        if($launchers.Count -ne 3 -or $shells.Count -ne 2 -or $workers.Count -ne 1 -or $servers.Count -ne 1){throw 'Expected three run16, two CMD, one worker and one broker'}
        $root=@($launchers | Where-Object {$_.ParentProcessId -notin $shells.ProcessId})
        if($root.Count -ne 1){throw 'Cannot identify unique outer run16'}
        $outerShell=@($shells | Where-Object {$_.ParentProcessId -eq $root[0].ProcessId})
        if($outerShell.Count -ne 1){throw 'Cannot identify outer native shell'}
        $inner=@($launchers | Where-Object {$_.ProcessId -eq $workers[0].ParentProcessId})
        if($inner.Count -ne 1){throw 'Cannot identify inner DOS launcher'}
        $survivors=if($NestedInteractive){@($root[0].ProcessId,$outerShell[0].ProcessId)}else{@()}
        $retained=@($chain | Where-Object {$_.Name -in @('run16.exe','cmd.exe') -or (($FrontendLoss -or $LauncherLoss -or $MiddleLayerLoss -or $RootTargetLoss) -and $_.Name -eq 'ntvdm.exe')} | ForEach-Object {
            $process=Get-Process -Id $_.ProcessId; [void]$process.Handle
            [pscustomobject]@{Process=$process;Name=$_.Name;Id=$_.ProcessId}
        })
        try {
            if($MiddleLayerLoss){
                $middle=@($launchers | Where-Object {$_.ParentProcessId -eq $outerShell[0].ProcessId})
                if($middle.Count -ne 1){throw 'Cannot identify middle launcher'}
                $middleTarget=@($shells | Where-Object {$_.ParentProcessId -eq $middle[0].ProcessId})
                if($middleTarget.Count -ne 1){throw 'Cannot identify middle native target'}
                $victimId=if($LauncherLoss){$middle[0].ProcessId}else{$middleTarget[0].ProcessId}
                Stop-Process -Id $victimId
                foreach($id in @($middle[0].ProcessId,$middleTarget[0].ProcessId)){
                    $item=@($retained | Where-Object {$_.Id -eq $id})[0]
                    if($LauncherLoss -and $id -eq $middleTarget[0].ProcessId){
                        if($item.Process.WaitForExit(500)){throw 'Inner launcher death terminated its native target'}
                        $results.Add("PASS handed-off native target survives launcher loss: PID=$id")
                        continue
                    }
                    if(!$item.Process.WaitForExit(5000)){throw "Middle pair remains alive: $id"}
                    if((!$LauncherLoss -or $id -eq $victimId) -and $item.Process.ExitCode -ne -1){throw 'Middle pair did not preserve native target termination status'}
                    $results.Add("PASS middle pair exit: $($item.Name) PID=$id code=$($item.Process.ExitCode)")
                }
                foreach($id in @($root[0].ProcessId,$outerShell[0].ProcessId,$inner[0].ProcessId,$workers[0].ProcessId)){
                    $item=@($retained | Where-Object {$_.Id -eq $id})[0]
                    if($item.Process.WaitForExit(300)){throw "Unexpected cross-layer termination: $id"}
                    $results.Add("PASS no recursive cleanup: $($item.Name) PID=$id survives")
                }
                if($MiddleLayerInputProbe){
                    $postFrontend=@($inner[0].ProcessId,$workers[0].ProcessId | ForEach-Object {
                        $p=Get-Process -Id $_;[void]$p.Handle;$p
                    })
                    $results.Add('OBSERVATION: sending recovery input with both outer CMD and descendant DOS alive; no second fault')
                } else {
                # Deliberately release the surviving DOS descendant with a
                # SECOND fault. No input is sent while both shells are live.
                # This cannot certify concurrent input ownership before release.
                Stop-Process -Id $workers[0].ProcessId
                $innerProcess=@($retained | Where-Object {$_.Id -eq $inner[0].ProcessId})[0].Process
                if(!$innerProcess.WaitForExit(5000) -or $innerProcess.ExitCode -ne 1067){throw 'Surviving inner launcher did not report the separate worker fault'}
                $results.Add('PASS separate descendant worker fault returns 1067; parent input recovery follows this release')
                }
            } else {
            $victimId=if($RootTargetLoss){$outerShell[0].ProcessId}elseif($FrontendLoss){$root[0].ProcessId}elseif($LauncherLoss){$inner[0].ProcessId}else{$workers[0].ProcessId}
            Stop-Process -Id $victimId
            foreach($item in @($retained | Where-Object {$_.Id -notin $survivors})){
                $mustSurvive=($LauncherLoss -and $item.Name -eq 'ntvdm.exe')
                if($mustSurvive){
                    if($item.Process.WaitForExit(300)){throw "Execution was ended by ancestor/root-I/O loss: $($item.Name) PID=$($item.Id) code=$($item.Process.ExitCode)"}
                    $results.Add("PASS survives ancestor/root-I/O loss: $($item.Name) PID=$($item.Id)")
                    continue
                }
                if(!$item.Process.WaitForExit(8000)){
                    if($item.Name -eq 'ntvdm.exe' -and $WorkerWindowObserver){
                        & $WorkerWindowObserver $item.Id "NTVDMConsoleTest-$($loss.Process.Id)" |
                            Set-Content -LiteralPath (Join-Path $LogRoot "$LogPrefix-worker-windows.txt") -Encoding utf8
                    }
                    throw "Nested process still alive: $($item.Name) PID=$($item.Id)"
                }
                $expectedCode=if(($FrontendLoss -and $item.Id -eq $victimId) -or ($LauncherLoss -and $item.Name -ne 'ntvdm.exe')){-1}else{$failureCode}
                if($RootTargetLoss -and $item.Id -in @($root[0].ProcessId,$victimId)){$expectedCode=-1}
                if(($FrontendLoss -or $RootTargetLoss) -and $item.Name -eq 'ntvdm.exe'){
                    $results.Add("PASS root session closes worker: PID=$($item.Id) code=$($item.Process.ExitCode)")
                    continue
                }
                if($item.Process.ExitCode -ne $expectedCode){throw "Wrong propagated code: $($item.Name) PID=$($item.Id) code=$($item.Process.ExitCode) expected=$expectedCode"}
                $results.Add("PASS chain exit: $($item.Name) PID=$($item.Id) code=$expectedCode")
            }
            }
            foreach($item in @($retained | Where-Object {$_.Id -in $survivors})){
                if($item.Process.HasExited){throw "Interactive owner unexpectedly exited: $($item.Name) PID=$($item.Id)"}
                $results.Add("PASS interactive owner survives: $($item.Name) PID=$($item.Id)")
            }
            if(!(PackageProcesses | Where-Object {$_.ProcessId -eq $servers[0].ProcessId})){throw 'Broker died with nested worker'}
        } finally {foreach($item in $retained){$item.Process.Dispose()}}
        [void]$inputGate.Set()
        FinishObserved $loss $(if($NestedInteractive){23}elseif($FrontendLoss -or $LauncherLoss -or $RootTargetLoss){[uint32]::MaxValue}else{$failureCode})
        if($MiddleLayerInputProbe){
            foreach($p in $postFrontend){
                if(!$p.WaitForExit(8000)){throw "Associated DOS endpoint survives completed root session: PID=$($p.Id)"}
                $results.Add("PASS root completion closes associated DOS endpoint: PID=$($p.Id) code=$($p.ExitCode)")
            }
        }
        if($NestedInteractive -and ((Get-Content -LiteralPath ($loss.Report+'.console.txt') -Raw) -notmatch '(?m)^\[\d+\]\s*NESTED-RECOVERED\s*$')){throw 'Interactive CMD did not execute the recovery command'}
        $after=StartObserved 'after-nested-loss' 'MEM.EXE'; FinishObserved $after 0
        if(((Get-Content -LiteralPath ($after.Report+'.console.txt') -Raw) -replace '\s','') -notmatch 'bytesavailableXMSmemory'){throw 'No real MEM output after nested loss'}
    } else {
        throw 'Use node test/broker/verify-broker-packages.mjs lifecycle for default broker lifecycle checks.'
    }
} finally {
    CollectOwned
    foreach($p in $postFrontend){$p.Dispose()}
    foreach($p in (PackageProcesses | Where-Object {$owned.Contains([int]$_.ProcessId)})){Stop-Process -Id $p.ProcessId -ErrorAction SilentlyContinue}
    foreach($p in (ObservedProcesses | Where-Object {$_.Name -eq 'cmd.exe' -and $owned.Contains([int]$_.ProcessId)})){Stop-Process -Id $p.ProcessId -ErrorAction SilentlyContinue}
    foreach($o in $observers){if(!$o.Process.HasExited){Stop-Process -Id $o.Process.Id -ErrorAction SilentlyContinue}}
    foreach($entry in @{
        MVDM_OBSERVER_INPUT_GATE=$previousGate
        MVDM_OBSERVER_POST_EXIT_MS=$previousPostExit
    }.GetEnumerator()){
        # Preserve absence, not an empty variable (which Win32 size queries
        # distinguish and presence-triggered observer switches would enable).
        if($null -eq $entry.Value){[Environment]::SetEnvironmentVariable($entry.Key,[NullString]::Value)}
        else{[Environment]::SetEnvironmentVariable($entry.Key,[string]$entry.Value)}
    }
    if($inputGate){[void]$inputGate.Set();$inputGate.Dispose()}
    $results | Set-Content -LiteralPath (Join-Path $LogRoot "$LogPrefix-results.txt") -Encoding utf8
    $results | Write-Output
}
