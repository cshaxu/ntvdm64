[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$RuntimeRoot,
    [Parameter(Mandatory)][string]$Observer,
    [Parameter(Mandatory)][string]$LogRoot
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
$source=(Resolve-Path $RuntimeRoot).Path
$observerPath=(Resolve-Path $Observer).Path
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$log=[IO.Path]::GetFullPath($LogRoot)
if(!$log.StartsWith((Join-Path $repo 'build')+'\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $log)){
    throw 'Require fresh build-only input evidence'
}
$null=New-Item -ItemType Directory -Path $log
Assert-TestEnvironment $observerPath @('private-desktop') "$log/environment.txt"
Get-FileHash -LiteralPath $observerPath | Select-Object Path,Hash | ConvertTo-Json | Set-Content "$log/inputs.json"
$enabled=@('MVDM_OBSERVER_PRIVATE_DESKTOP','MVDM_OBSERVER_WINDOW_INPUT','MVDM_OBSERVER_MILESTONE_INPUT')
$variables=$enabled+@('MVDM_OBSERVER_SHORT_HISTORY','MVDM_OBSERVER_WINDOW_CAPS_DIAGNOSTIC')
$saved=@{};foreach($name in $variables){$saved[$name]=[Environment]::GetEnvironmentVariable($name)}
try{
    foreach($name in $enabled){[Environment]::SetEnvironmentVariable($name,'1')}
    # The short-history fixture seeds 'prior shell output' beyond the prompt.
    # Those stale cells make an otherwise correct echo fail this exact test.
    Remove-Item Env:MVDM_OBSERVER_SHORT_HISTORY -ErrorAction SilentlyContinue
    foreach($mode in 'caps-negative','normal'){
        if($mode -eq 'caps-negative'){$env:MVDM_OBSERVER_WINDOW_CAPS_DIAGNOSTIC='1'}
        else{Remove-Item Env:MVDM_OBSERVER_WINDOW_CAPS_DIAGNOSTIC -ErrorAction SilentlyContinue}
        $failure=$null
        $runtime=$null;$scope=$null
        try{
            $runtime=New-PhysicalRuntimeStage $source -FreshPackageIdentity
            $scope=New-IsolatedPackageScope $runtime
            Save-IsolatedPackageManifest $runtime "$log/$mode.manifest.json"
            try {
                & "$repo/tools/audit/Verify-CommandExitStatus.ps1" -Observer $observerPath `
                    -PackageRoot $runtime -LogRoot $log -LogPrefix $mode -Cases native-zero -OrdinaryFrontend
            }catch{
                $failure=$_.Exception.Message
                $failure|Set-Content "$log/$mode.failure.txt"
            }
        }finally{
            try{if($scope){Stop-IsolatedPackageScope $scope}}
            finally{if($runtime){Remove-PhysicalRuntimeStage $runtime}}
        }
        $report=Get-Content "$log/$mode-native-zero.txt" -Raw
        $screen=Get-Content "$log/$mode-native-zero.txt.console.txt" -Raw
        if($mode -eq 'caps-negative'){
            if($failure -notmatch '^Observation timed out for native-zero after \d+ ms \(scripted input: failed\)\.' -or
                $report -notmatch '(?m)^result=timeout\r?$' -or
                $report -notmatch '(?m)^scripted-console-input=failed\r?$' -or
                $report -notmatch '(?m)^milestone-input=1 milestone-waits=1 ' -or
                $report -notmatch '(?m)^window-key-message-count=6 window-enter-count=0\r?$' -or
                $screen -cnotmatch '(?m)^\[\d+\] [A-Za-z]:\\[^>\r\n]*>VER\s*$'){
                throw "Wrong strict pre-Enter Caps failure: $failure"
            }
            'PASS wrong Caps: actual VER, exact echo rejection and zero Enter events'
        }else{
            if($failure -or $report -notmatch '(?m)^window-key-message-count=\d+ window-enter-count=2\r?$' -or
                $report -notmatch '(?m)^scripted-console-input=delivered\r?$'){
                throw "Normal exact Window input failed: $failure"
            }
            'PASS exact Window input: ver and exit delivered, two Enter events and native exit 0'
        }
    }
}finally{
    foreach($name in $variables){
        if($null -eq $saved[$name]){Remove-Item "Env:$name" -ErrorAction SilentlyContinue}
        else{[Environment]::SetEnvironmentVariable($name,$saved[$name])}
    }
}
