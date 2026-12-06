#requires -Version 7.0
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$RuntimeRoot,
    [Parameter(Mandatory)][string]$BuildCache,
    [Parameter(Mandatory)][string]$Observer,
    [Parameter(Mandatory)][string]$LogRoot,
    [ValidateSet('Product','Control','Full')][string]$Suite='Full',
    [string]$Win30InstallRoot='O:\w30',
    [string[]]$OnlyGates,
    [string]$Win31InstallRoot='O:\w31',
    [string]$Win95InstallRoot='O:\WINDOWS',
    [string]$Win95ProbeRoot,
    [string]$GuestFixture,
    [switch]$XpGuestMedia,
    [string]$Dos4gwFixtureRoot='O:\WINNT',
    [string]$Dos4gwPif='O:\WINNT\DOS4GW.PIF',
    [string]$WindowObserver,
    [string]$TerminalObserver,
    [string]$NativeHook64,
    [string]$NativeWorker,
    [string]$NativeFrontend,
    [string]$NativeMonitor,
    [string]$NativeLauncher,
    [string]$NativeService,
    [string]$MonitorRpc,
    [string]$Node='node',
    [string]$Python='python',
    [string[]]$WowBaselineRoots,
    [ValidateSet('Observed','Paced')][string]$InputPolicy='Observed',
    [switch]$FullDeadlines,
    [switch]$WindowOwnedConsole
)
$ErrorActionPreference='Stop'
$total=[Diagnostics.Stopwatch]::StartNew()
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$sourceRuntime=(Resolve-Path $RuntimeRoot).Path
$cache=(Resolve-Path $BuildCache).Path
$observerPath=(Resolve-Path $Observer).Path
if($Suite -ne 'Product' -or !$OnlyGates -or $OnlyGates -contains 'Console-17' -or $OnlyGates -contains 'Window-17' -or $OnlyGates -contains 'dos4gw-nesticle'){
    $Node=(Get-Command $Node -CommandType Application -ErrorAction Stop).Source
}
$Python=Get-Command $Python -CommandType Application -ErrorAction Stop |
    Select-Object -First 1 -ExpandProperty Source
$log=[IO.Path]::GetFullPath($LogRoot)
$build=(Join-Path $repo 'build')+'\'
if(!$log.StartsWith($build,[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $log)){
    throw 'Require a fresh repository-build evidence directory'
}
. "$repo/test/observation/isolated_package_cleanup.ps1"
if($Suite -ne 'Control' -and !$GuestFixture){
    & "$repo/tools/build-fixtures.cmd" x86 guest-command
    if($LASTEXITCODE){throw 'COMMAND guest fixture build failed'}
    $GuestFixture="$repo/build/.ninja/fixtures-x86/guest-probes/command/G7.COM"
}
$attachment=@{}
if($Suite -ne 'Product'){
    & "$repo/tools/build-fixtures.cmd" x64 version-negatives
    if($LASTEXITCODE){throw 'Version test fixture build failed'}
    $versionBuild=if($env:OPENNT_BROKER_PRODUCT_BUILD){$env:OPENNT_BROKER_PRODUCT_BUILD}else{"$repo/build/.ninja/msvc-x64-release/service"}
    $inputRoot="$log/control-inputs"
    $inputs=@()
    foreach($fixture in 'frontend-request-client-test.exe','broker-frontend-bootstrap-test.exe','monitor-rpc-test.exe','native-gui-startup-probe.exe'){
        $input=if($fixture -eq 'monitor-rpc-test.exe' -and $MonitorRpc){
            $MonitorRpc=(Resolve-Path -LiteralPath $MonitorRpc).Path
            if(!$MonitorRpc.StartsWith($build,[StringComparison]::OrdinalIgnoreCase)){throw 'Management fixture must be build-owned'}
            $MonitorRpc
        }else{Join-Path $cache $fixture}
        $inputs+=@($input,$fixture)
    }
    foreach($name in 'old-app','wrong-protocol','reply-app','reply-protocol','legacy-interface'){
        $inputs+=@("$versionBuild/diagnostics/version-$name/ntsrv.exe","version-negative-$name.exe")
    }
    & "$repo/tools/test/prepare-test-inputs.cmd" $inputRoot @inputs
    if($LASTEXITCODE){throw 'Control fixture preparation failed'}
    $testFiles=@(for($i=1;$i -lt $inputs.Count;$i+=2){Join-Path $inputRoot $inputs[$i]})
    $attachment=@{TestFiles=$testFiles;BindTestIdentity=$true;ReplaceTestFiles=$true}
}
$runtime=$null
try {
    $runtime=New-PhysicalRuntimeStage $sourceRuntime @attachment
    $runtimeScope=New-IsolatedPackageScope $runtime
    # The cache is an immutable comparison source; no gate launches from it.
    # It therefore has no process-ownership scope.  Requiring it to be a
    # build package incorrectly rejects the released package before a case.
    $cacheScope=$null
} catch {
    if($runtime){Remove-PhysicalRuntimeStage $runtime}
    throw
}
try {
$runtimeBinary=Get-PackageBinaryRoot $runtime
if($NativeWorker){
    $NativeWorker=(Resolve-Path -LiteralPath $NativeWorker).Path
    if(!$NativeHook64 -or !$NativeWorker.StartsWith($build,[StringComparison]::OrdinalIgnoreCase)){throw 'Native worker requires both Hooks and build-owned input'}
}
if($NativeFrontend){
    $NativeFrontend=(Resolve-Path -LiteralPath $NativeFrontend).Path
    if(!$NativeWorker -or !$NativeFrontend.StartsWith($build,[StringComparison]::OrdinalIgnoreCase)){throw 'Native frontend requires the native worker and a build-owned input'}
}
if($NativeMonitor){
    $NativeMonitor=(Resolve-Path -LiteralPath $NativeMonitor).Path
    if(!$NativeFrontend -or !$NativeMonitor.StartsWith($build,[StringComparison]::OrdinalIgnoreCase)){throw 'Native monitor requires the native frontend and a build-owned input'}
}
if($MonitorRpc){
    $MonitorRpc=(Resolve-Path -LiteralPath $MonitorRpc).Path
    if(!$MonitorRpc.StartsWith($build,[StringComparison]::OrdinalIgnoreCase)){throw 'Management fixture must be build-owned'}
}
if($NativeLauncher){
    $NativeLauncher=(Resolve-Path -LiteralPath $NativeLauncher).Path
    if(!$NativeMonitor -or !$NativeLauncher.StartsWith($build,[StringComparison]::OrdinalIgnoreCase)){throw 'Native launcher requires the native monitor and a build-owned input'}
}
if($NativeService){
    $NativeService=(Resolve-Path -LiteralPath $NativeService).Path
    if(!$NativeLauncher -or !$NativeService.StartsWith($build,[StringComparison]::OrdinalIgnoreCase)){throw 'Native service requires the native launcher and a build-owned input'}
}
foreach($name in @('run16.exe','ntsrv.exe','ntcon.exe','ntvdm.exe','ntvwm.exe','ntmon.exe')){
    $input=if($name -eq 'ntvwm.exe' -and $NativeWorker){$NativeWorker}elseif($name -eq 'ntcon.exe' -and $NativeFrontend){$NativeFrontend}elseif($name -eq 'ntmon.exe' -and $NativeMonitor){$NativeMonitor}elseif($name -eq 'run16.exe' -and $NativeLauncher){$NativeLauncher}elseif($name -eq 'ntsrv.exe' -and $NativeService){$NativeService}else{Join-Path $cache $name}
    if((Get-IsolatedFileSha256 $input) -ne (Get-IsolatedFileSha256 (Join-Path $runtimeBinary $name))){
        throw "Build cache/runtime mismatch: $name; build affected targets first"
    }
}
$packageNames=@('run16.exe','ntsrv.exe','ntcon.exe','ntvdm.exe','ntvwm.exe','ntmon.exe','WOW32.DLL','VDMREDIR.DLL')
if(Test-Path -LiteralPath (Join-Path $cache 'nthook32.dll')){
    $hook=Join-Path $runtimeBinary 'nthook32.dll'
    if(!(Test-Path -LiteralPath $hook) -or
       (Get-IsolatedFileSha256 (Join-Path $cache 'nthook32.dll')) -ne (Get-IsolatedFileSha256 $hook)){
        throw 'Build cache/runtime mismatch: nthook32.dll'
    }
    $packageNames+='nthook32.dll'
}
if(Test-Path -LiteralPath (Join-Path $runtimeBinary 'nthook64.dll')){
    if(!$NativeHook64 -or $packageNames -notcontains 'nthook32.dll'){
        throw 'Hook64 runtime requires explicit matching build input and Hook32'
    }
    $hook64=(Resolve-Path -LiteralPath $NativeHook64).Path
    if((Get-IsolatedFileSha256 $hook64) -ne (Get-IsolatedFileSha256 (Join-Path $runtimeBinary 'nthook64.dll'))){
        throw 'Build/runtime mismatch: nthook64.dll'
    }
    $packageNames+='nthook64.dll'
}elseif($NativeHook64){throw 'Hook64 build input missing from runtime'}
if(Test-Path -LiteralPath (Join-Path $runtimeBinary 'VCDEX.DLL')){
    $provider=Join-Path $cache 'VCDEX.DLL'
    if(!(Test-Path -LiteralPath $provider) -or
       (Get-IsolatedFileSha256 $provider) -ne (Get-IsolatedFileSha256 (Join-Path $runtimeBinary 'VCDEX.DLL'))){
        throw 'Build cache/runtime mismatch: VCDEX.DLL'
    }
    $packageNames+='VCDEX.DLL'
}elseif(Test-Path -LiteralPath (Join-Path $cache 'VCDEX.DLL')){throw 'VCDEX build input missing from runtime'}
foreach($name in 'NTVDMD.DLL','VJOY.DLL'){
    $path=Join-Path $runtimeBinary $name
    $input=Join-Path $cache $name
    if((Test-Path $path) -or (Test-Path $input)){
        if(!(Test-Path $path) -or !(Test-Path $input) -or (Get-IsolatedFileSha256 $path) -ne (Get-IsolatedFileSha256 $input)){throw "Build cache/runtime mismatch: $name"}
        $packageNames+=$name
    }
}
$manifest=foreach($name in $packageNames){
    $path=Join-Path $runtimeBinary $name
    $bytes=[IO.File]::ReadAllBytes($path);$pe=[BitConverter]::ToInt32($bytes,60)
    $machine=if($name -eq 'nthook64.dll' -or ($name -eq 'ntvwm.exe' -and $NativeWorker) -or ($name -eq 'ntcon.exe' -and $NativeFrontend) -or ($name -eq 'ntmon.exe' -and $NativeMonitor) -or ($name -eq 'run16.exe' -and $NativeLauncher) -or ($name -eq 'ntsrv.exe' -and $NativeService)){0x8664}else{0x14c}
    if([BitConverter]::ToUInt16($bytes,$pe+4) -ne $machine){throw "Wrong runtime machine: $name"}
    [pscustomobject]@{Name=$name;Sha256=(Get-IsolatedFileSha256 $path);Machine=$machine}
}
if($Suite -ne 'Control' -and (!$GuestFixture -or !$WindowObserver -or !$WowBaselineRoots)){
    throw 'Product gate requires guest fixture, Window observer and retained WOW baselines'
}
if(!(Test-Path -LiteralPath $log)){$null=New-Item -ItemType Directory -Path $log}
$manifest|ConvertTo-Json|Set-Content "$log/runtime-manifest.json"
} catch {
    Remove-PhysicalRuntimeStage $runtime
    throw
}
$timings=[Collections.Generic.List[object]]::new()
$preparationMs=$total.ElapsedMilliseconds
$variables=@('MVDM_OBSERVER_PRIVATE_DESKTOP','MVDM_OBSERVER_WINDOW_INPUT','MVDM_OBSERVER_CAF_OWNED_CONSOLE','MVDM_OBSERVER_CAF_OUTER_COMMAND','MVDM_OBSERVER_SHORT_HISTORY','TEST_RUNTIME_ROOT',
    'MVDM_TEST_DIRECT_CMD','MVDM_TEST_S34_REPEAT_DIR','OPENNT_BROKER_PRODUCT_BUILD',
    'OPENNT_VERSION_TEST_BUILD','OPENNT_VERSION_TEST_LOGS','OPENNT_VERSION_TEST_RUNTIME',
    'MVDM_OBSERVER_MILESTONE_INPUT','PATH')
$old=@{};foreach($name in $variables){$old[$name]=[Environment]::GetEnvironmentVariable($name)}
$environmentRequirements=Get-Content "$repo/test/environment-requirements.json" -Raw|ConvertFrom-Json
function Invoke-Gate([string]$Name,[scriptblock]$Body) {
    if($OnlyGates -and $Name -notin $OnlyGates){return}
    $entry=$environmentRequirements.gates.PSObject.Properties[$Name]
    if(!$entry){throw "Gate $Name has no environment classification"}
    $requirements=@($entry.Value)
    if($Name -eq 'win30-enhanced'){
        $requirements+=@(Get-GuestAudioRequirements $Win30InstallRoot)
    }elseif($Name -in @('win31-standard','win31-enhanced')){
        $requirements+=@(Get-GuestAudioRequirements $Win31InstallRoot)
    }
    $watch=[Diagnostics.Stopwatch]::StartNew();$passed=$false;$status='failed'
    $entered=$false;$failure=$null;$environmentFailure=$null
    try {
        Assert-TestEnvironment $observerPath $requirements "$log/$Name.environment.txt"
        $entered=$true
        & $Body;$passed=$true;$status='passed'
    } catch {
        $failure=$_.Exception.Message
        if($_.Exception.Message -like 'ENVIRONMENT_BLOCKED*'){$status='environment-blocked'}
        if($entered){
            try {Assert-TestEnvironment $observerPath $requirements "$log/$Name.environment-after-failure.txt"}
            catch {
                $environmentFailure=$_.Exception.Message
                if($environmentFailure -like 'ENVIRONMENT_BLOCKED*'){$status='environment-changed'}
            }
        }
        throw
    } finally {
        $watch.Stop()
        $bodyMs=$watch.ElapsedMilliseconds
        $cleanup=[Diagnostics.Stopwatch]::StartNew()
        $cleaned=$false
        try {
            Stop-IsolatedPackageScope $runtimeScope
            if($cacheScope){Stop-IsolatedPackageScope $cacheScope}
            $cleaned=$true
        }
        finally {
            $timings.Add([pscustomobject]@{Gate=$Name;ElapsedMs=$bodyMs;
                CleanupMs=$cleanup.ElapsedMilliseconds;Passed=($passed -and $cleaned);
                Status=$(if(!$cleaned){'cleanup-failed'}else{$status});EnvironmentRequirements=$requirements;
                Failure=$failure;EnvironmentFailure=$environmentFailure})
            $timings.ToArray()|ConvertTo-Json -Depth 4|Set-Content "$log/completed-gates.json"
        }
    }
}
function Invoke-ShortRuntime([scriptblock]$Body) {
    # Test packages execute from their physical build-owned path.  Do not
    # create an OS-global drive mapping: it leaks across sessions and hides
    # path/ownership bugs from the same isolated-package checks used below.
    & $Body
}
try {
    if ($Suite -ne 'Control') {
        Invoke-Gate 'guest-media' {
            $receipt=if($XpGuestMedia){@("$repo/docs/etc/evidence/t485-s1/h001-h008-package22.csv","$repo/docs/etc/evidence/t485-s1/h032-guest.csv")}
            & $Python "$repo/test/observation/verify-guest-media.py" `
                $runtime "$repo/assets/winnt-guest-manifest.json" @($receipt | Where-Object {$_}) *> "$log/guest-media.txt"
            if($LASTEXITCODE){throw 'Guest media contract failed; inspect guest-media.txt'}
        }
    }
    if ($Suite -eq 'Full') {
        Invoke-Gate 'mouse-callback-reentry' {
            & $Node "$repo/test/observation/verify-mouse-callback-reentry.mjs" --build-root "$log/mouse-callback-reentry"
            if($LASTEXITCODE){throw 'Mouse callback frame regression'}
        }
        $desktopFailures=@()
        foreach ($desktop in 'win30-enhanced','win31-standard','win31-enhanced','win95') {
            try {
                Invoke-Gate $desktop {
                    $install=if($desktop -eq 'win95'){$Win95InstallRoot}elseif($desktop -eq 'win30-enhanced'){$Win30InstallRoot}else{$Win31InstallRoot}
                    $probeOptions=@()
                    if($desktop -eq 'win95' -and $Win95ProbeRoot){$probeOptions=@('--probe-install-root',$Win95ProbeRoot)}
                    & $Node "$repo/test/integration/verify-guest-desktop-startup.mjs" --case $desktop --install-source $install --package-root $sourceRuntime --observer $observerPath --output-root "$log/$desktop" --dos-fullscreen-roundtrip ([int]($desktop -ne 'win31-standard')) @probeOptions
                    if($LASTEXITCODE){throw "Windows desktop gate failed: $desktop (exit $LASTEXITCODE)"}
                }
            } catch {
                $desktopFailures+="${desktop}: $($_.Exception.Message)"
            }
        }
        if($desktopFailures.Count){throw ($desktopFailures -join [Environment]::NewLine)}
        Invoke-Gate 'compat95-version' {
            $manifest=Get-Content "$repo/assets/release/addon-manifest.json" -Raw|ConvertFrom-Json
            $entry=@($manifest.drivers|Where-Object id -eq 'win95-compat')
            if($entry.Count -ne 1){throw 'Missing COMPAT95 identity'}
            foreach($input in $entry[0].sources){
                $source=if($input.path){$input.path}else{Join-Path (Split-Path $entry[0].source) $input.name}
                if((Get-IsolatedFileSha256 "$repo/$source") -ine $input.sha256){throw "Stale COMPAT95 input: $source"}
            }
            if((Get-IsolatedFileSha256 "$repo/assets/release/$($entry[0].file)") -ine $entry[0].sha256){throw 'Stale COMPAT95 image'}
            & "$repo/tools/build-addon.cmd" compat95-tests *> "$log/compat95-version-build.txt"
            if($LASTEXITCODE){throw 'DOS version fixture build failed'}
            & $Node "$repo/test/integration/private-drives/run-dos-version.mjs" --package-root $sourceRuntime --driver "$repo/assets/release/compat95.sys" --output-root "$log/compat95-version" *> "$log/compat95-version.txt"
            if($LASTEXITCODE){throw "DOS version guest verification failed"}
        }
        Invoke-Gate 'fatadd' {
            $addonManifest=Get-Content "$repo/assets/release/addon-manifest.json" -Raw|ConvertFrom-Json
            foreach($id in 'fatadd','fatadd-vdd'){
                $entry=@($addonManifest.drivers|Where-Object id -eq $id)
                if($entry.Count -ne 1){throw "Missing addon identity: $id"}
                foreach($input in $entry[0].sources){
                    if((Get-IsolatedFileSha256 "$repo/$($input.path)") -ine $input.sha256){throw "Stale addon input: $($input.path)"}
                }
                if((Get-IsolatedFileSha256 "$repo/assets/release/$($entry[0].file)") -ine $entry[0].sha256){throw "Stale addon image: $id"}
            }
            & "$repo/test/integration/private-drives/build-fat-addon.cmd" *> "$log/fatadd-build.txt"
            if($LASTEXITCODE){throw 'FATADD fixture build failed'}
            Push-Location $repo
            try {
                & "$repo/build/.ninja/addon-x86/fatadd-contract.exe" ('build\private-drives\fat-check-full-'+[Guid]::NewGuid().ToString('N')) *> "$log/fatadd-native.txt"
                if($LASTEXITCODE){throw 'FATADD native contracts failed'}
            } finally {Pop-Location}
            & $Node "$repo/test/integration/private-drives/run-multivol.mjs" --package-root $sourceRuntime --output-root "$log/fatadd-dos" *> "$log/fatadd-dos.txt"
            if($LASTEXITCODE){throw "FATADD dos guest verification failed"}
            & $Node "$repo/test/integration/private-drives/run-multivol.mjs" --package-root $sourceRuntime --output-root "$log/fatadd-missing" --missing-dll *> "$log/fatadd-missing.txt"
            if($LASTEXITCODE){throw "FATADD missing guest verification failed"}
            & $Node "$repo/test/integration/private-drives/run-multivol.mjs" --package-root $sourceRuntime --output-root "$log/fatadd-missing-duplicate" --missing-dll --duplicate-driver *> "$log/fatadd-missing-duplicate.txt"
            if($LASTEXITCODE){throw "FATADD missing-duplicate guest verification failed"}
            & $Node "$repo/test/integration/private-drives/run-multivol.mjs" --package-root $sourceRuntime --output-root "$log/fatadd-duplicate" --duplicate-driver *> "$log/fatadd-duplicate.txt"
            if($LASTEXITCODE){throw "FATADD duplicate guest verification failed"}
            & $Node "$repo/test/integration/private-drives/run-win95.mjs" --package-root $sourceRuntime --install-source $Win95InstallRoot --observer $observerPath --output-root "$log/fatadd-win95" --fatadd 1 *> "$log/fatadd-win95.txt"
            if($LASTEXITCODE){throw 'FATADD Win95 guest verification failed'}
        }
        Invoke-Gate 'guest-lfn' {
            foreach($arch in 'x86','x64') {
                & "$repo/tools/build-fixtures.cmd" $arch rtl-counted-oem
                if($LASTEXITCODE){throw "Counted OEM fixture build failed: $arch"}
                & "$repo/build/.ninja/fixtures-$arch/rtl-counted-oem.exe"
                if($LASTEXITCODE){throw "Counted OEM contract failed: $arch"}
            }
            & $Node "$repo/test/integration/verify-guest-lfn.mjs" --package-root $sourceRuntime --observer $observerPath --build-root "$log/guest-lfn"
            if($LASTEXITCODE){throw 'guest-lfn failed'}
        }
        Invoke-Gate 'guest-audio' {
            & "$repo/tools/build-fixtures.cmd" x86 sound-midi
            if($LASTEXITCODE){throw 'MIDI assembler fixture build failed'}
            & "$repo/build/.ninja/msvc-x86-release/worker/sound-midi.exe"
            if($LASTEXITCODE){throw 'MIDI assembler completion contract failed'}
            & $Node "$repo/test/integration/verify-guest-audio-output.mjs" --package-root $sourceRuntime --observer $observerPath --build-root "$log/audio-output"
            if($LASTEXITCODE){throw 'Guest audio output checks failed'}
            & $Node "$repo/test/integration/verify-win16-multimedia-timer-probe.mjs" --package-root $sourceRuntime --observer $observerPath --build-root "$log/audio-timer"
            if($LASTEXITCODE){throw 'audio-timer failed'}
        }
        $windowsAudioFailures=@()
        foreach($version in '31','95'){foreach($kind in 'wav','midi'){
            $gate="win$version-$kind"
            try {
                Invoke-Gate $gate {
                    $install=if($version -eq '95'){$Win95InstallRoot}else{$Win31InstallRoot}
                    $audioOptions=@()
                    if($version -eq '95' -and $Win95ProbeRoot){$audioOptions=@('--probe-install-root',$Win95ProbeRoot)}
                    & $Node "$repo/test/integration/verify-guest-windows-audio.mjs" --version $version --kind $kind --install-source $install --package-root $sourceRuntime --observer $observerPath --output-root "$log/$gate" @audioOptions
                    if($LASTEXITCODE){throw "Windows audio gate failed: $gate (exit $LASTEXITCODE)"}
                }
            } catch {$windowsAudioFailures+="${gate}: $($_.Exception.Message)"}
        }}
        if($windowsAudioFailures.Count){throw ($windowsAudioFailures -join [Environment]::NewLine)}
        Invoke-Gate 'wow-native-launch' {
            & $Node "$repo/test/integration/verify-win16-native-launch.mjs" --package-root $sourceRuntime --observer $observerPath --build-root "$log/wow-native-launch"
            if($LASTEXITCODE){throw 'wow-native-launch failed'}
        }
        Invoke-Gate 'wow-sol-options' {
            & $Node "$repo/test/integration/verify-wow-sol-options.mjs" --package-root $sourceRuntime --build-root "$log/sol-options" --observer $observerPath --no-trace 1
            if($LASTEXITCODE){throw 'sol-options failed'}
        }
    }
    Invoke-Gate 'startup-presentation' {
        & $Node "$repo/test/ntvdm-exe/softpc/verify-presentation-contracts.mjs" --kind startup --output-root "$log/startup-presentation" *> "$log/startup-presentation.txt"
        if($LASTEXITCODE){throw "Presentation gate failed: startup-presentation ($LASTEXITCODE)"}
    }
    Invoke-Gate 'console-font-restore' {
        & $Node "$repo/test/ntvdm-exe/softpc/verify-presentation-contracts.mjs" --kind font --output-root "$log/console-font-restore" *> "$log/console-font-restore.txt"
        if($LASTEXITCODE){throw "Presentation gate failed: console-font-restore ($LASTEXITCODE)"}
    }
    Invoke-Gate 'console-input-batch' {
        & $Node "$repo/test/observation/verify-console-input-batch.mjs" --build-root "$log/console-input-batch" --log-path "$log/console-input-batch/run.log" *> "$log/console-input-batch.txt"
        if($LASTEXITCODE){throw 'Console input batch regression failed'}
    }
    Invoke-Gate 'ntvdm-export-ordinals' {
        & $Python "$repo/test/observation/verify-ntvdm-export-ordinals.py" `
            (Join-Path $runtimeBinary 'ntvdm.exe') `
            "$repo/src/ntvdm-exe/ntvdm-export-ordinals.csv" *> "$log/ntvdm-export-ordinals.txt"
        if($LASTEXITCODE){throw 'NTVDM export ordinal contract failed; inspect ntvdm-export-ordinals.txt'}
    }
    # Match the ordinary command matrix's controlled lookup environment.
    # Original COMMAND's large-environment limitation is tested separately.
    $env:PATH=$runtimeBinary+';'+(Join-Path $env:SystemRoot 'System32')
    $env:MVDM_OBSERVER_PRIVATE_DESKTOP='1'
    # Only the ordinary shell matrix opts into echo/result milestones.
    # Other probes may have non-echo input contracts; do not reinterpret them.
    Remove-Item Env:MVDM_OBSERVER_MILESTONE_INPUT -ErrorAction SilentlyContinue
    Remove-Item Env:MVDM_OBSERVER_WINDOW_INPUT -ErrorAction SilentlyContinue
    if($Suite -ne 'Control'){
        Invoke-ShortRuntime {
            # Explicit disposable Console geometry, independent of RDP defaults.
            # Never resize an inherited user's Console.
            $env:MVDM_OBSERVER_SHORT_HISTORY='1'
            Invoke-Gate 'wow-frontiers' {
                & $Node "$repo/test/observation/observe-wow-frontiers.mjs" --observer $observerPath --window-observer $WindowObserver --prefix wow-restored --package-root $runtime --process-package-root $runtime --log-root $log --wait-target 1
                if($LASTEXITCODE){throw 'WOW frontier observation failed'}
                foreach($guest in @('winmine','sol','write')){
                    $current=Get-Content "$log/wow-restored-$guest-windows.txt" -Raw
                    $last=($current -split 'sample-ms=')[-1]
                    $pattern=switch($guest){
                        # The selected guest may be English or the retained
                        # Chinese media. Still require the exact baseline
                        # signature below; this is not a liveness waiver.
                        winmine {'visible=1 class=(?:00C900A800C000D7 text=00C900A800C000D7|004D0069006E00650073007700650065007000650072 text=004D0069006E00650073007700650065007000650072)'}
                        # Retained packages expose either the selected SOL
                        # status/static frontier or its visible main Solitaire
                        # window.  Both are exact UTF-16 application identities;
                        # do not weaken this to an arbitrary visible window.
                        sol {'visible=1 class=(?:005300740061007400690063 text=(?:00C400DA00B400E600B200BB00B900BB|004F007500740020006F00660020006D0065006D006F00720079)|0053006F006C006900740061006900720065 text=0053006F006C006900740061006900720065)'}
                        # As with SOL, retain the historical status/static
                        # signature as well as the exact visible Write main
                        # window emitted by the current retained baseline.
                        write {'visible=1 class=(?:005300740061007400690063 text=004E006F0074[0-9A-F]+|004D005300570052004900540045005F004D0045004E0055 text=005700720069007400650020002D002000280055006E007400690074006C006500640029)'}
                    }
                    foreach($baselineRoot in $WowBaselineRoots){
                        $prior=Join-Path $baselineRoot "wow-restored-$guest-windows.txt"
                        if(!(Test-Path $prior)){$prior=Join-Path $baselineRoot "closure-wow-r001-$guest-windows.txt"}
                        if(!(Test-Path $prior)){$prior=Join-Path $baselineRoot "wow-$guest-windows.txt"}
                        $baseline=Get-Content $prior -Raw
                        $signature=[regex]::Match($baseline,$pattern).Value
                        if(!$signature){throw "WOW baseline lacks required application frontier: $guest ($prior)"}
                        if(!$last.Contains($signature) -or !$last.Contains('alive=1')){
                            throw "WOW frontier changed: $guest"
                        }
                        $oldReport=Get-Content ($prior.Replace('-windows.txt','.txt')) -Raw
                        $report=Get-Content "$log/wow-restored-$guest.txt" -Raw
                        foreach($marker in @('result=timeout','exit=0x53504354')){
                            if(!$oldReport.Contains($marker) -or !$report.Contains($marker)){throw "WOW observation changed: $guest"}
                        }
                    }
                    "PASS independent retained WOW frontier $guest; not gameplay acceptance"
                }
            }
            # SHORT_HISTORY also seeds "prior shell output" into the screen;
            # it is not just a geometry setting. Do not leak that independent
            # dirty-screen fixture into the ordinary command/echo matrix.
            # The strict DIR gate below retains its own seeded-history test.
            Remove-Item Env:MVDM_OBSERVER_SHORT_HISTORY -ErrorAction SilentlyContinue
            foreach($mode in @('Console','Window')){
                if($mode -eq 'Window'){$env:MVDM_OBSERVER_WINDOW_INPUT='1'}else{Remove-Item Env:MVDM_OBSERVER_WINDOW_INPUT -ErrorAction SilentlyContinue}
                Invoke-Gate "$mode-17" {
                    try {
                        if($mode -eq 'Window' -and $WindowOwnedConsole){
                            Remove-Item Env:MVDM_OBSERVER_PRIVATE_DESKTOP -ErrorAction SilentlyContinue
                            $env:MVDM_OBSERVER_CAF_OWNED_CONSOLE='1'
                            # The observer uses this exact launch-image path
                            # to find only this isolated package's NTCON.
                            $env:MVDM_OBSERVER_CAF_OUTER_COMMAND='"'+(Join-Path $runtimeBinary 'run16.exe')+'"'
                        }
                        if($InputPolicy -eq 'Observed'){$env:MVDM_OBSERVER_MILESTONE_INPUT='1'}
                        & $Node "$repo/tools/audit/Verify-CommandExitStatus.mjs" --observer $observerPath --package-root $runtime --process-package-root $runtime --log-root $log --log-prefix "$mode-17" --xp-guest-media ([int][bool]$XpGuestMedia) --guest-fixture-path $GuestFixture
                        if($LASTEXITCODE){throw "Command exit matrix failed: $mode"}
                    }finally{
                        Remove-Item Env:MVDM_OBSERVER_MILESTONE_INPUT -ErrorAction SilentlyContinue
                        if($mode -eq 'Window' -and $WindowOwnedConsole){
                            Remove-Item Env:MVDM_OBSERVER_CAF_OWNED_CONSOLE -ErrorAction SilentlyContinue
                            Remove-Item Env:MVDM_OBSERVER_CAF_OUTER_COMMAND -ErrorAction SilentlyContinue
                            $env:MVDM_OBSERVER_PRIVATE_DESKTOP='1'
                        }
                    }
                }
            }
        }
    }
    if($Suite -ne 'Product'){
        Remove-Item Env:MVDM_OBSERVER_WINDOW_INPUT -ErrorAction SilentlyContinue
        Invoke-Gate 'rpc' {
            # native-command/native-registry are in-process archive cases,
            # now run concurrently in verify-service-fixtures, not duplicated here.
            # The fixture owns this finite contract list.  Do not retain
            # historical timeout/workerless labels after their implementations
            # were intentionally removed: ValidateSet rejection would make the
            # product gate fail before it exercised any actual peer.
            $cases=@('client','bootstrap','startup-rejections',
                'native-worker-failure','native-completed-worker-loss','monitor-rpc')
            & $Node "$repo/test/integration/verify-s7-rpc-fixtures.mjs" --observer $observerPath --package-root $runtimeBinary --report-prefix "$log/rpc" --cases ($cases -join ',')
            if($LASTEXITCODE){throw "RPC fixture verification failed"}
        }
        Invoke-Gate 'native-gui' {
            $guiOptions=@()
            if($MonitorRpc){$guiOptions+=@("--monitor-rpc",$MonitorRpc)}
            & $Node "$repo/test/integration/verify-native-gui-routing.mjs" --observer $observerPath --package-root $runtime --report-prefix "$log/gui" --full-deadlines ([int][bool]$FullDeadlines) @guiOptions
            if($LASTEXITCODE){throw "Native GUI routing verification failed"}
        }
        Invoke-ShortRuntime {
            $env:MVDM_OBSERVER_SHORT_HISTORY='1'
            Invoke-Gate 'version-negatives' {
                & $Node "$repo/tools/audit/Verify-ProductVersions.mjs" --build-root "$log/version-negative" --log-root "$log/version-negative/logs" --runtime $runtime
                if($LASTEXITCODE){throw 'Version negative gate failed'}
            }
            if($TerminalObserver){
                Invoke-Gate 'strict-dir' {
                    $env:TEST_RUNTIME_ROOT=$runtime
                    $env:MVDM_TEST_DIRECT_CMD='1'
                    $env:MVDM_TEST_S34_REPEAT_DIR='1'
                    try {
                        & $TerminalObserver 80 30 "$log/strict-dir.txt" --s34-full-dir
                        if($LASTEXITCODE){throw 'Strict DIR gate failed'}
                    }finally{
                        foreach($name in @('TEST_RUNTIME_ROOT','MVDM_TEST_DIRECT_CMD','MVDM_TEST_S34_REPEAT_DIR')){
                            if($null -eq $old[$name]){Remove-Item -LiteralPath ('Env:'+$name) -ErrorAction SilentlyContinue}
                            else{[Environment]::SetEnvironmentVariable($name,$old[$name])}
                        }
                    }
                }
            }else{throw 'Control gate requires the retained Terminal observer'}
            Invoke-Gate 'modern-edit-return' {
                & $Node "$repo/test/integration/verify-command-native-edit-return.mjs" --observer $observerPath `
                    --package-root $sourceRuntime --report-path "$log/modern-edit.txt" --logon-environment 1
                if($LASTEXITCODE){throw 'Modern EDIT return verification failed'}
            }
            Invoke-Gate 'cooked-return' {
                & $Node "$repo/test/integration/verify-frontend-relaunch.mjs" --case cooked-return --observer $observerPath --package-root $runtime --report-path "$log/cooked-return.txt"
                if($LASTEXITCODE){throw 'cooked-return frontend regression failed'}
            }
            Invoke-Gate 'rapid-relaunch' {
                & $Node "$repo/test/integration/verify-frontend-relaunch.mjs" --case rapid-relaunch --observer $observerPath --package-root $runtime --report-path "$log/rapid.txt"
                if($LASTEXITCODE){throw 'rapid-relaunch frontend regression failed'}
            }
            Invoke-Gate 'interactive-relaunch' {
                & $Node "$repo/test/integration/verify-frontend-relaunch.mjs" --case interactive-relaunch --observer $observerPath --package-root $runtime --report-path "$log/interactive.txt"
                if($LASTEXITCODE){throw 'interactive-relaunch frontend regression failed'}
            }
            Invoke-Gate 'session-isolation' {
                & $Node "$repo/test/integration/verify-ntvwm-session-management.mjs" --observer $observerPath `
                    --monitor-rpc (Join-Path $runtimeBinary "monitor-rpc-test.exe") --package-root $runtime `
                    --process-package-root $runtime --log-prefix isolation --log-root $log --two-sessions 1
                if($LASTEXITCODE){throw 'Session isolation failed'}
            }
            Invoke-Gate 'retirement-wiring' {
                & "$repo/tools/build-fixtures.cmd" x64 frontend-lifetime
                if($LASTEXITCODE){throw "Frontend lifetime fixture build failed"}
                & $Node "$repo/test/integration/verify-broker-retirement.mjs" --observer $observerPath --package-root $runtime --process-package-root $runtime --log-prefix retirement --log-root $log --full-deadlines ([int][bool]$FullDeadlines)
                if($LASTEXITCODE){throw "Broker retirement verification failed"}
            }
            Invoke-Gate 'keyb-tsr-exit' {
                & $Node "$repo/test/integration/verify-original-dos-programs.mjs" --case tsr --program KB16 `
                    --observer $observerPath --package-root $sourceRuntime `
                    --environment-probe "$repo/build/.ninja/fixtures-x64/logon-environment.exe" --log-root "$log/keyb-tsr"
                if($LASTEXITCODE){throw 'KB16 TSR exit verification failed'}
            }
        }
        Invoke-Gate 'nested-window-handoff' {
            & $Node "$repo/test/integration/verify-broker-io-handoff.mjs" --runtime-root $sourceRuntime `
                --observer $observerPath --report-prefix "$log/handoff" --case nested-window `
                --window-owned-console ([int][bool]$WindowOwnedConsole) --guest-path ((Join-Path $env:WINDIR 'System32')+';'+$env:WINDIR)
            if($LASTEXITCODE){throw 'Nested Window handoff gate failed'}
        }
        Invoke-Gate 'dos4gw-nesticle' {
            & $Node "$repo/test/integration/verify-dos4gw-nesticle.mjs" --runtime-root $sourceRuntime `
                --observer $observerPath --fixture-root $Dos4gwFixtureRoot --pif-path $Dos4gwPif `
                --python $Python --report-root "$log/dos4gw-nesticle"
            if($LASTEXITCODE){throw 'DOS4GW NESticle verification failed'}
        }
    }
    foreach($row in $manifest){if((Get-IsolatedFileSha256 (Join-Path $runtimeBinary $row.Name)) -ne $row.Sha256){throw 'Runtime identity changed during verification'}}
    if($OnlyGates -and @($OnlyGates|Where-Object {$_ -notin $timings.Gate}).Count){throw 'Requested gates were not executed in the selected suite'}
    if($OnlyGates){"PASS targeted gates only (not complete $Suite); identical $($packageNames.Count)-file package"}
    else{"PASS $Suite selected gates; identical $($packageNames.Count)-file package"}
}finally{
    try {
        Stop-IsolatedPackageScope $runtimeScope
        if($cacheScope){Stop-IsolatedPackageScope $cacheScope}
    } finally {
        foreach($name in $variables){
            if($null -eq $old[$name]){Remove-Item -LiteralPath ('Env:'+$name) -ErrorAction SilentlyContinue}
            else{[Environment]::SetEnvironmentVariable($name,$old[$name])}
        }
        $total.Stop()
        [pscustomobject]@{Suite=$Suite;ElapsedMs=$total.ElapsedMilliseconds;
            InputPolicy=$InputPolicy;WindowOwnedConsole=[bool]$WindowOwnedConsole;RequestedGates=$OnlyGates;
            PreparationMs=$preparationMs;Gates=$timings.ToArray()}|
            ConvertTo-Json -Depth 4|Set-Content "$log/timings.json"
        if($runtime){Remove-PhysicalRuntimeStage $runtime}
    }
}
