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
function Invoke-Binding($mode,$source,$destination,$success){
    $text=(& $Patcher $mode $source $destination 2>&1|Out-String)
    $code=$LASTEXITCODE
    Add-Content "$output/commands.txt" "$mode : exit=$code $text"
    if(($code -eq 0) -ne $success){throw "Unexpected $mode exit $code"}
}
Invoke-Binding prepare-rmm $originalPath "$output/patched.pdr" $true
Invoke-Binding prepare-rmm "$output/patched.pdr" "$output/repeated.pdr" $true
if((Get-FileHash "$output/patched.pdr").Hash -ne (Get-FileHash "$output/repeated.pdr").Hash){throw 'Preparation is not idempotent'}
Invoke-Binding restore-rmm "$output/patched.pdr" "$output/restored.pdr" $true
if((Get-FileHash "$output/restored.pdr").Hash -ne $before){throw 'Rollback is not byte-exact'}
Invoke-Binding restore-rmm "$output/restored.pdr" "$output/repeated-original.pdr" $true
$old=[IO.File]::ReadAllBytes($originalPath)
$new=[IO.File]::ReadAllBytes("$output/patched.pdr")
if($old.Length -ne $new.Length){throw 'RMM size changed'}
$expected=@(0x2686,0x2687)+@(0x26a9..0x26b7)
$actual=@(for($i=0;$i -lt $old.Length;$i++){if($old[$i] -ne $new[$i]){$i}})
if(($actual -join ',') -cne ($expected -join ',')){throw 'Changed bytes escaped the two registered ranges'}
Invoke-Binding prepare-rmm $originalPath "$output/patched.pdr" $false
Invoke-Binding prepare-rmm "$output/patched.pdr" "$output/patched.pdr" $false
if((Get-FileHash "$output/patched.pdr").Hash -cne 'B5D9CA8174402F3E53177FDB714A0069C26400DCAEE7975C6B9952B17474517B'){throw 'Rejected overwrite changed existing output'}
$old[0x2686]=$old[0x2686] -bxor 1
[IO.File]::WriteAllBytes("$output/unknown.pdr",$old)
Invoke-Binding prepare-rmm "$output/unknown.pdr" "$output/rejected.pdr" $false
Invoke-Binding restore-rmm "$output/unknown.pdr" "$output/rejected.pdr" $false
Invoke-Binding prepare-rmm "$output/absent.pdr" "$output/rejected.pdr" $false
if(Test-Path "$output/rejected.pdr"){throw 'Failure left output'}
if((Get-FileHash $originalPath).Hash -ne $before){throw 'Original input changed'}
[ordered]@{result='pass';patcher=(Get-FileHash $Patcher).Hash;original=$before;patched=(Get-FileHash "$output/patched.pdr").Hash;changedBytes=$actual.Count;checks='identity, two ranges, idempotence, exact reverse, existing/in-place output rejection, unknown/missing input rejection, source preservation';runtimeCoverage=$false}|ConvertTo-Json|Set-Content "$output/result.json"
