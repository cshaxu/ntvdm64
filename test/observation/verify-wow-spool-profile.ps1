param(
    [string]$RepositoryRoot = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path,
    [Parameter(Mandatory)][string]$PackageRoot
)
$ErrorActionPreference = 'Stop'
# Read the approved XP companion from the selected staged package.
$source = Join-Path (Resolve-Path -LiteralPath $PackageRoot).Path 'system32/WINSPOOL.EXE'
$manifest = Get-Content -LiteralPath (Join-Path $RepositoryRoot 'assets/winnt-guest-manifest.json') -Raw | ConvertFrom-Json
$member = @($manifest.files | Where-Object path -eq 'WINNT/SYSTEM32/WINSPOOL.EXE')
if ($member.Count -ne 1 -or (Get-FileHash -LiteralPath $source).Hash -ine $member[0].sha256) {
    throw 'Unrecognized XP WINSPOOL.EXE'
}
$bytes = [IO.File]::ReadAllBytes($source)
$ne = [BitConverter]::ToInt32($bytes, 0x3c)
if ($bytes.Length -ne $member[0].bytes -or [BitConverter]::ToUInt16($bytes, $ne) -ne 0x454e) {
    throw 'Unexpected WINSPOOL NE profile'
}
$moduleCount = [BitConverter]::ToUInt16($bytes, $ne + 0x1e)
$modules = $ne + [BitConverter]::ToUInt16($bytes, $ne + 0x28)
$names = $ne + [BitConverter]::ToUInt16($bytes, $ne + 0x2a)
if ($moduleCount -ne 1) { throw 'Unexpected WINSPOOL module dependencies' }
$name = $names + [BitConverter]::ToUInt16($bytes, $modules)
$dependency = [Text.Encoding]::ASCII.GetString($bytes, $name + 1, $bytes[$name])
if ($dependency -ne 'KERNEL') { throw 'WINSPOOL no longer imports only KERNEL' }
$segments = $ne + [BitConverter]::ToUInt16($bytes, $ne + 0x22)
$code = [BitConverter]::ToUInt16($bytes, $segments) -shl [BitConverter]::ToUInt16($bytes, $ne + 0x32)
# Own retained map/LST: argument sizes and original DGDI function numbers.
foreach ($row in @(@(0x10, '6A-0C-68-00-00-68-C4-01'),
                   @(0x1d, '6A-1A-68-00-00-68-C5-01'),
                   @(0x2a, '6A-12-68-00-00-68-C6-01'))) {
    if ([BitConverter]::ToString($bytes, $code + $row[0], 8) -ne $row[1]) {
        throw 'Original spool thunk ABI mismatch'
    }
}
# Entry 0x37 has the original cProc prologue; int 3 is at 0x41 (LST line 133).
if ($bytes[$code + 0x41] -ne 0xcc) { throw 'Original ExtTextOut limitation changed' }
[pscustomobject]@{
    result = 'XP_WINSPOOL_NE_PROFILE_OK'; source = $source
    sha256 = $member[0].sha256; bytes = $bytes.Length
    role = 'immutable original WOW16 printing facade'; imports = @($dependency)
    limitations = @('Original ExtTextOut export executes int 3; not repaired or accepted as functional')
} | ConvertTo-Json -Depth 3
