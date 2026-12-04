[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidateSet('31','95')][string]$Version,
    [Parameter(Mandatory)][ValidateSet('wav','midi')][string]$Kind,
    [Parameter(Mandatory)][string]$PackageRoot,
    [Parameter(Mandatory)][string]$InstallSource,
    [Parameter(Mandatory)][string]$Observer,
    [Parameter(Mandatory)][string]$OutputRoot,
    [string]$ProbeInstallRoot,
    [string]$SurfaceObserver,
    [ValidateRange(-1,31)][int]$MidiPort=-1
)
$ErrorActionPreference='Stop'
if($Kind -ne 'midi' -and $MidiPort -ne -1){throw 'Explicit MIDI port requires MIDI playback'}
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
if($SurfaceObserver){$SurfaceObserver=(Resolve-Path -LiteralPath $SurfaceObserver).Path}
$output=[IO.Path]::GetFullPath($OutputRoot)
if(!$output.StartsWith("$repo\build\",[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $output)){throw 'Fresh repository build output required'}
New-Item -ItemType Directory $output|Out-Null
$copy=$null;$audioJob=$null
try {
    . "$repo/test/observation/isolated_package_cleanup.ps1"
    $requirements=@('private-desktop','wave-output')
    if($Kind -eq 'midi'){$requirements+='midi-output'}
    Assert-TestEnvironment $Observer $requirements "$output/environment.txt"
    & "$repo/tools/build-fixtures.cmd" x64 audio-output-observer *> "$output/audio-build.txt"
    if($LASTEXITCODE){throw 'Audio endpoint observer build failed'}
    if(!$ProbeInstallRoot){$ProbeInstallRoot=Get-FreshGuestProbePath $InstallSource -MatchSourceLength:($Version -eq '95')}
    $copy=& "$PSScriptRoot/ntvdm64-386/New-Win${Version}ProbeCopy.ps1" -DriverImage "$repo/assets/release/ntvdm64.386" -InstanceDriver "$repo/assets/release/insignia.386" -InstallSource $InstallSource -InstallRoot $ProbeInstallRoot -OutputRoot "$output/copy"
    $dest=$copy.Destination
    if($MidiPort -ge 0){[IO.File]::WriteAllText("$dest/MIDIPORT.CMD","set probe port $MidiPort",[Text.Encoding]::ASCII)}
    @{midiPort=$MidiPort;defaultMapper=($MidiPort -eq -1)}|ConvertTo-Json|Set-Content "$output/routing.json"
    $modeOptions=if($Version -eq '31'){@('2')}else{@()}
    & "$repo/tools/test/select-guest-launch.cmd" $dest $copy.Task $Version 0 0 install @modeOptions *> "$output/select.txt"
    if($LASTEXITCODE){throw 'Guest launch profile selection failed'}
    & "$repo/tools/build-fixtures.cmd" x86 win31-profile $dest *> "$output/profile-build.txt"
    if($LASTEXITCODE){throw 'MCI guest witnesses did not build'}
    $line=Select-String -LiteralPath "$output/profile-build.txt" -Pattern '^NTVDM_PROFILE_BIN=(.+)$'
    if(!$line){throw 'Missing guest fixture output directory'}
    $cache=$line.Matches[0].Groups[1].Value
    $image=Join-Path $cache ($Kind.ToUpperInvariant()+'.EXE')
    if($Kind -eq 'midi'){Copy-Item "$cache/MIDIOK.EXE" "$dest/MIDIOK.EXE"}
    $media=if($Kind -eq 'wav'){"$PSScriptRoot/win95-sound/TADA.WAV"}else{"$cache/AUDIO.MID"}
    Copy-Item $media "$dest/AUDIO.$(if($Kind -eq 'wav'){'WAV'}else{'MID'})"
    $endpoint="$repo/build/.ninja/fixtures-x64/audio-output-observer.exe"
    [ordered]@{version=$Version;kind=$Kind;probe=(Get-FileHash $image).Hash;media=(Get-FileHash $media).Hash;endpoint=(Get-FileHash $endpoint).Hash;startupSource=(Get-FileHash "$repo/test/observation/win31_startup_contract.asm").Hash;audioSource=(Get-FileHash "$repo/test/observation/win31_audio.inc").Hash;runner=(Get-FileHash $PSCommandPath).Hash}|ConvertTo-Json|Set-Content "$output/inputs.json"
    if($Kind -eq 'midi'){
        [ordered]@{image=(Get-FileHash "$dest/MIDIOK.EXE").Hash;source=(Get-FileHash "$repo/test/observation/win31_midi_warning.inc").Hash;mediaSource=(Get-FileHash "$repo/test/observation/midi_tones.asm").Hash;scope='Only acknowledge the exact enabled MIDI Sequencer warning; do not alter mapper settings'}|ConvertTo-Json|Set-Content "$output/midi-inputs.json"
    }
    $audioJob=Start-Job -ArgumentList "$dest/SNDACT.BIN","$dest/SNDRDY.BIN",$endpoint,$output,"$dest/MCI.BIN" -ScriptBlock {
        param($marker,$ready,$exe,$log,$mci)
        $ErrorActionPreference='Stop';$p=$null
        try {
            $deadline=[DateTime]::UtcNow.AddSeconds(180)
            while(!(Test-Path -LiteralPath $marker)){
                if([DateTime]::UtcNow -gt $deadline){throw 'Guest MCI start marker timed out'}
                Start-Sleep -Milliseconds 50
            }
            $p=Start-Process $exe -ArgumentList ('"'+$ready+'"') -WindowStyle Hidden -PassThru -RedirectStandardOutput "$log/audio-output.txt" -RedirectStandardError "$log/audio-output.err"
            @{pid=$p.Id;path=$exe;ready=$ready;start=$p.StartTime}|ConvertTo-Json|Set-Content "$log/audio-process.json"
            $clock=[Diagnostics.Stopwatch]::StartNew();$seen=0;$times=@()
            do {
                if(Test-Path -LiteralPath $mci){
                    $stream=[IO.File]::Open($mci,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::ReadWrite)
                    try{$complete=[int][Math]::Floor($stream.Length/20)}finally{$stream.Dispose()}
                    if($complete -gt $seen){$times+=@{records=$complete;hostElapsedMs=$clock.ElapsedMilliseconds};$seen=$complete}
                }
                if($clock.ElapsedMilliseconds -ge 70000){throw 'Owned endpoint observer deadline'}
            }while(!$p.WaitForExit(20))
            $times|ConvertTo-Json|Set-Content "$log/host-mci-timing.json"
            $p.WaitForExit()
            if($p.ExitCode){throw 'Expected rendered 500Hz/1000Hz sequence was not observed'}
            'pass'
        } finally {if($p){if(!$p.HasExited){$p.Kill();$p.WaitForExit()};$p.Dispose()}}
    }
    & "$PSScriptRoot/win31_runtime_matrix_test.ps1" -PreparedProfile -Windows95:($Version -eq '95') -Win95ExitBoundary:($Version -eq '95') -PackageRoot $PackageRoot -InstallRoot $dest -Observer $Observer -OutputRoot "$output/runtime" -Cases '386-dosonly0' -WindowsProbeImage $image -TimeoutMs 150000 -SurfaceObserver $SurfaceObserver
    $bytes=[IO.File]::ReadAllBytes("$dest/MCI.BIN")
    [IO.File]::WriteAllBytes("$output/MCI.BIN",$bytes)
    $phases=if($MidiPort -ge 0){@(1,6,2,3,4)}else{@(1,2,3,4)}
    $count=2*$phases.Count
    if($bytes.Length -ne 20*$count){throw "Expected $count complete MCI records"}
    $operations=@()
    for($i=0;$i -lt $count;$i++){
        $at=$i*20
        if([Text.Encoding]::ASCII.GetString($bytes,$at,4) -cne 'MCI2' -or [BitConverter]::ToUInt16($bytes,$at+4) -ne ([int][Math]::Floor($i/$phases.Count)+1) -or [BitConverter]::ToUInt16($bytes,$at+6) -ne $phases[$i%$phases.Count] -or [BitConverter]::ToUInt32($bytes,$at+8) -ne 0){throw "MCI operation $i failed or out of order"}
        $begin=[BitConverter]::ToUInt32($bytes,$at+12);$end=[BitConverter]::ToUInt32($bytes,$at+16)
        $operations+=@{round=[int][Math]::Floor($i/$phases.Count)+1;phase=$phases[$i%$phases.Count];guestElapsedMs=([long]$end-$begin+4294967296)%4294967296}
    }
    $operations|ConvertTo-Json|Set-Content "$output/operations.json"
    if(!(Wait-Job $audioJob -Timeout 75)){throw 'Audio witness did not finish'}
    $audio=Receive-Job $audioJob -ErrorAction Stop
    if($audioJob.State -ne 'Completed' -or $audio -notcontains 'pass'){throw 'Audio endpoint witness failed'}
    $runtime=Get-Content "$output/runtime/matrix-results.json" -Raw|ConvertFrom-Json
    if(!$runtime.passed -or !$runtime.probeStarted -or !$runtime.progmanAndMode){throw 'Missing actual guest Windows startup/exit evidence'}
    [ordered]@{result='pass';version=$Version;kind=$Kind;mciOperations=$count;midiPort=$MidiPort;reopenRounds=2;endpoint='500Hz then1000Hz';probeSha256=(Get-FileHash $image).Hash;mediaSha256=(Get-FileHash $media).Hash;normalExit=$runtime.normalExit;knownExitOne=$runtime.knownExitOne;scope='actual installed guest MCI and render endpoint; not physical speakers or process-exclusive audio capture'}|ConvertTo-Json|Set-Content "$output/result.json"
} finally {
    if($audioJob){Stop-Job $audioJob -ErrorAction SilentlyContinue;Remove-Job $audioJob -Force -ErrorAction SilentlyContinue}
    if($copy){
        if(Test-Path "$($copy.Destination)/MIDIDEV.BIN"){Copy-Item "$($copy.Destination)/MIDIDEV.BIN" "$output/MIDIDEV.BIN" -Force}
        if(Test-Path "$($copy.Destination)/MIDIACK.BIN"){Copy-Item "$($copy.Destination)/MIDIACK.BIN" "$output/MIDIACK.BIN" -Force}
        if(Test-Path "$($copy.Destination)/MCI.BIN"){Copy-Item "$($copy.Destination)/MCI.BIN" "$output/MCI.BIN" -Force}
        . "$repo/test/observation/isolated_package_cleanup.ps1"
        Remove-OwnedGuestProbeCopy $copy.Destination $copy.Task $copy.Source
    }
}
