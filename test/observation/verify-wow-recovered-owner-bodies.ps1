param(
    [switch]$InputOnly,
    [switch]$ProbeOnly,
    [string]$XpRoot = 'O:/repos.external/winxpscodes',
    [string]$RepositoryRoot = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
)
$ErrorActionPreference = 'Stop'
if (!$InputOnly) {
    $xpProbe = @(git -C $XpRoot show 7e945f1167eb589f1d451d54b9a561877feceea9)
    if ($LASTEXITCODE) { throw 'Pinned XP probe blob unavailable' }
    $originalProbe = $xpProbe -join "`n"
    $mirrorProbe = [IO.File]::ReadAllText((Join-Path $RepositoryRoot 'src/non-mvdm/base/ntos/ex/probe.c'))
    $mirrorProbe = $mirrorProbe.Replace("`r`n", "`n")
    $marker = "VOID`nProbeForWrite ("
    if (!$originalProbe.Contains($marker) -or !$mirrorProbe.Contains($marker) -or
        $originalProbe.Substring($originalProbe.IndexOf($marker)).TrimEnd() -cne
        $mirrorProbe.Substring($mirrorProbe.IndexOf($marker)).TrimEnd()) {
        throw 'Unregistered XP-owner body change: ProbeForWrite / ProbeForRead'
    }
    Write-Output 'XP SP1 owner bodies verified: ProbeForWrite / ProbeForRead'
}
if ($ProbeOnly) { return }
& "$PSScriptRoot/verify-wow-selected-fixtures.ps1" -RepositoryRoot $RepositoryRoot -Group Input
if (!$InputOnly) {
    & "$PSScriptRoot/verify-wow-selected-fixtures.ps1" -RepositoryRoot $RepositoryRoot -Group Class
}
