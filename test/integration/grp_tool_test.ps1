param(
    [Parameter(Mandatory)][string]$Grp,
    [Parameter(Mandatory)][string]$FixtureRoot,
    [Parameter(Mandatory)][string]$BuildRoot
)

$ErrorActionPreference = 'Stop'
$grp = (Resolve-Path -LiteralPath $Grp).Path
$fixture = (Resolve-Path -LiteralPath $FixtureRoot).Path
$repo = (Resolve-Path "$PSScriptRoot/../..").Path
$build = [IO.Path]::GetFullPath($BuildRoot)
if (!$build.StartsWith((Join-Path $repo 'build')+'\',[StringComparison]::OrdinalIgnoreCase) -or
    (Test-Path -LiteralPath $build)) { throw 'Fresh build-owned evidence root required' }
Copy-Item -LiteralPath $fixture -Destination $build -Recurse -Force
$main = Join-Path $build 'MAIN.GRP'
$before = [IO.File]::ReadAllBytes($main)
$beforeTagOffset = [BitConverter]::ToUInt16($before, 6)
[byte[]]$beforeTag = @()
if ($beforeTagOffset -lt $before.Length) {
    $beforeTag = $before[$beforeTagOffset..($before.Length - 1)]
}
$beforeTagText = [Text.Encoding]::ASCII.GetString($beforeTag)
$beforeItems = @(& $grp show $main)
if ($LASTEXITCODE -ne 0) { throw 'Could not read source Program Manager items' }
$winfileItems = @($beforeItems | Where-Object {
    $_ -match '^ITEM[1-9][0-9]*=' -and
        [IO.Path]::GetFileName(($_ -split '=', 2)[1]) -ieq 'WINFILE.EXE'
})
if ($winfileItems.Count -ne 1) { throw 'Fixture must contain a unique WINFILE.EXE item' }
$winfileItem = ($winfileItems[0] -split '=', 2)[0]

$index=[int]($winfileItem.Substring(4))
& $grp set $main $index program (Join-Path $build 'WINFILE.EXE')
if ($LASTEXITCODE -ne 0) { throw "GRP field update failed: $LASTEXITCODE" }
$shown = & $grp get $main $index program
if ($LASTEXITCODE -ne 0 -or $shown -ne (Join-Path $build 'WINFILE.EXE')) { throw 'GRP field read failed' }
$bytes = [IO.File]::ReadAllBytes($main)
$afterTagOffset = [BitConverter]::ToUInt16($bytes, 6)
if ($afterTagOffset -le $beforeTagOffset) {
    throw 'GRP replacement did not make room before the Win3.1 tag records'
}
[byte[]]$afterTag = @()
if ($afterTagOffset -lt $bytes.Length) {
    $afterTag = $bytes[$afterTagOffset..($bytes.Length - 1)]
}
if (!$beforeTag.Length) {
    if ($afterTag.Length) { throw 'Tagless GRP acquired an unexpected tag suffix' }
} else {
    if ($afterTag.Length -lt 6 -or $beforeTag.Length -lt 6 -or
        [BitConverter]::ToString($afterTag[0..3]) -ne
        [BitConverter]::ToString($beforeTag[0..3])) {
        throw 'GRP replacement changed the leading tag identity'
    }
    if ([BitConverter]::ToUInt16($beforeTag, 0) -eq 0x8000 -and
        ($beforeTag.Length -lt 10 -or $afterTag.Length -lt 10 -or
         [BitConverter]::ToString($afterTag[0..9]) -ne
         [BitConverter]::ToString($beforeTag[0..9]))) {
        throw 'GRP replacement did not retain the Win3.1 tag header'
    }
}
[uint32]$checksum = 0
for ($offset = 0; $offset + 1 -lt $bytes.Length; $offset += 2) {
    $checksum = ($checksum + [uint32][BitConverter]::ToUInt16($bytes, $offset)) -band 0xffff
}
if ($checksum -ne 0) { throw 'GRP replacement did not preserve the PMCC checksum' }
$bytes[0] = 0
[IO.File]::WriteAllBytes((Join-Path $build 'INVALID.GRP'), $bytes)
$prior = $ErrorActionPreference
$ErrorActionPreference = 'Continue'
& $grp show (Join-Path $build 'INVALID.GRP') 2>$null
$invalid = $LASTEXITCODE
$ErrorActionPreference = $prior
if ($invalid -eq 0) { throw 'GRP show accepted malformed PMCC data' }
"PASS GRP explicit field update and PMCC rejection; source-tag-bytes=$($beforeTag.Length)"
