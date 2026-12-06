param(
    [ValidateSet('Alias','Subclass','Create','Bitmap','Lock','Input','Class','Cleanup','All')]
    [string]$Group = 'All',
    [string]$RepositoryRoot = (Resolve-Path "$PSScriptRoot/../..").Path
)
$ErrorActionPreference = 'Stop'
$cases = [ordered]@{
    Alias = @('standard-class','class-query')
    Subclass = @('window-procedure','class-procedure')
    Create = @('native-creation','creation-unwind')
    Bitmap = @('bitmap')
    Lock = @('retirement-lock','callback-graph')
    Input = @('input-lifetime')
    Class = @('class-client','class-lifetime')
    Cleanup = @('process-retirement','window-reclaim')
}
$root = Join-Path $RepositoryRoot ('build/xp-observation/' + [guid]::NewGuid())
$null = New-Item -ItemType Directory $root
$groups = if ($Group -eq 'All') { $cases.Keys } else { $Group }
$failed = @()
foreach ($key in $groups) {
    foreach ($name in $cases[$key]) {
        $arguments = @{ BuildRoot = (Join-Path $root $name) }
        try {
            $LASTEXITCODE = 0
            switch ($name) {
                'bitmap' { & node "$PSScriptRoot/verify-native-contracts.mjs" --suite wow-bitmap --output-root $arguments.BuildRoot }
                'input-lifetime' { & node "$PSScriptRoot/verify-native-contracts.mjs" --suite native-input-contracts --only membership,terminal --output-root $arguments.BuildRoot }
                default {
                    switch ($name) {
                        'creation-unwind' { $arguments.Case = 'native-creation'; $arguments.CreationUnwind = $true }
                        'retirement-lock' { $arguments.RetirementLockProbe = $true }
                        'callback-graph' { $arguments.Case = 'window-borrow'; $arguments.CallbackGraphOverlap = $true }
                        default { $arguments.Case = $name }
                    }
                    & "$PSScriptRoot/verify-wow-task-lifecycle.ps1" @arguments
                }
            }
            if ($LASTEXITCODE) { throw "Driver exit code $LASTEXITCODE" }
            Write-Output "PASS $name"
        } catch {
            $failed += $name
            Write-Warning "$name failed: $_"
        }
    }
}
if ($failed.Count) { throw "Failed: $($failed -join ', '). Logs: $root" }
