param([ValidateSet("sol","custom","scores")][string]$Case="sol",[string]$Tag="first",[switch]$Visible,[int]$Rounds=1,[switch]$NoCapture,[Parameter(Mandatory)][string]$PackageRoot,[Parameter(Mandatory)][string]$BuildRoot,[string]$Observer)
$ErrorActionPreference='Stop'
$repo=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot "../../.."));$root=[IO.Path]::GetFullPath($BuildRoot);$Variant="acceptance";if(!$Observer){$Observer=Join-Path $repo "build/.ninja/fixtures-x64/console-startup-observer.exe"}
$out="$root/$Variant-$Case-$Tag";New-Item -ItemType Directory $out -ErrorAction Stop|Out-Null
New-Item -ItemType Directory "$out/frames"|Out-Null
. "$repo/test/observation/isolated_package_cleanup.ps1"
$runtime=$null;$scope=$null;$observerProcess=$null
try {
 $package=[IO.Path]::GetFullPath($PackageRoot)
 $runtime=New-PhysicalRuntimeStage $package -FreshPackageIdentity
 $runtime|Set-Content "$out/runtime.txt"
 Save-IsolatedPackageManifest $runtime "$out/manifest.json"
 $scope=New-IsolatedPackageScope $runtime
 $env:RESEARCH_ENTRY_DEMAND="$out/entry-demand.txt"; $env:MVDM_WOW_SOL_OPTIONS_NO_DEBUG='1';$env:MVDM_WOW_SOL_DIALOG_WAIT_MS='30000'
 $env:RESEARCH_GEOMETRY='1'; $env:MVDM_SOL_PROFILE_CLOCK='1';$env:RESEARCH_CASE=$Case;$env:RESEARCH_ROUNDS=[string]$Rounds
 $env:RESEARCH_FRAMES="$out/frames"; $env:RESEARCH_TRACE="$out/trace.txt"
 if($NoCapture){$env:RESEARCH_NO_CAPTURE='1'}else{Remove-Item Env:RESEARCH_NO_CAPTURE -ErrorAction SilentlyContinue}
 foreach($name in @('MVDM_WOW_WINDOW_TRACE_PATH','MVDM_WOW_DIALOG_PROCEDURE_TRACE_PATH','MVDM_WOW_DIALOG_CREATE_TRACE_PATH','MVDM_WOW_CALLPROC_TRACE_PATH','MVDM_SOL_SAMPLE_PC')){Remove-Item "Env:$name" -ErrorAction SilentlyContinue}
 Get-ChildItem Env: | Where-Object Name -Like 'RESEARCH_*_RVA' | ForEach-Object {Remove-Item "Env:$($_.Name)"}
 $env:TEMP=$runtime;$env:TMP=$runtime;$env:PATH="$runtime/system32;"+$env:PATH
 $observer=[IO.Path]::GetFullPath($Observer)
 & $observer --environment-check $(if($Visible){2}else{1}) "$out/environment.txt"
 if($LASTEXITCODE){throw "Environment preflight failed $LASTEXITCODE"}
 if($Visible) {
  $env:RESEARCH_VISIBLE='1'
  $guest=if($Case -eq 'sol'){'SOL.EXE'}else{'WINMINE.EXE'}
  $args='"'+$runtime+'\system32\run16.exe" "'+$runtime+'" "'+$out+'\observer.txt" --wait "'+$runtime+'\'+$guest+'" --observation-timeout-ms 180000'
  $observerProcess=Start-Process $observer -ArgumentList $args -WindowStyle Hidden -PassThru
  $null=$observerProcess.Handle
  $deadline=[DateTime]::UtcNow.AddSeconds(15);$worker=$null
  do {$worker=Get-CimInstance Win32_Process -Filter "Name='ntvdm.exe'"|Where-Object {$_.ExecutablePath -eq "$runtime\system32\ntvdm.exe"}|Select-Object -First 1;if($worker -or $observerProcess.HasExited){break};Start-Sleep -Milliseconds 50}while([DateTime]::UtcNow -lt $deadline)
  if(!$worker){throw 'Owned worker not found'}
  & "$root/timeline-probe.exe" attach-pid $worker.ProcessId "$out/probe.txt" $Rounds
 } else {
  Remove-Item Env:RESEARCH_VISIBLE -ErrorAction SilentlyContinue
  & "$root/timeline-probe.exe" $runtime "$out/probe.txt"
 }
 $code=$LASTEXITCODE;$code|Set-Content "$out/probe-exit.txt"
 if($code){throw "Probe failed $code"}
 if($observerProcess){if(!$observerProcess.WaitForExit(20000)){throw 'Launcher failed to finish'};$observerProcess.ExitCode|Set-Content "$out/observer-exit.txt";if($observerProcess.ExitCode){throw 'Observer failed'}}
 0|Set-Content "$out/exit.txt"
}catch{$_|Out-String|Set-Content "$out/error.txt";1|Set-Content "$out/exit.txt";exit 1}
finally {
 if($observerProcess){if(!$observerProcess.HasExited){$observerProcess.Kill();$observerProcess.WaitForExit(5000)|Out-Null};$observerProcess.Dispose()}
 if($scope){Stop-IsolatedPackageScope $scope}
 if($runtime){Remove-PhysicalRuntimeStage $runtime}

}
