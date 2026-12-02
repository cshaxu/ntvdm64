param([Parameter(Mandatory)][string]$Observer,
      [Parameter(Mandatory)][string]$PackageRoot,
      [Parameter(Mandatory)][string]$GuiProbe,
      [Parameter(Mandatory)][string]$ReportPath)
$ErrorActionPreference='Stop'
$Observer=(Resolve-Path $Observer).Path
$ReportPath=[IO.Path]::GetFullPath($ReportPath)
$build=(Resolve-Path "$PSScriptRoot/../../build").Path+'\'
if(!$ReportPath.StartsWith($build,[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $ReportPath)){throw 'Require fresh build evidence'}
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
Assert-TestEnvironment $Observer @('private-desktop') "$ReportPath.environment.txt"
$fixture=Join-Path (New-Item -ItemType Directory -Path "$ReportPath.inputs").FullName 'GGUI.EXE'
Copy-Item -LiteralPath (Resolve-Path -LiteralPath $GuiProbe).Path -Destination $fixture
$stage=New-PhysicalRuntimeStage $PackageRoot -FreshPackageIdentity -TestFiles @($fixture)
$scope=$null
$process=$null
try {
    $scope=New-IsolatedPackageScope $stage
    Save-IsolatedPackageManifest $stage "$ReportPath.manifest.json"
    $tests=Join-Path $stage 'tests'
    $marker=Join-Path $tests 'S9GUI.OK'
    $text="ggui.exe --mark $marker`rmem`rexit`r"
    $start=[Diagnostics.ProcessStartInfo]::new($Observer)
    $start.UseShellExecute=$false
    $start.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden
    $start.Environment['MVDM_OBSERVER_PRIVATE_DESKTOP']='1'
    $binary=Get-PackageBinaryRoot $stage
    $start.Environment['PATH']="$tests;$binary;$env:SystemRoot\System32"
    foreach($argument in @((Join-Path $binary 'run16.exe'),$tests,$ReportPath,'command',
        '--observe-console-input-text',$text,'--observe-console-line-delay-ms','1600','--observation-timeout-ms','20000')){$start.ArgumentList.Add($argument)}
    $process=[Diagnostics.Process]::Start($start)
    if(!$process.WaitForExit(30000)){throw "Live observer: $($process.Id)"}
    $report=Get-Content $ReportPath -Raw
    $screen=Get-Content ($ReportPath+'.line-02.console.txt') -Raw
    if($process.ExitCode -or $report -notmatch 'result=exited' -or $report -notmatch 'exit=0x00000001' -or
        $screen -notmatch 'bytes total conventional memory' -or
        (Get-Content $marker -Raw) -ne 'S9-GUI-TARGET-EXECUTED') {throw 'DOS -> actual GUI -> DOS MEM failed'}
    Copy-Item -LiteralPath $marker -Destination "$ReportPath.gui-marker"
    'PASS DOS -> actual GUI marker -> DOS MEM -> launcher completion'
} finally {
    if($process){
        if(!$process.HasExited){$process.Kill();$null=$process.WaitForExit(5000)}
        $process.Dispose()
    }
    try {if($scope){Stop-IsolatedPackageScope $scope}} finally {Remove-PhysicalRuntimeStage $stage}
}
