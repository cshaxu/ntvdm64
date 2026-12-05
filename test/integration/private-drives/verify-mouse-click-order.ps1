param([Parameter(Mandatory)][string]$InstalledRoot,
      [Parameter(Mandatory)][string]$PackageRoot,
      [Parameter(Mandatory)][string]$OutputRoot,
      [ValidateSet('0','1')][string]$DosMode='1')
# Normalized frontend input, not raw RDP transport. Original CALC is the target.
$ErrorActionPreference='Stop'
$repo=[IO.Path]::GetFullPath("$PSScriptRoot/../../..")
$out=[IO.Path]::GetFullPath($OutputRoot)
if(!$out.StartsWith("$repo\build\",[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $out)){throw 'Fresh build-owned output required'}
New-Item -ItemType Directory $out|Out-Null
$probe="$repo/build/.ninja/fixtures-x64/mouse-tools/probe.exe"
$hook="$repo/build/.ninja/fixtures-x64/mouse-tools/mouse-hook.dll"
$surface="$repo/build/.ninja/fixtures-x64/mouse-tools/surface.exe"
$witness="$repo/build/.ninja/fixtures-x86/win95-mouse_click/MCLICK.EXE"
@($probe,$hook,$surface,$witness)|Get-FileHash|ConvertTo-Json|Set-Content "$out/inputs.json"
$start=[Diagnostics.ProcessStartInfo]::new('pwsh');$start.UseShellExecute=$false;$start.CreateNoWindow=$true
foreach($a in @('-NoProfile','-File',"$PSScriptRoot/run-setup-stage2.ps1",'-InstalledRoot',$InstalledRoot,'-PackageRoot',$PackageRoot,'-CompatDriver',"$repo/assets/release/compat95.sys",'-WitnessExe',$witness,'-PackageProfile','-SourcePackage','-IgnoreSerialWarnings','-ManualWitness','-Relaunch','-DosMode',$DosMode,'-OutputRoot',"$out/run",'-TimeoutMs','420000')){$start.ArgumentList.Add($a)}
$runner=[Diagnostics.Process]::Start($start);$owner=$null
try {
 $deadline=[DateTime]::UtcNow.AddSeconds(360)
 while(!(Test-Path "$out/run/run.json")){if($runner.HasExited -or [DateTime]::UtcNow -gt $deadline){throw 'Guest runner did not start'};Start-Sleep -Milliseconds 250}
 $owner=Get-Content "$out/run/run.json" -Raw|ConvertFrom-Json
 $stage=(Get-Content "$out/run/stage.txt" -Raw).Trim();$state="$stage/drivec/CALCST.BIN"
 function State {
  try{$b=[IO.File]::ReadAllBytes($state);if($b.Length-ne40-or[BitConverter]::ToUInt32($b,0)-ne0x43414c43){return $null};return ,@(0..9|ForEach-Object {[BitConverter]::ToUInt32($b,4*$_)})}catch{return $null}
 }
 do {
  $front=@(Get-CimInstance Win32_Process -Filter "Name='ntcon.exe'"|Where-Object {$_.ExecutablePath -ieq "$stage\system32\ntcon.exe"})
  if($runner.HasExited -or [DateTime]::UtcNow -gt $deadline){throw 'No owned frontend'}
  if(!$front.Count){Start-Sleep -Milliseconds 250}
 }while(!$front.Count)
 if($front.Count-ne1){throw 'Expected one owned frontend'}
 $fp=$front[0].ProcessId;$desktop="NTVDMConsoleTest-$($owner.pid)"
 # Launch from the settled shell, as in the reproduced original scenario.
 # This startup allowance does not pace the quick mouse pair itself.
 Start-Sleep -Seconds 60
 & $surface $fp $desktop "$out/before-launch.bmp"
 if($LASTEXITCODE){throw 'No pre-launch frame'}
 function RawKey($name,$scan,$value,$down,$mods=0){& $probe $fp $desktop $hook --key $scan $value $down $mods "$out/key-$name-$down.txt";if($LASTEXITCODE){throw "Key failed: $name"}}
 function Key($name,$scan,$value,$mods=0){RawKey $name $scan $value 1 $mods;RawKey $name $scan $value 0 $mods}
 Key 'welcome' 1 196609
 RawKey 'ctrl' 29 196612 1 1;Key 'start' 1 196609 1;RawKey 'ctrl' 29 196612 0
 Start-Sleep -Milliseconds 350;Key 'run' 19 82;Start-Sleep -Milliseconds 350
 $drive=([IO.File]::ReadAllText("$stage/drivec/WINDOWS/PATCH/ROOT.DOS")).Trim().Substring(0,1)
 $scans=@{A=30;B=48;C=46;D=32;E=18;F=33;G=34;H=35;I=23;J=36;K=37;L=38;M=50;N=49;O=24;P=25;Q=16;R=19;S=31;T=20;U=22;V=47;W=17;X=45;Y=21;Z=44}
 Key 'drive' $scans[$drive] ([int][char]$drive)
 RawKey 'shift' 42 196611 1 4;Key 'colon' 39 59 4;RawKey 'shift' 42 196611 0
 Key 'slash' 43 92
 foreach($ch in 'WITNESS.EXE'.ToCharArray()){if($ch-eq'.'){Key 'dot' 52 46}else{Key "letter-$ch" $scans[[string]$ch] ([int]$ch)}}
 Key 'enter' 28 131073
 while(!($s=State) -or !$s[3]){if($runner.HasExited -or [DateTime]::UtcNow -gt $deadline){throw 'No live calculator witness'};Start-Sleep -Milliseconds 250}
 function InputEvent($tag,$dx,$dy,$buttons){& $probe $fp $desktop $hook $dx $dy $buttons "$out/$tag-input.txt";if($LASTEXITCODE){throw "Input failed: $tag"}}
 function Snapshot($tag,$expected){Start-Sleep -Milliseconds 500;$r=State;if(!$r-or!$r[3]-or$r[2]-ne$expected){throw "Wrong button state after $tag"};$r|ConvertTo-Json|Set-Content "$out/$tag-state.json";& $surface $fp $desktop "$out/$tag.bmp";if($LASTEXITCODE){throw "Missing frame: $tag"}}
 InputEvent 'enter' 0 0 0;Start-Sleep -Milliseconds 300
 $s=State;InputEvent 'corner' $s[8] $s[9] 0;Start-Sleep -Milliseconds 300
 $s=State;InputEvent 'target' ([int]$s[6]-[int]$s[4]) ([int]$s[7]-[int]$s[5]) 0;Start-Sleep -Milliseconds 300
 $s=State;InputEvent 'correct' ([int]$s[6]-[int]$s[4]) ([int]$s[7]-[int]$s[5]) 0
 Snapshot 'before' 0
 1..6|ForEach-Object {InputEvent "quick$_" '--click' 0 1;Snapshot "quick$_" 0}
 InputEvent 'held-down' 0 0 1;Snapshot 'held-down' 1
 Start-Sleep -Milliseconds 500;InputEvent 'held-up' 0 0 0;Snapshot 'held-up' 0
 Copy-Item "$stage/drivec/CALCLOG.TXT" "$out/calculator.txt"
 if([IO.File]::ReadAllText("$out/calculator.txt") -notmatch 'display=\s*7777777\.?(\r?\n|$)'){throw 'Calculator did not receive all seven clicks'}
 Get-FileHash "$stage/system32/ntvdm.exe"|ConvertTo-Json|Set-Content "$out/tested-worker.json"
 @{passed=$true;quickPairs=6;heldPairs=1;display='7777777';dosMode=$DosMode;scope='Normalized input; real calculator; not raw RDP or normal shutdown'}|ConvertTo-Json|Set-Content "$out/result.json"
} finally {
 if($owner){Stop-Process -Id $owner.pid -ErrorAction SilentlyContinue}
 if(!$runner.WaitForExit(60000)){throw 'Runner cleanup did not finish; preserve owned scope'}
 $runner.Dispose()
 if(Test-Path "$out/run/cleanup.json"){Copy-Item "$out/run/cleanup.json" "$out/cleanup.json"}
}