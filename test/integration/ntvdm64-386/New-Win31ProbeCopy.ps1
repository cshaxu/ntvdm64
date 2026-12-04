# Shared preparation for isolated Win3.1 integration probes.
[CmdletBinding()]
param(
 [Parameter(Mandatory)][string]$DriverImage,
 [Parameter(Mandatory)][string]$InstallSource,
 [Parameter(Mandatory)][string]$InstallRoot,
 [Parameter(Mandatory)][string]$OutputRoot,
 [string]$InterruptObserver,
 [string]$RetirementDriver,
 [string]$InstanceDriver,
 [string]$MouseDriver
)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../../..").Path
$task=[IO.Path]::GetFullPath($OutputRoot)
$source=(Resolve-Path -LiteralPath $InstallSource).Path.TrimEnd('\')
$dest=[IO.Path]::GetFullPath($InstallRoot).TrimEnd('\')
$DriverImage=(Resolve-Path -LiteralPath $DriverImage).Path
if(!$task.StartsWith($repo+'\build\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $task)){throw 'Fresh repository build output required'}
if(!$dest.StartsWith('O:\tmp\',[StringComparison]::OrdinalIgnoreCase) -or $dest -match '[^\x21-\x7e]' -or (Test-Path $dest) -or $dest.StartsWith($source+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Fresh, short, independent O:/tmp guest copy required'}
if(!(Test-Path "$source/WIN.COM") -or !(Test-Path "$source/SYSTEM.INI")){throw 'Installed Windows 3.1 source required'}
New-Item -ItemType Directory $task|Out-Null
# This is a background integration runner. It uses the established matrix
# desktop/scope and normal guest shutdown, never foreground input automation.
$original=@(Get-ChildItem $source -Force -Recurse -File | ForEach-Object {[ordered]@{path=$_.FullName.Substring($source.Length);sha256=(Get-FileHash $_.FullName).Hash}})
$original|ConvertTo-Json|Set-Content "$task/original.json"
try {
& "$repo/tools/test/copy-guest-probe.cmd" $source $dest $task *> "$task/copy.log"
if($LASTEXITCODE){throw 'Owned guest installation copy failed'}
$installedRoot=$source
if(Test-Path -LiteralPath "$dest/PROGMAN.INI") {
    $discovery=& "$repo/assets/release/WINPATH.EXE" discover 31 $dest
    if($LASTEXITCODE){throw 'Cannot establish copied Program Manager root'}
    $discovery|Set-Content "$task/installed-root.txt"
    $roots=@($discovery|Where-Object {$_ -like 'OLD_ROOT=*'})
    if($roots.Count -ne 1){throw 'Ambiguous copied Program Manager root'}
    $installedRoot=$roots[0].Substring(9)
}
& "$repo/tools/test/rebase-guest-paths.cmd" $dest $source $task 31 *> "$task/path-rebase.log"
if($LASTEXITCODE){throw 'Copied guest path preparation failed'}
if($installedRoot -ine $source) {
    & "$repo/tools/test/rebase-guest-paths.cmd" $dest $installedRoot $task 31 *> "$task/installed-root-rebase.log"
    if($LASTEXITCODE){throw 'Copied installed-root preparation failed'}
}
$driverArgs=@($DriverImage,$InstanceDriver,$InterruptObserver,$RetirementDriver,$MouseDriver) | ForEach-Object {if($_){(Resolve-Path -LiteralPath $_).Path}else{'-'}}
& "$repo/tools/test/prepare-guest-ini.cmd" $dest Drivers $task 31 @driverArgs *> "$task/driver-preparation.log"
if($LASTEXITCODE){throw 'Copied guest driver preparation failed'}
$targets=@('PATCH/NTVDM64.386','PATCH/INSIGNIA.386','PATCH/INTS.386','PATCH/RETIRE.386','SYSTEM/MOUSE.DRV')
for($i=0;$i -lt $driverArgs.Count;$i++){
 if($driverArgs[$i] -ne '-' -and (Get-FileHash $driverArgs[$i]).Hash -ne (Get-FileHash (Join-Path $dest $targets[$i])).Hash){throw 'Driver staging mismatch'}
}
if($InstanceDriver){
 [ordered]@{source=$driverArgs[1];sha256=(Get-FileHash $driverArgs[1]).Hash;installed=(Get-FileHash "$dest/PATCH/INSIGNIA.386").Hash}|
  ConvertTo-Json|Set-Content "$task/instance-driver.json"
}
if($MouseDriver){(Get-FileHash $driverArgs[4]).Hash|Set-Content "$task/mouse-driver.sha256"}

[pscustomobject]@{Task=$task; Source=$source; Destination=$dest; Original=$original}
} catch {
 $failure=$_
 . "$repo/test/observation/isolated_package_cleanup.ps1"
 try {Remove-OwnedGuestProbeCopy $dest $task $source} catch {Write-Warning "Guest copy retained: $($_.Exception.Message)"}
 throw $failure
}
