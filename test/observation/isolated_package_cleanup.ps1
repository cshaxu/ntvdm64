# Test-only ownership boundary. Never use this for publication or O:\winnt.
# Caller creates the scope before starting any case; exact isolated paths are
# the only cleanup authority, not image names or normal idle deadlines.
$script:IsolatedPackageCleanupRoot=$PSScriptRoot
function Get-IsolatedFileSha256([string]$LiteralPath) {
    $path=(Resolve-Path -LiteralPath $LiteralPath -ErrorAction Stop).Path
    $algorithm=[Security.Cryptography.SHA256]::Create()
    $stream=[IO.File]::OpenRead($path)
    try {return ([BitConverter]::ToString($algorithm.ComputeHash($stream))).Replace('-','')}
    finally {$stream.Dispose();$algorithm.Dispose()}
}
function Save-IsolatedPackageManifest([string]$Runtime, [string]$Destination) {
    $manifest = Join-Path $Runtime 'product-system32-manifest.json'
    $rows = Get-Content -LiteralPath $manifest -Raw | ConvertFrom-Json
    $rows = @($rows)
    $expected = @('run16.exe','ntsrv.exe','ntcon.exe','ntvdm.exe','ntvwm.exe',
        'ntmon.exe','WOW32.DLL','VDMREDIR.DLL','nthook32.dll','nthook64.dll','VCDEX.DLL','NTVDMD.DLL','VJOY.DLL')
    if (!$rows.Count -or $rows.Count -gt $expected.Count -or
            @($rows | Select-Object -ExpandProperty Name -Unique).Count -ne $rows.Count) {
        throw 'Expected unique staged component records'
    }
    foreach ($row in $rows) {
        if ($row.Name -notin $expected -or $row.RelativePath -ne ('system32\' + $row.Name) -or
                [IO.Path]::GetFileName($row.Name) -ne $row.Name) {
            throw 'Invalid staged component path'
        }
        if ((Get-IsolatedFileSha256 (Join-Path $Runtime $row.RelativePath)) -ne $row.Sha256) {
            throw "Staged component hash mismatch: $($row.Name)"
        }
    }
    Copy-Item -LiteralPath $manifest -Destination $Destination
}
function Get-IsolatedPackageTool {
    $reader = Join-Path $script:IsolatedPackageCleanupRoot '../../build/.ninja/build-tools/ntvdm-package-id.exe'
    if (!(Test-Path -LiteralPath $reader -PathType Leaf)) {
        throw 'Build native tools with tools/build/bootstrap.cmd first'
    }
    return $reader
}
function Get-IsolatedPackageIdentity([string]$Image) {
    $identity = & (Get-IsolatedPackageTool) --read $Image
    if ($LASTEXITCODE -ne 0) { return $null }
    if ($identity -cnotmatch '^[0-9A-F]{32}$') { throw 'Invalid package identity reader output' }
    return $identity
}
function Get-PhysicalRuntimeStageRoot {
    return 'O:\tmp'
}
function Test-PhysicalRuntimeStage([string]$Path) {
    if (!(Test-Path -LiteralPath $Path -PathType Container)) { return $false }
    $root = (Resolve-Path -LiteralPath $Path).Path
    $stageRoot = (Get-PhysicalRuntimeStageRoot).TrimEnd('\') + '\'
    if (!$root.StartsWith($stageRoot, [StringComparison]::OrdinalIgnoreCase)) { return $false }
    return Test-Path -LiteralPath (Join-Path $root '.ntvdm64-test-stage.json') -PathType Leaf
}
function New-PhysicalRuntimeStage([string]$PackageRoot,
    [ValidateSet('run16.exe','ntsrv.exe','ntcon.exe','ntvdm.exe','ntvwm.exe')]
    [string[]]$RuntimeImages=@('run16.exe','ntsrv.exe','ntcon.exe','ntvdm.exe','ntvwm.exe'),
    [string[]]$TopLevelNames=@(),
    [switch]$FreshPackageIdentity,
    [string[]]$TestFiles=@(),
    [string]$TestSubdirectory,
    [switch]$TestInBinary,
    [string[]]$NativePeers=@(),
    [switch]$BindTestIdentity,
    [switch]$ReplaceTestFiles) {
    if(!$RuntimeImages.Count){throw 'At least one runtime image is required'}
    $runner=Join-Path $script:IsolatedPackageCleanupRoot '../../build/.ninja/build-tools/stage-runtime.cmd'
    $arguments=@('-PackageRoot',(Resolve-Path -LiteralPath $PackageRoot).Path)
    foreach($name in $RuntimeImages){$arguments+=@('-RuntimeImage',$name)}
    foreach($name in $TopLevelNames){$arguments+=@('-Include',$name)}
    foreach($file in $TestFiles){$arguments+=@('-TestFile',$file)}
    foreach($file in $NativePeers){$arguments+=@('-NativePeer',$file)}
    if($TestSubdirectory){$arguments+=@('-TestSubdirectory',$TestSubdirectory)}
    if($TestInBinary){$arguments+='-TestInBinary'}
    if($FreshPackageIdentity){$arguments+='-FreshPackageIdentity'}
    if($BindTestIdentity){$arguments+='-BindTestIdentity'}
    if($ReplaceTestFiles){$arguments+='-ReplaceTestFiles'}
    $stage=@(& $runner @arguments)
    if($LASTEXITCODE -or $stage.Count -ne 1){throw "CMD physical staging failed ($LASTEXITCODE)"}
    return $stage[0]
}
function Remove-PhysicalRuntimeStage([string]$Stage) {
    if (!(Test-PhysicalRuntimeStage $Stage)) { throw 'Refuse to remove a non-stage path' }
    $root = (Resolve-Path -LiteralPath $Stage).Path
    $marker = Get-Content -LiteralPath (Join-Path $root '.ntvdm64-test-stage.json') -Raw | ConvertFrom-Json
    foreach ($row in @($marker.binaries)) {
        $path = Join-Path (Get-PackageBinaryRoot $root) $row.name
        if (!(Test-Path -LiteralPath $path) -or
            (Get-IsolatedFileSha256 $path) -ne $row.sha256) {
            throw 'Test stage binary identity changed; preserve it for diagnosis'
        }
    }
    # A surviving broker keeps its image open; reject before recursive
    # removal so an active stage is not left partially deleted.
    $prefix=$root.TrimEnd('\')+'\'
    $active=@(Get-CimInstance Win32_Process | Where-Object {
        $_.ExecutablePath -and $_.ExecutablePath.StartsWith($prefix,[StringComparison]::OrdinalIgnoreCase)
    })
    if($active.Count){throw 'Test stage still has running processes; stop the owned scope before removal'}
    Remove-Item -LiteralPath $root -Recurse -Force
}
function Initialize-TestWindowInspector([string]$OutputRoot) {
    $repo=(Resolve-Path (Join-Path $script:IsolatedPackageCleanupRoot '../..')).Path
    & "$repo/tools/build-fixtures.cmd" x64 window-inspector *> "$OutputRoot/window-inspector-build.txt"
    if($LASTEXITCODE){throw 'Window inspector build failed'}
    return (Join-Path $repo 'build/.ninja/fixtures-x64/window-inspector.exe')
}

function Read-TestSessionWindows([string]$Inspector,[string]$Desktop,[int]$Actions,[int[]]$ProcessIds) {
    $arguments=@($Desktop,[string]$Actions)+@($ProcessIds | ForEach-Object {[string]$_})
    $encoded=@(& $Inspector @arguments 2>$null)
    if($LASTEXITCODE){throw [System.ComponentModel.Win32Exception]::new($LASTEXITCODE)}
    if(!$encoded.Count){return ''}
    if($encoded.Count -ne 1){throw 'Unexpected window inspection response'}
    return [Text.Encoding]::UTF8.GetString([Convert]::FromBase64String($encoded[0]))
}

function New-GuestProbeCopy {
    param(
        [Parameter(Mandatory)][ValidateSet('31','95')][string]$Version,
        [Parameter(Mandatory)][string]$DriverImage,
        [Parameter(Mandatory)][string]$InstallSource,
        [Parameter(Mandatory)][string]$InstallRoot,
        [Parameter(Mandatory)][string]$OutputRoot,
        [string]$InterruptObserver,
        [string]$RetirementDriver,
        [string]$InstanceDriver,
        [string]$MouseDriver
    )
    $source=(Resolve-Path -LiteralPath $InstallSource).Path
    $dest=[IO.Path]::GetFullPath($InstallRoot)
    $task=[IO.Path]::GetFullPath($OutputRoot)
    if((Test-Path -LiteralPath $dest) -or (Test-Path -LiteralPath $task)){
        throw 'Fresh guest copy and evidence paths required'
    }
    $runtimeNode=(Get-Command node -CommandType Application -ErrorAction Stop).Source
    $entry=Join-Path $script:IsolatedPackageCleanupRoot '../integration/prepare-guest-probe-copy.mjs'
    $arguments=@('--version',$Version,'--driver-image',$DriverImage,'--install-source',$source,
        '--install-root',$dest,'--output-root',$task)
    foreach($option in @(
        @{Key='--interrupt-observer';Value=$InterruptObserver},
        @{Key='--retirement-driver';Value=$RetirementDriver},
        @{Key='--instance-driver';Value=$InstanceDriver},
        @{Key='--mouse-driver';Value=$MouseDriver}
    )){
        if($option.Value){$arguments+=@($option.Key,$option.Value)}
    }
    $receipt=& $runtimeNode $entry @arguments
    if($LASTEXITCODE){throw "Guest copy preparation failed. Inspect $task"}
    return ($receipt | ConvertFrom-Json)
}

function Remove-OwnedGuestProbeCopy([string]$Destination,[string]$Task,[string]$Source,[switch]$LocalDirectory) {
    $entry=Join-Path $script:IsolatedPackageCleanupRoot '../integration/prepare-guest-probe-copy.mjs'
    & node $entry cleanup --destination $Destination --task $Task --source $Source --local ([int][bool]$LocalDirectory)
    if($LASTEXITCODE){throw "Guest probe cleanup failed: $Destination"}
}

function Get-PackageBinaryRoot([string]$PackageRoot) {
    # Test-only compatibility for sealed flat baselines and build-link caches.
    # Production has one layout: <root>\system32. Never mix the two layouts.
    $system=Join-Path $PackageRoot 'system32'
    if(Test-Path -LiteralPath (Join-Path $system 'run16.exe')){
        foreach($name in @('run16.exe','ntsrv.exe','ntcon.exe','ntvdm.exe','ntvwm.exe','ntmon.exe','WOW32.DLL','VDMREDIR.DLL')){
            if(Test-Path -LiteralPath (Join-Path $PackageRoot $name)){
                throw 'Mixed product binary layout'
            }
        }
        return $system
    }
    return $PackageRoot
}
function Assert-NoConflictingPackageBroker([string]$BrokerImage) {
    # A different verified UUID has a different endpoint. Unknown or equal
    # identity remains a conflict; never adopt or stop another test's broker.
    $ownIdentity=Get-IsolatedPackageIdentity $BrokerImage
    foreach($brokerRow in @(Get-CimInstance Win32_Process -Filter "Name='ntsrv.exe'")){
        $brokerProcess=$null
        try {
            try {$brokerProcess=[Diagnostics.Process]::GetProcessById($brokerRow.ProcessId)}catch [ArgumentException]{continue}
            $null=$brokerProcess.Handle
            if(!$brokerProcess.HasExited){
                $otherIdentity=if($brokerRow.ExecutablePath) {Get-IsolatedPackageIdentity $brokerRow.ExecutablePath}else{$null}
                if(!$ownIdentity -or !$otherIdentity -or $ownIdentity -eq $otherIdentity){
                    throw "Existing live broker $($brokerRow.ProcessId) $($brokerRow.ExecutablePath); no test ownership"
                }
            }
        }finally{if($brokerProcess){$brokerProcess.Dispose()}}
    }
}
function New-IsolatedPackageScope([string]$PackageRoot,[string]$LaunchRoot='') {
    $physical=(Resolve-Path $PackageRoot).Path
    $build=(Resolve-Path "${script:IsolatedPackageCleanupRoot}/../../build").Path+'\'
    if(!$physical.StartsWith($build,[StringComparison]::OrdinalIgnoreCase) -and
       !(Test-PhysicalRuntimeStage $physical)){
        throw 'Test cleanup requires a repository-build package'
    }
    $binary=Get-PackageBinaryRoot $physical
    Assert-NoConflictingPackageBroker (Join-Path $binary 'ntsrv.exe')
    $paths=@()
    $launchBinary=if($LaunchRoot){Get-PackageBinaryRoot $LaunchRoot}else{''}
    foreach($name in @('run16.exe','ntsrv.exe','ntcon.exe','ntvdm.exe','ntvwm.exe')){
        $file=Join-Path $binary $name
        $paths+=$file
        if($LaunchRoot){
            $alias=Join-Path $launchBinary $name
            if((Get-IsolatedFileSha256 $alias) -ne (Get-IsolatedFileSha256 $file)){throw 'Test alias identity mismatch'}
            $paths+=$alias
        }
    }
    $prior=@(Get-CimInstance Win32_Process | Where-Object {$_.ExecutablePath -in $paths})
    if($prior.Count){throw 'Existing package user; no test ownership'}
    [pscustomobject]@{Paths=$paths;Root=$physical}
}
function Stop-IsolatedPackageScope($Scope) {
    if(!$Scope -or !$Scope.Paths){throw 'Missing isolated test ownership scope'}
    $owned=@(Get-CimInstance Win32_Process | Where-Object {$_.ExecutablePath -in $Scope.Paths})
    Stop-IdentityCheckedProcesses $owned $Scope.Paths
    if(@(Get-CimInstance Win32_Process | Where-Object {$_.ExecutablePath -in $Scope.Paths}).Count){
        throw 'Owned package resource remains after explicit cleanup'
    }
}
# The caller supplies only rows already selected by its ownership boundary.
# Pin every process before killing any; validate image AND creation identity.
function Stop-IdentityCheckedProcesses($Rows,[string[]]$Paths) {
    $processes=@()
    try {
        foreach($row in $Rows){
            if($row.ExecutablePath -notin $Paths){throw 'Unowned cleanup image'}
            try {$process=[Diagnostics.Process]::GetProcessById($row.ProcessId)}catch{continue}
            try {
                $null=$process.Handle
                if($process.HasExited){$process.Dispose();continue}
                if($process.MainModule.FileName -ne $row.ExecutablePath -or
                    $process.MainModule.FileName -notin $Paths -or
                    !$row.CreationDate -or
                    [Math]::Abs(($process.StartTime.ToUniversalTime()-$row.CreationDate.ToUniversalTime()).Ticks) -gt 10){
                    throw 'Cleanup PID no longer identifies the owned package image'
                }
            }catch{$process.Dispose();throw}
            $processes+=$process
        }
        foreach($process in $processes){if(!$process.HasExited){
            try {$process.Kill()}
            catch [ComponentModel.Win32Exception] {
                # Stopping an owned broker can concurrently end its workers.
                # Accept only a signaled pinned process handle, never an
                # access-denied error by itself or a disappeared WMI row.
                if(!$process.WaitForExit(1000)){throw}
            }
        }}
        foreach($process in $processes){
            if(!$process.WaitForExit(5000)){throw 'Owned test process did not stop'}
        }
    }finally{foreach($process in $processes){$process.Dispose()}}
}
