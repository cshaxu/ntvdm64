param(
    [Parameter(Mandatory)][string]$RuntimeRoot,
    [Parameter(Mandatory)][string]$Observer,
    [Parameter(Mandatory)][string]$BuildRoot,
    [Parameter(Mandatory)][ValidateSet('interrupt16','interrupt32','code32','task-cleanup','ems-call','xms-failure')][string]$Case
)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
$baseline=(Resolve-Path $RuntimeRoot).Path
$observerPath=(Resolve-Path $Observer).Path
$out=[IO.Path]::GetFullPath($BuildRoot,$repo)
if(!$out.StartsWith((Join-Path $repo 'build')+'\',[StringComparison]::OrdinalIgnoreCase) -or
    (Test-Path $out)){throw 'Require a fresh build run root'}
# A fresh test-only package preserves the published inputs and sealed baseline.
New-Item -ItemType Directory $out | Out-Null
$definitions=@(); $target='COMMAND.COM'; $expected=@()
switch($Case){
    'interrupt16' {$source='dpmi_interrupt_return.asm';$expected=@('S38_INT16_RETURN_OK','S38_FAULT16_RETURN_NEGATIVE_OK','S38_HARDWARE_IRQ_RETURN_OK')}
    'interrupt32' {$source='dpmi_interrupt_return.asm';$definitions=@('-DCLIENT32');$expected=@('S38_INT32_RETURN_OK','S38_FAULT32_RETURN_NEGATIVE_OK','S38_HARDWARE_IRQ_RETURN_OK')}
    'code32' {$source='dpmi_interrupt_return.asm';$definitions=@('-DCLIENT32','-DCODE32');$expected=@('S38_INT32_RETURN_OK','S38_FAULT32_RETURN_NEGATIVE_OK','S38_HARDWARE_IRQ_RETURN_OK')}
    'task-cleanup' {$source='dpmi_task_cleanup.asm';$expected=@('S36_DPMI_TASK_EXIT_CAPACITY_RESTORED_OK')}
    'ems-call' {$source='ems_call_return_probe.asm';$expected=@('T430_EMS_CALL_RETURN_STACK_MAP_OK');$target='E30.PIF'}
    'xms-failure' {$source='xms_capability.asm';$definitions=@('-DFORCED_RELOCATION');$expected=@('S36_XMS_FORCED_RELOCATION_DATA_RELEASE_OK')}
}
$cache="$repo/build/.ninja/fixtures-x86"
$template=if($Case -eq 'ems-call'){"$cache/guest-probes/cpu-integration/CallReturn.COM"}else{"$cache/guest-probes/memory-transition/$Case.COM"}
if(!(Test-Path -LiteralPath $template -PathType Leaf) -or !(Test-Path -LiteralPath "$cache/logon-environment.exe" -PathType Leaf)){
    throw 'Build with tools\build-fixtures.cmd x86 guest-memory-transition'
}
& "$repo/tools/prepare-test-inputs.cmd" $out $template S6PROBE.COM
if($LASTEXITCODE){throw 'Memory probe preparation failed'}
$inputs=@(Join-Path $out 'S6PROBE.COM')
if($Case -eq 'task-cleanup'){
    foreach($child in @('D36N.COM','D36L.COM')){
        $inputs+="$cache/guest-probes/memory-transition/$child"
    }
}
$runtime=$null;$scope=$null
$environmentNames='PATH','MVDM_OBSERVER_PRIVATE_DESKTOP','MVDM_OBSERVER_MILESTONE_INPUT','MVDM_OBSERVER_SHORT_HISTORY'
$saved=@{}; foreach($name in $environmentNames){$saved[$name]=[Environment]::GetEnvironmentVariable($name,'Process')}
try{
$runtime=New-PhysicalRuntimeStage $baseline -FreshPackageIdentity -TestFiles $inputs
$scope=New-IsolatedPackageScope $runtime
Save-IsolatedPackageManifest $runtime (Join-Path $out 'stage-manifest.json')
@{runtime=$runtime}|ConvertTo-Json|Set-Content (Join-Path $out 'stage.json')
$binary=Get-PackageBinaryRoot $runtime
$probe=Join-Path $runtime 'tests/S6PROBE.COM'
$names='run16.exe','ntsrv.exe','ntvdm.exe','ntvwm.exe','ntcon.exe','ntmon.exe','WOW32.DLL','VDMREDIR.DLL'
$identity=@($names | ForEach-Object {
    [pscustomobject]@{name=$_;sha256=(Get-FileHash (Join-Path $binary $_)).Hash}
})
$identity | ConvertTo-Json | Set-Content (Join-Path $out 'package.json')
Get-FileHash (Join-Path "$PSScriptRoot/../observation" $source),$probe,$PSCommandPath,$observerPath |
    ConvertTo-Json | Set-Content (Join-Path $out 'guest-identity.json')
if($Case -eq 'task-cleanup'){
    Get-FileHash "$PSScriptRoot/../observation/dpmi_suballoc.asm",(Join-Path $runtime 'tests/D36N.COM'),(Join-Path $runtime 'tests/D36L.COM') |
        ConvertTo-Json | Set-Content (Join-Path $out 'child-identity.json')
}
Get-FileHash (Join-Path $binary 'DOSX.EXE'),(Join-Path $binary 'HIMEM.SYS') |
    ConvertTo-Json | Set-Content (Join-Path $out 'original-media.json')
    $env:PATH=$binary+';'+$saved['PATH']
    $env:MVDM_OBSERVER_PRIVATE_DESKTOP='1'
    $env:MVDM_OBSERVER_MILESTONE_INPUT='1'
    $env:MVDM_OBSERVER_SHORT_HISTORY='1'
    if($Case -eq 'ems-call'){
        & "$repo/tools/prepare-ems-test.cmd" $out
        if($LASTEXITCODE -ne 2){throw 'EMS preparation accepted a non-stage directory'}
        & "$repo/tools/prepare-ems-test.cmd" $runtime
        if($LASTEXITCODE){throw 'EMS profile generation failed'}
        $emsFiles=@('E30.COM','E30.PIF','E30.NT','E30AUTO.NT') | ForEach-Object {Join-Path $binary $_}
        $emsHashes=@($emsFiles | Get-FileHash)
        & "$repo/tools/prepare-ems-test.cmd" $runtime
        if($LASTEXITCODE -ne 2){throw 'EMS preparation overwrote an existing profile'}
        foreach($item in $emsHashes){
            if((Get-FileHash $item.Path).Hash -ne $item.Hash){throw 'Rejected EMS preparation changed an output'}
        }
        $emsHashes | ConvertTo-Json | Set-Content (Join-Path $out 'ems-preparation.json')
    }
    $report=Join-Path $out 'guest.txt'
    $start=[Diagnostics.ProcessStartInfo]::new()
    $start.FileName=$observerPath; $start.UseShellExecute=$false; $start.CreateNoWindow=$true
    . "$PSScriptRoot/../observation/logon-environment.ps1"
    $entries=Read-TestLogonEnvironment "$cache/logon-environment.exe" "$out/environment-process.json"
    $start.EnvironmentVariables.Clear()
    foreach($entry in $entries){$at=$entry.IndexOf('=',1);$start.EnvironmentVariables[$entry.Substring(0,$at)]=$entry.Substring($at+1)}
    $start.EnvironmentVariables['PATH']=$binary+';'+$start.EnvironmentVariables['PATH']
    $start.EnvironmentVariables['MVDM_OBSERVER_PRIVATE_DESKTOP']='1'
    $start.EnvironmentVariables['MVDM_OBSERVER_INITIAL_GEOMETRY']='80,30'
    $start.EnvironmentVariables['TEMP']=$runtime;$start.EnvironmentVariables['TMP']=$runtime
    $probeArgs=@((Join-Path $binary 'run16.exe'),$runtime,$report,'--wait',$target)
    # /c propagates the actual probe completion instead of treating bare EXIT's
    # established outer-shell status as the guest's result.
    if($Case -ne 'ems-call'){$probeArgs+=@('/c',$probe)}
    $probeArgs+=@('--observation-timeout-ms','25000')
    foreach($arg in $probeArgs){$start.ArgumentList.Add($arg)}
    $start.RedirectStandardOutput=$true; $start.RedirectStandardError=$true
    $p=[Diagnostics.Process]::new(); $p.StartInfo=$start
    try{
        if(!$p.Start()){throw 'Observer did not start'}
        $stdout=$p.StandardOutput.ReadToEndAsync(); $stderr=$p.StandardError.ReadToEndAsync()
        if(!$p.WaitForExit(35000)){$p.Kill($true);$p.WaitForExit();throw 'Observer timed out'}
        ($stdout.Result+$stderr.Result) | Set-Content (Join-Path $out 'observer.txt')
        if($p.ExitCode -or !(Test-Path $report)){throw 'Missing/failed observer report'}
        $text=Get-Content $report -Raw
        if($text -notmatch '(?m)^result=exited\r?$' -or $text -notmatch '(?m)^exit=0x00000000\r?$'){
            throw 'Guest/outer COMMAND did not exit zero'
        }
        $screenPath="$report.console.txt"
        $screen=Get-Content $screenPath -Raw
        foreach($marker in $expected){if($screen -notmatch [regex]::Escape($marker)){throw "Missing actual guest marker: $marker"}}
        if($screen -match 'S38_FAIL|S36_DPMI_FAIL|S36_DPMI_TASK_EXIT_FAIL|T430_EMS_CALL_RETURN_FAIL|S35_XMS_FAIL'){throw 'Guest failure marker'}
        foreach($row in $identity){if((Get-FileHash (Join-Path $binary $row.name)).Hash -ne $row.sha256){throw 'Product changed during test'}}
        [pscustomobject]@{case=$Case;result='PASS';markers=$expected;exit=0;definitions=$definitions} |
            ConvertTo-Json | Set-Content (Join-Path $out 'result.json')
        "PASS actual guest $Case"
    }finally{$p.Dispose()}
}finally{
    try{if($scope){Stop-IsolatedPackageScope $scope}}finally{
        foreach($name in $environmentNames){
            if($null -eq $saved[$name]){Remove-Item -LiteralPath ('Env:'+$name) -ErrorAction SilentlyContinue}
            else{[Environment]::SetEnvironmentVariable($name,$saved[$name],'Process')}
        }
        if($runtime){Remove-PhysicalRuntimeStage $runtime}
    }
}
