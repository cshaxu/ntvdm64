param(
    [string]$RepositoryRoot,
    [Parameter(Mandatory=$true)][string]$BuildRoot,
    [string]$Dumpbin = 'dumpbin.exe'
)
$ErrorActionPreference = 'Stop'
if (!$RepositoryRoot) {
    $RepositoryRoot = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
}
$Dumpbin = (Get-Command $Dumpbin -CommandType Application | Select-Object -First 1).Path
# XP PFNWOWHANDLERSIN x86 ABI and the intentionally unbound scheduling slot.
$bytes = [ordered]@{
    pfnLocalAlloc=12; pfnLocalReAlloc=20; pfnLocalLock=8; pfnLocalUnlock=8
    pfnLocalSize=8; pfnLocalFree=8; pfnGetExpWinVer=4
    pfn16GlobalAlloc=8; pfn16GlobalFree=4; pfnEmptyCB=0; pfnFindResourceEx=16
    pfnLoadResource=8; pfnFreeResource=8; pfnLockResource=8; pfnUnlockResource=8
    pfnSizeofResource=8; pfnWowWndProcEx=24; pfnWowDlgProcEx=24; pfnWowEditNextWord=20
    pfnWowCBStoreHandle=8; pfnGetProcModule16=4; pfnWowMsgBoxIndirectCallback=8
    pfnWowIlstrsmp=8; pfnWOWTellWOWThehDlg=4; pfnWowTask16SchedNotify=8
}
$fastCall = @('pfnGetProcModule16','pfnWowMsgBoxIndirectCallback','pfnWOWTellWOWThehDlg','pfnWowTask16SchedNotify')
$source = Join-Path $RepositoryRoot 'src/mvdm-host/wow32/wow32.c'
$header = Join-Path $RepositoryRoot 'src/non-mvdm/public/internal/windows/inc/wowuserp.h'
$code = Get-Content -Raw -LiteralPath $source
$declarations = Get-Content -Raw -LiteralPath $header
$table = [regex]::Match($declarations, '(?s)typedef struct tagAPFNWOWHANDLERSIN\s*\{(.*?)\}\s*PFNWOWHANDLERSIN')
if (!$table.Success) { throw 'Missing original input table' }
$fields = [regex]::Matches($table.Groups[1].Value, '(PFN\w+)\s+(pfn\w+)\s*;')
if ($fields.Count -ne $bytes.Count) { throw 'Callback inventory changed' }
$assignments = [regex]::Matches($code, 'pfnIn\.(\w+)\s*=\s*([^;]+);')
if ($assignments.Count -ne $bytes.Count) { throw 'Missing or duplicate input assignment' }
$assigned = @{}
foreach ($assignment in $assignments) {
    $slot = $assignment.Groups[1].Value
    $target = $assignment.Groups[2].Value.Trim()
    # Original LONG-to-DWORD return cast; the object must still prove @24.
    if ($slot -eq 'pfnWowWndProcEx' -and $target -eq '(PFNWOWWNDPROCEX)W32Win16WndProcEx') { $target = 'W32Win16WndProcEx' }
    if ($slot -eq 'pfnWowDlgProcEx' -and $target -eq '(PFNWOWDLGPROCEX)W32Win16DlgProcEx') { $target = 'W32Win16DlgProcEx' }
    if (!$bytes.Contains($slot) -or $assigned.ContainsKey($slot) -or $target -notmatch '^\w+$') {
        throw "Unknown, duplicate or cast callback assignment: $slot = $target"
    }
    $assigned[$slot] = $target
}
$BuildRoot = (Resolve-Path -LiteralPath $BuildRoot).Path
$objects = @('obj/wow32.obj','obj/wcall32.obj','obj/wcall16.obj','obj/wcommdlg.obj','obj/win95.obj','obj/wres32.obj','obj/wuclip.obj','obj/wmdisp32.obj',
    'obj/wudlg.obj','obj/wumsg.obj','obj/wuwind.obj','obj/wgfont.obj','obj/wuser.obj','obj/wdde.obj',
    'obj/compat/wow_user_task_lifecycle.obj')
$symbolSets = @{}
$identities = foreach ($relative in $objects) {
    $module = [IO.Path]::GetFileNameWithoutExtension($relative)
    $target = if ($relative.StartsWith('obj/compat/')) { "obj_compat_${module}_obj" } else { "original_$module" }
    $matches = @(Get-ChildItem -LiteralPath (Join-Path $BuildRoot "CMakeFiles/$target.dir") -Recurse -File -Filter "$module.c.obj")
    if ($matches.Count -ne 1) { throw "Expected one CMake object for $target" }
    $path = $matches[0].FullName
    $lines = @(& $Dumpbin /symbols $path)
    if ($LASTEXITCODE) { throw "Unable to inspect $path" }
    $symbolSets[$relative] = $lines
    [pscustomobject]@{path=[IO.Path]::GetRelativePath($BuildRoot, $path); sha256=(Get-FileHash -LiteralPath $path).Hash}
}
$rows = foreach ($field in $fields) {
    $type = $field.Groups[1].Value
    $slot = $field.Groups[2].Value
    if (!$assigned.ContainsKey($slot)) { throw "Unassigned $slot" }
    $convention = if ($slot -in $fastCall) { 'FASTCALL' } else { 'WINAPI' }
    if ($declarations -notmatch ('\('+$convention+'\s*\*'+[regex]::Escape($type)+'\)')) {
        throw "Calling convention changed for $type"
    }
    if ($slot -eq 'pfnWowTask16SchedNotify') {
        if ($assigned[$slot] -ne 'NULL') { throw 'Scheduling slot must remain explicitly unbound' }
        [pscustomobject]@{slot=$slot; type=$type; convention=$convention; symbol=$null; argumentBytes=$bytes[$slot]}
        continue
    }
    # The selected CCPU producer expands FASTCALL to empty and builds with /Gz.
    $symbol = '_'+$assigned[$slot]+'@'+$bytes[$slot]
    $suffix = '\|\s*'+[regex]::Escape($symbol)+'\s*$'
    if (!@($symbolSets['obj/wow32.obj'] | Where-Object { $_ -match 'UNDEF' -and $_ -match $suffix }).Count) {
        throw "Formal caller does not reference $symbol"
    }
    $owners = @($objects | Where-Object {
        @($symbolSets[$_] | Where-Object { $_ -match 'SECT\w+' -and $_ -match $suffix }).Count -gt 0
    })
    if ($owners.Count -ne 1) { throw "Expected one definition of $symbol, got $($owners.Count)" }
    [pscustomobject]@{slot=$slot; type=$type; convention=$convention; symbol=$symbol; object=$owners[0]; argumentBytes=$bytes[$slot]}
}
$dialogSymbol = '\|\s*_W32Win16DlgProcEx@24\s*$'
foreach ($consumer in @('obj/wudlg.obj','obj/wuwind.obj')) {
    if (!@($symbolSets[$consumer] | Where-Object { $_ -match 'UNDEF' -and $_ -match $dialogSymbol }).Count) {
        throw "XP dialog dispatch consumer ABI mismatch: $consumer"
    }
}
$nativeCallbacks = [ordered]@{
    'W32EnumFontFunc@16'='obj/wgfont.obj'
    'W32GrayStringProc@12'='obj/wuser.obj'
    'W32EnumWindowFunc@8'='obj/wuwind.obj'
    'W32DDEFreeGlobalMem32@4'='obj/wdde.obj'
}
foreach ($callback in $nativeCallbacks.Keys) {
    $pattern = '\|\s*_' + [regex]::Escape($callback) + '\s*$'
    if (!@($symbolSets[$nativeCallbacks[$callback]] | Where-Object {
        $_ -match 'SECT\w+' -and $_ -match $pattern
    }).Count) { throw "Original native callback ABI mismatch: $callback" }
}
if ($code -notmatch 'RegisterWowBaseHandlers\(W32DDEFreeGlobalMem32\)') {
    throw 'Global-free hook no longer binds the original body'
}
# ADAPTER-WOW-103: an unused wrapper or header mapping is not reconnection.
foreach ($encoding in @('A','W')) {
    $bridge = '\|\s*_wow_native_CallMsgFilter' + $encoding + '@8\s*$'
    $native = '\|\s*__imp__CallMsgFilter' + $encoding + '@8\s*$'
    $scope = $symbolSets['obj/compat/wow_user_task_lifecycle.obj']
    if (!@($scope | Where-Object { $_ -match 'SECT\w+' -and $_ -match $bridge }).Count -or
        !@($scope | Where-Object { $_ -match 'UNDEF' -and $_ -match $native }).Count) {
        throw "CallMsgFilter$encoding must define its stdcall scope and retain its actual native encoding"
    }
}
if (!@($symbolSets['obj/wumsg.obj'] | Where-Object {
        $_ -match 'UNDEF' -and $_ -match '\|\s*_wow_native_CallMsgFilterA@8\s*$'
    }).Count -or @($symbolSets['obj/wumsg.obj'] | Where-Object {
        $_ -match 'UNDEF' -and $_ -match '\|\s*__imp__CallMsgFilterA@8\s*$'
    }).Count) {
    throw 'Original ANSI CallMsgFilter still bypasses the WOW native-call boundary'
}
[pscustomobject]@{
    marker='WOW_USER_INPUT_CALLBACK_ABI_XP25_OK'
    sourceSha256=(Get-FileHash -LiteralPath $source).Hash
    headerSha256=(Get-FileHash -LiteralPath $header).Hash
    callbacks=$rows
    dialogCallback='W32Win16DlgProcEx@24: XP registrar, dialog thunk and window thunk reference the same definition'
    nativeCallbacks=$nativeCallbacks
    nativeMessageFilters='Both @8 definitions call their matching A/W USER import; original ANSI consumer references the bridge'
    objects=$identities
    limitation='Static x86 input-table ABI only; not real callback reachability, argument meaning, output-table or guest acceptance.'
} | ConvertTo-Json -Depth 5
