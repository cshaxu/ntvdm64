[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$PackageRoot,
    [Parameter(Mandatory)][string]$Observer,
    [Parameter(Mandatory)][Alias('EntryHookVdd')][string]$Vdd,
    [Parameter(Mandatory)][string]$LogRoot,
    [ValidateSet('Startup','Memory','Terminate','Multiline')][string]$Case='Startup',
    [switch]$WorkerLoss
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
$build = (Resolve-Path "$PSScriptRoot/../../build").Path + '\'
$LogRoot = [IO.Path]::GetFullPath($LogRoot)
if (!$LogRoot.StartsWith($build, [StringComparison]::OrdinalIgnoreCase) -or
    (Test-Path -LiteralPath $LogRoot)) { throw 'Require fresh repository build evidence' }
$Observer = (Resolve-Path -LiteralPath $Observer).Path
$Vdd = (Resolve-Path -LiteralPath $Vdd).Path
if ($WorkerLoss -and $Case -ne 'Startup') { throw 'WorkerLoss uses the ordinary entry-hook fixture' }
$template = switch ($Case) {
    Memory { 'S44-MEMORY-NTVDM.REG' }
    Terminate { 'S44-TERMINATE-NTVDM.REG' }
    Multiline { 'S45-VDD-MULTILINE-NTVDM.REG' }
    default { 'S44-ENTRY-HOOK-NTVDM.REG' }
}
$expectedVdd = switch ($Case) {
    Memory { 's44-memory-vdd.dll' }
    Terminate { 's44-terminate-vdd.dll' }
    default { 's44-entry-hook-vdd.dll' }
}
if ([IO.Path]::GetFileName($Vdd) -ine $expectedVdd) { throw "$Case requires $expectedVdd" }
$registryTemplate = "$PSScriptRoot/../mvdm-host/fixtures/$template"

function Start-S44Observation([string]$Name, [string]$Command, [string]$InputText, [string]$GateName) {
    $report = Join-Path $LogRoot "$Name.txt"
    $start = [Diagnostics.ProcessStartInfo]::new($Observer)
    $start.UseShellExecute = $false
    $start.CreateNoWindow = $true
    $start.WorkingDirectory = $runtime
    $start.EnvironmentVariables['MVDM_OBSERVER_PRIVATE_DESKTOP'] = '1'
    $start.EnvironmentVariables['S44_VDD_TRACE_PATH'] = $trace
    $start.EnvironmentVariables.Remove('MVDM_OBSERVER_INPUT_GATE') | Out-Null
    foreach ($argument in @($launcher, $runtime, $report, '--observation-timeout-ms', '20000')) {
        $start.ArgumentList.Add($argument)
    }
    if ($InputText) {
        $start.EnvironmentVariables['MVDM_OBSERVER_INPUT_GATE'] = $GateName
        $start.ArgumentList.Add('--observe-console-input-text')
        $start.ArgumentList.Add($InputText)
    }
    $start.ArgumentList.Add($Command)
    $process = [Diagnostics.Process]::Start($start)
    $observations.Add($process)
    [pscustomobject]@{ Process = $process; Report = $report }
}

function Read-S44Result($Observation) {
    if (!$Observation.Process.WaitForExit(30000) -or $Observation.Process.ExitCode) {
        throw "Observer failure: $($Observation.Report)"
    }
    $record = Get-Content -LiteralPath $Observation.Report -Raw
    if ($record -notmatch '(?m)^result=exited\r?$' -or
        $record -notmatch '(?m)^exit=0x([0-9a-f]+)\r?$') {
        throw "No natural launcher exit: $($Observation.Report)"
    }
    [Convert]::ToUInt32($Matches[1], 16)
}

function Wait-S44Prompt($Observation) {
    $snapshot = $Observation.Report + '.pre-input-console.txt.console.txt'
    $deadline = [DateTime]::UtcNow.AddSeconds(16)
    $prompt = '(?im)^\[\d+\]\s*' + [regex]::Escape($runtime) + '>'
    do {
        if ((Test-Path -LiteralPath $snapshot) -and
            (Get-Content -LiteralPath $snapshot -Raw) -match $prompt) { return }
        if ($Observation.Process.HasExited) { break }
        Start-Sleep -Milliseconds 50
    } while ([DateTime]::UtcNow -lt $deadline)
    throw "No held COMMAND prompt: $snapshot"
}

function Read-S44Workers {
    $rows = @(Get-CimInstance Win32_Process -Filter "Name='ntvdm.exe' OR Name='ntsrv.exe'")
    $worker = @($rows | Where-Object ExecutablePath -eq (Join-Path $binary 'ntvdm.exe'))
    $broker = @($rows | Where-Object ExecutablePath -eq (Join-Path $binary 'ntsrv.exe'))
    if ($worker.Count -ne 1 -or $broker.Count -ne 1 -or
        $worker[0].ParentProcessId -ne $broker[0].ProcessId) {
        throw 'Expected one worker created by the staged broker'
    }
    [pscustomobject]@{ Worker = $worker[0]; Broker = $broker[0] }
}

function Assert-S44Mem([string]$Report) {
    $console = Get-Content -LiteralPath ($Report + '.console.txt') -Raw
    if ($console -notmatch 'bytes total conventional memory' -or
        $console -notmatch 'MS-DOS resident in High Memory Area' -or
        $console -match 'Bad command or filename') { throw "Missing successful guest MEM output: $Report" }
    $markers = @(Get-Content -LiteralPath $trace)
    $required = @('CREATE', 'TERMINATE', 'BLOCK')
    if ($Case -eq 'Memory') { $required += @('MEMORY_CYCLE_OK', 'IRQ_CYCLE_OK', 'DMA_CYCLE_OK') }
    foreach ($marker in $required) {
        if ($markers -notcontains $marker) { throw "Missing shadow VDD callback: $marker in $trace" }
    }
}

$runtime = $null
$scope = $null
$gate = $null
$observations = [Collections.Generic.List[Diagnostics.Process]]::new()
try {
    $runtime = New-PhysicalRuntimeStage $PackageRoot -FreshPackageIdentity -TestFiles $Vdd
    $scope = New-IsolatedPackageScope $runtime
    $binary = Get-PackageBinaryRoot $runtime
    $launcher = Join-Path $binary 'run16.exe'
    $null = New-Item -ItemType Directory -Path $LogRoot
    Save-IsolatedPackageManifest $runtime (Join-Path $LogRoot 'stage-manifest.json')
    Get-FileHash -LiteralPath $Observer, $Vdd, $registryTemplate |
        Export-Csv -LiteralPath (Join-Path $LogRoot 'inputs.csv') -NoTypeInformation
    $bytes = [Text.Encoding]::ASCII.GetBytes($runtime)
    $payload = ($bytes | ForEach-Object { $_.ToString('x2') }) -join ','
    $registry = Get-Content -LiteralPath $registryTemplate -Raw
    $prefix = '"VDD"=hex(7):'
    $originalRoot = '4f,3a,5c,77,69,6e,6e,74,'
    if (!$registry.Contains($prefix + $originalRoot)) { throw 'Missing original fixture root bytes' }
    # Substitute only O:\winnt, keeping the selected REG_MULTI_SZ line structure.
    $registry = $registry.Replace($prefix + $originalRoot, $prefix + $payload + ',')
    [IO.File]::WriteAllText((Join-Path $binary 'NTVDM.REG'), $registry, [Text.Encoding]::ASCII)
    [IO.File]::WriteAllText((Join-Path $LogRoot 'NTVDM.REG'), $registry, [Text.Encoding]::ASCII)

    $trace = Join-Path $LogRoot 'startup-vdd.txt'
    if (!$WorkerLoss) {
        $startup = Start-S44Observation 'startup-mem' 'MEM.EXE' '' ''
        if ((Read-S44Result $startup) -ne 0) { throw 'Independent MEM launcher returned a failure' }
        if ($Case -eq 'Terminate') {
            $markers = @(Get-Content -LiteralPath $trace)
            if (($markers -join ',') -ne 'CREATE,TERMINATE_VDM_REQUEST') { throw 'Missing exact VDD termination request' }
            $report = Get-Content -LiteralPath $startup.Report -Raw
            $liveBroker = @(Get-CimInstance Win32_Process -Filter "Name='ntsrv.exe'" |
                Where-Object ExecutablePath -eq (Join-Path $binary 'ntsrv.exe'))
            if ($liveBroker.Count -ne 1 -or $report -notmatch "(?m)^direct-child pid=$($liveBroker[0].ProcessId) name=ntsrv\.exe " -or
                @(Get-CimInstance Win32_Process -Filter "Name='ntvdm.exe'" |
                    Where-Object ExecutablePath -eq (Join-Path $binary 'ntvdm.exe')).Count) {
                throw 'VDD termination must retire only the worker and preserve its broker'
            }
            $console = Get-Content -LiteralPath ($startup.Report + '.console.txt') -Raw
            if ($console -match 'bytes total conventional memory') { throw 'MEM executed after VDD termination request' }
            'S44_VDD_TERMINATE_END_TO_END_OK'
        } else {
            Assert-S44Mem $startup.Report
            'S44_VDD_SHADOW_END_TO_END_OK'
        }
    } else {
        $gateName = 'Local\MvdmS44-' + [guid]::NewGuid().ToString('N')
        $gate = [Threading.EventWaitHandle]::new($false, [Threading.EventResetMode]::ManualReset, $gateName)
        $loss = Start-S44Observation 'before-loss' 'COMMAND.COM' "exit`r" $gateName
        Wait-S44Prompt $loss
        $before = Read-S44Workers
        if (@(Get-Content -LiteralPath $trace) -notcontains 'CREATE') {
            throw 'No shadow VDD enrollment before worker loss'
        }
        Stop-IdentityCheckedProcesses @($before.Worker) $scope.Paths
        $null = $gate.Set()
        if ((Read-S44Result $loss) -ne 1067) { throw 'Worker loss must return 1067' }

        $trace = Join-Path $LogRoot 'restart-vdd.txt'
        $null = $gate.Reset()
        $recovery = Start-S44Observation 'restart-mem' 'COMMAND.COM' "mem.exe`rexit`r" $gateName
        Wait-S44Prompt $recovery
        $after = Read-S44Workers
        if ($after.Broker.ProcessId -ne $before.Broker.ProcessId -or
            $after.Broker.CreationDate -ne $before.Broker.CreationDate -or
            $after.Worker.ProcessId -eq $before.Worker.ProcessId) {
            throw 'Expected replacement worker from the original broker'
        }
        [pscustomobject]@{
            broker = $before.Broker.ProcessId
            lostWorker = $before.Worker.ProcessId
            replacementWorker = $after.Worker.ProcessId
        } | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $LogRoot 'worker-lifecycle.json')
        $null = $gate.Set()
        $result = Read-S44Result $recovery
        # Interactive XP COMMAND returns 1 after its built-in EXIT, while direct MEM returns 0.
        if ($result -ne 1) { throw "Post-loss COMMAND returned $result" }
        Assert-S44Mem $recovery.Report
        'S44_VDD_WORKER_LOSS_END_TO_END_OK'
    }
} finally {
    if ($gate) { $null = $gate.Set() }
    try {
        if ($scope) { Stop-IsolatedPackageScope $scope }
    } finally {
        foreach ($process in $observations) {
            if (!$process.HasExited -and !$process.WaitForExit(25000)) {
                $process.Kill()
                $null = $process.WaitForExit(5000)
            }
            $process.Dispose()
        }
        if ($gate) { $gate.Dispose() }
        if ($runtime) { Remove-PhysicalRuntimeStage $runtime }
    }
}
