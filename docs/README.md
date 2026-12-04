# Documentation Guide

This is the documentation entry point. Current authorities live in this
topology; retained pre-governance records are indexed supporting evidence.

## Task Reading Set

Read the documents required by your role before changing the repository:

1. Everyone: [this guide](README.md), the active [Status](states/CURRENT.md),
   [Execution Rules](rules/EXECUTION.md), and [CONTRIBUTING.md](../CONTRIBUTING.md).
2. Planning or coordination: [Queue](states/QUEUE.md), [Roadmap](design/ROADMAP.md),
   and [Documentation Rules](rules/DOCUMENT.md).
3. Product or implementation work: [Goal](design/GOAL.md),
   [System Architecture](design/ARCHITECTURE.md), [Source Layout](design/CODING.md),
   [Architecture Rules](rules/ARCHITECTURE.md), [Coding Rules](rules/CODING.md),
   and [CONTRIBUTING.md](../CONTRIBUTING.md).
4. Documentation changes: [Documentation Rules](rules/DOCUMENT.md) and every
   authority affected by the change.
5. Source, firmware, guest media, or Microsoft-component work:
   [source policy](etc/operations/policy/source-policy.md) before obtaining,
   importing, deriving, or researching material.

## Daily Operation

[STATUS.md](states/CURRENT.md) contains the one active S packet and the current
technical baseline. [QUEUE.md](states/QUEUE.md) contains only ordered, unnumbered
candidate T packages. [TODO.md](states/TODO.md) contains unplanned debt and does not
allocate work. Do not use one file to substitute for another.

## Orientation Map

| Need | Current authority |
| --- | --- |
| Objective and product direction | [design/GOAL.md](design/GOAL.md) and [design/ROADMAP.md](design/ROADMAP.md) |
| System and ownership boundaries | [design/ARCHITECTURE.md](design/ARCHITECTURE.md) and [rules/ARCHITECTURE.md](rules/ARCHITECTURE.md) |
| Coding, source layout, and contribution practice | [design/CODING.md](design/CODING.md), [rules/CODING.md](rules/CODING.md), and [CONTRIBUTING.md](../CONTRIBUTING.md) |
| Task admission, MTSP lifecycle, and closure | [rules/EXECUTION.md](rules/EXECUTION.md) |
| Documentation authority and record placement | [rules/DOCUMENT.md](rules/DOCUMENT.md) |

## Supporting Detail

[etc/README.md](etc/README.md) indexes evidence, research, provenance,
fixtures, operational material, migration records, and active-task supporting
plans. These records cannot override the authorities above. The supporting
[DOS audit book](../books/ntvdm-dos/README.md) and
[WOW32 audit book](../books/ntvdm-wow32/README.md) are reading guides to
separately maintained source audits, not product acceptance evidence.

## Governance Gate

Every delivery runs
`powershell -NoProfile -ExecutionPolicy Bypass -File tools/governance/Verify-DocumentationGovernance.ps1`
and the relative-link check named by the active packet. The gate enforces the
fixed topology, authority/state separation, current-status size limit,
supporting-record index, Markdown paths and anchors, and encoding integrity.
It is structural; delivery review still decides whether retained authorities
truthfully match the owner request and repository state.

[Proposal archive reconciliation](history/m0-td-proposal-archive-reconciliation.md)
separates current candidates from retained historical plans.
