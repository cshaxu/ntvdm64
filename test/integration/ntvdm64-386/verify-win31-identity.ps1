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
$env:PATH=(Split-Path $nasm)+';'+$hostPath;$env:TEMP='O:\tmp';$env:TMP='O:\tmp'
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
function Confirm-Reuse($rows){
  $b=[IO.File]::ReadAllBytes("$dest/PATCH/REUSE.BIN")
  Copy-Item "$dest/PATCH/REUSE.BIN" "$task/runtime/REUSE.BIN"
  $reportLength=if($ReuseMapRoot){40}else{36}
  if($b.Length -ne $reportLength -or [Text.Encoding]::ASCII.GetString($b,0,4) -ne 'VRUS'){throw 'Invalid reuse report'}
  $reuseResult=[ordered]@{vm=[BitConverter]::ToUInt32($b,4);generation=[BitConverter]::ToUInt64($b,8);oldGeneration=[BitConverter]::ToUInt64($b,16);error=[BitConverter]::ToUInt32($b,24);rejected=[BitConverter]::ToUInt32($b,28);consumed=[BitConverter]::ToUInt32($b,32)}
  $reuseResult|ConvertTo-Json|Set-Content "$task/runtime/vm-reuse.json"
  $previous=@($rows|Where-Object{$_.vm -eq $reuseResult.vm -and $_.generation -eq $reuseResult.oldGeneration})
  if($reuseResult.error -or $previous.Count -ne 1 -or $reuseResult.generation -le $reuseResult.oldGeneration -or $reuseResult.rejected -ne 2 -or $reuseResult.consumed -ne 1){throw 'Actual VMM handle reuse or stale generation rejection not proved'}
  if($ReuseMapRoot){
   if([BitConverter]::ToUInt32($b,36) -ne 1 -or [IO.File]::ReadAllText("$ReuseMapRoot/REUSE.OK") -cne 'REUSE-MAP'){throw 'Reused VM mapped read/write failed'}
   Copy-Item "$ReuseMapRoot/REUSE.OK" "$task/runtime/REUSE.OK"
   'PASS reused VM reads and writes configured mapping after old VM retirement'
  }
  'PASS actual VMM handle reuse, old direct/queued wake rejection and new counted completion'
  if($RetireCommand){'PASS reused VM executes a new native command and receives exit code37'}

}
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
  & node "$repo/test/integration/run-prepared-windows-desktop.mjs" @matrixArgs
 }
 if($LASTEXITCODE){throw 'Guest matrix runner failed'}
 if($NativeGuestDirectoryRoot){
  foreach($id in @('A','B')){
   $marker="$NativeHostDirectoryRoot/V$id/CWD.OK"
   $lines=[IO.File]::ReadAllLines($marker)
   if($lines.Count -ne 3 -or $lines[0] -ne $id -or $lines[2] -ne 'DIRECTORY-ID-OK'){throw "Native mapped cwd mismatch: $id"}
   Copy-Item $marker "$task/runtime/CWD-$id.OK"
  }
 }
 if($GuestResumeOrder){
  foreach($id in @('A','B')){
   $ack=[IO.File]::ReadAllBytes("$dest/PATCH/ACK-$id.OK")
   if($ack.Length -ne 1 -or $ack[0] -ne [byte][char]$id){throw "Guest resume acknowledgment failed: $id"}
   Copy-Item "$dest/PATCH/ACK-$id.OK" "$task/runtime/ACK-$id.OK"
  }
 }
 if($ServiceLoss -or $WorkerCloseMonitor){
  'PASS actual Win3.1 VM native chains retire after selected lifecycle action; no normal-exit claim'
  return
 }
 if(!(Test-Path "$dest/PATCH/VMLOAD.BIN")){throw 'No guest API result'}
 $b=[IO.File]::ReadAllBytes("$dest/PATCH/VMLOAD.BIN")
 Copy-Item "$dest/PATCH/VMLOAD.BIN" "$task/runtime/VMLOAD.BIN"
 $result=[ordered]@{api=[BitConverter]::ToUInt32($b,0);signature=[BitConverter]::ToUInt32($b,4);vm=[BitConverter]::ToUInt32($b,8);driver=(Get-FileHash "$dest/PATCH/NTVDM64.386").Hash}
 $result|ConvertTo-Json|Set-Content "$task/runtime/vxd-result.json"
 if($InitializationFailure){
  $rollback=[IO.File]::ReadAllBytes("$task/initialization-rollback.bin")
  if($rollback.Length -ne 4 -or [BitConverter]::ToUInt32($rollback,0) -ne 1 -or $result.signature -eq 0x4e544d56){throw 'Initialization failure and actual IRQ rollback not proved'}
  'PASS injected arm failure, real guest rollback, released host IRQ/hook and normal Windows exit'
  return
 }
 if($result.signature -ne 0x4e544d56 -or !$result.vm){throw 'VxD API identity did not pass'}

 if($RetirementDriver){
  $rows=@(foreach($id in 'A','B'){
   $data=[IO.File]::ReadAllBytes("$dest/PATCH/$id.BIN")
   Copy-Item "$dest/PATCH/$id.BIN" "$task/runtime/$id.BIN"
   if($data.Length -ne 28 -or [Text.Encoding]::ASCII.GetString($data,0,4) -ne 'VRET'){throw 'Invalid retirement witness output'}
   [pscustomobject]@{name=$id;vm=[BitConverter]::ToUInt32($data,4);generation=[BitConverter]::ToUInt64($data,8);error=[BitConverter]::ToUInt32($data,16);blocked=[BitConverter]::ToUInt32($data,20);rejected=[BitConverter]::ToUInt32($data,24)}
  })
  $rows|ConvertTo-Json|Set-Content "$task/runtime/vm-retirement.json"
  if($rows[0].error -or $rows[1].error -or !$rows[0].vm -or !$rows[1].vm -or $rows[0].vm -eq $rows[1].vm -or $rows[1].blocked -ne 0x400 -or $rows[1].rejected -ne 1){throw 'Forced retirement/stale wake failed'}
  if($RetireCommand){
   if(!(Test-Path "$dest/PATCH/NATIVE.OK") -or (Get-Content "$dest/PATCH/NATIVE.OK" -Raw).Trim() -ne 'READY'){throw 'Native command execution before VM retirement not proved'}
   Copy-Item "$dest/PATCH/NATIVE.OK" "$task/runtime/NATIVE.OK"
   'PASS native command started before forced VM retirement through production ingress'
  }
  'PASS forced retirement of blocked VM, rejected late wake and normal Windows exit'
  if($Reuse){Confirm-Reuse $rows}
  return
 }

 $rows=@(foreach($id in 'A','B'){
  $data=[IO.File]::ReadAllBytes("$dest/PATCH/$id.BIN")
  Copy-Item "$dest/PATCH/$id.BIN" "$task/runtime/$id.BIN"
  $expectedBytes=if($Continuation){76}else{72}
  if($GuestCodepage){$expectedBytes+=8}
  if($GuestGridControl){$expectedBytes+=16}
  if($GuestGridSwitch){$expectedBytes+=2}
  if($UnreadInputImage){$expectedBytes+=8}
  if($VideoApplication){$expectedBytes+=10}
  if($Keyboard){$expectedBytes+=2}
  if($data.Length -ne $expectedBytes -or [Text.Encoding]::ASCII.GetString($data,0,4) -ne 'VMID'){throw 'Invalid witness output'}
  $row=[ordered]@{name=$id;signature=[BitConverter]::ToUInt32($data,4);vm=[BitConverter]::ToUInt32($data,8);generation=[BitConverter]::ToUInt64($data,12);status=[BitConverter]::ToUInt16($data,20);negativeStatus=[BitConverter]::ToUInt16($data,22);negativeResult=[BitConverter]::ToUInt32($data,24);start=[BitConverter]::ToUInt32($data,28);finish=[BitConverter]::ToUInt32($data,32)}
  if($row.signature -ne 0x4e544d56 -or !$row.vm -or !$row.generation -or ($row.status -band 1) -or !($row.negativeStatus -band 1) -or $row.negativeResult -ne 1){throw "Identity/negative API failed: $id"}
  $row.callback=[BitConverter]::ToUInt32($data,36)
  $row.callbackCount=[BitConverter]::ToUInt16($data,40)
  $row.callbackErrors=[BitConverter]::ToUInt16($data,42)
  if(!$row.callback -or $row.callbackCount -ne 160 -or $row.callbackErrors){throw "Callback identity/stack/register/flags failed: $id"}
  $row.waitCount=[BitConverter]::ToUInt16($data,44)
  $row.waitErrors=[BitConverter]::ToUInt16($data,46)
  if($row.waitCount -ne 3 -or $row.waitErrors){throw "Counted precompletion/stale generation failed: $id"}
  $row.pairCount=[BitConverter]::ToUInt16($data,48)
  $row.pairErrors=[BitConverter]::ToUInt16($data,50)
  if($row.pairCount -ne 1 -or $row.pairErrors){throw "Blocked cross-VM wait/wake failed: $id"}
  $row.notificationPublished=[BitConverter]::ToUInt64($data,52)
  $row.notificationSeen=[BitConverter]::ToUInt64($data,60)
  $row.notificationIrq=[BitConverter]::ToUInt16($data,68)
  $row.notificationErrors=[BitConverter]::ToUInt16($data,70)
  if(!$row.notificationPublished -or $row.notificationSeen -lt $row.notificationPublished -or $row.notificationIrq -gt 15 -or $row.notificationErrors){throw "Actual PIC/VPICD notification failed: $id"}
  if($Continuation){
   if($GuestCodepage){Write-Host "$id codepage stage/actual/result/cell=$(@(0..3|ForEach-Object{[BitConverter]::ToUInt16($data,76+2*$_)}) -join ',')"}
   if($VideoApplication){
    $video=@(0..4|ForEach-Object{[BitConverter]::ToUInt16($data,76+2*$_)})
    Write-Host "$id VIDEO stage/samples/height/offset=$($video -join ',')"
   }
   if($UnreadInputImage){
    $inputState=@(0..3|ForEach-Object{[BitConverter]::ToUInt16($data,76+2*$_)})
    Write-Host "$id unread stage/index/actual/expected=$($inputState -join ',')"
   }
   $row.continuationCount=[BitConverter]::ToUInt16($data,72)
   $row.continuationErrors=[BitConverter]::ToUInt16($data,74)
   if($GuestGridControl){Write-Host ("{0} grid stage={1} return={2:X8} row={3} height={4}" -f $id,[BitConverter]::ToUInt16($data,76),[BitConverter]::ToUInt32($data,78),[BitConverter]::ToUInt16($data,82),[BitConverter]::ToUInt16($data,84))}
   if($GuestGridControl){
    if($GuestGridSwitch){
     $row.gridConfigurations=[BitConverter]::ToUInt16($data,92)
     if($row.gridConfigurations -ne 3){throw "Guest grid transitions incomplete: $id"}
    }
    $row.fontNonzeroBytes=[BitConverter]::ToUInt16($data,86)
    $row.palettePreservationChecks=[BitConverter]::ToUInt16($data,90)
    if($row.palettePreservationChecks -ne 3){throw "Guest palette preservation not proved: $id"}
    $row.fontPreservationChecks=[BitConverter]::ToUInt16($data,88)
    Write-Host "$id actual font nonzero=$($row.fontNonzeroBytes) preservation-checks=$($row.fontPreservationChecks) palette-checks=$($row.palettePreservationChecks)"
    if(!$row.fontNonzeroBytes -or $row.fontPreservationChecks -ne 3){throw "Actual nonempty guest glyph preservation not proved: $id"}
   }
   $expectedContinuations=if($DirectImageOnly){1}elseif($ProductionComspecImage){1}elseif($ProductionNative){2}else{3}
   if($row.continuationCount -ne $expectedContinuations -or $row.continuationErrors){throw "Detached BOP continuation state failed: $id"}
  }
  if($Keyboard){
   $row.keyboard=[BitConverter]::ToUInt16($data,$expectedBytes-2)
   $expectedKey=if($id -eq 'A'){if($ConsumeKeyboard){0}else{0x1e61}}else{0x3062}
   if($row.keyboard -ne $expectedKey){throw "Guest keyboard calibration failed: $id got $($row.keyboard)"}
  }
  [pscustomobject]$row
 })
 $rows|ConvertTo-Json|Set-Content "$task/runtime/vm-pair.json"
 if($BlockedKeyboard){
  $trace=@(Get-Content "$task/continuation-trace.txt")
  $blocked=-1;$sent=-1;$wake=-1;$target=''
  for($i=0;$i -lt $trace.Count;++$i){
   if($trace[$i] -match '^18 ([0-9a-f]{8}) ([0-9a-f]{8})$' -and $blocked -lt 0){
    if(!([Convert]::ToUInt32($Matches[2],16) -band 0x400)){throw 'Stimulus target was not blocked'}
    $blocked=$i;$target=$Matches[1]
   }
   if($blocked -ge 0 -and $sent -lt 0 -and $trace[$i] -match '^17 \w+ 00000041$'){$sent=$i}
   if($sent -ge 0 -and $trace[$i] -match '^19 '){$wake=$i;break}
  }
  if($blocked -lt 0 -or $sent -le $blocked -or $wake -le $sent){throw 'Missing blocked/stimulus/wake ordering'}
  $before=@()
  if($wake -gt $sent+1){$before=@($trace[($sent+1)..($wake-1)]|Where-Object{$_ -match "^1033 $target "})}
  if($ConsumeKeyboard){
   $accepted=@($trace|Where-Object{$_ -match '^22 '})
   if($accepted.Count -ne 2 -or $accepted[0] -ne "22 $target 0000001e" -or
      $accepted[1] -ne "22 $target 0000009e"){throw 'Exact target make/break consumption not proved'}
  }
  [ordered]@{target=$target;blocked=$blocked;stimulus=$sent;firstHostWake=$wake;
   irq1BeforeHostWake=$before.Count;traceSha256=(Get-FileHash "$task/continuation-trace.txt").Hash}|
   ConvertTo-Json|Set-Content "$task/runtime/blocked-keyboard.json"
 }
 # These INT1A intervals start at .timing AFTER commands and peer wake;
 # they are not VM lifetime intervals. Requiring their overlap rejects valid
 # scheduling. The blocked-peer signal requires both generations to be live.
 if($rows[0].vm -eq $rows[1].vm -or $rows[0].generation -eq $rows[1].generation -or
    @($rows|Where-Object {$_.pairCount -ne 1 -or $_.pairErrors}).Count){throw 'Distinct live VM identities and blocked-peer wake not proved'}
 'PASS two concurrent DOS VMs, distinct identity/generation, negative API and 320 callback identity/stack/register/flags checks'
 if($NestedCommand){
  foreach($id in 'A','B'){
   $cells=[IO.File]::ReadAllBytes("$dest/PATCH/$id.TXT")
   Copy-Item "$dest/PATCH/$id.TXT" "$task/runtime/$id.TXT"
   if($cells.Length -ne 4000){throw 'Nested text extent mismatch'}
   $chars=[byte[]]::new(2000)
   for($i=0;$i -lt 2000;$i++){$chars[$i]=$cells[2*$i]}
   $screen=[Text.Encoding]::ASCII.GetString($chars)
   [IO.File]::WriteAllText("$task/runtime/$id.text.txt",$screen)
   if($ReentrantCommand -and !$screen.Contains('command /c cmd /c mem')){throw "Reentrant command line absent in VM $id"}
   if($NestedMapImage){
    $nativeResult=if($NestedMapMissing){51}elseif($id -eq 'A'){37}else{38}
    if(!$screen.Contains("NESTED-RC=$nativeResult")){throw "Inner mapped exit not returned to VM $id"}
    $marker="$NestedMapRoot/NEST$id.OK"
    if($NestedMapMissing){
     if($screen.Contains("NESTED-MAP-$id") -or (Test-Path $marker)){throw 'Missing input produced a false success'}
    }else{
     if(!$screen.Contains("NESTED-MAP-$id") -or [IO.File]::ReadAllText($marker) -cne "NESTED-MAP-$id`r`n"){throw "Inner mapped output mismatch: $id"}
     Copy-Item $marker "$task/runtime/NEST$id.OK"
    }
   }elseif($NestedRedirect){
    $redirect=Join-Path "$directoryRoot/V$id" 'result.txt'
    $text=[IO.File]::ReadAllText($redirect)
    Copy-Item -LiteralPath $redirect -Destination "$task/runtime/$id.redirect.txt"
    if($text -notmatch 'bytes total conventional memory' -or $text -notmatch 'largest executable program size' -or
       $text -notmatch "(?m)^$id\s*$"){throw "Nested redirect/append content invalid in VM $id"}
    if($screen -notmatch 'bytes total conventional memory'){throw "Nested pipe output absent in VM $id"}
   } elseif($screen -notmatch 'bytes total conventional memory' -or $screen -notmatch 'largest executable program size'){throw "Actual MEM output not returned to VM $id"}
  }
  if($NestedMapMissing){'PASS missing inner DOS input returns51 without success markers, outer guests restored'}
  elseif($NestedMapImage){'PASS inner mapped DOS read/write, distinct exit codes and outer guest restoration in both VMs'}
  else{'PASS nested MEM output actually returned to both guest VMs before EXIT'}
 }
 if($UnreadInputImage){
  foreach($id in 'A','B'){foreach($round in '0','1'){
   $record="$dest/PATCH/INPUT-$id-$round.txt"
   $first=Get-Content $record -TotalCount 1
   $count=if($UnreadInputMode -eq 'sequence'){40}else{2}
   if($first -notmatch "synthetic-unread=$UnreadInputMode .*requested=$count written=$count .*error=0$"){throw "Native unread records not proved: $id/$round"}
   Copy-Item $record "$task/runtime/INPUT-$id-$round.txt"
  }}
  "PASS real native unread-input $UnreadInputMode returned through guest BIOS peek/read in both VMs and both command rounds"
 }
 if($ProductionComspecImage){'PASS production 54:0A with short-lived test COMSPEC in both DOS VMs; interactive input untested'}
 elseif($DirectImageOnly){'PASS direct image 54:08 AH=0 in both DOS VMs; shell branches untested'}
 elseif($ProductionNative){'PASS production native 54:08 AH=0/AH=1 in both DOS VMs; guest input and 54:0A untested'}
 elseif($RealCommand){'PASS real native 54:08 AH=0/AH=1 and 54:0A in both DOS VMs; 0A input is provider stimulus, full guest I/O untested'}
 elseif($Continuation){'PASS 54:08 AH=0/AH=1 and 54:0A in both actual DOS VMs; diagnostic results only'}
 if($Reuse){Confirm-Reuse $rows}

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
