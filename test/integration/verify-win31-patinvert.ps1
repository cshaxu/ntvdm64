param(
 [Parameter(Mandatory)][string]$PackageRoot,
 [Parameter(Mandatory)][string]$InstallSource,
 [Parameter(Mandatory)][string]$InstallRoot,
 [Parameter(Mandatory)][string]$VgaDriver,
 [Parameter(Mandatory)][string]$Observer,
 [Parameter(Mandatory)][string]$OutputRoot,
 [ValidateSet('standard-installed','standard-mini-vga','enhanced-installed')]
 [string[]]$Variants=@('standard-installed','standard-mini-vga','enhanced-installed')
)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
Set-Location $repo
$out=[IO.Path]::GetFullPath($OutputRoot)
if(Test-Path $out){throw 'Fresh output required'}
$vga=(Resolve-Path $VgaDriver).Path
# Accept only the independently recorded Mini-Windows VGA fixture identity.
if((Get-FileHash $vga).Hash -ne '53312ED013BDA513C74E33659F4EE7D1B4F2B1CF1A06AED672432A8FBC4A820A'){throw 'Unexpected original VGA driver'}
$probe="$repo/build/.ninja/fixtures-x64/guest-probes/win31-matrix/PATINV.EXE"
if(!(Test-Path $probe)){throw 'Build tools/build-fixtures.cmd x64 win31-matrix first'}
. "$PSScriptRoot/../observation/isolated_package_cleanup.ps1"
$copy=New-GuestProbeCopy -Version 31 -DriverImage assets/release/NTVDM64.386 -InstanceDriver assets/release/INSIGNIA.386 -InstallSource $InstallSource -InstallRoot $InstallRoot -OutputRoot $out
$root=$copy.Destination
$results=@()
try {
 $image=[IO.File]::ReadAllBytes($probe)
 $text=[Text.Encoding]::ASCII.GetString($image)
 $offset=$text.IndexOf('@W31_PIXEL_PATH@',[StringComparison]::Ordinal)
 if($offset -lt 0 -or $text.IndexOf('@W31_PIXEL_PATH@',$offset+1,[StringComparison]::Ordinal) -ge 0){throw 'Pixel path field must occur once'}
 $pathBytes=[Text.Encoding]::ASCII.GetBytes("$root\PATCH\PIXELS.BIN")
 if($pathBytes.Length -ge 128){throw 'Pixel path exceeds probe field'}
 [Array]::Clear($image,$offset,128)
 [Array]::Copy($pathBytes,0,$image,$offset,$pathBytes.Length)
 $probe="$out/PATINV.EXE"
 [IO.File]::WriteAllBytes($probe,$image)
 Copy-Item "$root/SYSTEM.INI" "$out/original-system.ini"
 & tools/test/prepare-win31-matrix.cmd launch $root $out 0 0 none 0
 if($LASTEXITCODE){throw 'Profile preparation failed'}
 foreach($variant in $Variants){
  Copy-Item "$out/original-system.ini" "$root/SYSTEM.INI"
  $enhanced=$variant -eq 'enhanced-installed'
  & assets/release/PIF.EXE update "$root/PATCH/WIN.PIF" --arguments $(if($enhanced){'/3'}else{'/s'})
  if($LASTEXITCODE){throw 'PIF update failed'}
  if($variant -eq 'standard-mini-vga'){
   Copy-Item $vga "$root/SYSTEM/VGAMINI.DRV"
   & assets/release/INI.EXE "$root/SYSTEM.INI" "$out/mini-system.ini" set boot display.drv VGAMINI.DRV
   if($LASTEXITCODE){throw 'Display selection failed'}
   Copy-Item "$out/mini-system.ini" "$root/SYSTEM.INI"
  }
  $pixels="$root/PATCH/PIXELS.BIN"
  if(Test-Path $pixels){Remove-Item -LiteralPath $pixels}
  $case=if($enhanced){'386-dosonly0'}else{'std-dosonly0'}
  & "$PSScriptRoot/win31_runtime_matrix_test.ps1" -PackageRoot $PackageRoot -InstallRoot $root -Observer $Observer -OutputRoot "$out/$variant" -WindowsProbeImage $probe -TimeoutMs 60000 -Cases $case -PreparedProfile
  $bytes=[IO.File]::ReadAllBytes($pixels)
  if($bytes.Length -ne 4096){throw 'Incomplete pixel witness'}
  Copy-Item $pixels "$out/$variant-pixels.bin"
  $index=0
  foreach($width in @(1,2,3,8)){foreach($x in 8..15){foreach($pixel in 0..31){
   $expected=if($pixel -ge $x -and $pixel -lt ($x+$width)){0}else{0x00ffffff}
   $actual=[BitConverter]::ToUInt32($bytes,$index)
   if($actual -ne $expected){throw "$variant width=$width x=$x pixel=$pixel expected=$expected actual=$actual"}
   $index+=4
  }}}
  $results+= [ordered]@{variant=$variant;rectangles=32;pixels=1024;passed=$true;sha256=(Get-FileHash $pixels).Hash}
  $results|ConvertTo-Json -Depth 4|Set-Content "$out/result.json"
 }
 $results|ConvertTo-Json -Depth 4|Set-Content "$out/result.json"
} finally {
 . "$repo/test/observation/isolated_package_cleanup.ps1"
 Remove-OwnedGuestProbeCopy $root $out $copy.Source
}
