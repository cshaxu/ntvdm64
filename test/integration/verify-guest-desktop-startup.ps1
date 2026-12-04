[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidateSet('win30-enhanced','win31-standard','win31-enhanced','win95')][string]$Case,
    [Parameter(Mandatory)][string]$PackageRoot,
    [Parameter(Mandatory)][string]$InstallSource,
    [Parameter(Mandatory)][string]$Observer,
    [Parameter(Mandatory)][string]$OutputRoot,
    [string]$ProbeInstallRoot,
    [switch]$DosFullscreenRoundtrip,
    [switch]$ExitReturnTrace,
    [switch]$ExitWaitTrace,
    [string]$SurfaceObserver,
    [switch]$NoExitSound
)
$ErrorActionPreference='Stop'
if($ExitReturnTrace -and !$DosFullscreenRoundtrip){throw 'ExitReturnTrace requires fullscreen roundtrip'}
if($ExitWaitTrace -and !$ExitReturnTrace){throw 'ExitWaitTrace requires ExitReturnTrace'}
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$is95=$Case -eq 'win95'
$version=if($is95){'95'}elseif($Case -eq 'win30-enhanced'){'30'}else{'31'}
$mode=if($Case -eq 'win31-standard'){'std'}else{'386'}
$copyVersion=if($is95){'95'}else{'31'} # Win3.x shares the INI/PIF and owned-copy format.
$prepare="$PSScriptRoot/ntvdm64-386/New-Win${copyVersion}ProbeCopy.ps1"
. "$repo/test/observation/isolated_package_cleanup.ps1"
if(!$ProbeInstallRoot){$ProbeInstallRoot=Get-FreshGuestProbePath $InstallSource -MatchSourceLength:$is95}
$copy=& $prepare -InstallSource $InstallSource -InstallRoot $ProbeInstallRoot -OutputRoot $OutputRoot -DriverImage "$repo/assets/release/ntvdm64.386" -InstanceDriver "$repo/assets/release/insignia.386"
try {
    if($NoExitSound) {
        $iniPath=Join-Path $copy.Destination 'WIN.INI'
        $raw=[IO.File]::ReadAllBytes($iniPath)
        $text=[Text.Encoding]::Latin1.GetString($raw)
        $section=[regex]::Match($text,'(?ims)^\[sounds\][^\r\n]*\r?\n(?<body>.*?)(?=^\[|\z)')
        if(!$section.Success){throw 'No Sounds section for diagnostic control'}
        $body=$section.Groups['body'].Value
        if([regex]::Matches($body,'(?im)^SystemExit=.*$').Count -ne 1){throw 'Expected exactly one SystemExit setting'}
        $changed=[regex]::Replace($body,'(?im)^SystemExit=[^\r\n]*','SystemExit=')
        $text=$text.Substring(0,$section.Groups['body'].Index)+$changed+$text.Substring($section.Groups['body'].Index+$body.Length)
        [IO.File]::WriteAllBytes("$OutputRoot/exit-sound-before.ini",$raw)
        [IO.File]::WriteAllBytes($iniPath,[Text.Encoding]::Latin1.GetBytes($text))
        Copy-Item $iniPath "$OutputRoot/exit-sound-after.ini"
    }
    $requirements=@('private-desktop')+@(Get-GuestAudioRequirements $InstallSource -Windows95:$is95)
    Assert-TestEnvironment $Observer $requirements "$OutputRoot/environment.txt"
    $options=if($is95){@()}elseif($mode -eq 'std'){@('1')}else{@('2')}
    & "$repo/tools/test/select-guest-launch.cmd" $copy.Destination $copy.Task $version 0 0 install @options *> "$OutputRoot/select.log"
    if($LASTEXITCODE){throw "Could not select the installed $Case profile"}
    $runtimeOptions=@{}
    if($SurfaceObserver){$runtimeOptions.SurfaceObserver=(Resolve-Path $SurfaceObserver).Path}
    if($DosFullscreenRoundtrip) {
        if($mode -ne '386'){throw 'DOS fullscreen roundtrip requires enhanced mode'}
        & "$repo/tools/build-fixtures.cmd" x86 win31-profile $copy.Destination *> "$OutputRoot/profile-build.log"
        if($LASTEXITCODE){throw 'Fullscreen witnesses did not build'}
        $line=Select-String -LiteralPath "$OutputRoot/profile-build.log" -Pattern '^NTVDM_PROFILE_BIN=(.+)$'
        if(!$line){throw 'Missing fullscreen witness directory'}
        $cache=$line.Matches[0].Groups[1].Value
        & "$repo/tools/test/prepare-test-inputs.cmd" -GuestPatch $copy.Destination $copy.Task "$PackageRoot/system32/COMMAND.COM" COMMAND.COM
        if($LASTEXITCODE){throw 'Cannot stage unchanged guest COMMAND'}
        & "$repo/tools/test/prepare-test-inputs.cmd" -GuestRoot $copy.Destination $copy.Task "$cache/ROUNDKEY.COM" FULLKEY.COM
        if($LASTEXITCODE){throw 'Cannot stage fullscreen keyboard witness'}
        & "$repo/assets/release/PIF.EXE" create "$($copy.Destination)/DOSCHECK.PIF" --title 'DOS fullscreen roundtrip' --program "$($copy.Destination)\PATCH\COMMAND.COM" --directory $copy.Destination --arguments "/c $($copy.Destination)\FULLKEY.COM" --config '' --autoexec '' --close-on-exit --w386-flags 0x21002 --min-memory 128 --max-memory 640
        if($LASTEXITCODE){throw 'Cannot configure windowed DOS prompt'}
        $roundImage=if($version -eq '30'){'ROUND30.EXE'}else{'ROUND.EXE'}
        $selectedProbe=if($ExitWaitTrace){"$cache/ROUNDWAIT.EXE"}elseif($ExitReturnTrace){"$cache/ROUNDTRACE.EXE"}else{"$cache/$roundImage"}
        $runtimeOptions.WindowsProbeImage=$selectedProbe
        $runtimeOptions.FullscreenRoundtrip=$true
    }
    & "$PSScriptRoot/win31_runtime_matrix_test.ps1" -PreparedProfile -PackageRoot $PackageRoot -InstallRoot $copy.Destination -Observer $Observer -OutputRoot "$OutputRoot/runtime" -Cases "$mode-dosonly0" -Windows95:$is95 -Win95ExitBoundary:$is95 -TimeoutMs 150000 @runtimeOptions
    if($DosFullscreenRoundtrip) {
        $witness="$OutputRoot/runtime/$mode-dosonly0.observer.txt.roundtrip.txt"
        if(!(Test-Path $witness) -or (Get-Content $witness -Raw).Trim() -cne 'window-input=1 fullscreen-text=1 returned-window-input=1 second-fullscreen=1 same-window=1') {throw 'Missing actual DOS window/fullscreen roundtrip'}
        foreach($name in 'WINDOW.BIN','FULL.RUN','RETURN.REQ','RETURN.FOC','RETURN.KEY','EXEC.TXT') {
            $path=Join-Path "$($copy.Destination)/PATCH" $name
            if(!(Test-Path $path)){throw "Missing guest handshake: $name"}
            Copy-Item $path "$OutputRoot/$name"
        }
        $window=[IO.File]::ReadAllBytes("$OutputRoot/WINDOW.BIN")
        if($window.Length -ne 14 -or [BitConverter]::ToUInt16($window,4) -eq 0 -or
           [BitConverter]::ToInt16($window,10) -le [BitConverter]::ToInt16($window,6) -or
           [BitConverter]::ToInt16($window,12) -le [BitConverter]::ToInt16($window,8)) {throw 'Invalid guest window geometry'}
    }
} finally {
    if($ExitReturnTrace -and (Test-Path "$($copy.Destination)/PATCH/EXITRET.BIN")){
        Copy-Item "$($copy.Destination)/PATCH/EXITRET.BIN" "$OutputRoot/EXITRET.BIN"
    }
    if($DosFullscreenRoundtrip) {
        foreach($name in 'WINDOW.BIN','FULL.RUN','RETURN.REQ','RETURN.FOC','RETURN.KEY','EXEC.TXT') {
            $path=Join-Path "$($copy.Destination)/PATCH" $name
            if(Test-Path $path){Copy-Item $path "$OutputRoot/$name" -Force}
        }
    }
    . "$repo/test/observation/isolated_package_cleanup.ps1"
    Remove-OwnedGuestProbeCopy $copy.Destination $copy.Task $copy.Source
}
