[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$PackageRoot,
    [Parameter(Mandatory)][string]$Observer,
    [Parameter(Mandatory)][string]$EnvironmentProbe,
    [Parameter(Mandatory)][string]$LogRoot
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
. "$PSScriptRoot/../observation/guest_archive.ps1"
. "$PSScriptRoot/../observation/logon-environment.ps1"
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$logs=[IO.Path]::GetFullPath($LogRoot)
if(!$logs.StartsWith($repo+'\build\',[StringComparison]::OrdinalIgnoreCase) -or
    (Test-Path -LiteralPath $logs)){throw 'Require a fresh repository-build evidence directory'}
$null=New-Item -ItemType Directory -Path $logs
$observerPath=(Resolve-Path $Observer).Path
Assert-TestEnvironment $observerPath @('private-desktop') "$logs/environment.txt"
$entries=Read-TestLogonEnvironment (Resolve-Path $EnvironmentProbe).Path "$logs/environment-process.json"
foreach($case in @('share','ansi-absent','ansi-loaded')){
    $report=Join-Path $logs ($case+'.txt')
    if(Test-Path $report){throw 'Use fresh evidence'}
    $stage=New-PhysicalRuntimeStage $PackageRoot -FreshPackageIdentity
    $scope=$null
    $child=$null
    try {
        $scope=New-IsolatedPackageScope $stage
        Get-Content -LiteralPath "$stage/.ntvdm64-test-stage.json" -Raw |
            Set-Content -LiteralPath "$logs/$case-stage.json"
        Copy-VerifiedGuestArchiveMembers -Destination "$stage/system32" -Members @{
            'WINNT/SYSTEM32/SHARE.EXE'='SHARE.EXE'
            'WINNT/SYSTEM32/ANSI.SYS'='ANSI.SYS'
        }|ConvertTo-Json|Set-Content "$logs/$case-media.json"
        $target="$stage\system32\SHARE.EXE"
        $expectedExit='00000000'
        if($case -ne 'share'){
            # Authored 8086 COM probe, not a modified/rebuilt original guest:
            # INT2F AX=1A00 must return AL=FF (original ANSI install query).
            # Otherwise exit2. When installed, INT21 AH=40 writes the escape
            # payload to stdout, then INT21 AX=4C00 exits. Payload is at0120.
            $payload=[Text.Encoding]::ASCII.GetBytes([char]27+'[2J'+[char]27+'[4;7HANSI-ORIGINAL-OK')
            $code=[byte[]](0xB8,0,0x1A,0xCD,0x2F,0x3C,0xFF,0x74,5,
                0xB8,2,0x4C,0xCD,0x21,0xBB,1,0,
                0xB9,$payload.Length,0,0xBA,0x20,1,0xB4,0x40,0xCD,0x21,
                0xB8,0,0x4C,0xCD,0x21)
            $target="$stage\ANSITEST.COM"
            [IO.File]::WriteAllBytes($target,$code+$payload)
            Copy-Item $target "$logs/$case.com"
            if($case -eq 'ansi-loaded'){
                [IO.File]::AppendAllText("$stage/system32/CONFIG.NT",
                    "`r`ndevice=$stage\system32\ANSI.SYS`r`n",[Text.Encoding]::ASCII)
            }else{$expectedExit='00000002'}
            Copy-Item "$stage/system32/CONFIG.NT" "$logs/$case-config.nt"
        }
        $info=[Diagnostics.ProcessStartInfo]::new($observerPath)
        $info.UseShellExecute=$false
        $info.CreateNoWindow=$true
        $info.Environment.Clear()
        foreach($entry in $entries){
            $split=$entry.IndexOf('=',1)
            $info.Environment[$entry.Substring(0,$split)]=$entry.Substring($split+1)
        }
        $info.Environment['MVDM_OBSERVER_PRIVATE_DESKTOP']='1'
        foreach($argument in @("$stage\system32\run16.exe",$stage,$report,
            '--wait',$target,'--observation-timeout-ms','20000')){$info.ArgumentList.Add($argument)}
        $child=[Diagnostics.Process]::Start($info)
        if(!$child.WaitForExit(30000)){throw "$case observer exceeded its deadline"}
        $result=Get-Content $report -Raw
        if($result -notmatch '(?m)^result=exited\r?$' -or
           $result -notmatch ('(?m)^exit=0x'+$expectedExit+'\r?$')){
            throw "$case did not return the expected original result"
        }
        if($case -eq 'ansi-loaded'){
            $console=Get-Content "$report.console.txt" -Raw
            if($console -notmatch '(?m)^\[3\] {7}ANSI-ORIGINAL-OK\r?$'){
                throw 'ANSI clear/cursor-position sequence did not render at row4,column7'
            }
        }
        Write-Output "PASS $case exit=$expectedExit"
    } finally {
        if($child){
            if(!$child.HasExited){$child.Kill();$null=$child.WaitForExit(5000)}
            $child.Dispose()
        }
        try {if($scope){Stop-IsolatedPackageScope $scope}} finally {Remove-PhysicalRuntimeStage $stage}
    }
}
