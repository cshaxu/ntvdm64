param([Parameter(Mandatory)][string]$PackageRoot,
      [Parameter(Mandatory)][string]$Probe,
      [Parameter(Mandatory)][string]$Observer,
      [Parameter(Mandatory)][string]$RunRoot)
$ErrorActionPreference='Stop'
$PackageRoot=(Resolve-Path $PackageRoot).Path
$Probe=(Resolve-Path $Probe).Path;$Observer=(Resolve-Path $Observer).Path
$RunRoot=[IO.Path]::GetFullPath($RunRoot)
$build=(Resolve-Path "$PSScriptRoot/../../build").Path+'\'
if(!$RunRoot.StartsWith($build,[StringComparison]::OrdinalIgnoreCase) -or
   (Test-Path -LiteralPath $RunRoot)){throw 'Require fresh build evidence'}
$null=New-Item -ItemType Directory -Path $RunRoot
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
Assert-TestEnvironment $Observer @('private-desktop') (Join-Path $RunRoot 'environment.txt')
Get-FileHash -LiteralPath $Probe,$Observer | Select-Object Path,Hash | ConvertTo-Json | Set-Content "$RunRoot/inputs.json"
$runtime=$null;$scope=$null
try{
    $runtime=New-PhysicalRuntimeStage $PackageRoot -FreshPackageIdentity
    $scope=New-IsolatedPackageScope $runtime
    $binary=Get-PackageBinaryRoot $runtime
    Save-IsolatedPackageManifest $runtime (Join-Path $RunRoot 'stage-manifest.json')
    $tests=Join-Path $runtime 'tests'
    $nativeProbe=Join-Path $tests 'HROOT.EXE'
    if(Test-Path -LiteralPath $nativeProbe){throw 'Existing staged HROOT.EXE'}
    if(!(Test-Path -LiteralPath $tests)){$null=New-Item -ItemType Directory -Path $tests}
    Copy-Item -LiteralPath $Probe -Destination $nativeProbe
    $scope.Paths+=@($nativeProbe)
    foreach($case in @('direct','dos-native','nested-dos-native')){
        $tail=switch($case){
            'direct' {@($nativeProbe)}
            'dos-native' {@((Join-Path $binary 'COMMAND.COM'),'/c','HROOT.EXE')}
            'nested-dos-native' {@((Join-Path $binary 'COMMAND.COM'),'/c','COMMAND.COM','/c','HROOT.EXE')}
        }
        $report=Join-Path $RunRoot ($case+'.txt')
        $hostReport=Join-Path $RunRoot ($case+'.host.txt')
        $start=[Diagnostics.ProcessStartInfo]::new($Observer)
        $start.UseShellExecute=$false;$start.CreateNoWindow=$true
        $start.Environment['MVDM_OBSERVER_PRIVATE_DESKTOP']='1'
        $start.Environment['MVDM_OBSERVER_SHORT_HISTORY']='1'
        $start.Environment['HOST_ROOT_REPORT']=$hostReport
        $start.Environment['NtvdmSystemRoot']='C:\wrong-root'
        $start.Environment['PATH']=($binary+';')+(Join-Path $env:SystemRoot 'System32')
        foreach($argument in (@((Join-Path $binary 'run16.exe'),$tests,$report)+$tail+@('--observation-timeout-ms','20000'))){$start.ArgumentList.Add($argument)}
        $process=[Diagnostics.Process]::Start($start)
        try{
            if(!$process.WaitForExit(30000)){throw "Owned observer timeout $($process.Id)"}
            $result=Get-Content $report -Raw
            if($process.ExitCode -or $result -notmatch '(?m)^result=exited\r?$' -or
                $result -notmatch '(?m)^exit=0x00000000\r?$'){throw "Handoff failed $case : $result"}
            $text=[IO.File]::ReadAllText($hostReport,[Text.Encoding]::Unicode)
            if(!$text.Contains("SYSTEMROOT=$env:SystemRoot`n") -or !$text.Contains("Windows=$env:SystemRoot`n") -or
               !$text.Contains("System=$(Join-Path $env:SystemRoot 'system32')`n")){
                throw "Native host root changed $case : $text"
            }
            if(!(Get-Content ($report+'.console.txt') -Raw).Contains('NATIVE-HOST-ROOT-PASS')){throw 'Missing actual native output'}
            "PASS native host root retained: $case"
        }finally{
            if(!$process.HasExited){$process.Kill();$null=$process.WaitForExit(5000)}
            $process.Dispose()
            Stop-IsolatedPackageScope $scope
        }
    }
}finally{
    try{if($scope){Stop-IsolatedPackageScope $scope}}
    finally{if($runtime){Remove-PhysicalRuntimeStage $runtime}}
}
