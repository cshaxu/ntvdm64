param([Parameter(Mandatory)][string]$RunRoot)
$ErrorActionPreference='Stop'
$repo=[IO.Path]::GetFullPath("$PSScriptRoot/../..")
$root=[IO.Path]::GetFullPath($RunRoot)
if(!$root.StartsWith("$repo\build\",[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $root)){throw 'Fresh build-owned output required'}
New-Item -ItemType Directory $root|Out-Null
# This producer test requires exclusive use of the addon build cache. It never
# publishes the comment-only candidates and restores both inputs in finally.
$inputs=@(foreach($name in 'fatadd.asm','fatadd.c'){
 $path="$repo/src/addon/fatadd/$name"
 @{path=$path;bytes=[IO.File]::ReadAllBytes($path);time=(Get-Item $path).LastWriteTimeUtc;hash=(Get-FileHash $path).Hash}
})
$marker='FATADD_BACKDATED_REBUILD'
try {
 foreach($input in $inputs){
  $suffix=if($input.path.EndsWith('.asm')){"`n; $marker`n"}else{"`n/* $marker */`n"}
  [IO.File]::WriteAllBytes($input.path,[byte[]]($input.bytes+[Text.Encoding]::ASCII.GetBytes($suffix)))
  (Get-Item $input.path).LastWriteTimeUtc=[DateTime]::SpecifyKind([DateTime]'2000-01-01',[DateTimeKind]::Utc)
 }
 & "$repo/tools/build-addon.cmd" fatadd *> "$root/backdated-build.log"
 if($LASTEXITCODE){throw 'Backdated candidate build failed'}
 if(!(Select-String -LiteralPath "$repo/build/.ninja/addon/fatadd/fatadd.lst" -SimpleMatch $marker -Quiet)){throw 'NASM did not consume the backdated source'}
 if(!(Select-String -LiteralPath "$root/backdated-build.log" -Pattern 'Building C object.*fatadd-vdd' -Quiet)){throw 'The child x86 producer did not recompile the backdated C input'}
} finally {
 foreach($input in $inputs){
  [IO.File]::WriteAllBytes($input.path,$input.bytes)
  (Get-Item $input.path).LastWriteTimeUtc=$input.time
 }
 & "$repo/tools/build-addon.cmd" fatadd *> "$root/restored-build.log"
 if($LASTEXITCODE){throw 'Restored producer build failed'}
 foreach($input in $inputs){if((Get-FileHash $input.path).Hash -ne $input.hash){throw 'Producer source restoration failed'}}
}
if(Select-String -LiteralPath "$repo/build/.ninja/addon/fatadd/fatadd.lst" -SimpleMatch $marker -Quiet){throw 'Restored source did not rebuild the SYS'}
@{asmRebuilt=$true;cRecompiled=$true;sourcesRestored=$true;published=$false}|ConvertTo-Json|Set-Content "$root/result.json"
'PASS backdated ASM and C inputs rebuild their real producer outputs; sources restored'
