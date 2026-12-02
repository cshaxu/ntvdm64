[CmdletBinding()]
param(
    [string]$BuildRoot,
    [Parameter(Mandatory)][string]$Observer,
    [Parameter(Mandatory)][string]$LogPrefix,
    [Parameter(Mandatory)][string]$LogRoot,
    [switch]$ExpandedBackend,
    [string[]]$Only
)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
if(!$BuildRoot){$BuildRoot=Join-Path $repo 'build/.ninja'}
$BuildRoot=(Resolve-Path -LiteralPath $BuildRoot).Path
$Observer=(Resolve-Path -LiteralPath $Observer).Path
$LogRoot=[IO.Path]::GetFullPath($LogRoot)
$build=(Join-Path $repo 'build')+'\'
if(!$BuildRoot.StartsWith($build,[StringComparison]::OrdinalIgnoreCase) -or
   !$LogRoot.StartsWith($build,[StringComparison]::OrdinalIgnoreCase) -or
   (Test-Path -LiteralPath $LogRoot)){
    throw 'Use a repository build cache and fresh build-owned logs'
}
if($LogPrefix -notmatch '^[a-z0-9-]+$'){throw 'Invalid log prefix'}
$frontend='msvc-x64-release/frontend'
$launcher='msvc-x64-release/launcher'
$native='msvc-x64-release/worker'
$worker='msvc-x86-release/worker'
# These are native transport/component contracts, not DOS or RPC acceptance.
# Nonzero expected results witness the actual callback/forced-close branches.
$cases=@(
    @{Name='console-frontend-test';Family=$frontend;Witness='real Console stream'},
    @{Name='console-video-test';Family=$frontend;Witness='copied frame chunks'},
    @{Name='console-pointer-contract-test';Family=$frontend;Witness='mock host only'},
    @{Name='frontend-scope-lifetime-test';Family=$launcher;Witness='final join complete'},
    @{Name='frontend-request-client-test';Family=$worker;
      Witness='PASS client-only RPC submission, authority stripping, real exit 37, I/O barrier and errors; no parent-resume entry'},
    @{Name='native-console-capture-test';Family=$worker;Witness='native Console presentation'},
    @{Name='console-channel-lifetime-test';Family=$frontend;Arg='--private-desktop-full';
      FilePattern='(?ms)^channel handles before=(\d+) after=\1\r?$.*^PASS private Console handoff fixture\r?$';Timeout=120000},
    @{Name='console-client-test';Family=$worker;Suffix='normal';Exit='00000049';Witness='original-shape close callback'},
    @{Name='console-client-test';Family=$worker;Suffix='broken';Arg='--broken-pipe';Witness='native error and idle frontend loss'},
    @{Name='console-client-test';Family=$worker;Suffix='close-hang';Arg='--close-hang';Exit='c000013a';Witness='original-shape close callback'}
)
if($ExpandedBackend){
    $cases+=@(
        @{Name='ntvwm-console-state';Family='fixtures-x64';Witness='NTVWM-STATE PASS'},
        @{Name='ntvwm-text-frame-test';Family=$worker;FilePattern='(?m)^NTVWM-TEXT-FRAME checks=[1-9]\d* failures=0\b'},
        @{Name='ntvwm-presentation-test';Family=$native;FilePattern='(?m)^NTVWM-PRESENTATION checks=[1-9]\d* failures=0\b'},
        @{Name='frontend-text-handoff-test';Family=$frontend;FilePattern='(?m)^FRONTEND-TEXT-HANDOFF checks=[1-9]\d* failures=0\b'}
    )
}
if($Only){
    foreach($name in $Only){
        if($name -notin $cases.Name){throw "Unknown contract: $name"}
    }
    $cases=@($cases | Where-Object {$_.Name -in $Only})
}
New-Item -ItemType Directory -Path $LogRoot|Out-Null
Assert-TestEnvironment $Observer @('private-desktop') "$LogRoot/environment.txt"
$images=@($cases|ForEach-Object {Join-Path $BuildRoot ($_.Family+'/'+$_.Name+'.exe')}|Select-Object -Unique)
Get-FileHash -LiteralPath (@($Observer)+$images)|Select-Object Path,Hash|ConvertTo-Json|Set-Content "$LogRoot/inputs.json"
$previous=$env:MVDM_OBSERVER_PRIVATE_DESKTOP
$failures=[Collections.Generic.List[string]]::new()
try {
    $env:MVDM_OBSERVER_PRIVATE_DESKTOP='1'
    foreach($case in $cases){
        $name=$case.Name
        if($case.Suffix){$name+='-'+$case.Suffix}
        $report=Join-Path $LogRoot ($LogPrefix+'-'+$name+'.txt')
        try {
            $image=Join-Path $BuildRoot ($case.Family+'/'+$case.Name+'.exe')
            $output="$report.checks.txt"
            $timeout=if($case.Timeout){$case.Timeout}else{30000}
            $arguments=@($image,(Split-Path -LiteralPath $image),$report,
                '--observation-timeout-ms',$timeout)
            if($case.Arg){$arguments+=$case.Arg}
            if($case.FilePattern){$arguments+=$output}
            & $Observer @arguments
            if($LASTEXITCODE){throw ('Observer failed: '+$name)}
            $expected=if($case.Exit){$case.Exit}else{'00000000'}
            $result=Get-Content -LiteralPath $report
            if($result -notcontains 'result=exited' -or $result -notcontains ('exit=0x'+$expected)){
                throw ('Unexpected result: '+$name)
            }
            if($case.FilePattern){
                if((Get-Content -LiteralPath $output -Raw) -notmatch $case.FilePattern){
                    throw ('Missing capability witness: '+$name)
                }
            }else{
                $screen=Get-Content -LiteralPath ($report+'.console.txt') -Raw
                # The observer records screen rows, so a word may wrap mid-token.
                $cells=($screen -replace '(?m)^\[\d+\] ','') -replace '\s',''
                if($screen -notmatch 'PASS' -or !$cells.Contains(($case.Witness -replace '\s',''))){
                    throw ('Missing capability witness: '+$name)
                }
            }
            Write-Output ('PASS '+$name+' expected exit '+$expected)
        } catch {
            $failures.Add($name+': '+$_.Exception.Message)
            Write-Warning ('FAIL '+$name+': '+$_.Exception.Message)
        }
    }
    if($failures.Count){throw ('Frontend contract failures: '+($failures -join '; '))}
} finally {$env:MVDM_OBSERVER_PRIVATE_DESKTOP=$previous}
