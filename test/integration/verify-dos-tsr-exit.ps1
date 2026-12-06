[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$PackageRoot,
    [Parameter(Mandatory)][string]$Observer,
    [Parameter(Mandatory)][string]$EnvironmentProbe,
    [Parameter(Mandatory)][string]$LogRoot,
    [ValidateSet('KB16','NLSFUNC')][string]$Program='KB16',
    [string]$Node='node'
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
$guestNode=(Get-Command $Node -CommandType Application -ErrorAction Stop).Source
$guestArchive="$PSScriptRoot/../observation/guest-archive.mjs"
New-Item -ItemType Directory -Force $LogRoot|Out-Null
$logs=(Resolve-Path $LogRoot).Path
$report=Join-Path $logs 'tsr-direct.txt'
if(Test-Path $report){throw 'Use fresh evidence'}
$observerPath=(Resolve-Path $Observer).Path
$probePath=(Resolve-Path $EnvironmentProbe).Path
$stage=New-PhysicalRuntimeStage $PackageRoot
$scope=New-IsolatedPackageScope $stage
$child=$null
try {
    $programFile=if($Program -eq 'KB16'){'KB16.COM'}else{'NLSFUNC.EXE'}
    $dataFile=if($Program -eq 'KB16'){'KEYBOARD.SYS'}else{'COUNTRY.SYS'}
    $members=@{'WINNT/SYSTEM32/COMMAND.COM'='COMMAND.COM'}
    foreach($name in @($programFile,$dataFile)){$members['WINNT/SYSTEM32/'+$name]=$name}
    $memberArgs=@(foreach($member in $members.Keys){$member;$members[$member]})
    & $guestNode $guestArchive copy "$stage/system32" @memberArgs | Set-Content "$logs/guest-media.json"
    if($LASTEXITCODE){throw 'Guest archive preparation failed'}
    $entries=@(& $guestNode "$PSScriptRoot/../observation/logon-environment.mjs" $probePath "$logs/environment-process.json" | ConvertFrom-Json)
    if($LASTEXITCODE){throw 'Current-token environment query failed'}
    $info=[Diagnostics.ProcessStartInfo]::new($observerPath)
    $info.UseShellExecute=$false
    $info.CreateNoWindow=$true
    $info.Environment.Clear()
    foreach($entry in $entries){
        $split=$entry.IndexOf('=',1)
        $info.Environment[$entry.Substring(0,$split)]=$entry.Substring($split+1)
    }
    $info.Environment['MVDM_OBSERVER_PRIVATE_DESKTOP']='1'
    # Both original utilities terminate resident. COMMAND supplies the DOS
    # prompt; its explicit EXIT must complete the original Run16 waiter.
    $programArguments="$stage\system32\$dataFile"
    if($Program -eq 'KB16'){$programArguments='US,437,'+$programArguments}
    foreach($argument in @("$stage/system32/run16.exe",$stage,$report,'--wait',
        "$stage/system32/$programFile",$programArguments,
        '--observe-console-input-marker',($stage.ToUpperInvariant()+'>'),
        '--observe-console-input-escaped','exit\r','--observation-timeout-ms','20000')){
        $info.ArgumentList.Add($argument)
    }
    $child=[Diagnostics.Process]::Start($info)
    if(!$child.WaitForExit(30000)){throw "$Program observer exceeded its deadline"}
    $result=Get-Content $report -Raw
    $console=(Get-Content "$report.pre-input-console.txt.console.txt" -Raw)+
        (Get-Content "$report.console.txt" -Raw)
    if($result -notmatch '(?m)^result=exited\r?$' -or
       $result -notmatch '(?m)^exit=0x00000000\r?$' -or
       $console -match 'Invalid|Incorrect DOS|Unable|not been installed'){
        throw "Original $Program installation / COMMAND EXIT did not succeed"
    }
    Write-Output "PASS archive $Program TSR installation, COMMAND prompt and normal Run16 exit0"
} finally {
    if($child){
        if(!$child.HasExited){$child.Kill();$null=$child.WaitForExit(5000)}
        $child.Dispose()
    }
    Stop-IsolatedPackageScope $scope
    Remove-PhysicalRuntimeStage $stage
}
