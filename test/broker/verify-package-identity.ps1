[CmdletBinding()]
param([Parameter(Mandatory)][string]$Fixture,[Parameter(Mandatory)][string]$OutputRoot,[string]$ScopeDll)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$root=[IO.Path]::GetFullPath($OutputRoot)
$build=[IO.Path]::GetFullPath((Join-Path $repo 'build'))+'\'
if(!$root.StartsWith($build,[StringComparison]::OrdinalIgnoreCase) -or (Test-Path -LiteralPath $root)) {
    throw 'Use a fresh build-owned fixture root'
}
$source=(Resolve-Path -LiteralPath $Fixture).Path
$moduleSource=if($ScopeDll){(Resolve-Path -LiteralPath $ScopeDll).Path}
# The broker requires these identity participants even when the release also
# contains VCDEX and VJOY. This synthetic fixture tests that broker contract.
$names=@('run16.exe','ntsrv.exe','ntcon.exe','ntvdm.exe','ntvwm.exe','ntmon.exe',
    'WOW32.DLL','VDMREDIR.DLL','nthook32.dll','nthook64.dll','NTVDMD.DLL')
$ids=@([guid]::NewGuid(),[guid]::NewGuid())
$results=@()
for($i=0;$i -lt 2;$i++) {
    $dir=Join-Path $root "package-$i"
    New-Item -ItemType Directory -Path $dir -Force | Out-Null
    $paths=@()
    foreach($name in @('identity-test.exe')+$names) {
        $path=Join-Path $dir $name
        Copy-Item -LiteralPath $source -Destination $path
        $paths+=$path
    }
    if($moduleSource) {
        $module=Join-Path $dir 'identity-provider.dll'
        Copy-Item -LiteralPath $moduleSource -Destination $module
        $paths+=$module
    }
    & "$repo/build/.ninja/build-tools/ntvdm-package-id.exe" (([guid]($ids[$i])).ToString()) $paths
    if($LASTEXITCODE){throw "Native package identity write failed ($LASTEXITCODE)"}
    $text=& (Join-Path $dir 'identity-test.exe') accept
    if($LASTEXITCODE){throw "Package $i rejected: $text"}
    $results+=($text -join '')
    if($moduleSource) {
        $moduleText=& $source accept $module
        if($LASTEXITCODE -or ($moduleText -join '') -cne $results[-1]){
            throw "Module from package $i did not select its own identity: $moduleText"
        }
    }
}
if($results[0] -eq $results[1]){throw 'Distinct package identities produced identical endpoints'}
$dir=Join-Path $root 'package-0'
Copy-Item -LiteralPath (Join-Path $root 'package-1/ntvdm.exe') -Destination (Join-Path $dir 'ntvdm.exe') -Force
$text=& (Join-Path $dir 'identity-test.exe') reject
if($LASTEXITCODE){throw "Mixed package not rejected: $text"}
if($moduleSource) {
    $module=Join-Path $dir 'identity-provider.dll'
    $moduleText=& $source reject $module
    if($LASTEXITCODE -or $moduleText -notcontains 'identity-error=1306'){
        throw "Mixed module package not rejected with ERROR_REVISION_MISMATCH: $moduleText"
    }
    'PASS DLL scope uses the module package instead of its foreign host executable'
}
Copy-Item -LiteralPath $source -Destination (Join-Path $dir 'ntvdm.exe') -Force
$text=& (Join-Path $dir 'identity-test.exe') reject
if($LASTEXITCODE){throw "Missing resource not rejected: $text"}
$results
'PASS separate package IDs, mixed-component rejection, missing-resource rejection'
