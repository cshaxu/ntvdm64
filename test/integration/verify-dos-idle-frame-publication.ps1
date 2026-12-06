param(
    [Parameter(Mandatory=$true)][string]$RuntimeRoot,
    [Parameter(Mandatory=$true)][string]$Observer,
    [Parameter(Mandatory=$true)][string]$DiagnosticWorker,
    [Parameter(Mandatory=$true)][string]$ReportRoot,
    [ValidateSet('Console','Window')][string]$Display='Console'
)
$ErrorActionPreference='Stop'
$source=(Resolve-Path -LiteralPath $RuntimeRoot).Path
$observerPath=(Resolve-Path -LiteralPath $Observer).Path
$worker=(Resolve-Path -LiteralPath $DiagnosticWorker).Path
$reports=[IO.Path]::GetFullPath($ReportRoot)
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$build=$repo+'\build\'
if(!$reports.StartsWith($build,[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $reports)){
    throw 'Require a fresh repository-build evidence directory'
}
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
$guestNode=(Get-Command node -CommandType Application -ErrorAction Stop).Source
$guestArchive="$PSScriptRoot/../observation/guest-archive.mjs"
. "$PSScriptRoot/../observation/console_wire_diagnostic.ps1"
$banner=& $guestNode $guestArchive banner (Join-Path $source 'system32/COMMAND.COM') 1
if($LASTEXITCODE){throw 'COMMAND identity verification failed'}
$protocol=Get-Content -LiteralPath (Join-Path $repo 'src/compat/include/console_io.h') -Raw
$version=[regex]::Match($protocol,'(?m)^#define CONSOLE_IO_VERSION (\d+)u\s*$')
if(!$version.Success){throw 'Missing Console I/O wire version'}
$wireVersion='{0:x8}' -f [uint32]$version.Groups[1].Value
$null=New-Item -ItemType Directory $reports
Assert-TestEnvironment $observerPath @('private-desktop') (Join-Path $reports 'environment.txt')
$diagnostic=New-ConsoleWireDiagnosticPackage $source $worker $observerPath $reports
$runtime=$null;$scope=$null
try {
    $runtime=New-PhysicalRuntimeStage $diagnostic -FreshPackageIdentity
    $scope=New-IsolatedPackageScope $runtime
    Save-IsolatedPackageManifest $runtime (Join-Path $reports 'staged-manifest.json')
    $binary=Get-PackageBinaryRoot $runtime
    foreach($case in @('command','edit')) {
        $prefix=Join-Path $reports $case
        if(Test-Path ($prefix+'.txt')){throw 'Fresh reports required'}
        $start=[Diagnostics.ProcessStartInfo]::new($observerPath)
        $start.UseShellExecute=$false;$start.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden
        $start.Environment['MVDM_OBSERVER_PRIVATE_DESKTOP']='1'
        $start.Environment['MVDM_TEST_CONSOLE_WIRE_PATH']=$prefix
        $start.Environment.Remove('MVDM_OBSERVER_WINDOW_INPUT') | Out-Null
        if($Display -eq 'Window'){$start.Environment['MVDM_OBSERVER_WINDOW_INPUT']='1'}
        $start.Environment['MVDM_OBSERVER_OWN_JOB']='1'
        $start.Environment['PATH']=$binary+';'+(Join-Path $env:SystemRoot 'System32')
        $arguments=@((Join-Path $binary 'run16.exe'),$runtime,($prefix+'.txt'),'command',
            '--observation-timeout-ms','12000')
        if($case -eq 'edit'){$arguments+=@('--observe-console-input-text',"edit`r")}
        elseif($Display -eq 'Window'){$arguments+=@('--observe-console-input-text',"ver`r")}
        foreach($argument in $arguments){$start.ArgumentList.Add($argument)}
        $elapsed=[Diagnostics.Stopwatch]::StartNew()
        $process=[Diagnostics.Process]::Start($start)
        try {
            if(!$process.WaitForExit(25000)){throw "Observer timeout PID=$($process.Id)"}
            $elapsed.Stop()
            $report=Get-Content ($prefix+'.txt') -Raw
            if($process.ExitCode -or $report -notmatch '(?m)^result=timeout\r?$' -or
                $report -notmatch '(?m)^exit=0x53504354\r?$'){throw 'Guest did not stay running through the owned idle timeout'}
            $requests=@(Get-ChildItem ($prefix+'-*.log') | ForEach-Object {
                $workerPid=[regex]::Match($_.Name,'-(\d+)\.log$').Groups[1].Value
                foreach($line in Get-Content $_.FullName) {
                    if($line -match "^(\d+) .* begin .* write requested=\d+ .* error=0 words=$wireVersion,([0-9a-f]{8}),([0-9a-f]{8}),([0-9a-f]{8}),([0-9a-f]{8}),([0-9a-f]{8}),([0-9a-f]{8}),([0-9a-f]{8})") {
                        [pscustomobject]@{Time=[uint64]$matches[1];Pid=$workerPid;
                            Generation=[Convert]::ToUInt32($matches[2],16);Sequence=[Convert]::ToUInt32($matches[3],16);
                            Operation=[Convert]::ToUInt32($matches[4],16);X=[Convert]::ToUInt32($matches[6],16);Y=[Convert]::ToUInt32($matches[7],16)}
                    }
                }
            })
            if(!$requests.Count){throw 'No authenticated worker protocol requests observed'}
            # VIDEO_BEGIN precedes the first explicitly skipped wire value.
            $names=[regex]::Matches(($protocol -split 'enum console_io_operation')[1].Split('}')[0],'CONSOLE_IO_[A-Z_]+')
            $video=1
            while($names[$video-1].Value -ne 'CONSOLE_IO_VIDEO_BEGIN'){$video++}
            $first=($requests|Measure-Object Time -Minimum).Minimum
            $late=@($requests|Where-Object {$_.Time -ge $first+4000 -and $_.Time -le $first+9000})
            $frames=@($requests|Where-Object {$_.Operation -eq $video -and $_.X -eq 1}|Sort-Object Time,Sequence)
            $initialFrames=$frames.Count
            $screen=Get-Content ($prefix+'.txt.console.txt') -Raw
            # A healthy idle video worker may emit no queries either. Prove the
            # bounded live observation and real output, not artificial traffic.
            if($elapsed.ElapsedMilliseconds -lt 11000 -or ($Display -eq 'Console' -and $case -eq 'command' -and !$screen.Contains($banner)) -or
                ($Display -eq 'Console' -and $case -eq 'edit' -and $screen -notmatch 'Welcome to the MS-DOS Editor') -or
                ($Display -eq 'Window' -and !$initialFrames)){throw 'Missing actual guest output or continuing guest observation'}
            if($Display -eq 'Window'){
                $caf=Get-Content ($prefix+'.txt.caf.txt') -Raw
                if($caf -notmatch '(?m)^caf-visible-window=1\b' -or $caf -notmatch '(?m)^result=pass stage=verify-owner error=0\r?$'){
                    throw 'Window was not actually observed'
                }
            }
            $previous=@{};$changed=0;$redundant=0
            foreach($frame in $frames){
                $key="$($frame.Pid):$($frame.Generation)"
                $path="$prefix-$($frame.Pid)-$($frame.Generation)-$($frame.Sequence).frame"
                $bytes=[IO.File]::ReadAllBytes($path)
                # Copied description: five uint32 fields, 256 palette values,
                # kind. Followed by the actual acknowledged text payload.
                $headerBytes=262*4
                if($bytes.Length -lt $headerBytes+36 -or $bytes.Length -ne $headerBytes+[BitConverter]::ToUInt32($bytes,16)){
                    throw 'Truncated real frame snapshot'
                }
                $exact=[Convert]::ToBase64String($bytes)
                $isLate=$frame.Time -ge $first+4000 -and $frame.Time -le $first+9000
                if($previous.ContainsKey($key)){
                    $prior=$previous[$key]
                    $mutations=@($requests|Where-Object {
                        $_.Pid -eq $frame.Pid -and $_.Generation -eq $frame.Generation -and
                        $_.Sequence -gt $prior.Sequence -and $_.Sequence -lt $frame.Sequence -and
                        (($_.Operation -eq 3 -and ($_.X -ne $prior.X -or $_.Y -ne $prior.Y)) -or
                         $_.Operation -in @(1,4,5,6,7,8,14,15,16,17,46) -or
                         ($_.Operation -eq $video -and $_.X -ne 1))
                    })
                    if($isLate -and $exact -eq $prior.Exact -and !$mutations.Count){$redundant++}
                    if($isLate -and $exact -ne $prior.Exact){$changed++}
                }
                $previous[$key]=@{Exact=$exact;Sequence=$frame.Sequence;
                    X=[BitConverter]::ToInt32($bytes,$headerBytes+8);Y=[BitConverter]::ToInt32($bytes,$headerBytes+12)}
            }
            if($redundant){throw "Idle $case still publishes $redundant identical frames without a modifying operation"}
            "$case idle-redundant-frame-publications=0 interval-ms=5000 total-publications=$initialFrames changed-idle-publications=$changed other-requests=$($late.Count)" |
                Set-Content ($prefix+'-assertions.txt')
            "PASS $case real guest idle publication"
        }finally{
            if(!$process.HasExited){$process.Kill();$null=$process.WaitForExit(5000)}
            $process.Dispose()
        }
        Stop-IsolatedPackageScope $scope
    }
}finally{
    if($scope){Stop-IsolatedPackageScope $scope}
    if($runtime){Remove-PhysicalRuntimeStage $runtime}
}
