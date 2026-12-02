param(
    [string]$GuestUser = 'O:/winnt/system32/USER.EXE',
    [string]$RepositoryRoot = (Resolve-Path "$PSScriptRoot/../..").Path
)
$ErrorActionPreference = 'Stop'
$profile = Get-Content -Raw -LiteralPath (Join-Path $RepositoryRoot 'docs/etc/evidence/t485-s1/n023-user-guest-exports.json') | ConvertFrom-Json
if ((Get-FileHash -LiteralPath $GuestUser).Hash -ine $profile.sha256) { throw 'Unexpected XP USER.EXE identity' }
$bytes = [IO.File]::ReadAllBytes($GuestUser)
if (!$profile.exports.Count) { throw 'Empty XP USER export profile' }
foreach ($export in $profile.exports) {
    $span = [BitConverter]::ToString($bytes, $export.fileOffset, $export.hex.Length / 2).Replace('-','')
    if ($span -ine $export.hex) { throw "XP USER export differs: $($export.name)" }
}
[pscustomobject]@{ result='XP_USER_EXPORT_PROFILE_OK'; guestHash=$profile.sha256; exports=$profile.exports.Count } | ConvertTo-Json
