[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Patcher,
    [Parameter(Mandatory)][string]$Original,
    [Parameter(Mandatory)][string]$OutputRoot
)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
$output=[IO.Path]::GetFullPath($OutputRoot)
if(!$output.StartsWith("$repo\build\",[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $output)){throw 'Fresh repository build output required'}
$originalPath=(Resolve-Path $Original).Path
$before=(Get-FileHash $originalPath).Hash
if($before -cne '209F29406247807C4193BFC443661A003B69F9391C11BB0B4E4F8A60AEFBE2B0'){throw 'This test requires the registered original RMM'}
New-Item -ItemType Directory $output|Out-Null
# The binding feature is retired. Keep this entry as a no-mutation regression.
foreach($mode in 'prepare-rmm','restore-rmm'){
 $destination=Join-Path $output ($mode+'.pdr')
 & $Patcher $mode $originalPath $destination 2>$null
 if($LASTEXITCODE -ne 64 -or (Test-Path $destination)){throw "Retired RMM operation accepted: $mode"}
 & $Patcher $mode $originalPath $originalPath 2>$null
 if($LASTEXITCODE -ne 64){throw "Retired in-place operation accepted: $mode"}
 if((Get-FileHash $originalPath).Hash -ne $before){throw 'Original input changed'}
}
[ordered]@{result='pass';patcher=(Get-FileHash $Patcher).Hash;original=$before;checks='retired prepare/restore return 64, no output, in-place rejection, source preservation';runtimeCoverage=$false}|ConvertTo-Json|Set-Content "$output/result.json"
