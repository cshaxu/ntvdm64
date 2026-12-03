[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$RuntimeRoot,
    [Parameter(Mandatory)][string]$Observer,
    [Parameter(Mandatory)][string]$LogRoot,
    [ValidateSet('Console','Window')][string[]]$Modes=@('Console','Window'),
    [ValidateSet('nested-mem-typeahead','dos-native-typeahead')]
    [ValidateCount(1,2)][string[]]$Cases=@('nested-mem-typeahead','dos-native-typeahead')
)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$sourceRuntime=(Resolve-Path $RuntimeRoot).Path
$observerPath=(Resolve-Path $Observer).Path
if(@($Cases | Select-Object -Unique).Count -ne $Cases.Count){throw 'Duplicate typeahead cases'}
$log=[IO.Path]::GetFullPath($LogRoot)
if(!$log.StartsWith((Join-Path $repo 'build')+'\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $log)){
    throw 'Require a fresh build-root typeahead evidence directory'
}
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
$null=New-Item -ItemType Directory -Path $log
Assert-TestEnvironment $observerPath @('private-desktop') "$log/environment.txt"
$null=Get-IsolatedManifestIdentity $sourceRuntime
$verifier="$repo/tools/audit/Verify-CommandExitStatus.ps1"
Get-FileHash -LiteralPath $PSCommandPath,$observerPath,$verifier,"$PSScriptRoot/../observation/typeahead_witness.ps1" |
    ConvertTo-Json | Set-Content "$log/inputs.json"
$variables=@('MVDM_OBSERVER_PRIVATE_DESKTOP','MVDM_OBSERVER_WINDOW_INPUT',
    'MVDM_OBSERVER_SHORT_HISTORY','MVDM_OBSERVER_MILESTONE_INPUT',
    'MVDM_OBSERVER_AFTER_FIRST_LINE_EVENT','MVDM_OBSERVER_WAIT_PROMPT_AFTER_FIRST_LINE')
$old=@{};foreach($name in $variables){$old[$name]=[Environment]::GetEnvironmentVariable($name)}
$timings=@()
try {
    # The native observer distinguishes an absent switch from an empty value.
    foreach($name in $variables){Remove-Item -LiteralPath "Env:$name" -ErrorAction SilentlyContinue}
    $env:MVDM_OBSERVER_PRIVATE_DESKTOP='1'
    $env:MVDM_OBSERVER_SHORT_HISTORY='blank'
    foreach($mode in $Modes){
        if($mode -eq 'Window'){$env:MVDM_OBSERVER_WINDOW_INPUT='1'}else{Remove-Item Env:MVDM_OBSERVER_WINDOW_INPUT -ErrorAction SilentlyContinue}
        $watch=[Diagnostics.Stopwatch]::StartNew();$passed=$false
        $runtime=$null;$scope=$null
        $prefix="$($mode.ToLowerInvariant())-typeahead"
        try {
            $runtime=New-PhysicalRuntimeStage $sourceRuntime -FreshPackageIdentity
            $scope=New-IsolatedPackageScope $runtime
            Save-IsolatedPackageManifest $runtime "$log/$prefix-manifest.json"
            & $verifier -Observer $observerPath -PackageRoot $runtime -ProcessPackageRoot $runtime -LogRoot $log `
                -LogPrefix $prefix -Cases $Cases -OrdinaryFrontend -ObservationTimeoutMs 60000 -XpGuestMedia
            $summary=@(Get-Content "$log/$prefix-summary.json" -Raw | ConvertFrom-Json)
            if($summary.Count -ne $Cases.Count -or @($summary | Where-Object {$_.Case -notin $Cases -or $_.Actual -ne $_.Expected}).Count){
                throw 'Missing or incorrect typeahead case verdict'
            }
            $passed=$true
        }finally{
            try{if($scope){Stop-IsolatedPackageScope $scope}}finally{
                if($runtime){Remove-PhysicalRuntimeStage $runtime}
                $timings+=[pscustomobject]@{Mode=$mode;Passed=$passed;ElapsedMs=$watch.ElapsedMilliseconds}
            }
        }
    }
}finally{
    foreach($name in $variables){
        if($null -eq $old[$name]){Remove-Item -LiteralPath "Env:$name" -ErrorAction SilentlyContinue}
        else{[Environment]::SetEnvironmentVariable($name,$old[$name])}
    }
    $timings | ConvertTo-Json | Set-Content "$log/timings.json"
}
