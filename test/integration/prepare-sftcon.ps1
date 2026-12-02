[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutputRoot)

$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$out=([IO.Path]::GetFullPath($OutputRoot)).TrimEnd('\')
if(!$out.StartsWith($repo+'\build\',[StringComparison]::OrdinalIgnoreCase) -or
    !(Test-Path -LiteralPath $out -PathType Container) -or (Test-Path -LiteralPath "$out/probe-build.log")){
    throw 'Require a build-owned output with a fresh probe build log'
}
& "$repo/tools/build-fixtures.cmd" x86 guest-api *> "$out/probe-build.log"
if($LASTEXITCODE){throw 'SFTCON guest witness build failed'}

$release=Join-Path $repo 'assets/release'
$manifest=Get-Content "$release/addon-manifest.json" -Raw | ConvertFrom-Json
$files=@("$repo/build/.ninja/fixtures-x86/guest-probes/api/SFTTEST.COM")
foreach($name in 'KRNLEXEC.SYS','SFTCON.SYS'){
    $records=@($manifest.drivers | Where-Object file -eq $name)
    $file=Join-Path $release $name
    if($records.Count -ne 1 -or (Get-FileHash -LiteralPath $file).Hash -ne $records[0].sha256){
        throw "Released driver identity mismatch: $name"
    }
    $copy=Join-Path $out $name
    [IO.File]::Copy($file,$copy)
    if((Get-FileHash -LiteralPath $copy).Hash -ne $records[0].sha256){throw "Staged driver identity mismatch: $name"}
    $files+=$copy
}
Get-FileHash -LiteralPath $files | Export-Csv -NoTypeInformation "$out/inputs.csv"
$files
