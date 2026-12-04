param([string]$SetupPayload,[string]$SetupQualifyingWindows,[string]$SetupVdd,[string]$SetupAddon,[ValidateRange(30000,3600000)][int]$SetupTimeoutMs=30000,[switch]$SetupSkipScan,[switch]$SetupContinue,[switch]$SetupForceDos,[string]$SetupMedia,[switch]$NoMapping,[string]$SystemTransferProgram,[string]$SystemTransferSource,[Parameter(Mandatory)][string]$PackageRoot,[string]$SubstReleaseGate,
      [switch]$SkipBuild,[switch]$FreshPackageIdentity,[switch]$InvalidTarget,[switch]$RequireBootCleanup,[switch]$CancelOnReady,[switch]$ForceKill,[switch]$RetainSetup,
      [switch]$MapRuntimeDrive,[switch]$MirrorRuntimeFiles,[switch]$IsolateRawDisks,[switch]$RuntimeCommandOnly,[switch]$ExpectRuntimeDriveRejection,
      [switch]$NativeLaunchHostPathControl,[string]$NativeLaunchSnapshotMap,[switch]$NativeLaunchCheck,[switch]$OpenCreateOnly,[switch]$PackageTemp,[switch]$LfnPathCheck,[switch]$LfnFileCheck,[switch]$AddedDriveCheck,[switch]$SubstCheck,[switch]$PifSearchCheck,[switch]$InvalidSearchItem)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../../..").Path
. "$repo/test/observation/isolated_package_cleanup.ps1"
$out=Join-Path $repo ('build/private-drives/dos-'+[Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory $out|Out-Null
if(!$SkipBuild) {
$build=Start-Process $env:ComSpec -ArgumentList '/d /c test\integration\private-drives\build-guest.cmd' -WorkingDirectory $repo -WindowStyle Hidden -PassThru -RedirectStandardOutput "$out/build.log" -RedirectStandardError "$out/build.err"
@{pid=$build.Id;start=$build.StartTime}|ConvertTo-Json|Set-Content "$out/build-run.json"
if(!$build.WaitForExit(30000)){taskkill /PID $build.Id /T /F;throw 'Owned guest build deadline'}
$build.WaitForExit()
if($build.ExitCode){throw 'Guest probe assembly failed'}
}
if(($SetupSkipScan -or $SetupContinue -or $SetupForceDos) -and !$SetupMedia){throw 'Setup options require Setup media'}
if($SetupPayload -and (!$SetupMedia -or $SetupVdd -or $SetupAddon -or $SetupForceDos)){throw 'Package Setup requires media and owns its addon/ForceDOS profile'}
if($RetainSetup -and !$SetupMedia){throw 'Retaining installation files requires an isolated Setup case'}
if($SetupMedia -and (!$IsolateRawDisks -or $SystemTransferProgram)){throw 'Setup requires all-letter isolation and its own observer'}
if($SetupAddon -and !$SetupMedia){throw 'Setup addon requires isolated Setup case'}
if($SystemTransferSource -and !$SystemTransferProgram){throw 'System source requires system-transfer observer'}
if($SystemTransferProgram -and !$IsolateRawDisks){throw 'System transfer observation requires all-letter raw-disk isolation'}
if($IsolateRawDisks -and (!$MapRuntimeDrive -or !$MirrorRuntimeFiles -or $NoMapping -or $InvalidTarget)){throw 'Raw disk isolation requires valid mapping and explicit runtime-file mirror'}
if(($LfnPathCheck -or $LfnFileCheck) -and $OpenCreateOnly){throw 'LFN path check requires full DOS case'}
if($PifSearchCheck -and ($NoMapping -or $InvalidTarget -or $MapRuntimeDrive -or $OpenCreateOnly -or $LfnPathCheck -or $LfnFileCheck -or $AddedDriveCheck -or $SubstCheck)){throw 'PIF search requires standalone mapped case'}
if($InvalidSearchItem -and !$PifSearchCheck){throw 'Invalid search item requires PIF search case'}
if($RuntimeCommandOnly -and (!$MapRuntimeDrive -or $MirrorRuntimeFiles)){throw 'COMMAND-only input requires runtime drive mapping without full mirror'}
if($RequireBootCleanup -and ($NoMapping -or $InvalidTarget -or $PackageTemp)){throw 'Boot cleanup requires valid mapping and default guest temp'}
if($CancelOnReady -and (!$SubstCheck -or !$RequireBootCleanup -or $ExpectRuntimeDriveRejection)){throw 'Cancel requires SUBST readiness and boot cleanup checks'}
if($ForceKill -and !$CancelOnReady){throw 'Force kill requires the isolated cancellation readiness test'}
if($SubstReleaseGate -and (!$SubstCheck -or $CancelOnReady -or (Test-Path $SubstReleaseGate) -or (Test-Path "$SubstReleaseGate.ready.json"))){throw 'Release gate requires a fresh ordinary SUBST test'}
if($AddedDriveCheck -and ($OpenCreateOnly -or $LfnPathCheck -or $LfnFileCheck)){throw 'Added-drive case must run separately'}
if($AddedDriveCheck -and ([IO.Directory]::GetLogicalDrives() -contains 'Z:\')){throw 'Added-drive test requires host Z absent'}
if($SubstCheck -and ($AddedDriveCheck -or $OpenCreateOnly -or $LfnPathCheck -or $LfnFileCheck -or $NoMapping)){throw 'SUBST case requires isolated mapped run'}
if($SubstCheck -and ([IO.Directory]::GetLogicalDrives() -contains 'Z:\')){throw 'SUBST test requires host Z absent'}
if($NativeLaunchCheck -and ($NoMapping -or $InvalidTarget -or $MapRuntimeDrive -or $SubstCheck -or $AddedDriveCheck -or $PifSearchCheck -or $OpenCreateOnly -or $LfnPathCheck -or $LfnFileCheck)){throw 'Native launch requires standalone mapped case'}
if($NativeLaunchCheck -and ((Test-Path -LiteralPath 'C:\HOST.EXE') -or (Test-Path -LiteralPath 'C:\WORK'))){throw 'Native launch control requires absent host C:\HOST.EXE and C:\WORK'}
if($NativeLaunchSnapshotMap -and !$NativeLaunchCheck){throw 'Native snapshot requires NativeLaunchCheck'}
if($NativeLaunchHostPathControl -and (!$NativeLaunchCheck -or $NativeLaunchSnapshotMap)){throw 'Host path control requires native launch without snapshot'}
$probe=if($SetupMedia){'DRVSETUP.COM'}elseif($SystemTransferProgram){'DRVSYS.COM'}elseif($NativeLaunchHostPathControl){'DRVNHST.COM'}elseif($NativeLaunchSnapshotMap){'DRVNOBS.COM'}elseif($NativeLaunchCheck){'DRVNAT.COM'}elseif($SubstCheck){'DRVSUB.COM'}elseif($AddedDriveCheck){'DRVADD.COM'}elseif($LfnFileCheck){'DRVLFIO.COM'}elseif($LfnPathCheck){'DRVLFN.COM'}elseif($OpenCreateOnly){'DRVOPEN.COM'}else{'DRVTEST.COM'}
$expected=if($OpenCreateOnly){"DOS-OPEN-CREATE-OK`r`n"}else{"DOS-MAP-OK`r`n"}
$attachment=@{TestFiles=@("$repo/build/private-drives/$probe")}
if($CancelOnReady){$attachment=@{TestFiles=@("$repo/build/.ninja/msvc-x64-release/monitor/monitor-rpc-test.exe");BindTestIdentity=$true}}
$stage=New-PhysicalRuntimeStage $PackageRoot -FreshPackageIdentity:($FreshPackageIdentity -or [bool]$SetupPayload) @attachment
$scope=New-IsolatedPackageScope $stage
$child=$null
$watcher=$null
$priorPath=$env:PATH
$priorDesktop=$env:MVDM_OBSERVER_PRIVATE_DESKTOP
$priorTemp=$env:TEMP
$priorTmp=$env:TMP
$setupHostDrive=$null
try {
    if($CancelOnReady){
        & "$PSScriptRoot/prepare-cancel.cmd" $stage (Resolve-Path "$repo/build/private-drives/$probe").Path
        if($LASTEXITCODE){throw 'Cancel probe preparation failed'}
        Get-FileHash "$stage/system32/monitor-rpc-test.exe"|ConvertTo-Json|Set-Content "$out/cancel-client-hash.json"
    }
    Save-IsolatedPackageManifest $stage "$out/components.json"
    $stage|Set-Content "$out/stage.txt"
    if($PackageTemp){
        New-Item -ItemType Directory "$stage/hosttemp"|Out-Null
        $env:TEMP="$stage\hosttemp"
        $env:TMP=$env:TEMP
    }
    $drive=Join-Path $stage 'drivec'
    New-Item -ItemType Directory $drive|Out-Null
    [IO.File]::WriteAllText("$drive/MARKER.TXT",'MAPPED',[Text.Encoding]::ASCII)
    if(!$NoMapping) {
        $target=if($InvalidTarget){"$stage/missing"}else{$drive}
        [IO.File]::WriteAllText("$stage/ntvdm64.ini","[Drives]`r`nC=$target`r`n",[Text.Encoding]::ASCII)
        if($AddedDriveCheck){[IO.File]::AppendAllText("$stage/ntvdm64.ini","Z=$target`r`n",[Text.Encoding]::ASCII)}
        if($MapRuntimeDrive) {
            $other=Join-Path $stage 'driveroot'
            $guestTests=Join-Path $other ($stage.Substring(3)+'\tests')
            New-Item -ItemType Directory $guestTests -Force|Out-Null
            Copy-Item "$repo/build/private-drives/$probe" "$guestTests/$probe"
            if($RuntimeCommandOnly){
                $guestSystem=Join-Path (Split-Path $guestTests) 'system32'
                New-Item -ItemType Directory $guestSystem|Out-Null
                Copy-Item "$stage/system32/COMMAND.COM" "$guestSystem/COMMAND.COM"
                $originalHash=(Get-FileHash "$stage/system32/COMMAND.COM").Hash
                $copiedHash=(Get-FileHash "$guestSystem/COMMAND.COM").Hash
                if($originalHash -ne $copiedHash){throw 'COMMAND copy identity mismatch'}
                @{source=$originalHash;copied=$copiedHash;guestSystem=$guestSystem}|ConvertTo-Json|Set-Content "$out/runtime-command-copy.json"
            }
            if($MirrorRuntimeFiles) {
                $guestRoot=Split-Path $guestTests
                foreach($name in @('system32','system','softpc','SYSTEM.INI')) {
                    $source=Join-Path $stage $name
                    if(Test-Path $source){Copy-Item -LiteralPath $source -Destination $guestRoot -Recurse}
                }
            }
            [IO.File]::AppendAllText("$stage/ntvdm64.ini","$($stage[0])=$other`r`n",[Text.Encoding]::ASCII)
        }
        if($IsolateRawDisks){
            # All guest letters, including floppy slots, use owned directories.
            # This is explicit fixture provisioning, never product startup repair.
            foreach($code in 65..90){
                $letter=[char]$code
                if($letter -eq 'C' -or $letter -eq $stage[0]){continue}
                [IO.File]::AppendAllText("$stage/ntvdm64.ini","$letter=$drive`r`n",[Text.Encoding]::ASCII)
            }
        }
        Copy-Item "$stage/ntvdm64.ini" "$out/ntvdm64.ini"
    }
    if($SetupQualifyingWindows){
        if(!$SetupMedia -or !$IsolateRawDisks){throw 'Qualification media requires isolated Setup'}
        New-Item -ItemType Directory "$drive/W31"|Out-Null
        Get-ChildItem -LiteralPath $SetupQualifyingWindows -Force | Where-Object {$_.Name -ne 'PATCH'} | Copy-Item -Destination "$drive/W31" -Recurse
        Get-ChildItem "$drive/W31" -File -Recurse | ForEach-Object {@{relative=$_.FullName.Substring(("$drive/W31").Length);sha256=(Get-FileHash $_.FullName).Hash;bytes=$_.Length}} | ConvertTo-Json | Set-Content "$out/w31-qualifier-files.json"
    }
    if($SetupVdd){
        if(!$SetupAddon -or !$IsolateRawDisks){throw 'VDD requires isolated addon case'}
        Copy-Item -LiteralPath $SetupVdd -Destination "$stage/system32/FATADD.DLL"
        Copy-Item -LiteralPath $SetupVdd -Destination "$out/FATADD.DLL"
    }
    if($SetupAddon){
        if([IO.Path]::GetExtension($SetupAddon) -ine '.sys'){throw 'Setup addon must be FATADD.SYS, loaded by CONFIG.NT'}
        Copy-Item -LiteralPath $SetupAddon -Destination "$drive/FATADD.SYS"
        Copy-Item -LiteralPath $SetupAddon -Destination "$out/FATADD.SYS"
        foreach($sys in @("$stage/system32","$guestRoot/system32")){
            [IO.File]::AppendAllText("$sys/CONFIG.NT","`r`ndevice=C:\FATADD.SYS`r`n",[Text.Encoding]::ASCII)
        }
        Get-FileHash "$out/FATADD.SYS"|ConvertTo-Json|Set-Content "$out/addon-input.json"
    }
    if($SetupMedia){
        Copy-Item -LiteralPath "$repo/build/private-drives/$probe" -Destination "$out/$probe"
        Get-FileHash "$out/$probe"|ConvertTo-Json|Set-Content "$out/observer-input.json"
        Copy-Item -LiteralPath $SetupMedia -Destination "$drive/SETUPIN" -Recurse
        Get-ChildItem "$drive/SETUPIN" -File -Recurse|Get-FileHash|ConvertTo-Json|Set-Content "$out/setup-inputs.json"
    }
    if($SystemTransferProgram){
        Copy-Item -LiteralPath $SystemTransferProgram -Destination "$drive/SYS.COM"
        Get-FileHash -LiteralPath $SystemTransferProgram|ConvertTo-Json|Set-Content "$out/system-transfer-input.json"
        if($SystemTransferSource){
            Copy-Item -LiteralPath $SystemTransferSource -Destination "$drive/SYSIN" -Recurse
            Get-ChildItem "$drive/SYSIN" -File|Get-FileHash|ConvertTo-Json|Set-Content "$out/system-source-inputs.json"
        }
    }
    if($NativeLaunchCheck){
        New-Item -ItemType Directory "$drive/WORK"|Out-Null
        Copy-Item "$repo/build/private-drives/HOST.EXE" "$drive/HOST.EXE"
        if($NativeLaunchHostPathControl){
            [IO.File]::WriteAllText("$drive/IMAGE.TXT", "$drive\HOST.EXE", [Text.Encoding]::ASCII)
            Copy-Item "$drive/IMAGE.TXT" "$out/image-control.txt"
        }
        Get-FileHash "$drive/HOST.EXE"|ConvertTo-Json|Set-Content "$out/native-image.json"
    }
    $env:PATH="$stage/system32;$env:SystemRoot/System32"
    if($SetupPayload){
        $payload=(Resolve-Path -LiteralPath $SetupPayload).Path
        & $env:ComSpec /d /c "call `"$repo/tools/win95-setup/APPLY.CMD`" `"$drive/SETUPIN`" `"$payload`"" > "$out/apply.log" 2> "$out/apply.err"
        if($LASTEXITCODE){throw 'Source package deployment failed'}
        $scan=if($SetupSkipScan){'--skip-scandisk'}else{''}
        # The product wrapper uses host paths, like the other Setup packages.
        # Expose one owned drive under the same letter on both sides; mapping
        # belongs to this isolation fixture, not to SETUP.CMD.
        $setupHostDrive=90..68|ForEach-Object {[char]$_}|Where-Object {!(Test-Path "${_}:\")}|Select-Object -First 1
        if(!$setupHostDrive){throw 'No unused host drive for isolated Setup'}
        & "$env:SystemRoot/System32/subst.exe" "${setupHostDrive}:" $drive
        if($LASTEXITCODE){$setupHostDrive=$null;throw 'Cannot expose owned Setup drive'}
        "${setupHostDrive}:"|Set-Content "$out/setup-host-drive.txt"
        Write-Output "Choose ${setupHostDrive}:\WINDOWS as the installation directory. This host drive and guest drive both refer to the owned installation copy."
        $sourcePatch="${setupHostDrive}:\SETUPIN\PATCH"
        $env:PATH="$sourcePatch;$env:PATH"
        Get-ChildItem -LiteralPath $sourcePatch -File|Get-FileHash|ConvertTo-Json|Set-Content "$out/source-patch.json"
    }
    if($PifSearchCheck){
        $prepare=Start-Process $env:ComSpec -ArgumentList ('/d /c test\integration\private-drives\prepare-search-pif.cmd "'+$stage+'"') -WorkingDirectory $repo -WindowStyle Hidden -PassThru -RedirectStandardOutput "$out/pif-prepare.log" -RedirectStandardError "$out/pif-prepare.err"
        @{pid=$prepare.Id;start=$prepare.StartTime;stage=$stage}|ConvertTo-Json|Set-Content "$out/pif-prepare-run.json"
        if(!$prepare.WaitForExit(30000)){taskkill /PID $prepare.Id /T /F;throw 'Owned PIF preparation deadline'}
        $prepare.WaitForExit();if($prepare.ExitCode){throw 'PIF preparation failed'}
        Copy-Item "$stage/tests/DRVSRCH.PIF" "$out/DRVSRCH.PIF"
        $env:PATH="C:\BIN;$env:PATH"
        if($InvalidSearchItem){$env:PATH='"C:\BIN";'+$env:PATH}
        $env:PATH|Set-Content "$out/search-path.txt"
    }
    $env:MVDM_OBSERVER_PRIVATE_DESKTOP='1'
    $report="$out/observer.txt"
    $observer="$repo/build/.ninja/fixtures-x64/console-startup-observer.exe"
    $arguments=@("$stage\system32\run16.exe",$stage,$report,'--wait',"$stage/tests/$probe",'--observation-timeout-ms','30000')
    if($SetupForceDos){
        if(!$SetupMedia){throw 'ForceDOS comparison requires Setup media'}
        Get-FileHash "$stage/system32/FORCEDOS.EXE"|ConvertTo-Json|Set-Content "$out/forcedos-input.json"
        $arguments=@("$stage\system32\run16.exe",$stage,$report,'--wait',"$stage/system32/FORCEDOS.EXE","$stage/tests/$probe",'--observation-timeout-ms','30000')
    }
    if($SetupMedia){$arguments[$arguments.IndexOf('--observation-timeout-ms')+1]="$SetupTimeoutMs"}
    if($SetupPayload){
        # Exercise the actual product wrapper, including post-install deployment.
        $arguments=@($env:ComSpec,$stage,$report,'/d','/c',"$sourcePatch/SETUP.CMD")
        if($scan){$arguments+=$scan}
        $arguments+=@('--observation-timeout-ms',"$SetupTimeoutMs")
    }
    if($SetupContinue){
        if(!$SetupForceDos -and !$SetupPayload){throw 'Setup continuation requires explicit ForceDOS comparison'}
        $arguments+=@('--observe-console-input-marker','"ESC to continue with Setup"','--observe-console-input-escaped','\e')
        if(!$SetupSkipScan){$arguments+=@('--observe-console-input-next-marker','"To continue, press ENTER. To quit Setup, press ESC."','--observe-console-input-next-escaped','\r')}
    }
    if($PifSearchCheck){$arguments[4]="$stage/tests/DRVSRCH.PIF"}
    $watcher=Start-Process "$repo/build/private-drives/worker-exit.exe" -ArgumentList @("$stage\system32\ntvdm.exe","$out/worker-exit.txt") -WindowStyle Hidden -PassThru
    @{pid=$watcher.Id;start=$watcher.StartTime}|ConvertTo-Json|Set-Content "$out/watcher-run.json"
    $child=Start-Process $observer -ArgumentList $arguments -WindowStyle Hidden -PassThru -RedirectStandardOutput "$out/observer.log" -RedirectStandardError "$out/observer.err"
    @{pid=$child.Id;start=$child.StartTime;arguments=$arguments}|ConvertTo-Json|Set-Content "$out/run.json"
    if($NativeLaunchSnapshotMap){
        $waiting=[Diagnostics.Stopwatch]::StartNew()
        while(!(Test-Path "$drive/EXECSTAT.BIN")){
            if($child.WaitForExit(50) -or $waiting.Elapsed.TotalSeconds -gt 20){throw 'Native EXEC witness unavailable before snapshot'}
        }
        $workers=@(Get-CimInstance Win32_Process|Where-Object {$_.ExecutablePath -ieq "$stage\system32\ntvdm.exe"})
        if($workers.Count -ne 1){throw 'Expected one exact-stage native launch worker'}
        $sample=Start-Process "$repo/build/private-drives/ccpu-snapshot.exe" -ArgumentList @($workers[0].ProcessId,$NativeLaunchSnapshotMap) -WindowStyle Hidden -PassThru -RedirectStandardOutput "$out/native-snapshot.log" -RedirectStandardError "$out/native-snapshot.err"
        @{pid=$sample.Id;start=$sample.StartTime;worker=$workers[0].ProcessId;map=$NativeLaunchSnapshotMap}|ConvertTo-Json|Set-Content "$out/native-snapshot.json"
        if(!$sample.WaitForExit(10000)){throw 'Native snapshot deadline'}
        $sample.Refresh();$sample.ExitCode|Set-Content "$out/native-snapshot.exit"
        if($sample.ExitCode){throw 'Native snapshot failed'}
        [IO.File]::WriteAllText("$drive/NATIVE.ACK",'done')
    }
    if($SetupSkipScan -and (Test-Path "$PackageRoot/system32/ntvdm.exe.map") -and !$child.WaitForExit(15000)){
        $workers=@(Get-CimInstance Win32_Process|Where-Object {$_.ExecutablePath -ieq "$stage\system32\ntvdm.exe"})
        if($workers.Count -eq 1){
            $map=(Resolve-Path "$PackageRoot/system32/ntvdm.exe.map").Path
            $sample=Start-Process "$repo/build/private-drives/ccpu-snapshot.exe" -ArgumentList @($workers[0].ProcessId,$map) -WindowStyle Hidden -PassThru -RedirectStandardOutput "$out/setup-snapshot.log" -RedirectStandardError "$out/setup-snapshot.err"
            @{pid=$sample.Id;start=$sample.StartTime;worker=$workers[0].ProcessId;map=$map;deadline=(Get-Date).AddSeconds(10)}|ConvertTo-Json|Set-Content "$out/setup-snapshot-run.json"
            try {if(!$sample.WaitForExit(10000)){$sample.Kill();throw 'Setup snapshot deadline'};$sample.WaitForExit();$sample.ExitCode|Set-Content "$out/setup-snapshot.exit"}finally{$sample.Dispose()}
        }
    }
    $observerWaitMs=if($SetupMedia){$SetupTimeoutMs+15000}else{45000}
    $substIsolationObserved=$false
    $cancelObserved=$false
    if($SubstCheck){
        $deadline=[Diagnostics.Stopwatch]::StartNew()
        while(!$child.WaitForExit(50)){
            if($deadline.Elapsed.TotalSeconds -gt 45){throw 'Owned DOS SUBST observer deadline'}
            if(!$substIsolationObserved -and (Test-Path "$drive/SUBST.ON")){
                if([IO.Directory]::GetLogicalDrives() -contains 'Z:\'){throw 'Guest SUBST changed host Z'}
                if($SubstReleaseGate){
                    if(!(Test-Path "$SubstReleaseGate.ready.json")){
                        @{stage=$stage;output=$out;ready=(Get-Date).ToUniversalTime().ToString('o')}|ConvertTo-Json|Set-Content "$SubstReleaseGate.ready.json"
                    }
                    if(!(Test-Path $SubstReleaseGate)){continue}
                }
                $substIsolationObserved=$true
                if($CancelOnReady){
                    $workers=@(Get-CimInstance Win32_Process|Where-Object {$_.ExecutablePath -ieq "$stage\system32\ntvdm.exe"})
                    if($workers.Count -ne 1){throw 'Expected one exact-stage worker for cancellation'}
                    $victim=[Diagnostics.Process]::GetProcessById($workers[0].ProcessId)
                    $null=$victim.Handle
                    try {
                        if($victim.HasExited -or (Test-Path "$drive/RESULT.TXT")){throw 'Guest completed before cancellation'}
                        $workers|Select-Object ProcessId,CreationDate,ExecutablePath|ConvertTo-Json|Set-Content "$out/cancel-target.json"
                        if($ForceKill){
                            @{target=$victim.Id;image=$workers[0].ExecutablePath;requested=(Get-Date).ToString('o');operation='TerminateProcess through pinned Process.Kill'}|ConvertTo-Json|Set-Content "$out/force-kill.json"
                            $victim.Kill()
                            if(!$victim.WaitForExit(10000)){throw 'Exact-stage worker survived force kill'}
                            $victim.ExitCode|Set-Content "$out/cancel-worker.exit"
                            $cancelObserved=$true
                        }else{
                        $close=Start-Process "$stage/system32/monitor-rpc-test.exe" -ArgumentList @('--terminate',"$($victim.Id)") -WindowStyle Hidden -PassThru -RedirectStandardOutput "$out/cancel.out" -RedirectStandardError "$out/cancel.err"
                        try {
                            @{pid=$close.Id;start=$close.StartTime;target=$victim.Id;command='monitor-rpc-test --terminate'}|ConvertTo-Json|Set-Content "$out/cancel-run.json"
                            if(!$close.WaitForExit(18000)){$close.Kill();throw 'Owned cancel request deadline'}
                            $close.WaitForExit();$close.ExitCode|Set-Content "$out/cancel.exit"
                            if($close.ExitCode){throw 'Management cancellation failed'}
                            if(!$victim.WaitForExit(10000)){throw 'Worker survived management cancellation'}
                            $victim.ExitCode|Set-Content "$out/cancel-worker.exit"
                            $cancelObserved=$true
                        } finally {$close.Dispose()}
                        }
                    } finally {$victim.Dispose()}
                }else{[IO.File]::WriteAllText("$drive/SUBST.ACK",'host-Z-absent')}
            }
        }
    }elseif(!$child.WaitForExit($observerWaitMs)){throw 'Owned DOS observer deadline'}
    $child.WaitForExit()
    $workerExitObserved=$watcher.WaitForExit(5000)
    $text=Get-Content $report -Raw
    # An installer may remain on its restart page when observation is stopped.
    # Release its file handles before collecting the retained installation.
    if($RetainSetup){Stop-IsolatedPackageScope $scope}
    $guestFile=Test-Path "$drive/RESULT.TXT"
    if($guestFile){Copy-Item "$drive/RESULT.TXT" "$out/guest-result.txt"}
    # Preserve the controlled mapped-folder state before isolated-stage cleanup.
    # This records residual temp files without copying their configuration text.
    @(Get-ChildItem -LiteralPath $drive -Recurse -Force | ForEach-Object {
        @{path=$_.FullName.Substring($drive.Length);directory=$_.PSIsContainer;
          bytes=$(if($_.PSIsContainer){0}else{$_.Length})}
    }) | ConvertTo-Json -Depth 3 | Set-Content "$out/mapped-tree.json"
    if($SetupMedia){
        @(Get-ChildItem -LiteralPath $drive -Recurse -Force -File | ForEach-Object {
            @{path=$_.FullName.Substring($drive.Length);sha256=(Get-FileHash -LiteralPath $_.FullName).Hash;bytes=$_.Length}
        }) | ConvertTo-Json | Set-Content "$out/mapped-file-hashes.json"
    }
    if($NativeLaunchCheck){
        if(Test-Path "$drive/EXECSTAT.BIN"){Copy-Item "$drive/EXECSTAT.BIN" "$out/exec-status.bin"}
        if(Test-Path "$drive/WORK/HOST.OK"){Copy-Item "$drive/WORK/HOST.OK" "$out/native-result.txt"}
    }
    if($AddedDriveCheck -and ([IO.Directory]::GetLogicalDrives() -contains 'Z:\')){throw 'Host Z appeared during isolated mapping test'}
    if($SystemTransferProgram -or $SetupMedia){
        foreach($name in 'SYSOUT.TXT','SYSSTAT.BIN','SETUPOUT.TXT','SETUPSTA.BIN','SETUPLOG.TXT','DETLOG.TXT','INT21.BIN','INT13.BIN'){
            if(Test-Path "$drive/$name"){Copy-Item "$drive/$name" "$out/$name"}
        }
    }
    $pass=$text -match '(?m)^result=exited\r?$' -and $text -match '(?m)^exit=0x00000025\r?$' -and $guestFile
    if($CancelOnReady){$pass=$cancelObserved -and $workerExitObserved -and !$guestFile -and (Test-Path "$drive/SUBST.ON") -and !(Test-Path "$drive/SUBST.ACK") -and $text -match '(?m)^result=exited\r?$'}
    if($RequireBootCleanup){
        $residual=@(Get-ChildItem -LiteralPath "$drive/temp" -Force -ErrorAction SilentlyContinue)
        $clean=$workerExitObserved -and (Test-Path -LiteralPath "$drive/temp" -PathType Container) -and !$residual.Count
        @{passed=$clean;workerExitObserved=$workerExitObserved;residual=@($residual|ForEach-Object {$_.Name})}|ConvertTo-Json|Set-Content "$out/boot-cleanup.json"
        $pass=$pass -and $clean
    }
    if($pass -and !$CancelOnReady){$pass=(Get-Content "$out/guest-result.txt" -Raw) -ceq $expected}
    if($NativeLaunchCheck){$pass=$pass -and (Test-Path "$out/native-result.txt"); if($pass){$pass=[IO.File]::ReadAllText("$out/native-result.txt") -ceq "NATIVE-CWD-OK`r`n"}}
    if($SubstCheck){$pass=$pass -and $substIsolationObserved -and !([IO.Directory]::GetLogicalDrives() -contains 'Z:\')}
    if($NoMapping){$pass=$text -match '(?m)^result=exited\r?$' -and $text -match '(?m)^exit=0x0000000a\r?$' -and !$guestFile}
    if($InvalidTarget -or $ExpectRuntimeDriveRejection){$pass=$text -match '(?m)^result=exited\r?$' -and $text -match '(?m)^exit=0x0000042b\r?$' -and !$guestFile}
    if($ExpectRuntimeDriveRejection){
        $pass=$pass -and $workerExitObserved -and
            ((Get-Content "$out/worker-exit.txt" -Raw) -match '(?m)^worker-exit=00000032\r?$')
    }
    @{setupForceDos=[bool]$SetupForceDos;setupSkipScan=[bool]$SetupSkipScan;setupObserved=[bool]$SetupMedia;systemTransferObserved=[bool]$SystemTransferProgram;rawDisksIsolated=[bool]$IsolateRawDisks;nativeLaunchHostPathControl=[bool]$NativeLaunchHostPathControl;passed=$pass;substIsolationObserved=$substIsolationObserved;packageTemp=[bool]$PackageTemp;openCreateOnly=[bool]$OpenCreateOnly;probe=$probe;pifSearchCheck=[bool]$PifSearchCheck;invalidSearchItem=[bool]$InvalidSearchItem;noMapping=[bool]$NoMapping;invalidTarget=[bool]$InvalidTarget;runtimeDriveMapped=[bool]$MapRuntimeDrive;runtimeDriveRejectionExpected=[bool]$ExpectRuntimeDriveRejection;runtimeFilesMirrored=[bool]$MirrorRuntimeFiles;runtimeCommandOnly=[bool]$RuntimeCommandOnly;workerExitObserved=$workerExitObserved;observerExit=$child.ExitCode;guestFile=$guestFile;end=(Get-Date).ToString('o')}|ConvertTo-Json|Set-Content "$out/result.json"
    if($SetupPayload){
        # Installation acceptance is checked against this stopped tree by
        # verify-setup-stage1; a DOS mapping probe exit is not its contract.
        Write-Output "Setup observation retained for stage1 verification: $out"
        return
    }
    if(!$pass){throw "DOS mapping failed; see $out"}
    if($CancelOnReady){@{beforeScopeCleanup=$true;managedCancel=($cancelObserved -and !$ForceKill);forceKill=[bool]$ForceKill;workerExited=$workerExitObserved;guestCompleted=$guestFile;hostZAbsent=!([IO.Directory]::GetLogicalDrives() -contains 'Z:\')}|ConvertTo-Json|Set-Content "$out/cancel-result.json"}
    Write-Output "PASS DOS mapping test assertions: $out"
} finally {
    if($child){if(!$child.HasExited){$child.Kill();$child.WaitForExit(5000)|Out-Null};$child.Dispose()}
    if($watcher){if(!$watcher.HasExited){$watcher.Kill();$watcher.WaitForExit(5000)|Out-Null};$watcher.Dispose()}
    $env:PATH=$priorPath
    $env:MVDM_OBSERVER_PRIVATE_DESKTOP=$priorDesktop
    $env:TEMP=$priorTemp
    $env:TMP=$priorTmp
    Stop-IsolatedPackageScope $scope
    if($setupHostDrive){& "$env:SystemRoot/System32/subst.exe" "${setupHostDrive}:" /d}
    try {
        if($RetainSetup -and $drive -and (Test-Path -LiteralPath $drive)) {
            Copy-Item -LiteralPath $drive -Destination "$out/retained-drivec" -Recurse
            'Stopped installation state; inspect Setup logs before classifying completion.' |
                Set-Content "$out/retained-drivec-status.txt" -Encoding UTF8
        }
    } finally {
        Remove-PhysicalRuntimeStage $stage
    }
    if(!$SubstReleaseGate){$out|Set-Content "$repo/build/private-drives/latest-dos-run.txt"}
}
