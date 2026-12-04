#requires -Version 7.0
param([Parameter(Mandatory)][string]$PackageRoot,[string]$InstallSource='O:\WINDOWS',[switch]$NoMapping,[switch]$Fatadd)
if($Fatadd -and $NoMapping){throw 'FATADD requires explicit directory mappings'}
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../../..").Path
. "$repo/test/observation/isolated_package_cleanup.ps1"
$package=(Resolve-Path $PackageRoot).Path
$source=(Resolve-Path $InstallSource).Path.TrimEnd('\')
$id=[Guid]::NewGuid().ToString('N')
$out=Join-Path $repo "build/private-drives/win95-$id"
$install='O:\tmp\'+$id.Substring(0,3)
if($source.Length -ne $install.Length -or (Test-Path $install)){throw 'Fresh equal-length installed copy required'}
$observer="$repo/build/.ninja/fixtures-x64/console-startup-observer.exe"
if(!(Test-Path "$repo/build/private-drives/W31MAP.EXE")){throw 'Build the authored Win16 mapping probe first'}
if(!(Test-Path 'C:\Windows\win.ini')){throw 'Hidden-host-file control is absent'}
New-Item -ItemType Directory $out|Out-Null
$copy=$null;$process=$null
$oldFatConfig=$env:NTVDM_FAT_CONFIG;$oldFatLog=$env:NTVDM_FAT_LOG
try {
    $preflight=Start-Process $observer -ArgumentList @('--environment-check','9',"$out/environment.txt") -WindowStyle Hidden -PassThru
    try {
        @{pid=$preflight.Id;start=$preflight.StartTime}|ConvertTo-Json|Set-Content "$out/environment-run.json"
        if(!$preflight.WaitForExit(10000)){$preflight.Kill();throw 'Environment preflight deadline'}
        $preflight.WaitForExit();$preflight.ExitCode|Set-Content "$out/environment-exit.txt"
        if($preflight.ExitCode){throw 'Environment preflight failed'}
    } finally {$preflight.Dispose()}
    $copy=& "$repo/test/integration/ntvdm64-386/New-Win95ProbeCopy.ps1" -DriverImage "$repo/assets/release/NTVDM64.386" -InstanceDriver "$repo/assets/release/INSIGNIA.386" -InstallSource $source -InstallRoot $install -OutputRoot "$out/install"
    $stage=Join-Path $out 'package'
    & "$PSScriptRoot/copy-win31-package.cmd" $package $stage
    if($LASTEXITCODE){throw 'Build-owned package copy failed'}
    Save-IsolatedPackageManifest $stage "$out/components.json"
    # A copied installation may use a different patch revision. Apply this
    # checkout's complete released patch before selecting its launch profile.
    $applyStage=New-PhysicalRuntimeStage $stage -FreshPackageIdentity
    $applyScope=New-IsolatedPackageScope $applyStage
    try {
        & "$repo/tools/test/prepare-win95-patch.cmd" $install $copy.Task $applyStage *> "$out/apply.log"
        if($LASTEXITCODE){throw 'Owned Win95 patch application failed'}
    } finally {
        Stop-IsolatedPackageScope $applyScope
        Remove-PhysicalRuntimeStage $applyStage
    }
    & "$repo/tools/test/select-guest-launch.cmd" $install $copy.Task 95 0 0 select *> "$out/select-launch.log"
    if($LASTEXITCODE){throw 'Owned Win95 profile selection failed'}
    $drive=Join-Path $install 'drivec'
    New-Item -ItemType Directory $drive|Out-Null
    [IO.File]::WriteAllText("$drive/MARKER.TXT",'MAPPED',[Text.Encoding]::ASCII)
    if(!$NoMapping){
        [IO.File]::WriteAllText("$stage/ntvdm64.ini","[Drives]`r`nC=$drive`r`n",[Text.Encoding]::ASCII)
        Copy-Item "$stage/ntvdm64.ini" "$out/ntvdm64.ini"
    }
    if($Fatadd){
        $driveD=Join-Path $install 'drived'
        New-Item -ItemType Directory $driveD|Out-Null
        [IO.File]::WriteAllText("$drive/MARKER.TXT",'C',[Text.Encoding]::ASCII)
        [IO.File]::WriteAllText("$driveD/MARKER.TXT",'D',[Text.Encoding]::ASCII)
        [IO.File]::AppendAllText("$stage/ntvdm64.ini","D=$driveD`r`n",[Text.Encoding]::ASCII)
        Copy-Item "$repo/assets/release/FATADD.DLL" "$stage/SYSTEM32/FATADD.DLL"
        Copy-Item "$repo/assets/release/FATADD.SYS" "$drive/FATADD.SYS"
        [IO.File]::AppendAllText("$install/PATCH/CONFIG.NT","`r`ndevice=C:\FATADD.SYS`r`n",[Text.Encoding]::ASCII)
        [IO.File]::WriteAllText("$out/fatadd.ini","[Storage]`r`nDirectory=$out`r`n[Volumes]`r`nC=$drive`r`nD=$driveD`r`n",[Text.Encoding]::Unicode)
        $env:NTVDM_FAT_CONFIG="$out/fatadd.ini";$env:NTVDM_FAT_LOG="$out/fatadd.log"
        Copy-Item "$stage/ntvdm64.ini" "$out/ntvdm64.ini"
    }
    Copy-Item "$install/SYSTEM.INI" "$out/SYSTEM.INI"
    Copy-Item "$install/PATCH/WIN.PIF" "$out/WIN.PIF"
    $arguments=@('-NoProfile','-File',"$repo/test/integration/win31_runtime_matrix_test.ps1",'-Windows95','-Win95ExitBoundary','-PreparedProfile','-PackageRoot',$stage,'-InstallRoot',$install,'-Observer',$observer,'-OutputRoot',"$out/matrix",'-Cases','386-dosonly0','-TimeoutMs','90000')
    if(!$NoMapping){
        $image=if($Fatadd){"$repo/build/private-drives/setup-addon/MULTIPM.EXE"}else{"$repo/build/private-drives/W31MAP.EXE"}
        $arguments+=@('-WindowsProbeImage',$image)
    }
    $process=Start-Process pwsh -ArgumentList $arguments -WindowStyle Hidden -PassThru -RedirectStandardOutput "$out/matrix.log" -RedirectStandardError "$out/matrix.err"
    @{pid=$process.Id;start=$process.StartTime;arguments=$arguments;deadline=(Get-Date).AddSeconds(240)}|ConvertTo-Json -Depth 3|Set-Content "$out/run.json"
    if(!$process.WaitForExit(240000)){throw 'Owned Win95 matrix deadline'}
    $process.WaitForExit()
    $matrix=Get-Content "$out/matrix/matrix-results.json" -Raw|ConvertFrom-Json
    $result=if($Fatadd){"$drive/MULTIPM.TXT"}else{"$drive/W31MAP.TXT"}
    $guestFile=Test-Path $result
    if($guestFile){Copy-Item $result "$out/guest-result.txt"}
    $mapped=if($NoMapping){!$guestFile}elseif($Fatadd){$guestFile}else{$guestFile -and [IO.File]::ReadAllText($result) -ceq "WIN31-MAP-OK`r`n"}
    if($process.ExitCode -ne 0 -or !$matrix.probeStarted -or !$matrix.progmanAndMode -or !$matrix.exitAccepted){
        throw "Win95 startup/lifecycle failed before disk assertions; inspect $out/matrix/matrix-results.json"
    }
    if($Fatadd){foreach($letter in 'C','D'){
        $boot=[IO.File]::ReadAllBytes("$out/$letter.boot")
        # This probe reads the generated MBR and updates the VBR OEM byte.
        if($boot.Length -ne 1024 -or $boot[515] -ne [byte]([int][char]$letter+30)){throw 'FATADD protected-mode VBR mismatch'}
    }}
    $passed=$process.ExitCode -eq 0 -and $matrix.probeStarted -and $matrix.progmanAndMode -and $matrix.exitAccepted -and $mapped
    @{passed=$passed;noMapping=[bool]$NoMapping;guestFile=$guestFile;normalExit=$matrix.normalExit;knownExitOne=$matrix.knownExitOne;matrixExit=$process.ExitCode}|ConvertTo-Json|Set-Content "$out/result.json"
    if(!$passed){throw "Win95 mapping assertions failed: $out"}
    Write-Output "PASS Win95 mapping assertions (exit classification recorded): $out"
} catch {
    $_|Out-String|Set-Content "$out/failure.txt"
    throw
} finally {
    $env:NTVDM_FAT_CONFIG=$oldFatConfig;$env:NTVDM_FAT_LOG=$oldFatLog
    if($process){if(!$process.HasExited){$process.Kill($true);$process.WaitForExit(5000)|Out-Null};$process.Dispose()}
    foreach($inputFile in Get-ChildItem "$out/matrix" -Filter '*.inputs.json' -ErrorAction SilentlyContinue){
        $physical=(Get-Content $inputFile.FullName -Raw|ConvertFrom-Json).stage
        if($physical -and (Test-Path $physical)){$scope=New-IsolatedPackageScope $physical;Stop-IsolatedPackageScope $scope;Remove-PhysicalRuntimeStage $physical}
    }
    if($copy){
        try {
            foreach($row in $copy.Original){if((Get-FileHash ($copy.Source+$row.path)).Hash -ne $row.sha256){throw "Original installation changed: $($row.path)"}}
            'PASS original installation hashes unchanged'|Set-Content "$out/source-unchanged.txt"
        } finally {Remove-OwnedGuestProbeCopy $copy.Destination $copy.Task $copy.Source}
    }
    $out|Set-Content "$repo/build/private-drives/latest-win95-run.txt"
}
