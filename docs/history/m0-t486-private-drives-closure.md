# M0 T486 S1 closure — directory-backed guest drives

The owner accepts the same-package verification evidence and explicitly approves
formal closure: “接受同一包的验证证据并收口”. T486 S1 and T486 are closed
in this independent worktree. The original checkout's T485 remains independent.

Implementation commit `9a1a8e8ad` is pushed to
`origin/codex/private-drive-mapping`. Runtime package
`EA526CBE-71AC-49A1-B8BF-7534C6FD66F4` is staged under
`build/private-drives/runtime36`; its13 host components are synchronized with
this worktree's `assets/release/` and match the tested manifest. The shared
installation and main branch were not changed. Main integration is not claimed.

## Behavior and requirement evidence

| Requirement | Evidence and conclusion |
| --- | --- |
| Read ntvdm64.ini from compat_system_root_w() | Shared guest-drive initialization and configuration fixtures; ANSI and BOM UTF16LE supported, unsupported BOMs explicitly rejected. |
| Replace configured guest drive and never fall back | Actual mapped/no-map/invalid-target DOS controls; mapped-file identity, hidden host-file rejection and expected failure verified. |
| Consistent file, directory, enumeration and drive view | Shared resolver bindings at OEM, COMMAND, LFN and NT boundaries; real DOS file/LFN, added-drive/DPB and private SUBST controls pass. Handle I/O uses the resolved open handle. |
| VM and worker isolation | Win31 enhanced VM pair in both completion orders, independent workers, per-VM cwd/SUBST, cancellation and force-kill controls pass. Historical reuse/retirement evidence retains its runtime32 scope. |
| Guest Windows and nested boundaries | Runtime36 Win31/Win95 mapped-file controls pass. Runtime35-diag mapped/unmapped nested DOS controls retain their package and injected-input scope; mapping source comparison is49 identical entries and one README change. |
| Runtime-owning drive without compensation | Runtime27 missing-media failure and explicitly supplied-media success retained; no automatic copies, SHELL rewriting, prewarm or host-path escape. |
| Preserve host namespaces and original media | No global SUBST/device-map changes; native host-program namespace retained. Owned test copies and cleanup receipts;1746 guest mirror files byte-identical. |
| Build, regression and delivered identity | Cached build, eight library boundary graphs, mapping controls and Full33/33 pass.13 tested/published component hashes match. |

The [delivery receipt](../etc/evidence/private-drives/runtime36-delivery-result.json)
contains actual gate results, mapping controls, package identity, census and
post-test formatting details. The [central review](../etc/evidence/private-drives/central-filesystem-review-zh.md)
retains failed experiments, boundary reviews and the complete chronology.
A single empty line after the final brace of application_search.c was removed
after testing; all preceding source bytes are unchanged. This changes no token,
directive, string or executable line number and does not invalidate the binary.

## Explicit delivery-order approval

The isolated runtime was staged before Full. The identical release assets were
synchronized after Full, followed by commit and push. This differs from the
ordinary build/publish/test/commit/push sequence. The owner approved this exact
deviation after being shown the commit, Full33/33 result,13 matching hashes and
unchanged shared installation. It is a one-time recorded approval, not a rule
change or permission to treat different packages as equivalent.

## Scope limits

This is a directory-backed guest drive view, not a raw-sector disk. With mapping
enabled, explicit UNC/device-namespace paths fail with ERROR_NOT_SUPPORTED.
Native shell argument tails are not rewritten. Missing mapped startup files
retain their natural failure. Configuration is captured at worker startup.
Win95 checks retain knownExitOne=true and normalExit=false; no normal-exit claim.
Historical COMMAND/BAT wrapper return behavior, failed experimental NativePair
API lookup and provider-injected nested input are retained with their actual
scope; general VxD/input redesign and physical-keyboard acceptance are not added
to this mapping task. The owner excluded Win31 standard mode as a feature scope;
its passing generic Full gate does not change that scope.

## Mirror accounting and final checks

Non-guest population1355:815 byte-identical,1113 identical after supported
exclusions,242 differing,2030 points/35031 changed lines. Against67ff9c46f:
0 files,-1 byte-identical,-1 exclusion-identical,+1 differing,+12 points/+28 lines.
All measured source hashes were checked; unresolved masks0. The two retained
raw unified patch evidence files contain intentional space-prefixed empty
context lines. The staged whitespace check excludes only those raw artifacts;
all other content passes. Documentation governance is required for this final
closure update. No destructive Git cleanup was performed; backups remain.

## S2 closure — mapping quality cleanup

The owner requested actual cleanup of redundancy, duplication, architectural
overlap, nesting and special cases. S2 applies to the tree-identical squashed
S1 baseline9ca44de80. It changes9 project-owned production files,+100/-115,
net-15 lines, one test file and no mirrored source.

No-map initialization now returns NULL without creating drive/VM state.
Current directories use actual-length storage; cloning shares the string-copy
helper and avoids the nested absent-SUBST branch. Explicit-context and bound
file opens share one implementation; ANSI/OEM conversion is shared, and pure
OEM binding/open forwarders are removed. Resolver, operation, ABI and VM
ownership responsibilities remain separate. No boot-media compensation or
mapped-file host fallback is added.

Cached product build, core and original-OEM boundary controls, concurrent
instances and the sensitive split-pair negative control pass. Eight library
boundary graphs pass.15 actual mapping runtime receipts and Full33/33 pass
for UUID0FCB930A-3BE4-4A93-9A9C-D36D6C27A13E. Its13 components were published
to both independent locations before Full;26 hashes and all9 changed source
hashes match after testing. The validation runner exited0 and terminated.

The [S2 receipt](../etc/evidence/private-drives/runtime37-cleanup-result.json)
retains actual results and identities. The combined build/test wrapper initially
returned1 because a new test incorrectly required the INI cache flush return
value to be true; the product build itself passed. Literal independent INI
fixtures corrected that test; both failed and passing logs remain. This was
not repaired by changing product code after building.

The [review](../etc/evidence/private-drives/central-filesystem-review-zh.md)
contains every finding and disposition, including retained API semantics,
consistent snapshots and deferred buffer/snapshot optimizations. Global
minimality is not claimed. S1 limitations and historical package labels remain;
Win95 knownExitOne is not normal exit. This delivery follows build, independent
dual publication, Full, commit and push. It does not integrate main or change
the shared installation. Governance and whitespace checks gate its commit.
