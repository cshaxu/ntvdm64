[CmdletBinding()]
param(
 [Parameter(Mandatory)][string]$DriverImage,
 [Parameter(Mandatory)][string]$PackageRoot,
 [Parameter(Mandatory)][string]$InstallSource,
 [Parameter(Mandatory)][string]$InstallRoot,
 [Parameter(Mandatory)][string]$Observer,
 [Parameter(Mandatory)][string]$OutputRoot,
 [string]$RetirementDriver,
 [string]$InstanceDriver,
 [string]$MouseDriver,
 [switch]$ExplicitVmd,
 [switch]$RetireCommand,
 [string]$RetireGuestImage,
 [switch]$ServiceLoss,
 [string]$WorkerCloseMonitor,
 [string]$RegistrySnapshotMonitor,
 [string]$RegistrySnapshotMarker,
 [switch]$ConsoleClose,
 [string]$InterruptObserver,
 [switch]$Keyboard,
 [switch]$BlockedKeyboard,
 [switch]$ConsumeKeyboard,
 [switch]$Reuse,
 [string]$ReuseMapRoot,
 [switch]$InitializationFailure,
 [switch]$Continuation,
 [switch]$RealCommand,
 [switch]$ProductionNative,
 [string]$ProductionComspecImage,
 [switch]$NestedCommand,
 [string]$NestedMapImage,
 [string]$NestedMapRoot,
 [switch]$NestedMapMissing,
 [switch]$NestedMapDirect,
 [switch]$ReentrantCommand,
 [switch]$NestedRedirect,
 [switch]$FillApplication,
 [string]$OrderedCommandImage,
 [string]$GuestOrderedImage,
 [switch]$DirectImageOnly,
 [switch]$GuestResumeOrder,
 [string]$NativeGuestDirectoryRoot,
 [string]$NativeHostDirectoryRoot,
 [switch]$ResizeCommand,
 [switch]$VisibleResizeCommand,
 [switch]$VisibleResizeRoundTrip,
 [switch]$GuestGridControl,
 [switch]$GuestCustomFont,
 [ValidateSet(0,437,850)][int]$GuestCodepage=0,
 [switch]$GuestGridSwitch,
 [switch]$GuestScanlineControl,
 [ValidateSet('386-dosonly0','386-dosonly1')][string]$RuntimeCase='386-dosonly0',
 [string]$UnreadInputImage,
 [ValidateSet('sequence','repeat','function','extended','oem')][string]$UnreadInputMode='sequence',
 [ValidateSet('A','B')][string]$FirstCommand='A',
 [switch]$TraceContinuation,
 [switch]$VideoApplication,
 [switch]$VideoDistinctFonts,
 [switch]$VideoShortFont,
 [switch]$VideoFontControl,
 [switch]$VideoFontEarlyControl,
 [switch]$VideoFontDirectControl,
 [switch]$VideoFontLinearControl,
 [switch]$FullscreenVmControl,
 [switch]$DeferredContinuation,
 [switch]$DirectoryYield,
 [switch]$DirectoryNetCds,
 [switch]$DirectorySnapshotControl,
 [switch]$LocalDirectoryControl,
 [string]$DosWitnessImage
)
$ErrorActionPreference='Stop'
$node=(Get-Command node -CommandType Application -ErrorAction Stop | Select-Object -First 1).Source
$runner="$PSScriptRoot/verify-win31-identity.mjs"
$runnerArgs=@()
foreach($entry in $PSBoundParameters.GetEnumerator()){
 if($entry.Value -is [System.Management.Automation.SwitchParameter]){
  if($entry.Value.IsPresent){$runnerArgs+=('-'+$entry.Key)}
 }else{$runnerArgs+=@('-'+$entry.Key,[string]$entry.Value)}
}
$lifecycle=$ServiceLoss -or $WorkerCloseMonitor
if($lifecycle){$runnerArgs+='--prepare-lifecycle'}
& $node $runner @runnerArgs
if($LASTEXITCODE){throw 'Win31 identity runner failed'}
if(!$lifecycle){return}

# The standalone matrix still owns the lifecycle interruption cases.
$state=Get-Content -LiteralPath "$OutputRoot/lifecycle-inputs.json" -Raw | ConvertFrom-Json
$cleanup="$PSScriptRoot/../prepare-guest-probe-copy.mjs"
$priorEnvironment=@{}
try {
 foreach($entry in (Get-ChildItem Env: | Where-Object {$_.Name -like 'MVDM_*'})){
  $priorEnvironment[$entry.Name]=$entry.Value
  [Environment]::SetEnvironmentVariable($entry.Name,$null,'Process')
 }
 foreach($entry in $state.Environment.PSObject.Properties){
  if(!$priorEnvironment.ContainsKey($entry.Name)){$priorEnvironment[$entry.Name]=[Environment]::GetEnvironmentVariable($entry.Name,'Process')}
  [Environment]::SetEnvironmentVariable($entry.Name,[string]$entry.Value,'Process')
 }
 $matrix=@{
  PreparedProfile=$true;PackageRoot=$PackageRoot;InstallRoot=$state.Destination;Observer=$Observer;
  OutputRoot="$($state.Task)/runtime";WindowsProbeImage="$($state.Task)/controller.exe";TimeoutMs=90000;Cases=$state.RuntimeCase;
  ServiceLossMarkers=@("$($state.Destination)\PATCH\HOLD-A.txt","$($state.Destination)\PATCH\HOLD-B.txt")
 }
 if($RegistrySnapshotMonitor){$matrix.RegistrySnapshotMonitor=$RegistrySnapshotMonitor;$matrix.RegistrySnapshotMarker=$RegistrySnapshotMarker}
 if($WorkerCloseMonitor){$matrix.WorkerCloseMonitor=$WorkerCloseMonitor;$matrix.ConsoleClose=$ConsoleClose}
 & "$PSScriptRoot/../win31_runtime_matrix_test.ps1" @matrix
 if($LASTEXITCODE){throw 'Guest lifecycle matrix failed'}
 'PASS actual Win3.1 VM native chains retire after selected lifecycle action; no normal-exit claim'
} finally {
 foreach($name in $priorEnvironment.Keys){[Environment]::SetEnvironmentVariable($name,$priorEnvironment[$name],'Process')}
 try {
  $runtime="$($state.Task)/runtime"
  if(Test-Path -LiteralPath $runtime){
   foreach($name in @('A.BIN','B.BIN','A.TXT','B.TXT','VMLOAD.BIN','NATIVE.OK','REUSE.BIN')){
    $file="$($state.Destination)/PATCH/$name"
    if(Test-Path -LiteralPath $file){Copy-Item -LiteralPath $file -Destination "$runtime/$name" -Force}
   }
  }
  $original=Get-Content -LiteralPath "$($state.Task)/original.json" -Raw | ConvertFrom-Json
  if(@(Get-ChildItem $state.Source -Force -Recurse -File).Count -ne $original.Count){throw 'Original installation file inventory changed'}
  foreach($row in $original){if((Get-FileHash ($state.Source+$row.path)).Hash -ne $row.sha256){throw "Original changed: $($row.path)"}}
  'Original Windows installation bytes verified unchanged'
 } finally {
  try {
   & $node $cleanup cleanup --destination $state.Destination --task $state.Task --source $state.Source --local 0
   if($LASTEXITCODE){throw 'Win31 lifecycle guest cleanup failed'}
  } finally {
   if($state.LocalDirectory){
    & $node $cleanup cleanup --destination $state.LocalDirectory --task $state.Task --source $state.Source --local 1
    if($LASTEXITCODE){throw 'Win31 lifecycle local fixture cleanup failed'}
   }
  }
 }
}
