# S23 P42: original debug-file branch layout

## Scope and whole-file result

Files146-150 in DIR order: base/debug/btrace.c, dasm.c, debuggng.c,
ega_dump.c and pigyoda.c under mvdm-host/softpc.new.
All8differences X01874-X01881 were inserted numeric#line directives after
existing original conditional exclusions. They introduce no functional fix
or modern-system boundary, so their previous line-mapping purpose is not
retention evidence. Restore nonexcluded original bytes and physical positions.

|File|Nonerror points/lines before|After|Preserved error exclusions|
|---|---|---|---|
|btrace.c|3/3|0/0|3|
|dasm.c|2/2|0/0|2|
|debuggng.c|1/1|0/0|1|
|ega_dump.c|1/1|0/0|1|
|pigyoda.c|1/1|0/0|1|

## Exact original reference and exclusion handling

[Per-file identities and measurements](s23-debug-prefix-points.json) record
the fixed XP SP1 blob/SHA256, current before/after hashes, raw differences,
nonexcluded differences, original branches and all8restored IDs.
The reference remains a2f6d7c93aa4f11efc51147566d5961c59a8ef89 raw Git objects.
No CRLF/EOF/#line normalization hides a primary difference.

Each existing#error remains under its original condition. Its original body
extent is reserved with blank lines after the diagnostic, so retained source
again occupies its exact original physical positions. The error directive
multiset, condition skeleton and nonblank selected code are unchanged.
Only already-proved excluded body spans receive that layout; no new condition
or exclusion is invented. Nonexcluded bytes match original exactly, including
LF/EOF. SCCSID, SEGMENTATION, PROD, EGG and PIG conditions stay original.

No function, declaration or data unit in a retained branch is deleted or
reimplemented. Already#error-excluded debug implementations are not expanded
into the product. No extra diagnostic mapping remains. Source/header
dependencies, ABI, algorithms, queues and callbacks are unchanged.

## Accounting and delivery boundary

All five files are now equal after the evidenced error bodies are excluded;
they are not wholly byte-identical because the errors intentionally remain.
Total delta minus8points/minus8lines, all8removed added lines and0deleted
original lines. There are no new pending decisions. Pending remains499.
Audit150/429files,1881ordered initialpoints plus5coupled=1886/7321;
5435initialpoints remain. Local restoration8points/8lines is not delivered
until the P42 receipt records cached build, dual publication, Full and Git.

Current non-guest census1340files/798byte-identical/891nonerror-identical/
449different,6896points/45259lines. All1746guest source files remain raw XP
originals; none is changed or rebuilt. This is the150file checkpoint, so a
new final-package Full is required despite the format-only source changes.
Known sealed Win95 test-input and exit1 boundaries remain explicit in the
delivery receipt. Prior P40 Full is historical, not substituted for this run.

## Full attempts in progress

P42 cached build, dual publication and core fixture passed. The initial Full
passed guest-media, Win31 standard and Win31 enhanced (including actual DOS
window/fullscreen roundtrip). Win95 timed out before the guest readiness
witness; a visible LibKvmWindow titled Windows 95 was present. A retry using
a fresh copy of the current O:/WINDOWS installation also timed out. Neither
attempt proves a blue screen or an audio regression. Owner acceptance of WAV
and MIDI remains valid and the audio side conversation is closed.

Evidence: build/t485-s23/p42/full and win95-current-input. Remaining-gate
attempts full-remaining and full-remaining2 were stopped by live, unowned
O:/WINNT brokers with the same embedded package UUID. The x86/x64 counted-OEM
core checks passed within the second attempt, but guest-lfn did not finish.
No unrelated broker was terminated. Same package UUID and Windows logon/session
select the same RPC endpoint even from different directories/private desktops.
This test-isolation limitation is separate from the Win95 readiness timeout.
No Full completion, final receipt or Git delivery is claimed yet.
## P41 good-version comparison

The owner identifies 2cc8b03e4 (P41) as manually accepted. Comparing all13
preserved P41 product binaries with published P42 proves full binary equality
except the16-byte embedded package UUID and PE COFF/debug timestamps. No other
bytes are discarded by this comparison. The exact SHA256 values and normalized
field offsets are in [binary equivalence](s23-p42-binary-equivalence.json).
All executable code, data, relocations and other resources are identical.

The same current-install/fullscreen-probe case also timed out with the preserved
P41 package (build/t485-s23/p42/win95-p41-control). Captured surfaces show the
Win95 startup logo. A read-only non-atomic CPU snapshot shows protected-mode
execution, not a terminated worker. Thus changing P42 instructions is not an
evidence-backed repair. This does not negate the owner's earlier P41 acceptance.

Current copied SYSTEM.INI adds wave=mmsystem.dll and midi=mmsystem.dll under
[drivers] compared with the prior successful audio-input record. A controlled
P41 run removes only these two lines in an owned copy; outcome is pending.
No real installation or original guest binary is changed by this comparison.
## Existing instance isolation reused

Desktop matrix cases already use New-PhysicalRuntimeStage -FreshPackageIdentity;
their Win95 timeouts are not evidence of an external broker collision. The Full
outer stage and some nested tests preserve the source UUID, which explains the
separate preflight failures. Reuse the existing identity mechanism once for the
remaining Full input package, with its matching comparison cache. The formal
assets and O:/WINNT publication are unchanged. [Derivation](s23-p42-isolated-full-derivation.json)
proves every one of the13 images equals the published image except exactly one
16-byte package UUID resource; no timestamps, instructions or other bytes differ.
This is explicitly a derived isolated test identity, not raw SHA equality with
the release. No product endpoint policy was changed. Evidence is under
build/t485-s23/p42/full-isolated-remainder; only unexecuted/failed gates run.

The two-line INI removal did not resolve startup. Restoring the prior successful
SYSTEM/USER hive candidates and SYSTEM.INI in a copy also timed out. Thus neither
candidate is established as the root cause. The owner subsequently expressed
uncertainty whether P40 rather than P41 was the last good manual version; a P40
same-flow control is running. Do not assign the regression interval without its
result. P41/P42 binary equivalence remains proved independently of recollection.
P40 same-flow control also timed out. Its actual generated CONFIG, AUTOEXEC and
WIN.INI matched P41; the SYSTEM.INI source differed only by a repeated disabled
comment after profile selection. P40 historical Full still proves its earlier
actual roundtrip; current failures do not invalidate that acceptance or identify
a code-regression interval.

P42 with only AUTOEXEC restored to P40's successful short content also timed out.
The environment-clearing change is traced to ec0f49b70, but it is NOT proved to
cause this hang. Do not remove audio functionality on that inference. Source
comparison against P40's successful original installation identifies two newly
present binaries, MSMPU401.DRV and MSMPU401.VXD, besides configuration/hives and
routine runtime artifacts. A separate owned-copy presence test is in progress;
no real-install files or guest bytes are changed.
[Consolidated Full progress](s23-p42-full-progress.json):27/28 gates passed; only Win95 remains. The24-gate remainder completed with independent test identity. Do not repeat these passing gates without a relevant code/input change.

## Delivery checkpoint

[P42 receipt](s23-p42-result.json) supersedes the local-only snapshot: five files restored,8points/8lines removed; cached build, dual26, consolidated Full32/32 and MIDI regressions passed. Audio repair separately nets0points/+4lines. Current global counts and delivery identity are in the receipt.
