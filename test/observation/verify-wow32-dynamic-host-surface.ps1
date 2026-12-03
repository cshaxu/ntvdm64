param(
    [Parameter(Mandatory = $true)]
    [string]$RepositoryRoot,
    [string]$Dumpbin = 'dumpbin.exe'
)

$ErrorActionPreference = 'Stop'

function Get-DumpbinText {
    param([string]$Dumpbin, [string]$Path)
    if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) { throw "Missing host dependency: $Path" }
    $text = & $Dumpbin /exports $Path
    if ($LASTEXITCODE) { throw "Unable to inspect exports: $Path" }
    return ($text -join "`n")
}

function Assert-NamedExports {
    param([string]$Name, [string]$Exports, [string[]]$Expected)
    $missing = @($Expected | Where-Object {
        -not [bool]($Exports -match ('(?m)\s' + [regex]::Escape($_) + '$'))
    })
    if ($missing.Count -ne 0) { throw "$Name misses original WOW32 exports: $($missing -join ', ')" }
    Write-Output "$Name named exports: $($Expected.Count)"
}

$root = (Resolve-Path -LiteralPath $RepositoryRoot).Path
$wow32 = Join-Path $root 'src\mvdm-host\wow32'
$dumpbin = (Get-Command $Dumpbin -CommandType Application | Select-Object -First 1).Path
$systemX86 = [Environment]::GetFolderPath([Environment+SpecialFolder]::SystemX86)
if (!$systemX86) { throw 'No x86 system library directory is available.' }

$wsockOrdinals = @(Select-String -LiteralPath (Join-Path $wow32 'wsext.c') -Pattern '\(char \*\)\s*([0-9]+)' -AllMatches |
    ForEach-Object { $_.Matches | ForEach-Object { [int]$_.Groups[1].Value } })
if ($wsockOrdinals.Count -ne 49) { throw "Expected 49 original WSOCK32 ordinal entries, found $($wsockOrdinals.Count)." }
$wsockExports = Get-DumpbinText -Dumpbin $dumpbin -Path (Join-Path $systemX86 'WSOCK32.DLL')
$missingOrdinals = @($wsockOrdinals | Where-Object {
    -not [bool]($wsockExports -match ('(?m)^\s*' + $_ + '\s+'))
})
if ($missingOrdinals.Count -ne 0) { throw "WSOCK32.DLL misses original WOW32 ordinal exports: $($missingOrdinals -join ', ')" }
Write-Output "WSOCK32 ordinal exports: $($wsockOrdinals.Count)"

$spoolNames = @('EXTDEVICEMODE', 'DEVICEMODE', 'DEVICECAPABILITIES', 'OpenPrinterA', 'StartDocPrinterA', 'StartPagePrinter', 'EndPagePrinter', 'EndDocPrinter', 'ClosePrinter', 'WritePrinter', 'DeletePrinter', 'GetPrinterDriverDirectoryA', 'AddPrinterA', 'AddPrinterDriverA', 'AddPortExA')
Assert-NamedExports -Name 'WINSPOOL.DRV' -Exports (Get-DumpbinText -Dumpbin $dumpbin -Path (Join-Path $systemX86 'WINSPOOL.DRV')) -Expected $spoolNames

$mediaFiles = @('wmmedia.c') | ForEach-Object { Join-Path $wow32 $_ }
$mediaNames = @(Select-String -LiteralPath $mediaFiles -Pattern 'GET_MULTIMEDIA_API\(\s*"([^"]+)"' -AllMatches |
    ForEach-Object { $_.Matches | ForEach-Object { $_.Groups[1].Value } } | Sort-Object -Unique)
# The other 76 names belonged to original literal-#if-0 bodies, not selected APIs.
$expectedMediaNames = @('WOW32DriverCallback', 'WOW32ResolveMultiMediaHandle')
if (@(Compare-Object $expectedMediaNames $mediaNames).Count) {
    throw 'Selected original WINMM lazy-export names changed.'
}
Assert-NamedExports -Name 'WINMM.DLL' -Exports (Get-DumpbinText -Dumpbin $dumpbin -Path (Join-Path $systemX86 'WINMM.DLL')) -Expected $mediaNames
# This checks named system exports only; it does not verify local OLE ownership.

Write-Output 'WOW32_DYNAMIC_HOST_SURFACE_OK'
