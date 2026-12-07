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
if($ProductionNative -or $ProductionComspecImage){
 if($Continuation -or $RealCommand -or ($ProductionNative -and $ProductionComspecImage)){throw 'Production modes select their own continuation'}
 if($ProductionComspecImage){$ProductionComspecImage=(Resolve-Path -LiteralPath $ProductionComspecImage).Path}
 $Continuation=$true; $RealCommand=$true
}
if($VisibleResizeRoundTrip){$VisibleResizeCommand=$true}
if($VisibleResizeCommand){$ResizeCommand=$true}
if($GuestGridSwitch -and !$GuestGridControl){throw 'Grid switching requires guest grid control'}
if($GuestCustomFont -and !$GuestGridControl){throw 'Custom font requires guest grid control'}
if($GuestCodepage -and (!$OrderedCommandImage -or !$RealCommand -or $ResizeCommand -or $GuestGridControl -or $ServiceLoss -or $WorkerCloseMonitor)){throw 'Codepage witness requires independent real ordered commands'}
if($GuestScanlineControl -and !$GuestGridSwitch){throw 'Scanline control requires guest grid switching'}
if($GuestGridControl -and (!$RealCommand -or !$OrderedCommandImage -or $ResizeCommand -or $NestedCommand)){throw 'Guest grid control requires independent real ordered commands'}
if([bool]$RegistrySnapshotMonitor -ne [bool]$RegistrySnapshotMarker){throw 'Registry snapshot requires monitor and marker'}
if($ResizeCommand -and (!$OrderedCommandImage -or !$RealCommand -or $ServiceLoss -or $WorkerCloseMonitor)){throw 'Resize requires independent real ordered commands'}
if($ConsoleClose -and !$WorkerCloseMonitor){throw 'Console close requires management monitor'}
if($ServiceLoss -and $WorkerCloseMonitor){throw 'Select service loss or managed worker close'}
if(($ServiceLoss -or $WorkerCloseMonitor) -and (!$OrderedCommandImage -or !$RealCommand)){throw 'Termination requires real ordered native tasks'}
if($UnreadInputImage -and (!$RealCommand -or $OrderedCommandImage -or $NestedCommand)){throw 'Unread input requires separate RealCommand witness'}
if($FillApplication -and (!$Continuation -or $RealCommand)){throw 'Fill application requires diagnostic Continuation'}
if($NestedRedirect -and !$ReentrantCommand){throw 'Nested redirection requires reentrant commands'}
if($ReentrantCommand -and !$NestedCommand){throw 'Reentrant command witness requires NestedCommand'}
if($NestedCommand -and !$RealCommand){throw 'Nested command witness requires RealCommand'}
if($NestedMapMissing -and !$NestedMapImage){throw 'Missing mapped input control requires NestedMapImage'}
if($NestedMapDirect -and !$NestedMapImage){throw 'Direct nested execution requires NestedMapImage'}
if($NestedMapImage -or $NestedMapRoot){
 if(!$NestedCommand -or !$NestedMapImage -or !$NestedMapRoot -or $ReentrantCommand -or $NestedRedirect -or $ProductionNative){throw 'Nested mapping requires the separate diagnostic NestedCommand witness'}
 if([IO.File]::ReadAllText("$NestedMapRoot/NESTED.TXT") -ne 'NESTED-MAP'){throw 'Supplied mapped input missing'}
 foreach($name in @('NESTED.TXT','NESTA.OK','NESTB.OK')){if(Test-Path "C:\$name"){throw "Host C control must be absent: $name"}}
 foreach($name in @('NESTA.OK','NESTB.OK')){if(Test-Path "$NestedMapRoot/$name"){throw 'Fresh nested mapping output required'}}
}
if($RealCommand -and !$ProductionNative -and !$ProductionComspecImage){
 $diagnosticMap=Join-Path $PackageRoot 'system32/ntvdm.exe.map'
 if(!(Test-Path $diagnosticMap) -or !(Select-String -LiteralPath $diagnosticMap -SimpleMatch 'mvdm_vm_bridge_bop_direct' -Quiet)){
  throw 'RealCommand input fixture requires the staged vm-continuation diagnostic worker and its link map; use ProductionNative for ordinary AH0/AH1 tests'
 }
}
if($DirectImageOnly -and (!$ProductionNative -or !$GuestOrderedImage)){throw 'Direct image requires ProductionNative and explicit guest ordered image'}
if($GuestResumeOrder -and !$DirectImageOnly){throw 'Guest resume order requires DirectImageOnly'}
if($NativeGuestDirectoryRoot -or $NativeHostDirectoryRoot){
 if(!$GuestResumeOrder -or !$NativeHostDirectoryRoot -or $NativeGuestDirectoryRoot -notmatch '^[A-Za-z]:\\'){throw 'Native mapped cwd requires guest resume order and explicit guest/host roots'}
}
if($GuestOrderedImage -and (!$OrderedCommandImage -or $ResizeCommand -or $GuestCodepage -or $ServiceLoss -or $WorkerCloseMonitor -or $UnreadInputImage -or $GuestOrderedImage -notmatch '^[A-Za-z]:\\[^"\r\n]+$')){throw 'Guest ordered image requires an explicit drive path and ordinary real ordered commands'}
if($OrderedCommandImage -and !$RealCommand){throw 'Ordered native commands require RealCommand'}
if($RetireCommand -and (!$RetirementDriver -or $Continuation -or $DosWitnessImage)){throw 'Command retirement requires the retirement driver and production witness'}
if($RetireGuestImage -and (!$RetireCommand -or $Reuse -or $RetireGuestImage -notmatch '^[A-Za-z]:\\[^"\r\n ]+$')){throw 'Retirement guest image requires ordinary native retirement and explicit drive image'}
if($RealCommand -and (!$Continuation -or $VideoApplication -or $Keyboard -or $DeferredContinuation)){throw 'Real command witness requires non-deferred Continuation without keyboard/video diagnostics'}
if($Reuse -and $RetirementDriver -and !$RetireCommand){throw 'Combined reuse requires real command retirement'}
if($ReuseMapRoot){
 if(!$Reuse -or $RetirementDriver -or [IO.File]::ReadAllText("$ReuseMapRoot/REUSE.TXT") -ne 'REUSE-MAP'){throw 'Mapped reuse requires ordinary reuse and supplied sentinel'}
 if((Test-Path 'C:\REUSE.TXT') -or (Test-Path 'C:\REUSE.OK') -or (Test-Path "$ReuseMapRoot/REUSE.OK")){throw 'Fresh mapped reuse control required'}
}
if($InitializationFailure -and ($Reuse -or $RetirementDriver)){throw 'Initialization failure is a separate witness'}
if($Continuation -and ($InitializationFailure -or $Reuse -or $RetirementDriver)){throw 'Continuation is a separate witness'}
if($VideoApplication -and !$Continuation){throw 'VIDEO application requires continuation witness'}
if($VideoDistinctFonts -and (!$VideoApplication -or $VideoFontControl -or $VideoFontDirectControl)){throw 'Distinct fonts require the addon VIDEO path'}
if($VideoShortFont -and (!$VideoApplication -or $VideoFontControl -or $VideoFontDirectControl)){throw 'Short VIDEO font requires real addon application without font-control substitutes'}
if($VideoFontControl -and !$VideoApplication){throw 'Font control requires VIDEO application; it is not driver font acceptance'}
if($VideoFontDirectControl -and (!$VideoApplication -or $VideoFontControl)){throw 'Direct font control requires VIDEO application and excludes BIOS control'}
if($FullscreenVmControl -and !$VideoApplication -and !$GuestGridControl){throw 'Fullscreen control requires VIDEO or guest grid witness; it is not windowed acceptance'}
if($TraceContinuation -and !$Continuation){throw 'Continuation tracing requires its witness'}
if($DeferredContinuation -and !$Continuation){throw 'Deferred completion requires its witness'}
if($DirectorySnapshotControl -and (!$Continuation -or $RealCommand)){throw 'Directory snapshot control requires diagnostic continuation'}
if($DirectoryYield -and (!$Continuation -or $DeferredContinuation)){throw 'Directory yield control requires immediate continuation'}
if($Keyboard -and ($InitializationFailure -or $Reuse -or $RetirementDriver)){throw 'Keyboard calibration requires ordinary identity witnesses'}
if($Keyboard -and !$InterruptObserver){throw 'Keyboard calibration requires the diagnostic interrupt observer and host package'}
if($BlockedKeyboard -and (!$Keyboard -or !$DeferredContinuation -or !$TraceContinuation)){throw 'Blocked keyboard requires calibrated input, deferred continuations and tracing'}
if($ConsumeKeyboard -and !$BlockedKeyboard){throw 'Consumption witness requires blocked keyboard calibration'}
if($LocalDirectoryControl -and !$Continuation){throw 'Local directory control requires continuation'}
$repo=(Resolve-Path "$PSScriptRoot/../../..").Path
$PackageRoot=(Resolve-Path -LiteralPath $PackageRoot).Path
$Observer=(Resolve-Path -LiteralPath $Observer).Path
$hostSystem32=Join-Path $env:SystemRoot 'System32'
$hostCmd=Join-Path $hostSystem32 'cmd.exe'
$nativeCommand=if($hostCmd -match '\s'){('"'+$hostCmd+'"')}else{$hostCmd}
$hostPath="$hostSystem32;$env:SystemRoot"
$runtimeNode=(Get-Command node -CommandType Application -ErrorAction Stop | Select-Object -First 1).Source
. "$PSScriptRoot/../../observation/isolated_package_cleanup.ps1"
$copy=New-GuestProbeCopy -Version 31 -DriverImage $DriverImage -InstallSource $InstallSource -InstallRoot $InstallRoot -OutputRoot $OutputRoot -InterruptObserver $InterruptObserver -RetirementDriver $RetirementDriver -InstanceDriver $InstanceDriver -MouseDriver $MouseDriver
$task=$copy.Task; $source=$copy.Source; $dest=$copy.Destination; $original=$copy.Original
$localOwnedDirectory=$null
try {
$enc=[Text.Encoding]::GetEncoding(28591)
$patch=Join-Path $dest 'PATCH'
$addVmd=$ExplicitVmd -and [IO.File]::ReadAllText("$dest/SYSTEM.INI",$enc) -notmatch '(?im)^[ \t]*device[ \t]*=[ \t]*\*vmd[ \t]*(?:;[^\r\n]*)?$'
$loadCase=if($InitializationFailure){'none'}else{'pair'}
& "$repo/tools/test/prepare-win31-matrix.cmd" launch $dest $task ([int]($RuntimeCase -eq '386-dosonly1')) 0 $loadCase ([int]$addVmd)
if($LASTEXITCODE){throw 'Identity launch profile preparation failed'}

function Install-IdentityInput([string]$InputFile,[string]$Name) {
 & "$repo/tools/test/prepare-test-inputs.cmd" -GuestPatch $dest $task $InputFile $Name
 if($LASTEXITCODE){throw "Identity input preparation failed: $Name"}
}

$dosDefines=@()
if($RetireCommand){$dosDefines+='-DRETIRE_COMMAND=1'}
if($Continuation){$dosDefines=@('-DCONTINUATION=1')}
if($RealCommand){$dosDefines+='-DREAL_COMMAND=1'}
if($ProductionNative -or $ProductionComspecImage){$dosDefines+='-DPRODUCTION_NATIVE_ONLY=1'}
if($DirectImageOnly){$dosDefines+='-DDIRECT_IMAGE_ONLY=1'}
if($GuestResumeOrder){$dosDefines+='-DGUEST_RESUME_ORDER=1'}
if($ProductionComspecImage){$dosDefines+='-DPRODUCTION_COMSPEC_ONLY=1'}
if($GuestGridControl){$dosDefines+='-DGUEST_GRID_CONTROL=1'}
if($GuestCustomFont){$dosDefines+='-DGUEST_CUSTOM_FONT=1'}
if($GuestCodepage){$dosDefines+=('-DGUEST_CODEPAGE='+$GuestCodepage)}
if($GuestGridSwitch){$dosDefines+='-DGUEST_GRID_SWITCH=1'}
if($GuestScanlineControl){$dosDefines+='-DGUEST_SCANLINE_CONTROL=1'}
if($NestedCommand){$dosDefines+='-DNESTED_COMMAND=1'}
if($NestedMapDirect){$dosDefines+='-DNESTED_MAP_DIRECT=1'}
if($NestedMapMissing){$dosDefines+='-DNESTED_MAP_MISSING=1'}
if($UnreadInputImage){
 $dosDefines+='-DUNREAD_INPUT=1'
 $dosDefines+=('-DUNREAD_MODE='+$UnreadInputMode)
 Install-IdentityInput $UnreadInputImage 'UNREAD.EXE'
}
if($OrderedCommandImage){
 $dosDefines+='-DORDERED_COMMAND=1'
 if($ResizeCommand){$dosDefines+='-DRESIZED_COMMAND=1'}
 if($VisibleResizeCommand){$dosDefines+='-DVISIBLE_RESIZED_COMMAND=1'}
 if($VisibleResizeRoundTrip){$dosDefines+='-DVISIBLE_RESIZE_ROUNDTRIP=1'}
 Install-IdentityInput $OrderedCommandImage 'ORDER.EXE'
}
if($DirectoryYield){$dosDefines+='-DDIRECTORY_YIELD=1'}
if($DirectoryNetCds){if((Get-FileHash (Join-Path $PackageRoot 'system32/NTDOS.SYS')).Hash -ne '957662320654AD5251C3A8B228A5DADEC28AA65DDDBCBA38C3658A6E7F93BC84'){throw 'Unexpected NTDOS identity'};$dosDefines+='-DDIRECTORY_NETCDS=1'}
if($Keyboard){$dosDefines+='-DKEYBOARD=1'}
if($BlockedKeyboard){$dosDefines+='-DBLOCKED_KEYBOARD=1'}
if($ConsumeKeyboard){$dosDefines+='-DCONSUME_KEYBOARD=1'}
if($VideoApplication){$dosDefines+='-DVIDEO_APPLICATION=1'}
if($VideoDistinctFonts){$dosDefines+='-DVIDEO_DISTINCT_FONTS=1'}
if($VideoShortFont){$dosDefines+='-DVIDEO_SHORT_FONT=1'}
if($VideoFontControl){$dosDefines+='-DVIDEO_FONT_CONTROL=1'}
if($VideoFontEarlyControl){if(!$VideoFontControl -and !$VideoFontDirectControl){throw 'Early font control requires a font control'};$dosDefines+='-DVIDEO_FONT_EARLY_CONTROL=1'}
if($VideoFontDirectControl){$dosDefines+='-DVIDEO_FONT_DIRECT_CONTROL=1'}
if($VideoFontLinearControl){if(!$VideoFontDirectControl){throw 'Linear control requires direct font control'};$dosDefines+='-DVIDEO_FONT_LINEAR_CONTROL=1'}
if($DosWitnessImage){
 & "$repo/tools/test/prepare-test-inputs.cmd" $task (Resolve-Path -LiteralPath $DosWitnessImage).Path identity.com
 if($LASTEXITCODE){throw 'Identity DOS witness input preparation failed'}
} else {
 & node "$PSScriptRoot/build-vm-identity.mjs" "$task/identity.com" $(if($RetirementDriver){'retirement'}else{'dos'}) @$dosDefines
 if($LASTEXITCODE){throw 'Identity probe build failed'}
}
$directoryRoot="$dest\PATCH"
if($LocalDirectoryControl){
 $directoryRoot=Join-Path ([IO.Path]::Combine([Environment]::GetFolderPath('LocalApplicationData'),'Temp')) ([IO.Path]::GetFileName($dest))
 if($directoryRoot -notmatch '^C:\\' -or (Test-Path $directoryRoot) -or $directoryRoot.Length -gt 55){throw 'Fresh short C: temporary directory required'}
 & "$repo/tools/test/create-guest-probe.cmd" $directoryRoot $task --local
 if($LASTEXITCODE){throw 'Local directory creation failed'}
 $localOwnedDirectory=$directoryRoot
}
& "$repo/tools/build-fixtures.cmd" x64 win31-probe-paths *> "$task/identity-paths-build.log"
if($LASTEXITCODE){throw 'Identity binder build failed'}
if($NestedCommand){
 Install-IdentityInput "$PackageRoot/system32/MEM.EXE" 'MEM.EXE'
 if((Get-FileHash "$PackageRoot/system32/MEM.EXE").Hash -ne (Get-FileHash "$dest/PATCH/MEM.EXE").Hash){throw 'Nested MEM copy differs'}
 if($NestedMapImage){Install-IdentityInput $NestedMapImage 'NESTCHK.COM'}
 if($ReentrantCommand -or $NestedMapImage){
  Install-IdentityInput "$PackageRoot/system32/COMMAND.COM" 'COMMAND.COM'
  if((Get-FileHash "$PackageRoot/system32/COMMAND.COM").Hash -ne (Get-FileHash "$dest/PATCH/COMMAND.COM").Hash){throw 'Nested COMMAND copy differs'}
 }
}
foreach($id in 'A','B'){
 $directory="$dest\PATCH"
 # Font/application isolation control uses a shared, stable working directory.
 # The default VA/VB contract remains a separate strict directory test.
 if($NativeGuestDirectoryRoot){
  $directory="$NativeGuestDirectoryRoot\V$id"
  if([IO.File]::ReadAllText("$NativeHostDirectoryRoot/V$id/OWN.TXT") -ne $id -or (Test-Path "$NativeHostDirectoryRoot/V$id/CWD.OK")){throw 'Fresh supplied native cwd witness required'}
 }elseif($Continuation -and !$DirectorySnapshotControl){$directory="$directoryRoot\V$id";New-Item -ItemType Directory -Path $directory|Out-Null}
 $binding=@('--identity',"$task/identity.com","$dest/PATCH/$id.COM",
  '@VM_IDENTITY_RESULT@',"$dest\PATCH\$id.BIN",'@VM_PAIR_READY@',"$dest\PATCH\PAIR.KEY",'@VM_ROLE@',$id)
 if($NestedCommand){$binding+=@('@VM_NESTED_OUTPUT@',"$dest\PATCH\$id.TXT")}
 if($RetireCommand){
  $retireLine=if($RetireGuestImage){"$RetireGuestImage $dest\PATCH\NATIVE.OK"}else{"$nativeCommand /c `"echo READY>$dest\PATCH\NATIVE.OK & pause`""}
  $retireLine+=[char]13
  $binding+=@('@VM_NATIVE_READY@',"$dest\PATCH\NATIVE.OK",'@VM_NATIVE_COMMAND@',
   $retireLine)
 }
 if($RealCommand -or $RetireCommand){
  # The matrix later creates its own short physical runtime. Its path is not
  # known here; the repository package path is not necessarily DOS-addressable.
  # Give the nested DOS witness an immutable MEM copy in the short guest fixture.
  $commandPath="$PackageRoot\system32;$hostPath"
  if($NestedCommand){
   $commandPath="$dest\PATCH;$commandPath"
  }
  $binding+=@('--env',"ROLE=$id",'--env','ROUND=0','--env',"PATH=$commandPath")
  if($NativeGuestDirectoryRoot){$binding+=@('--env','CHECK_CWD=1','--env',"EXPECTED_CWD=$NativeHostDirectoryRoot\V$id")}
 }
 if($OrderedCommandImage -or $UnreadInputImage){
  $image=if($GuestOrderedImage){$GuestOrderedImage}else{"$dest\PATCH\ORDER.EXE"}
  $command=("$image T479-$([IO.Path]::GetFileName($dest)) $FirstCommand"+[char]13)
  if($GuestResumeOrder){
   $command=("$image T479-$([IO.Path]::GetFileName($dest)) $FirstCommand guest-resume $dest\PATCH\ACK"+[char]13)
   $binding+=@('@VM_RESUME_ACK@',"$dest\PATCH\ACK-$id.OK")
  }
  if($ResizeCommand){
   $resizeMode=if($VisibleResizeRoundTrip){'visible-roundtrip'}elseif($VisibleResizeCommand){'visible-resize'}else{'resize'}
   $command=("$dest\PATCH\ORDER.EXE T481-$([IO.Path]::GetFileName($dest)) $FirstCommand $resizeMode $dest\PATCH\RESIZE"+[char]13)
  }
  if($GuestCodepage){$command=("$dest\PATCH\ORDER.EXE T481-$([IO.Path]::GetFileName($dest)) $FirstCommand codepage $dest\PATCH\CODEPAGE"+[char]13)}
  if($ServiceLoss -or $WorkerCloseMonitor){$command=("$dest\PATCH\ORDER.EXE T481 $FirstCommand hold $dest\PATCH\HOLD"+[char]13)}
  if($UnreadInputImage){$command=("$dest\PATCH\UNREAD.EXE $dest\PATCH\INPUT $UnreadInputMode --vm"+[char]13)}
  $binding+=@('@VM_ORDER_COMMAND@',$command)
 }
 if($Continuation){$binding+=@('@VM_DIRECTORY@',$directory)}
 & "$repo/build/.ninja/fixtures-x64/win31-probe-paths.exe" @binding
 if($LASTEXITCODE){throw 'DOS identity field binding failed'}
 $vmFlags=if($FullscreenVmControl){'0x2100a'}else{'0x21002'}
 & "$repo/assets/release/PIF.EXE" create "$dest/PATCH/$id.PIF" --title "VM identity $id" --program "$dest\PATCH\$id.COM" --directory $directory --arguments '' --config '' --autoexec '' --close-on-exit --w386-flags $vmFlags --min-memory 128 --max-memory 640
 if($LASTEXITCODE){throw 'DOS VM PIF build failed'}

}
$defines=@()
if($InitializationFailure){$defines=@('-DINIT_FAILURE=1')}
if($Reuse){
 $reuseDefines=@()
 if($ReuseMapRoot){$reuseDefines+='-DREUSE_MAP_CHECK=1'}
 if($RetireCommand){$reuseDefines+='-DRETIRE_COMMAND=1'}
 & node "$PSScriptRoot/build-vm-identity.mjs" "$task/reuse.com" reuse @$reuseDefines
 if($LASTEXITCODE){throw 'Identity probe build failed'}
 if($RetireCommand){
  & "$repo/build/.ninja/fixtures-x64/win31-probe-paths.exe" --identity "$task/reuse.com" "$dest/PATCH/REUSE.COM" `
     '@VM_NATIVE_COMMAND@' ("$nativeCommand /c exit 37"+[char]13) --env "PATH=$hostPath"
  if($LASTEXITCODE){throw 'Reuse native command binding failed'}
 } else {Install-IdentityInput "$task/reuse.com" 'REUSE.COM'}
 & "$repo/assets/release/PIF.EXE" create "$dest/PATCH/REUSE.PIF" --title 'VM reuse' --program "$dest\PATCH\REUSE.COM" --directory "$dest\PATCH" --arguments '' --config '' --autoexec '' --close-on-exit --w386-flags 0x21002
 if($LASTEXITCODE){throw 'Reuse PIF build failed'}
 $defines=@('-DREUSE=1')
}
if($Keyboard){$defines+='-DKEYBOARD=1'}
if($BlockedKeyboard){$defines+='-DBLOCKED_KEYBOARD=1'}
& node "$PSScriptRoot/build-vm-identity.mjs" "$task/controller.exe" controller @$defines
if($LASTEXITCODE){throw 'Identity probe build failed'}
$fields=@(@('@VM_API_PATH@',"$dest\PATCH\VMLOAD.BIN"),@('@VM_A_PATH@',"$dest\PATCH\A.BIN"),@('@VM_B_PATH@',"$dest\PATCH\B.BIN"))
if($Reuse){$fields+=@(@('@VM_REUSE_PROGRAM@',"$dest\PATCH\REUSE.PIF"),@('@VM_REUSE_RESULT@',"$dest\PATCH\REUSE.BIN"))}
& "$repo/tools/build-fixtures.cmd" x64 win31-probe-paths *> "$task/controller-paths-build.log"
if($LASTEXITCODE){throw 'Controller path binder build failed'}
$binding=@('--fields',"$task/controller.exe")
foreach($field in $fields){$binding+=@($field[0],$field[1])}
& "$repo/build/.ninja/fixtures-x64/win31-probe-paths.exe" @binding
if($LASTEXITCODE){throw 'Controller path binding failed'}
$keep=@('SystemRoot','WINDIR','COMSPEC','PATHEXT','SYSTEMDRIVE','NUMBER_OF_PROCESSORS','PROCESSOR_ARCHITECTURE','PROCESSOR_IDENTIFIER','OS','PSExecutionPolicyPreference')
$nasm=(Get-Command nasm.exe -CommandType Application | Select-Object -First 1).Source
Get-ChildItem Env:|Where-Object {$_.Name -notin $keep}|ForEach-Object{Remove-Item -LiteralPath ('Env:'+ $_.Name)}
$env:PATH=(Split-Path $nasm)+';'+(Split-Path $runtimeNode)+';'+$hostPath;$env:TEMP='O:\tmp';$env:TMP='O:\tmp'
if($ProductionComspecImage){$env:COMSPEC=$ProductionComspecImage}
if($InitializationFailure){$env:MVDM_INIT_FAILURE_REPORT="$task/initialization-rollback.bin"}
if($RealCommand){$env:MVDM_REAL_COMMAND='1'}
if($NestedCommand){$env:MVDM_NESTED_COMMAND='1'}
if($ReentrantCommand){$env:MVDM_REENTRANT_COMMAND='1'}
if($NestedRedirect){$env:MVDM_NESTED_REDIRECT='1'}
if($NestedMapImage){$env:MVDM_NESTED_MAP='1'}
if($NestedMapDirect){$env:MVDM_NESTED_MAP_DIRECT='1'}
if($FillApplication){$env:MVDM_FILL_APPLICATION='1'}
if($TraceContinuation){$env:MVDM_CONTINUATION_TRACE="$task/continuation-trace.txt"}
if($InterruptObserver){$env:MVDM_INTERRUPT_OBSERVATION='1'}
if($BlockedKeyboard){$env:MVDM_BLOCKED_KEYBOARD='1'}
if($ConsumeKeyboard){$env:MVDM_CONSUME_KEYBOARD='1'}
if($VideoApplication){$env:MVDM_VIDEO_APPLICATION='1'}
if($VideoDistinctFonts){$env:MVDM_VIDEO_DISTINCT_FONTS='1'}
if($DeferredContinuation){$env:MVDM_CONTINUATION_DEFER='1'}
if($DirectoryNetCds){$env:MVDM_DIRECTORY_NETCDS='1'}
if($DirectorySnapshotControl){$env:MVDM_DIRECTORY_SNAPSHOT='1'}
if($LocalDirectoryControl){$env:MVDM_CONTINUATION_LOCAL='1'}
if($DosWitnessImage){$env:MVDM_SCREEN_UNSEEDED='1'}
try {
 if($ServiceLoss -or $WorkerCloseMonitor) {
  $retirementOptions=@{ServiceLossMarkers=@("$dest\PATCH\HOLD-A.txt","$dest\PATCH\HOLD-B.txt")}
  if($RegistrySnapshotMonitor){$retirementOptions.RegistrySnapshotMonitor=$RegistrySnapshotMonitor;$retirementOptions.RegistrySnapshotMarker=$RegistrySnapshotMarker}
  if($WorkerCloseMonitor){$retirementOptions.WorkerCloseMonitor=$WorkerCloseMonitor;$retirementOptions.ConsoleClose=$ConsoleClose}
  & "$repo/test/integration/win31_runtime_matrix_test.ps1" -PreparedProfile -PackageRoot $PackageRoot -InstallRoot $dest -Observer $Observer -OutputRoot "$task/runtime" -WindowsProbeImage "$task/controller.exe" -TimeoutMs 90000 -Cases $RuntimeCase @retirementOptions
 } else {
  $matrixArgs=@('--package-root',$PackageRoot,'--install-root',$dest,'--observer',$Observer,
   '--output-root',"$task/runtime",'--windows-probe-image',"$task/controller.exe",
   '--timeout-ms','90000','--case',$RuntimeCase)
  if($RegistrySnapshotMonitor){$matrixArgs+=@('--registry-snapshot-monitor',$RegistrySnapshotMonitor,'--registry-snapshot-marker',$RegistrySnapshotMarker)}
  if($RetireCommand){$matrixArgs+=@('--retire-native-command','1')}
  & $runtimeNode "$repo/test/integration/run-prepared-windows-desktop.mjs" @matrixArgs
 }
 if($LASTEXITCODE){throw 'Guest matrix runner failed'}
 if($ServiceLoss -or $WorkerCloseMonitor){
  'PASS actual Win3.1 VM native chains retire after selected lifecycle action; no normal-exit claim'
  return
 }
 $checks=@()
 $selected=@{
  Retirement=$RetirementDriver; RetireCommand=$RetireCommand; InitializationFailure=$InitializationFailure;
  Reuse=$Reuse; Continuation=$Continuation; RealCommand=$RealCommand; DirectImageOnly=$DirectImageOnly;
  ProductionComspec=$ProductionComspecImage;
  ProductionNative=$ProductionNative; GuestCodepage=$GuestCodepage; GuestGridControl=$GuestGridControl;
  GuestGridSwitch=$GuestGridSwitch; Keyboard=$Keyboard; BlockedKeyboard=$BlockedKeyboard;
  ConsumeKeyboard=$ConsumeKeyboard; VideoApplication=$VideoApplication; NestedCommand=$NestedCommand;
  NestedMapMissing=$NestedMapMissing; ReentrantCommand=$ReentrantCommand; NestedRedirect=$NestedRedirect;
  GuestResumeOrder=$GuestResumeOrder
 }
 foreach($name in $selected.Keys){if($selected[$name]){$checks+=$name}}
 $receiptArgs=@('--install-root',$dest,'--output-root',$task)
 if($checks.Count){$receiptArgs+=@('--checks',($checks -join ','))}
 if($ReuseMapRoot){$receiptArgs+=@('--reuse-map-root',$ReuseMapRoot)}
 if($NestedMapImage){$receiptArgs+=@('--nested-map-root',$NestedMapRoot)}
 if($NestedRedirect){$receiptArgs+=@('--directory-root',$directoryRoot)}
 if($UnreadInputImage){$receiptArgs+=@('--unread-input-mode',$UnreadInputMode)}
 if($NativeGuestDirectoryRoot){$receiptArgs+=@('--native-host-directory-root',$NativeHostDirectoryRoot)}
 & $runtimeNode "$PSScriptRoot/verify-win31-identity-receipts.mjs" @receiptArgs
 if($LASTEXITCODE){throw 'Win31 identity witness validation failed'}
} finally {
 # Preserve guest-owned witnesses even when the matrix fails before validation.
 if(Test-Path "$task/runtime"){
  foreach($name in @('A.BIN','B.BIN','A.TXT','B.TXT','VMLOAD.BIN','NATIVE.OK','REUSE.BIN')){
   if(Test-Path "$dest/PATCH/$name"){Copy-Item "$dest/PATCH/$name" "$task/runtime/$name" -Force}
  }
 }
 if(@(Get-ChildItem $source -Force -Recurse -File).Count -ne $original.Count){throw 'Original installation file inventory changed'}
 foreach($row in $original){if((Get-FileHash ($source+$row.path)).Hash -ne $row.sha256){throw "Original changed: $($row.path)"}}
 'Original Windows installation bytes verified unchanged'
}
} finally {
 . "$repo/test/observation/isolated_package_cleanup.ps1"
 Remove-OwnedGuestProbeCopy $dest $task $source
 if($localOwnedDirectory){Remove-OwnedGuestProbeCopy $localOwnedDirectory $task $source -LocalDirectory}
}
