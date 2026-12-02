param(
    [string]$BuildRoot = 'build/.ninja/msvc-x86-release/wow32',
    [string]$XpRoot = 'O:/repos.external/winxpscodes',
    [switch]$RequireLocalRegistration
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$build = (Resolve-Path (Join-Path $root $BuildRoot)).Path
if (!$build.StartsWith(($root + '\build\'), [StringComparison]::OrdinalIgnoreCase)) {
    throw 'Select a repository build root.'
}
$revision = 'a2f6d7c93aa4f11efc51147566d5961c59a8ef89'
$source = 'Source/XPSP1/NT/windows/core/ntuser/client/client.c'
$text = (& git -C $XpRoot cat-file blob "${revision}:$source") -join "`n"
if ($LASTEXITCODE) { throw 'Pinned XP registration source unavailable.' }
$start = $text.IndexOf('ULONG_PTR UserRegisterWowHandlers(')
if ($start -lt 0) { throw 'XP registration entry missing.' }
$end = $text.IndexOf('return (ULONG_PTR)&gSharedInfo;', $start)
if ($end -le $start) { throw 'XP registration return missing.' }
$assignments = [regex]::Matches($text.Substring($start, $end - $start),
    'apfnWowOut->(pfn\w+)\s*=\s*(\w+)\s*;')
$header = [IO.File]::ReadAllText((Join-Path $root 'src/non-mvdm/public/internal/windows/inc/wowuserp.h'))
$headerStart = $header.IndexOf('pfnCsCreateWindowEx;')
$headerEnd = $header.IndexOf('pfnFillWindow;', $headerStart)
if ($headerStart -lt 0 -or $headerEnd -lt $headerStart) { throw 'Output ABI boundary changed.' }
$fields = @([regex]::Matches($header.Substring($headerStart, $headerEnd + 'pfnFillWindow;'.Length - $headerStart),
    '\b(pfn\w+)\s*;') | ForEach-Object { $_.Groups[1].Value })
$names = @($assignments | ForEach-Object { $_.Groups[1].Value })
if ($assignments.Count -ne 20 -or $fields.Count -ne 20 -or
    @(Compare-Object $names $fields).Count -ne 0) { throw 'Output ABI/source slots do not match.' }
$bridgePath = Join-Path $root 'src/compat/wow_user_registration_bridge.c'
$bridge = [IO.File]::ReadAllText($bridgePath)
$surface = (& (Join-Path $PSScriptRoot 'verify-wow32-registration-surface.ps1') -RepositoryRoot $root) | ConvertFrom-Json
$ownerPath = Join-Path $root 'src/non-mvdm/windows/core/ntuser/client/clglobal.c'
$ownerText = [IO.File]::ReadAllText($ownerPath)
if (!$bridge.Contains('provider->exchange(input, output);')) { throw 'Registration no longer calls the provider exchange.' }
$exchange = [regex]::Match($ownerText, '(?ms)^void WINAPI wow_original_registration_exchange\(.*?^}')
if (!$exchange.Success) { throw 'Registration exchange missing.' }
$bridgeAssignments = @([regex]::Matches($exchange.Value, 'output->(pfn\w+)\s*=\s*([^;]+);') | ForEach-Object {
    [pscustomobject]@{ slot = $_.Groups[1].Value; target = $_.Groups[2].Value.Trim() }
})
if ($bridgeAssignments.Count -ne 20 -or
    @(Compare-Object @($bridgeAssignments.slot) $fields).Count -ne 0 -or
    @($bridgeAssignments | Where-Object { [string]::IsNullOrWhiteSpace($_.target) }).Count -ne 0) {
    throw 'Local registration bridge does not populate exactly every output slot.'
}
$mapPath = Join-Path $build 'wow32.dll.map'
$map = [IO.File]::ReadAllText($mapPath)
$bindings = @{
    pfnServerLoadCreateCursorIcon = 'wow_private_user_load_create_cursor_icon'
    pfnServerLoadCreateMenu = 'wow_private_user_load_create_menu'
    pfnGetMenuIndex = 'wow_private_user_get_menu_index'
    pfnWowGetDefWindowProcBits = 'wow_private_user_get_def_window_proc_bits'
    pfnFillWindow = 'registered_fill_window'
}
# A recovered core has a different ABI from the output-table callback. Its
# presence is useful recovery evidence, never permission to assign the slot.
$cores = @{
    pfnWowGetDefWindowProcBits = 'WowGetDefWindowProcBits'
    pfnDirectedYield = 'xxxDirectedYield'
    pfnYieldTask = 'xxxUserYield'
    pfnWowWaitForMsgAndEvent = 'xxxSleepTask'
    pfnRegisterClassWOWA = 'wow_original_register_class'
    pfnRegisterUserHungAppHandlers = 'xxxRegisterUserHungAppHandlers'
    pfnInitTask = 'xxxInitTask'
}
function Symbol-Line([string]$symbol) {
    # Exact stdcall symbol, not a similarly named WOW caller or import pointer.
    $pattern = '(?m)^\s*\d+:\w+\s+_' + [regex]::Escape($symbol) + '@\d+\s+[^\r\n]+\r?$'
    $match = [regex]::Match($map, $pattern)
    if ($match.Success) { $match.Value.Trim() } else { $null }
}
if (!(Symbol-Line 'W32Init')) { throw 'Map does not expose the selected WOW32 ABI symbols.' }
$registration = Symbol-Line 'UserRegisterWowHandlers'
$registrationKind = if (!$registration) { 'absent' }
    elseif ($registration -match '(?i):[^\s]+\.dll\s*$') { 'external-dll-import' }
    else { 'local-symbol-runtime-unverified' }
$rows = @($assignments | ForEach-Object {
    $field = $_.Groups[1].Value
    $owner = $_.Groups[2].Value
    $binding = $bindings[$field]
    [ordered]@{
        slot = $field
        originalOwner = $owner
        originalSymbol = Symbol-Line $owner
        bindingCandidate = $binding
        bindingSymbol = if ($binding) { Symbol-Line $binding } else { $null }
        recoveredCore = $cores[$field]
        recoveredCoreSymbol = if ($cores[$field]) { Symbol-Line $cores[$field] } else { $null }
        acceptance = 'not-established-by-symbol-presence'
    }
})
[ordered]@{
    kind = 'composition-observation-not-runtime-acceptance'
    originalRegistrationRevision = $revision
    originalRegistrationSource = $source
    localExchangeSHA256 = (Get-FileHash $ownerPath).Hash
    registrationSurface = $surface.result
    localRegistrationBridgeSHA256 = (Get-FileHash $bridgePath).Hash
    providerSHA256 = (Get-FileHash (Join-Path $build 'wow32.dll')).Hash
    mapSHA256 = (Get-FileHash $mapPath).Hash
    registrationSymbol = $registration
    registrationKind = $registrationKind
    localRegistrationGate = ($registrationKind -eq 'local-symbol-runtime-unverified')
    localOutputSlotCount = $bridgeAssignments.Count
    slots = $rows
} | ConvertTo-Json -Depth 5
if ($RequireLocalRegistration -and $registrationKind -ne 'local-symbol-runtime-unverified') {
    throw "WOW output registration is $registrationKind; linked recovery cores do not populate the output table."
}
