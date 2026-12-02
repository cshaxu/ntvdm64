[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Observer,
    [Parameter(Mandatory)][string]$PackageRoot,
    [Parameter(Mandatory)][string]$LogPrefix,
    [ValidateSet('WIN32','WIN64')][string]$ExpectedKind='WIN32',
    [Parameter(Mandatory)][string]$LogRoot
)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$LogRoot=[IO.Path]::GetFullPath($LogRoot)
if(!$LogRoot.StartsWith((Join-Path $repo 'build')+'\',[StringComparison]::OrdinalIgnoreCase) -or
    (Test-Path -LiteralPath $LogRoot)){throw 'Require fresh build evidence'}
if($LogPrefix -notmatch '^[a-z0-9-]+$'){throw 'Invalid log prefix'}
$Observer=(Resolve-Path -LiteralPath $Observer).Path
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
$null=New-Item -ItemType Directory -Path $LogRoot
Assert-TestEnvironment $Observer @('private-desktop') (Join-Path $LogRoot 'environment.txt')
$runtime=$null;$scope=$null
$oldPrivate=$env:MVDM_OBSERVER_PRIVATE_DESKTOP
$oldWindow=$env:MVDM_OBSERVER_WINDOW_INPUT
$oldColumns=$env:MVDM_OBSERVER_BUFFER_COLUMNS
try {
    $runtime=New-PhysicalRuntimeStage $PackageRoot -FreshPackageIdentity
    $scope=New-IsolatedPackageScope $runtime
    $binary=Get-PackageBinaryRoot $runtime
    $scope.Paths+=Join-Path $binary 'ntmon.exe'
    Save-IsolatedPackageManifest $runtime (Join-Path $LogRoot 'stage-manifest.json')
    $image=[IO.File]::ReadAllBytes((Join-Path $binary 'ntmon.exe'))
    $pe=[BitConverter]::ToInt32($image,60)
    $expectedMachine=if($ExpectedKind -eq 'WIN64'){0x8664}else{0x14c}
    if([BitConverter]::ToUInt16($image,$pe+4) -ne $expectedMachine){throw 'Monitor kind expectation differs from actual target machine'}
    $env:MVDM_OBSERVER_PRIVATE_DESKTOP='1'
    # Match the original 120-column native-TUI acceptance buffer. Keep the
    # physical viewport/font unchanged, including narrow RDP scrollbars.
    $env:MVDM_OBSERVER_BUFFER_COLUMNS='120'
    foreach($mode in @('console','window')){
        $report=Join-Path $LogRoot "$LogPrefix-$mode.txt"
        if(Test-Path $report){throw 'Use fresh evidence'}
        if($mode -eq 'window'){$env:MVDM_OBSERVER_WINDOW_INPUT='1'}
        else{Remove-Item Env:MVDM_OBSERVER_WINDOW_INPUT -ErrorAction SilentlyContinue}
        try {
            & $Observer (Join-Path $binary 'run16.exe') $runtime $report `
                --observation-timeout-ms 15000 --observe-console-input-marker 'CONSOLE' `
                --observe-console-input-text ([string][char]27) (Join-Path $binary 'ntmon.exe')
            if($LASTEXITCODE){throw 'Observer failed'}
            $record=Get-Content $report -Raw
            if(!(Test-Path ($report+'.pre-input-console.txt.console.txt'))){
                throw "NTMon never reached the authoritative tree/input gate in $mode; see $report"
            }
            $screen=Get-Content ($report+'.pre-input-console.txt.console.txt') -Raw
            if($record -notmatch '(?m)^result=exited\r?$' -or
               $record -notmatch '(?m)^exit=0x00000000\r?$' -or
               $record -notmatch '(?m)^scripted-console-input=delivered\r?$' -or
               # This observer captures only the physical viewport, which may
               # clip the centered title on narrow RDP/private desktops. The
               # formal layout fixture checks all 80 title/footer cells.
               $screen -notmatch 'NTVDM Task' -or
               $screen -notmatch 'CONSOLE' -or $screen -notmatch $ExpectedKind -or
               $screen -match 'UNBOUND|MEMBERS='){
                throw "Actual NTMon tree/ESC/exit failed in $mode"
            }
            if($mode -eq 'window'){
                $caf=Get-Content ($report+'.caf.txt') -Raw
                $owner=[regex]::Match($caf,'(?m)^caf-visible-window=1 frontend=(\d+)\r?$').Groups[1].Value
                if(!$owner -or $caf -notmatch "(?m)^window-input-owner=$owner\r?$" -or
                   $caf -notmatch '(?m)^result=pass stage=verify-owner error=0\r?$'){
                    throw 'Missing actual Window/input routing witness'
                }
                $inputRecord=Get-Content ($report+'.window-input.txt') -Raw
                if($inputRecord -notmatch "(?m)^frontend=$owner input-delivered=1 " -or
                   $record -notmatch '(?m)^window-key-message-count=2 window-enter-count=0\r?$' -or
                   $record -notmatch '(?m)^window-key-failure=none error=0 message=257 key=27\r?$'){
                    throw 'Owned Window did not receive the ESC key pair'
                }
            }elseif($record -notmatch '(?m)^window-key-message-count=0 window-enter-count=0\r?$'){
                throw 'Console case unexpectedly used the Window input route'
            }
            Write-Output "PASS actual NTMon $mode title, ESC input and direct exit 0 through NTVWM"
        } finally {
            Stop-IsolatedPackageScope $scope
        }
    }
} finally {
    try{if($scope){Stop-IsolatedPackageScope $scope}}finally{
        $env:MVDM_OBSERVER_PRIVATE_DESKTOP=$oldPrivate
        $env:MVDM_OBSERVER_WINDOW_INPUT=$oldWindow
        $env:MVDM_OBSERVER_BUFFER_COLUMNS=$oldColumns
        if($runtime){Remove-PhysicalRuntimeStage $runtime}
    }
}
