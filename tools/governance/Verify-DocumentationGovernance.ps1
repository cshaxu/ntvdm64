[CmdletBinding()]
param(
    [string]$RepositoryRoot = '',
    [switch]$SelfTest
)

if ([string]::IsNullOrWhiteSpace($RepositoryRoot)) {
    $RepositoryRoot = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
}

$ErrorActionPreference = 'Stop'
$docs = (Resolve-Path -LiteralPath (Join-Path $RepositoryRoot 'docs')).Path
# Source tests have one root; build products and logs never belong beside CMakeLists.
if (Test-Path -LiteralPath (Join-Path $RepositoryRoot 'tests')) {
    throw 'Use the canonical test directory, not tests.'
}
$rootDebris = @(Get-ChildItem -LiteralPath $RepositoryRoot -File | Where-Object {
    $_.Extension -in @('.obj', '.pdb', '.ilk', '.exp', '.lib', '.log') -or
    $_.Name -in @('report', 'stdout.txt', 'stderr.txt', 'report.console.txt')
})
if ($rootDebris.Count) { throw ('Repository-root build/log debris: ' + ($rootDebris.Name -join ', ')) }
$requiredFiles = @('README.md', 'states/CURRENT.md', 'states/QUEUE.md', 'states/TODO.md')
$requiredDirectories = @('rules', 'design', 'proposals', 'history', 'states', 'etc')
$requiredRules = @('DOCUMENT.md', 'EXECUTION.md', 'ARCHITECTURE.md', 'CODING.md')
$requiredDesign = @('GOAL.md', 'ARCHITECTURE.md', 'CODING.md', 'UI.md', 'ROADMAP.md')

function Assert-ExactNames([string[]]$Actual, [string[]]$Expected, [string]$Label) {
    if (@(Compare-Object ($Expected | Sort-Object) ($Actual | Sort-Object)).Count -ne 0) {
        throw "$Label has an invalid path set."
    }
}

function Get-MarkdownHeadings([string]$Text) {
    $inFence = $false
    foreach ($line in [regex]::Split($Text, "`r?`n")) {
        if ($line -match '^\s*```') { $inFence = -not $inFence; continue }
        if ($inFence) { continue }
        $match = [regex]::Match($line, '^(?<marks>#{1,6})[ \t]+(?<text>.+?)\s*$')
        if ($match.Success) { [pscustomobject]@{ Level = $match.Groups['marks'].Value.Length; Text = $match.Groups['text'].Value } }
    }
}

function Get-MarkdownAnchor([string]$Heading) {
    $anchor = [regex]::Replace($Heading.ToLowerInvariant(), '[^a-z0-9 _-]', '')
    return ([regex]::Replace([regex]::Replace($anchor, '\s+', '-'), '-+', '-')).Trim('-')
}

function Get-MarkdownLinks([string]$Text) {
    $inFence = $false
    foreach ($line in [regex]::Split($Text, "`r?`n")) {
        if ($line -match '^\s*```') { $inFence = -not $inFence; continue }
        if ($inFence) { continue }
        foreach ($match in [regex]::Matches($line, '\[[^\]]*\]\((?<destination><[^>]+>|[^)\s]+)(?:\s+[^)]*)?\)')) {
            $value = $match.Groups['destination'].Value.Trim('<', '>')
            if (-not [string]::IsNullOrWhiteSpace($value)) { $value }
        }
    }
}

function Get-LinkTarget([string]$Source, [string]$Destination) {
    $parts = $Destination.Split('#', 2)
    $path = if ([string]::IsNullOrWhiteSpace($parts[0])) { $Source } else { [System.IO.Path]::GetFullPath((Join-Path (Split-Path -Parent $Source) $parts[0])) }
    [pscustomobject]@{ Path = $path; Fragment = if ($parts.Count -eq 2) { $parts[1] } else { '' } }
}

function Assert-RelativeLinks([string[]]$MarkdownPaths) {
    foreach ($path in $MarkdownPaths) {
        foreach ($destination in @(Get-MarkdownLinks (Get-Content -Raw -LiteralPath $path))) {
            if ($destination -match '^[a-z][a-z0-9+.-]*:' -or $destination.StartsWith('//')) { continue }
            $target = Get-LinkTarget $path $destination
            if (-not (Test-Path -LiteralPath $target.Path)) { throw "Markdown link in $path targets a missing path: $destination" }
            if (-not [string]::IsNullOrWhiteSpace($target.Fragment)) {
                if ($target.Path -notmatch '\.md$') { throw "Markdown link in $path uses an anchor on a non-Markdown target: $destination" }
                $anchors = @(Get-MarkdownHeadings (Get-Content -Raw -LiteralPath $target.Path) | ForEach-Object { Get-MarkdownAnchor $_.Text })
                if ($anchors -notcontains $target.Fragment.ToLowerInvariant()) { throw "Markdown link in $path targets a missing anchor: $destination" }
            }
        }
    }
}

function Test-IntermissionContinuation([string]$Baseline,[int]$Task,[int]$Subtask) {
    $closed=[regex]::Match($Baseline, '(?m)^\*\*No active (?:numeric )?M/T/S packet\.\*\* T(?<task>\d+) S(?<subtask>\d+) is closed\b')
    if(!$closed.Success){return $false}
    $priorTask=[int]$closed.Groups['task'].Value
    $priorS=[int]$closed.Groups['subtask'].Value
    return $Task -eq $priorTask -and $Subtask -eq ($priorS+1) -and
        $Baseline -match ('\bT'+$priorTask+' remains open\.')
}

if ($SelfTest) {
    $intermission="**No active M/T/S packet.** T477 S1 is closed.`nT477 remains open."
    if(!(Test-IntermissionContinuation $intermission 477 2) -or
        !(Test-IntermissionContinuation ($intermission.Replace("`n",' ')) 477 2) -or
        (Test-IntermissionContinuation $intermission 477 1) -or
        (Test-IntermissionContinuation $intermission 477 3) -or
        (Test-IntermissionContinuation $intermission 478 2) -or
        (Test-IntermissionContinuation ($intermission.Replace('remains open','is closed')) 477 2) -or
        (Test-IntermissionContinuation ($intermission.Replace('No active','Active')) 477 2)) {
        throw 'Documentation governance self-test failed: intermission must continue the open T at its exact next S.'
    }

    $sample = "# Title`n`n## Kept"
    if (@(Get-MarkdownHeadings $sample).Count -ne 2 -or (Get-MarkdownAnchor 'A / B') -ne 'a-b') {
        throw 'Documentation governance self-test failed: Markdown parser contract.'
    }
    $rejected = $false
    try { Assert-ExactNames @('unexpected.md') @('README.md') 'self-test' } catch { $rejected = $true }
    if (-not $rejected) { throw 'Documentation governance self-test failed: invalid topology was accepted.' }
    $fixture = Join-Path ([System.IO.Path]::GetTempPath()) ("ntvdm64-governance-" + [guid]::NewGuid().ToString('N'))
    try {
        New-Item -ItemType Directory -Force -Path $fixture | Out-Null
        foreach ($name in @('docs', 'README.md', 'AGENTS.md', 'CONTRIBUTING.md')) { Copy-Item -Recurse -Force (Join-Path $RepositoryRoot $name) (Join-Path $fixture $name) }
        New-Item -ItemType Directory -Force -Path (Join-Path $fixture 'tools/governance'), (Join-Path $fixture 'artifacts/documentation-archive/20260910/etc/evidence') | Out-Null
        Copy-Item -Force $PSCommandPath (Join-Path $fixture 'tools/governance/Verify-DocumentationGovernance.ps1')
        Copy-Item -Force (Join-Path $RepositoryRoot 'artifacts/documentation-archive/20260910/etc/evidence/m0-t95-status-ledger-20260811.md') (Join-Path $fixture 'artifacts/documentation-archive/20260910/etc/evidence/m0-t95-status-ledger-20260811.md')
        $fixtureStatus = Join-Path $fixture 'docs/states/CURRENT.md'
        (Get-Content -Raw $fixtureStatus).Replace('Td S4 P2', 'Td S1 P1') | Set-Content -NoNewline $fixtureStatus
        $fixtureDoc = Join-Path $fixture 'docs/selftest.md'
        [System.IO.File]::WriteAllText($fixtureDoc, "# Self-test`n`n[valid](README.md)")
        Assert-RelativeLinks @($fixtureDoc)
        [System.IO.File]::WriteAllText($fixtureDoc, "# Self-test`n`n[bad](missing.md)")
        $rejected = $false
        try { Assert-RelativeLinks @($fixtureDoc) } catch { $rejected = $true }
        if (-not $rejected) { throw 'Documentation governance self-test failed: broken link was accepted.' }
    } finally { if (Test-Path -LiteralPath $fixture) { Remove-Item -LiteralPath $fixture -Recurse -Force } }
    Write-Host 'Documentation governance self-test passed.'
}

if (-not (Test-Path -LiteralPath $docs -PathType Container)) {
    throw "Missing documentation root: $docs"
}

foreach ($name in $requiredFiles) {
    $path = Join-Path $docs $name
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) {
        throw "Missing authority document: docs/$name"
    }
    if ((Get-Content -LiteralPath $path -Raw).Length -eq 0) {
        throw "Empty authority document: docs/$name"
    }
}
foreach ($name in $requiredDirectories) {
    if (-not (Test-Path -LiteralPath (Join-Path $docs $name) -PathType Container)) {
        throw "Missing authority directory: docs/$name"
    }
}
Assert-ExactNames @(Get-ChildItem -LiteralPath $docs -File | ForEach-Object Name) @('README.md') 'docs/'
Assert-ExactNames @(Get-ChildItem -LiteralPath $docs -Directory | ForEach-Object Name) @('design', 'etc', 'history', 'proposals', 'rules', 'states') 'docs/'
Assert-ExactNames @(Get-ChildItem -LiteralPath (Join-Path $docs 'rules') -File | ForEach-Object Name) $requiredRules 'docs/rules/'
Assert-ExactNames @(Get-ChildItem -LiteralPath (Join-Path $docs 'design') -File | ForEach-Object Name) $requiredDesign 'docs/design/'
Assert-ExactNames @(Get-ChildItem -LiteralPath (Join-Path $docs 'states') -File | ForEach-Object Name) @('CURRENT.md', 'QUEUE.md', 'TODO.md') 'docs/states/'
foreach ($directory in @('rules', 'design', 'states', 'history')) {
    if (@(Get-ChildItem -LiteralPath (Join-Path $docs $directory) -Directory).Count -ne 0) {
        throw "docs/$directory/ must not contain subdirectories."
    }
}
foreach ($name in $requiredRules) {
    if (-not (Test-Path -LiteralPath (Join-Path $docs "rules/$name") -PathType Leaf)) {
        throw "Missing rule: docs/rules/$name"
    }
}
foreach ($name in $requiredDesign) {
    if (-not (Test-Path -LiteralPath (Join-Path $docs "design/$name") -PathType Leaf)) {
        throw "Missing design authority: docs/design/$name"
    }
}

Get-ChildItem -LiteralPath (Join-Path $docs 'history') -File -Filter '*.md' | ForEach-Object {
    if ($_.Name -notmatch '^m\d+-(?:t\d+|td)-.+\.md$') {
        throw "History record must use task-id and introduction naming: docs/history/$($_.Name)"
    }
}

$requiredTitles = @{
    'README.md' = 'Documentation Guide'; 'rules/ARCHITECTURE.md' = 'Architecture Rules';
    'rules/CODING.md' = 'Coding Rules'; 'rules/DOCUMENT.md' = 'Documentation Rules';
    'rules/EXECUTION.md' = 'Execution Rules'; 'design/ARCHITECTURE.md' = 'System Architecture';
    'design/CODING.md' = 'Source Layout'; 'design/GOAL.md' = 'Project Goal';
    'design/ROADMAP.md' = 'Roadmap'; 'design/UI.md' = 'Product UX';
    'states/CURRENT.md' = 'Project Status'; 'states/QUEUE.md' = 'Queue'; 'states/TODO.md' = 'Debt Ledger'
}
foreach ($relativePath in $requiredTitles.Keys) {
    $headings = @(Get-MarkdownHeadings (Get-Content -Raw -LiteralPath (Join-Path $docs $relativePath)))
    if ($headings.Count -eq 0 -or $headings[0].Level -ne 1 -or $headings[0].Text -ne $requiredTitles[$relativePath]) {
        throw "docs/$relativePath must begin with '# $($requiredTitles[$relativePath])'."
    }
    if ((@($headings | Where-Object Level -eq 1)).Count -ne 1) {
        throw "docs/$relativePath must contain exactly one level-one title."
    }
}
$requiredH2 = @{
    'README.md' = @('Task Reading Set','Daily Operation','Governance Gate')
    'rules/DOCUMENT.md' = @('Fixed Topology','Authority Roles','Governance Gate')
    'rules/EXECUTION.md' = @('Request Lifecycle','MTSP And Td','Evidence, Verification, And Closure')
    'states/CURRENT.md' = @('Current Work','Current Technical Baseline')
    'states/QUEUE.md' = @()
    'states/TODO.md' = @()
}
foreach ($relativePath in $requiredH2.Keys) {
    $h2 = @(Get-MarkdownHeadings (Get-Content -Raw -LiteralPath (Join-Path $docs $relativePath)) | Where-Object Level -eq 2 | ForEach-Object Text)
    foreach ($required in $requiredH2[$relativePath]) {
        if ($h2 -notcontains $required) { throw "docs/$relativePath is missing required section '$required'." }
    }
}

$statusPath = Join-Path $docs 'states/CURRENT.md'
$statusBytes = (Get-Item -LiteralPath $statusPath).Length
if ($statusBytes -gt 32768) {
    throw 'docs/states/CURRENT.md exceeds its 32 KiB control-plane limit.'
}
if ($statusBytes -gt 16384) {
    Write-Warning 'docs/states/CURRENT.md exceeds its normal 16 KiB target; document the temporary exception and compact it when practical.'
}
$status = Get-Content -LiteralPath $statusPath -Raw
foreach ($heading in @('## Current Work', '## Current Technical Baseline')) {
    if ($status -notmatch [regex]::Escape($heading)) {
        throw "states/CURRENT.md is missing '$heading'"
    }
}
foreach ($heading in @('## Recent M0 Closures', '## Recent Governance')) {
    if ($status -notmatch [regex]::Escape($heading)) { throw "states/CURRENT.md is missing '$heading'" }
}
$closureSection = [regex]::Match($status, '(?ms)^## Recent M0 Closures\r?\n(?<body>.*?)(?=^## |\z)')
$closureRows = @([regex]::Matches($closureSection.Groups['body'].Value, '(?m)^\|\s*T\d+\s*\|'))
if ($closureRows.Count -gt 8) { throw 'CURRENT.md may retain at most eight numeric task closure rows.' }
$governanceSection = [regex]::Match($status, '(?ms)^## Recent Governance\r?\n(?<body>.*?)(?=^## |\z)')
$governanceRows = @([regex]::Matches($governanceSection.Groups['body'].Value, '(?m)^- \*\*M\d+ Td S\d+ P\d+:'))
if ($governanceRows.Count -gt 8) { throw 'CURRENT.md may retain at most eight governance closure rows.' }
$hasActivePacket = $status -match '\*\*Active:\s+(M\d+\s+T\d+\s+S\d+|Td\s+S\d+\s+P\d+)\b'
$hasExplicitIntermission = $status -match '\*\*No active (?:numeric )?M/T/S packet\.'
if (-not $hasActivePacket -and -not $hasExplicitIntermission) {
    throw 'states/CURRENT.md must identify an active M<milestone> T<task> S<subtask> packet, an active Td S<subtask> P<part> packet, or explicitly state that no M/T/S packet is active.'
}
if ($hasActivePacket -and $hasExplicitIntermission) {
    throw 'states/CURRENT.md cannot identify an active packet and a no-active-packet intermission simultaneously.'
}
if ($hasActivePacket) {
    $activePacketCount = [regex]::Matches($status, '(?m)^## Active Packet\s*$').Count
    if ($activePacketCount -ne 1) {
        throw "states/CURRENT.md must contain exactly one active packet; found $activePacketCount."
    }
    foreach ($field in @(
        'Identifier Mode', 'Admission And Approval', 'Objective', 'Non-goals',
        'Reference Baseline', 'Files And ABI Surface', 'Applicable Rules',
        'Verification', 'Expected Markers', 'Asset Needs',
        'Reporting Requirements', 'Stop Conditions', 'Exit Criteria',
        'Original Owner Request', 'Similar-Issue Sweep'
    )) {
        if ($status -notmatch ('(?m)^\|\s*' + [regex]::Escape($field) + '\s*\|\s*\S.+?\|\s*$')) {
            throw "states/CURRENT.md active packet is missing a non-empty '$field' row."
        }
    }
    $tdMatch = [regex]::Match($status, '\*\*Active:\s+Td\s+S(?<subtask>\d+)\s+P(?<part>\d+)\*\*')
    if ($tdMatch.Success) {
        $prior = @(git -C $RepositoryRoot log --format=%s | ForEach-Object { [regex]::Match($_, '^M\d+ Td S(?<subtask>\d+) P(?<part>\d+):') } | Where-Object Success)
        $activeS = [int]$tdMatch.Groups['subtask'].Value; $activeP = [int]$tdMatch.Groups['part'].Value
        $maxS = if ($prior.Count -eq 0) { 0 } else { (($prior | ForEach-Object { [int]$_.Groups['subtask'].Value } | Measure-Object -Maximum).Maximum) }
        $sameS = @($prior | Where-Object { [int]$_.Groups['subtask'].Value -eq $activeS })
        $expectedP = if ($sameS.Count -eq 0) { 1 } else { (($sameS | ForEach-Object { [int]$_.Groups['part'].Value } | Measure-Object -Maximum).Maximum + 1) }
        if (-not (($activeS -eq $maxS -and $activeP -eq $expectedP) -or ($activeS -eq ($maxS + 1) -and $activeP -eq 1))) { throw 'Active Td identifier is not the next valid S/P allocation.' }
    }
    $numericMatch = [regex]::Match($status, '\*\*Active:\s+M\d+ T(?<task>\d+) S(?<subtask>\d+)\*\*')
    if ($numericMatch.Success) {
        $historyTasks = @(Get-ChildItem -LiteralPath (Join-Path $docs 'history') -File | ForEach-Object { [regex]::Match($_.Name, '^m\d+-t(?<task>\d+)-') } | Where-Object Success | ForEach-Object { [int]$_.Groups['task'].Value })
        $latestClosedTask = ($historyTasks | Measure-Object -Maximum).Maximum
        $expectedTask = $latestClosedTask + 1
        $activeTask = [int]$numericMatch.Groups['task'].Value
        $activeS = [int]$numericMatch.Groups['subtask'].Value
        # Independent worktrees may admit the next T while the committed
        # baseline's task is still active elsewhere. Admission is not closure.
        $baselineStatus = (git -C $RepositoryRoot show HEAD:docs/states/CURRENT.md 2>$null) -join "`n"
        $baselinePacket = [regex]::Match($baselineStatus, '\*\*Active:\s+M\d+ T(?<task>\d+) S(?<subtask>\d+)\*\*')
        $baselineAdmission = $false
        if ($baselinePacket.Success) {
            $baselineTask = [int]$baselinePacket.Groups['task'].Value
            $baselineS = [int]$baselinePacket.Groups['subtask'].Value
            $baselineAdmission = $baselineTask -gt $latestClosedTask -and (
                ($activeTask -eq $baselineTask -and $activeS -ge $baselineS) -or
                ($activeTask -eq ($baselineTask + 1) -and $activeS -eq 1))
        }
        if(!$baselinePacket.Success -and $activeTask -gt $latestClosedTask) {
            $baselineAdmission=Test-IntermissionContinuation $baselineStatus $activeTask $activeS
        }
        $reservation = [regex]::Match($status, '(?m)^\| Parallel Task Reservation \| M\d+ T(?<task>\d+);')
        if ($reservation.Success -and $activeS -eq 1 -and
            [int]$reservation.Groups['task'].Value -eq $expectedTask -and
            $activeTask -eq ($expectedTask + 1)) {
            $baselineAdmission = $true
        }
        $reopenedTask = $activeTask -eq $latestClosedTask
        $latestClosedS = 0
        if ($reopenedTask) {
            $taskHistory = @(Get-ChildItem -LiteralPath (Join-Path $docs 'history') -File |
                Where-Object { $_.Name -match ('^m\d+-t' + $activeTask + '-') } |
                ForEach-Object { Get-Content -LiteralPath $_.FullName -Raw })
            $closedS = @($taskHistory | ForEach-Object {
                [regex]::Matches($_, '\bS(?<subtask>\d+)\b')
            } | ForEach-Object { [int]$_.Groups['subtask'].Value })
            if ($closedS.Count -gt 0) {
                $latestClosedS = ($closedS | Measure-Object -Maximum).Maximum
            }
        }
        # A not-yet-closed T may proceed sequentially from one bounded S to
        # the next.  Its prior S closure records are checked below.  History
        # is reserved for closed T packages, so requiring it here would make
        # the execution rule's in-place S continuation impossible.
        if (-not $baselineAdmission -and ((-not $reopenedTask -and
             ($activeTask -ne $expectedTask -or $activeS -lt 1)) -or
            ($reopenedTask -and $activeS -lt ($latestClosedS + 1)))) {
            throw "New numeric packet must allocate T$expectedTask S1, or reopen T$latestClosedTask at its next S."
        }
        # Explicit owner admission can reserve the immediately preceding S
        # in another worktree. This is not a closure or a general skip.
        $parallelS = 0
        $parallel = [regex]::Match($status, '(?m)^\| Parallel S Reservation \| M\d+ T(?<task>\d+) S(?<subtask>\d+); owner-authorized independent worktree; \[[^\]]+\]\(\.\./etc/evidence/[^)]+\.md\) \|$')
        if ($parallel.Success) {
            $parallelS = [int]$parallel.Groups['subtask'].Value
            if ([int]$parallel.Groups['task'].Value -ne $activeTask -or
                $parallelS -ne ($activeS - 1) -or
                -not (Test-Path -LiteralPath (Join-Path $RepositoryRoot '.git') -PathType Leaf)) {
                throw 'Parallel S reservation requires an independent linked worktree and its immediately preceding S.'
            }
        }
        if ($activeS -gt 1) {
            foreach ($priorS in 1..($activeS - 1)) {
                if ($priorS -eq $parallelS) { continue }
                $closureHeading = '(?ms)^## S' + $priorS + ' Closure Record\r?\n(?<body>.*?)(?=^## |\z)'
                $closure = [regex]::Match($status, $closureHeading)
                if (-not $closure.Success -or $closure.Groups['body'].Value -notmatch '\]\(\.\./etc/evidence/[^)]+\.md\)') {
                    throw "Active T$activeTask S$activeS requires a linked S$priorS closure record."
                }
            }
        }
        if ($status -notmatch '(?m)^\|\s*Candidate Proposal\s*\|[^|]*\]\(\.\./proposals/[^)]+\.md\)[^|]*\|\s*$') { throw 'New numeric packet must link its candidate proposal.' }
    }
} elseif ([regex]::Matches($status, '(?m)^## Active Packet\s*$').Count -ne 0) {
    throw 'states/CURRENT.md must not retain an Active Packet section during an explicit intermission.'
}

$queue = Get-Content -LiteralPath (Join-Path $docs 'states/QUEUE.md') -Raw
if ($queue -match '\bT\d+\b') {
    throw 'QUEUE.md must contain only unnumbered candidate T packages; numeric T identifiers belong in STATUS.md at admission.'
}
if ($queue -match '\bS\d+\b|\bP\d+\b') {
    throw 'QUEUE.md must not contain S or P identifiers.'
}
$queueRows = @([regex]::Matches($queue, '(?m)^\|\s*\d+\s*\|.+\|\s*\[[^\]]+\]\(\.\./proposals/[^)]+\.md\)\s*\|\s*$'))
$candidateRows = @([regex]::Matches($queue, '(?m)^\|\s*\d+\s*\|.*$'))
if ($queueRows.Count -ne $candidateRows.Count) { throw 'Every Queue candidate row must link one proposal file.' }
$queueOrder = 1
foreach ($row in $candidateRows) {
    if ($row.Value -notmatch ('^\|\s*' + $queueOrder + '\s*\|')) {
        throw 'Queue candidate order must be consecutive and start at one.'
    }
    if (($row.Value.Split('|')).Count -ne 5) {
        throw 'Every Queue candidate row must have exactly three columns.'
    }
    $queueOrder++
}
foreach ($proposal in @(Get-ChildItem -LiteralPath (Join-Path $docs 'proposals') -File -Filter '*.md')) {
    if ($proposal.Name -match 'proposal-(?:wow16-single-process-lifecycle-recovery|cross-process-broker-closure|multiprocess-release-matrix)-001\.md' -and $queue -notmatch [regex]::Escape($proposal.Name)) {
        throw "Current proposal is not linked by Queue: $($proposal.Name)"
    }
}
$todo = Get-Content -Raw -LiteralPath (Join-Path $docs 'states/TODO.md')
if ($todo -notmatch '(?m)^\|\s*Priority\s*\|\s*Debt\s*\|\s*Admission path\s*\|\s*$') { throw 'TODO.md must retain the priority, debt, and admission-path table.' }

$documentRules = Get-Content -LiteralPath (Join-Path $docs 'rules/DOCUMENT.md') -Raw
if ($documentRules -notmatch 'Migration Exception') {
    throw 'DOCUMENT.md must define the controlled migration exception.'
}
foreach ($record in @('etc/operations/policy/source-policy.md')) {
    if (-not (Test-Path -LiteralPath (Join-Path $docs $record) -PathType Leaf)) {
        throw "Missing governance record: docs/$record"
    }
}

$etc = Join-Path $docs 'etc'
$etcIndex = Join-Path $etc 'README.md'
if (-not (Test-Path -LiteralPath $etcIndex -PathType Leaf)) {
    throw 'docs/etc/ must contain README.md index.'
}
$indexedSupportingPaths = @(
    (Get-MarkdownLinks (Get-Content -Raw -LiteralPath $etcIndex)) |
    Where-Object { $_ -notmatch '^[a-z][a-z0-9+.-]*:' } |
    ForEach-Object { (Get-LinkTarget $etcIndex $_).Path }
)
Get-ChildItem -LiteralPath $etc -Recurse -File -Filter '*.md' |
    Where-Object { $_.FullName -ne (Resolve-Path -LiteralPath $etcIndex).Path } |
    ForEach-Object {
        if ($indexedSupportingPaths -notcontains $_.FullName) {
            throw "Supporting record is not indexed by docs/etc/README.md: $($_.FullName)"
        }
    }

$markdownPaths = @(
    Get-Item -LiteralPath (Join-Path $RepositoryRoot 'README.md') -ErrorAction SilentlyContinue
    Get-Item -LiteralPath (Join-Path $RepositoryRoot 'AGENTS.md') -ErrorAction SilentlyContinue
    Get-Item -LiteralPath (Join-Path $RepositoryRoot 'CONTRIBUTING.md') -ErrorAction SilentlyContinue
    Get-ChildItem -LiteralPath $docs -Recurse -File -Filter '*.md'
) | Where-Object { $null -ne $_ } | Sort-Object FullName -Unique
foreach ($markdownPath in $markdownPaths) {
    try {
        $utf8Text = [System.IO.File]::ReadAllText($markdownPath.FullName, [System.Text.UTF8Encoding]::new($false, $true))
    } catch {
        throw "Documentation is not valid UTF-8: $($markdownPath.FullName)"
    }
    if ($utf8Text -match '\u00E2|\u00C3|\uFFFD') {
        throw "Documentation contains encoding corruption: $($markdownPath.FullName)"
    }
}
foreach ($currentPath in @($markdownPaths | Where-Object { $_.FullName -notmatch '\\(history|proposals)\\' })) {
    $currentText = [System.IO.File]::ReadAllText($currentPath.FullName, [System.Text.UTF8Encoding]::new($false, $true))
    foreach ($pathMatch in [regex]::Matches($currentText, '(?i)\b[a-z]:\\[^\s`"'']+')) {
        $value = $pathMatch.Value
        # O:\winnt is the sole current runtime-package root.  O:\ntvdm64 may
        # occur only in retained supporting evidence or compact historical
        # checkpoints inside CURRENT; it cannot re-enter a current rule/design.
        $legacyNtvdm64 = $value -match '^(?i:O:\\ntvdm64(?:\\|$))' -and
            $currentPath.FullName -match '(?i)\\docs\\(?:etc\\|states\\CURRENT\.md$)'
        # Owner-approved Windows installation and task scratch locations are
        # evidence paths, not additional product runtime-package roots.
        $approvedGuestEvidence = $value -match '^(?i:O:\\(?:w31|windows|tmp)(?:\\|$))' -and
            $currentPath.FullName -match '(?i)\\docs\\etc\\'
        if ($value -notmatch '^(?i:O:\\winnt(?:\\|$)|O:\\repos\.external(?:\\|$))' -and -not $legacyNtvdm64 -and -not $approvedGuestEvidence) { throw "Unapproved local path in current authority: $($currentPath.FullName): $value" }
    }
}
Assert-RelativeLinks @($markdownPaths | ForEach-Object FullName)

$archivedStatusLedger = Join-Path $RepositoryRoot 'artifacts/documentation-archive/20260910/etc/evidence/m0-t95-status-ledger-20260811.md'
if (-not (Test-Path -LiteralPath $archivedStatusLedger -PathType Leaf)) {
    throw 'Missing archived M0 T95 status ledger.'
}

Write-Host 'Documentation governance verification passed.'
