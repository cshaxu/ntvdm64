[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$PackageRoot,
    [Parameter(Mandatory)][string]$Observer,
    [Parameter(Mandatory)][string]$EnvironmentProbe,
    [Parameter(Mandatory)][string]$LogRoot
)
$ErrorActionPreference='Stop'
$runtimeNode=(Get-Command node -CommandType Application -ErrorAction Stop).Source
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
$guestNode=(Get-Command node -CommandType Application -ErrorAction Stop).Source
$guestArchive="$PSScriptRoot/../observation/guest-archive.mjs"
New-Item -ItemType Directory -Force $LogRoot|Out-Null
$logs=(Resolve-Path $LogRoot).Path
$report=Join-Path $logs 'qbasic.txt'
if(Test-Path $report){throw 'Use fresh evidence'}
$observerPath=(Resolve-Path $Observer).Path
$probePath=(Resolve-Path $EnvironmentProbe).Path
$stage=New-PhysicalRuntimeStage $PackageRoot
$scope=New-IsolatedPackageScope $stage
$child=$null
try {
    & $guestNode $guestArchive copy $stage 'WINNT/QBASIC.EXE' 'QBASIC.EXE' 'WINNT/QBASIC.HLP' 'QBASIC.HLP' | Set-Content "$logs/guest-media.json"
    if($LASTEXITCODE){throw 'Guest archive preparation failed'}
    # Authored BASIC input exercises the unchanged interpreter, not a rebuilt
    # or patched guest. All writable test files belong to this physical stage.
    [IO.File]::WriteAllText("$stage/QBTEST.IN", "XP-QBASIC-READ-WRITE`r`n",[Text.Encoding]::ASCII)
    $program=@(
        "OPEN `"$stage\QBTEST.IN`" FOR INPUT AS #1",
        'LINE INPUT #1, value$', 'CLOSE #1',
        "OPEN `"$stage\QBTEST.OUT`" FOR OUTPUT AS #1",
        'PRINT #1, value$ + "-OK"', 'CLOSE #1',
        'PRINT "XP-QBASIC-EXEC-OK"', 'SYSTEM'
    ) -join "`r`n"
    [IO.File]::WriteAllText("$stage/QBTEST.BAS",$program+"`r`n",[Text.Encoding]::ASCII)
    Copy-Item "$stage/QBTEST.BAS" "$logs/input.bas"
    $entries=@(& $runtimeNode "$PSScriptRoot/../observation/logon-environment.mjs" $probePath "$logs/environment-process.json" | ConvertFrom-Json)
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
    foreach($argument in @("$stage\system32\run16.exe",$stage,$report,'--wait',
        "$stage\QBASIC.EXE",'/RUN',"$stage\QBTEST.BAS",'--observation-timeout-ms','30000')){
        $info.ArgumentList.Add($argument)
    }
    $child=[Diagnostics.Process]::Start($info)
    if(!$child.WaitForExit(40000)){throw 'QBASIC observer exceeded its deadline'}
    $result=Get-Content $report -Raw
    $console=Get-Content "$report.console.txt" -Raw
    if($result -notmatch '(?m)^result=exited\r?$' -or
       $result -notmatch '(?m)^exit=0x00000000\r?$' -or
       $console -notmatch 'XP-QBASIC-EXEC-OK'){
        throw 'Original QBASIC execution or normal exit failed; inspect the console report'
    }
    $output=[IO.File]::ReadAllText("$stage/QBTEST.OUT")
    [IO.File]::WriteAllText("$logs/output.txt",$output,[Text.Encoding]::ASCII)
    if($output -cne "XP-QBASIC-READ-WRITE-OK`r`n"){throw 'QBASIC read/write contents differ'}
    Write-Output 'PASS archive QBASIC executes BASIC, reads and writes exact file contents, and exits0'
} finally {
    if($child){
        if(!$child.HasExited){$child.Kill();$null=$child.WaitForExit(5000)}
        $child.Dispose()
    }
    try {Stop-IsolatedPackageScope $scope} finally {Remove-PhysicalRuntimeStage $stage}
}
