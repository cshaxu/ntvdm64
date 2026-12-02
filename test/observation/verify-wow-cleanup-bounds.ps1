param(
    [string]$RepositoryRoot = (Resolve-Path "$PSScriptRoot/../..").Path,
    [string]$XpRoot = 'O:/repos.external/winxpscodes'
)
$ErrorActionPreference = 'Stop'
$path = 'windows/core/ntuser/kernel/cleanup.c'
$xp = (& git -C $XpRoot cat-file blob "a2f6d7c93aa4f11efc51147566d5961c59a8ef89:Source/XPSP1/NT/$path") -join "`n"
if ($LASTEXITCODE) { throw 'Pinned XP cleanup unavailable' }
$owner = Get-Content -LiteralPath (Join-Path $RepositoryRoot "src/non-mvdm/$path") -Raw
$fields = Get-Content -LiteralPath (Join-Path $RepositoryRoot 'src/compat/include/wow_cleanup_bindings.h') -Raw
foreach ($contract in @('for (iSel = ICLS_BUTTON; iSel < ICLS_MAX; iSel++)','if (iSel == ICLS_MAX)')) {
    if (!$xp.Contains($contract) -or !$owner.Contains($contract)) { throw "XP class lookup bound changed: $contract" }
}
$limit = [regex]::Match($owner,'(?m)^#define ICLS_MAX (\d+)\s*$')
$xpUser = (& git -C $XpRoot cat-file blob 'a2f6d7c93aa4f11efc51147566d5961c59a8ef89:Source/XPSP1/NT/windows/core/ntuser/inc/user.h') -join "`n"
if ($LASTEXITCODE) { throw 'Pinned XP class bounds unavailable' }
$xpLimit = [regex]::Match($xpUser,'(?m)^#define ICLS_MAX\s+(\d+)\b')
if (!$limit.Success -or !$xpLimit.Success -or $limit.Groups[1].Value -ne $xpLimit.Groups[1].Value) {
    throw 'Selected class limit differs from XP'
}
foreach ($array in @('atomSysClass','restore_procs')) {
    if (!$fields.Contains("${array}[$($limit.Groups[1].Value)];")) { throw "Class array extent differs: $array" }
}
if ([regex]::Matches($owner,'if \(!DestroyClass\(ppcls\)\)\s*\{\s*context->object_release_failed = TRUE;\s*return;').Count -ne 2) {
    throw 'Both failed unlink paths must stop traversal'
}
& "$PSScriptRoot/verify-wow-selected-fixtures.ps1" -RepositoryRoot $RepositoryRoot -Group Cleanup
