#requires -Version 7.0
param([Parameter(Mandatory)][string]$PackageRoot,[string]$InstallSource='O:\w31',[switch]$NoMapping,[switch]$StartupOnly,[switch]$DisablePaging,[switch]$CaptureSurface,[string]$SnapshotMap,[switch]$SnapshotAfterPairInput,[switch]$VmPair,[switch]$NativePair,[switch]$ExecParent,[switch]$NoUmb,[switch]$LowDos,[switch]$InstanceDriver,[ValidateSet('A','B')][string]$FirstVm='A')
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../../..").Path
. "$repo/test/observation/isolated_package_cleanup.ps1"
if($NativePair -and (!$VmPair -or !$ExecParent -or !$InstanceDriver -or $NoMapping)){throw 'Native pair requires mapped VM pair, EXEC parent and instance driver'}
if($VmPair -and $StartupOnly){throw 'VM pair requires its controller'}
if($SnapshotAfterPairInput -and (!$VmPair -or !$SnapshotMap)){throw 'Pair-input snapshot requires VmPair and SnapshotMap'}
$id=[Guid]::NewGuid().ToString('N')
$out=Join-Path $repo "build/private-drives/win31-$id"
$install="O:\tmp\d$($id.Substring(0,7))"
if(Test-Path $install){throw 'Installation copy already exists'}
if(!(Test-Path 'C:\Windows\win.ini')){throw 'Hidden-host-file control is absent'}
if(!(Test-Path "$repo/build/private-drives/W31MAP.EXE")){throw 'Run build-guest.cmd first'}
New-Item -ItemType Directory $out|Out-Null
$stage=$null;$process=$null
try {
    $preflight=Start-Process "$repo/build/.ninja/fixtures-x64/console-startup-observer.exe" -ArgumentList @('--environment-check','9',"$out/environment.txt") -WindowStyle Hidden -PassThru
    try {
        @{pid=$preflight.Id;start=$preflight.StartTime;timeoutSeconds=10}|ConvertTo-Json|Set-Content "$out/environment-process.json"
        if(!$preflight.WaitForExit(10000)){$preflight.Kill();throw 'Environment preflight deadline'}
        $preflight.WaitForExit();$preflight.ExitCode|Set-Content "$out/environment-exit.txt"
        if($preflight.ExitCode){throw "Environment-blocked: see $out/environment.txt"}
    } finally {$preflight.Dispose()}
    Copy-Item -LiteralPath $InstallSource -Destination $install -Recurse
    [IO.File]::WriteAllText("$install/.private-drives-test-owner",$id)
    $encoding=[Text.Encoding]::GetEncoding(28591)
    # Relocate configuration text only; all guest executables retain their bytes.
    foreach($file in Get-ChildItem $install -Recurse -File | Where-Object {$_.Extension -in '.INI','.NT'}) {
        $text=$encoding.GetString([IO.File]::ReadAllBytes($file.FullName))
        $text=[regex]::Replace($text,[regex]::Escape($InstallSource),[Text.RegularExpressions.MatchEvaluator]{param($match) $install},'IgnoreCase')
        [IO.File]::WriteAllBytes($file.FullName,$encoding.GetBytes($text))
    }
    $manifest=foreach($file in Get-ChildItem $InstallSource -Recurse -File | Where-Object {$_.Extension -notin '.INI','.NT'}) {
        $relative=$file.FullName.Substring($InstallSource.TrimEnd('\').Length).TrimStart('\')
        $before=(Get-FileHash $file.FullName).Hash
        $after=(Get-FileHash (Join-Path $install $relative)).Hash
        if($before -ne $after){throw "Guest copy identity mismatch: $relative"}
        @{path=$relative;sha256=$before}
    }
    $manifest|ConvertTo-Json|Set-Content "$out/guest-copy-identities.json"
    & "$PSScriptRoot/create-win31-profile.cmd" $install $(if($DisablePaging){'nopaging'}else{'default'})
    if($LASTEXITCODE){throw 'Isolated PIF generation failed'}
    if($InstanceDriver){
        & "$PSScriptRoot/enable-instance.cmd" $install *> "$out/instance-preparation.log"
        if($LASTEXITCODE){throw 'NIDDB driver preparation failed'}
        $sourceHash=(Get-FileHash "$repo/assets/release/INSIGNIA.386").Hash
        $copyHash=(Get-FileHash "$install/PATCH/INSIGNIA.386").Hash
        if($sourceHash -ne $copyHash){throw 'NIDDB driver identity mismatch'}
        @{source=$sourceHash;installed=$copyHash}|ConvertTo-Json|Set-Content "$out/instance-driver.json"
    }
    if($NativePair){
        [IO.File]::WriteAllText("$install/.ntvdm64-guest-owner",$out)
        & "$repo/tools/test/prepare-guest-ini.cmd" $install Drivers $out 31 (Resolve-Path "$repo/assets/release/ntvdm64.386").Path (Resolve-Path "$repo/assets/release/INSIGNIA.386").Path '-' '-' '-' *> "$out/native-driver-preparation.log"
        if($LASTEXITCODE){throw 'Native pair VxD profile failed'}
        $a=(Get-FileHash "$repo/assets/release/ntvdm64.386").Hash
        $b=(Get-FileHash "$install/PATCH/NTVDM64.386").Hash
        if($a -ne $b){throw 'Native pair VxD hash mismatch'}
        @{source=$a;installed=$b}|ConvertTo-Json|Set-Content "$out/native-driver.json"
    }
    Copy-Item "$install/PATCH/WIN.PIF" "$out/WIN.PIF"
    Copy-Item "$install/SYSTEM.INI" "$out/SYSTEM.INI"
    & "$repo/assets/release/PIF.EXE" show "$install/PATCH/WIN.PIF" | Set-Content "$out/pif-profile.txt"
    # The matrix owns physical staging; its source must be a build-owned package.
    $stage=Join-Path $out 'package'
    & "$PSScriptRoot/copy-win31-package.cmd" (Resolve-Path $PackageRoot).Path $stage
    if($LASTEXITCODE){throw 'Build-owned package copy failed'}
    Save-IsolatedPackageManifest $stage "$out/components.json"
    $drive=Join-Path $install 'drivec'
    New-Item -ItemType Directory $drive|Out-Null
    [IO.File]::WriteAllText("$drive/MARKER.TXT",'MAPPED',[Text.Encoding]::ASCII)
    if(!$NoMapping){
        [IO.File]::WriteAllText("$stage/ntvdm64.ini","[Drives]`r`nC=$drive`r`n",[Text.Encoding]::ASCII)
        Copy-Item "$stage/ntvdm64.ini" "$out/ntvdm64.ini"
    }
    $pairReleased=$false;$pairSecond=$false;$pairDone=$false
    if($VmPair){
        New-Item -ItemType Directory "$drive/A","$drive/B"|Out-Null
        & "$PSScriptRoot/prepare-vm-pair.cmd" $install $out $(if($NoMapping){'native'}else{'mapped'}) $(if($ExecParent){'exec'}else{'batch'}) $(if($LowDos){'low'}elseif($NoUmb){'noumb'}else{'default'}) $(if($NativePair){'host'}else{'dos'}) *> "$out/pair-build.log"
        if($LASTEXITCODE){throw 'VM pair fixture build failed'}
        if($NativePair){
            Copy-Item "$repo/build/private-drives/HOSTPAIR.EXE" "$drive/HOST.EXE"
            Get-FileHash "$drive/HOST.EXE"|ConvertTo-Json|Set-Content "$out/native-helper.json"
        }
    }
    $arguments=@('-NoProfile','-File',"$repo/test/integration/win31_runtime_matrix_test.ps1",'-PackageRoot',$stage,'-InstallRoot',$install,
        '-Observer',"$repo/build/.ninja/fixtures-x64/console-startup-observer.exe",'-OutputRoot',"$out/matrix",
        '-PreparedProfile','-Cases','386-dosonly0','-TimeoutMs','90000')
    if($VmPair){$arguments+=@('-WindowsProbeImage',"$out/pair/controller.exe")}
    elseif(!$NoMapping -and !$StartupOnly){$arguments+=@('-WindowsProbeImage',"$repo/build/private-drives/W31MAP.EXE")}
    if($CaptureSurface){$arguments+=@('-SurfaceObserver',"$repo/build/private-drives/surface.exe")}
    $process=Start-Process pwsh -ArgumentList $arguments -WindowStyle Hidden -PassThru -RedirectStandardOutput "$out/matrix.log" -RedirectStandardError "$out/matrix.err"
    @{pid=$process.Id;start=$process.StartTime;arguments=$arguments;deadline=(Get-Date).AddSeconds(240)}|ConvertTo-Json -Depth 4|Set-Content "$out/run.json"
    $elapsed=[Diagnostics.Stopwatch]::StartNew();$sampled=$false
    while(!$process.WaitForExit(1000)) {
        if($elapsed.Elapsed.TotalSeconds -gt 240){throw 'Owned Win31 matrix deadline'}
        if($VmPair){
            foreach($role in 'A','B'){if(Test-Path "$install/PATCH/$role.ERR"){throw "VM $role reported failure"}}
            if(!$pairReleased -and (Test-Path "$install/PATCH/A.RUN") -and (Test-Path "$install/PATCH/B.RUN") -and (!$NativePair -or ((Test-Path "$drive/A/HOST.RUN") -and (Test-Path "$drive/B/HOST.RUN")))){
                $a=[IO.File]::ReadAllBytes("$install/PATCH/A.RUN");$b=[IO.File]::ReadAllBytes("$install/PATCH/B.RUN")
                if($a.Length -ne 3 -or $b.Length -ne 3 -or [BitConverter]::ToUInt16($a,1) -eq [BitConverter]::ToUInt16($b,1)){throw 'Not two distinct guest VM handles'}
                foreach($role in 'A','B'){Copy-Item "$install/PATCH/$role.RUN" "$out/$role.RUN"}
                $physical=(Get-Content "$out/matrix/386-dosonly0.inputs.json" -Raw|ConvertFrom-Json).stage
                $workerImage=Join-Path $physical 'system32/ntvdm.exe'
                $workers=@(Get-CimInstance Win32_Process | Where-Object {$_.ExecutablePath -ieq $workerImage} | Select-Object ProcessId,ParentProcessId,ExecutablePath,CreationDate)
                ConvertTo-Json -InputObject $workers|Set-Content "$out/both-vm-workers.json"
                if($workers.Count -ne 1){throw 'Two VM markers are not attributed to a single worker'}

                if($NativePair){
                    foreach($role in 'A','B'){
                        if([IO.File]::ReadAllText("$drive/$role/HOST.RUN") -cne $role){throw 'Native cwd identity mismatch'}
                    }
                    [IO.File]::WriteAllText("$drive/$FirstVm/HOST.GO",'go')
                }
                [IO.File]::WriteAllText("$install/PATCH/$FirstVm.GO",'go');$pairReleased=$true
            }
            $second=if($FirstVm -eq 'A'){'B'}else{'A'}
            if(!$pairSecond -and (Test-Path "$install/PATCH/$second.RET")){
                Get-ChildItem "$install/PATCH" -File | Where-Object {$_.Extension -in '.RUN','.END','.RET','.GO'} |
                    Select-Object Name,Length,LastWriteTimeUtc | ConvertTo-Json | Set-Content "$out/unreleased-return-markers.json"
                throw "Unreleased VM $second has a COMMAND return marker"
            }

            if($pairReleased -and !$pairSecond -and (Test-Path "$install/PATCH/$FirstVm.END") -and (Test-Path "$install/PATCH/$FirstVm.RET")){
                if(Test-Path "$install/PATCH/$second.END"){throw 'Second VM finished before release'}
                if($NativePair){
                    if(!(Test-Path "$drive/$FirstVm/HOST.END") -or (Test-Path "$drive/$second/HOST.END")){throw 'Native completion order mismatch'}
                    [IO.File]::WriteAllText("$drive/$second/HOST.GO",'go')
                }
                [IO.File]::WriteAllText("$install/PATCH/$second.GO",'go');$pairSecond=$true
            }
            if($pairSecond -and !$pairDone -and (Test-Path "$install/PATCH/$second.END") -and (Test-Path "$install/PATCH/$second.RET")){
                foreach($role in 'A','B'){
                    if([IO.File]::ReadAllText("$install/PATCH/$role.RET").Trim() -cne 'OK'){throw "VM $role return code witness failed"}
                    Copy-Item "$install/PATCH/$role.END" "$out/$role.END"
                    Copy-Item "$install/PATCH/$role.RET" "$out/$role.RET"
                }
                [IO.File]::WriteAllText("$install/PATCH/ALL.DON",'done');$pairDone=$true
            }
        }
        $inputs="$out/matrix/386-dosonly0.inputs.json"
        if($SnapshotMap -and !$sampled -and $elapsed.Elapsed.TotalSeconds -gt 15 -and (Test-Path $inputs) -and (!$SnapshotAfterPairInput -or (Test-Path "$install/PATCH/PAIR9.STP"))) {
            $identity=Get-Content $inputs -Raw|ConvertFrom-Json
            $image=Join-Path $identity.stage 'system32/ntvdm.exe'
            $workers=@(Get-CimInstance Win32_Process|Where-Object {$_.ExecutablePath -ieq $image})
            if($workers.Count -eq 1) {
                $workers[0]|Select-Object ProcessId,CreationDate,ExecutablePath|ConvertTo-Json|Set-Content "$out/snapshot-target.json"
                $snapshot=Start-Process "$repo/build/private-drives/ccpu-snapshot.exe" -ArgumentList @($workers[0].ProcessId,$SnapshotMap) -WindowStyle Hidden -PassThru -RedirectStandardOutput "$out/ccpu-snapshot.log" -RedirectStandardError "$out/ccpu-snapshot.err"
                try {
                    @{pid=$snapshot.Id;start=$snapshot.StartTime;map=$SnapshotMap;timeoutSeconds=10}|ConvertTo-Json|Set-Content "$out/snapshot-process.json"
                    if(!$snapshot.WaitForExit(10000)){$snapshot.Kill();throw 'Owned snapshot deadline'}
                    $snapshot.WaitForExit();$snapshot.ExitCode|Set-Content "$out/snapshot-exit.txt"
                } finally {$snapshot.Dispose()}
                $sampled=$true
            }
        }
    }
    $process.WaitForExit()
    $result=Join-Path $drive 'W31MAP.TXT'
    $matrix=$null
    if(Test-Path "$out/matrix/matrix-results.json"){$matrix=Get-Content "$out/matrix/matrix-results.json" -Raw|ConvertFrom-Json}
    $passed=$process.ExitCode -eq 0 -and (Test-Path $result) -and
        $matrix.probeStarted -and $matrix.progmanAndMode -and $matrix.normalExit
    if(Test-Path $result){Copy-Item $result "$out/guest-result.txt"}
    if($passed){$passed=([IO.File]::ReadAllText($result) -ceq "WIN31-MAP-OK`r`n")}
    if($VmPair){$passed=$pairDone -and $process.ExitCode -eq 0 -and $matrix.normalExit}
    if(!$VmPair -and ($NoMapping -or $StartupOnly)){$passed=$process.ExitCode -eq 0 -and $matrix.probeStarted -and $matrix.progmanAndMode -and $matrix.normalExit -and !(Test-Path $result)}
    @{nativePair=[bool]$NativePair;passed=$passed;lowDos=[bool]$LowDos;noUmb=[bool]$NoUmb;execParent=[bool]$ExecParent;vmPair=[bool]$VmPair;firstVm=$FirstVm;pairDone=$pairDone;noMapping=[bool]$NoMapping;startupOnly=[bool]$StartupOnly;pagingDisabled=[bool]$DisablePaging;matrixExit=$process.ExitCode;guestFile=(Test-Path $result)}|ConvertTo-Json|Set-Content "$out/result.json"
    if(!$passed){throw "Win31 mapped-drive assertions failed: $out"}
    Write-Output "PASS Win31 enhanced mapped-drive assertions: $out"
} catch {
    $_|Out-String|Set-Content "$out/failure.txt"
    foreach($role in 'A','B'){foreach($ext in 'RUN','END','ERR','RET','PAR','DBG'){
        if(Test-Path "$install/PATCH/$role.$ext"){Copy-Item "$install/PATCH/$role.$ext" "$out/$role.$ext"}
    }}
    throw
} finally {
    if($NativePair -and (Test-Path "$install/drivec")){
        foreach($role in 'A','B'){
            New-Item -ItemType Directory "$out/native-$role" -Force|Out-Null
            Get-ChildItem "$install/drivec/$role" -File -ErrorAction SilentlyContinue|Copy-Item -Destination "$out/native-$role"
        }
    }
    if($VmPair -and (Test-Path "$install/PATCH")){
        Get-ChildItem "$install/PATCH" -Filter 'PAIR*.ST*' | Copy-Item -Destination $out
        Get-ChildItem "$install/PATCH" -Filter '*.PAR' | Copy-Item -Destination $out
    }
    if($process){if(!$process.HasExited){$process.Kill($true);$process.WaitForExit(5000)|Out-Null};$process.Dispose()}
    foreach($inputFile in Get-ChildItem "$out/matrix" -Filter '*.inputs.json' -ErrorAction SilentlyContinue) {
        $matrixStage=(Get-Content $inputFile.FullName -Raw|ConvertFrom-Json).stage
        if($matrixStage -and (Test-Path $matrixStage)) {
            $scope=New-IsolatedPackageScope $matrixStage
            Stop-IsolatedPackageScope $scope
            Remove-PhysicalRuntimeStage $matrixStage
        }
    }
    $resolved=[IO.Path]::GetFullPath($install)
    if($resolved -ne $install -or !(Split-Path $resolved -Parent).Equals('O:\tmp',[StringComparison]::OrdinalIgnoreCase)){throw 'Unexpected cleanup path'}
    if((Test-Path "$install/.private-drives-test-owner") -and [IO.File]::ReadAllText("$install/.private-drives-test-owner") -ceq $id){Remove-Item -LiteralPath $resolved -Recurse -Force}
    $out|Set-Content "$repo/build/private-drives/latest-win31-run.txt"
}
