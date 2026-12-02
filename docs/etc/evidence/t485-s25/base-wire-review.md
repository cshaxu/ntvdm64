# S25 BASE command projection review

Review base `28cd6d277`; pinned XP source
`a2f6d7c93aa4f11efc51147566d5961c59a8ef89`.
This extends P7/P8's dispatch and capture review to the scalar projection;
it does not count their previously reviewed groups again.

| Production file | Checked contract and conclusion |
| --- | --- |
| common/base_srv/base_command.c | Check excludes output-only task/state; Update copies only inputs appropriate to its entry selector; Get validates a temporary native message before publication. Wire request/generation/observation metadata is autonomous protocol, not a stale XP CSR layout. Keep unchanged. |
| common/base_srv/base_payload.c | Eight pointer/length pairs match XP basemsg.h:222-293. First four lengths are USHORT; environment/desktop/title/reserved lengths are ULONG. Validation precedes reply copying, including all capacities; reply storage is allocated before server consumption. Keep unchanged. |
| common/base_srv/base_startup.c | Nine scalars match XP vdm.c:2040-2053: position, dimensions, character dimensions, fill, flags and show state. Native size is reconstructed; strings and standard handles belong to separate message/attachment fields. Keep unchanged. |
| common/base_srv/base_values.c | Selected values use XP ULONG/USHORT/WORD/BOOLEAN widths. The three-bit standard-stream mask describes attachment presence, not transported native HANDLEs. Narrow values are validated before native assignment. Keep unchanged. |

Native header definitions were checked against raw XP Git object output,
not merely against their current local consumers. These four files implement
the explicit modern standalone transport boundary. Their OpenNt symbol names
are provenance, not evidence of obsolete field semantics.

## Verification

Rebuilt existing x86 broker-original-fixtures using the CMD entry. The existing
original-server-lifecycle-test.exe completed with exit0 and24 PASS groups.
Relevant assertions cover scalar direction, truncated/wrong-generation
envelopes, USHORT overflow, reply capacities before mutation, single-NUL empty
environment, PIF terminators with zero returned length, nine startup scalars,
absent/invalid startup and actual pipe-backed stream delivery/cleanup.
The fixture also exercises original admission, waits, generations, registry
lifetime and nested request bindings. This is an in-process native fixture,
not a new real-RPC or guest startup acceptance claim.

The first supervisor used an incorrect ntvdm output path; no test launched.
After correcting it to worker, the first run lacked required media in its
working directory and stopped at kernel short-path lookup. The successful
retry used build-owned media copied byte-identically from P17's runtime:
MEM.EXE, KRNL386.EXE and WRITE.EXE. No guest executed or changed. Build was not
repeated for these runner corrections. Failed/final logs remain under
build/t485-s25/base-wire-review. The [receipt](base-wire-result.json) pins six
source inputs, verified unchanged across the successful run.

No production, mirror, guest or test-source changes. Product build/publication
remain P17; no repeat Full. One bounded verified group is added, not four
whole-file certification claims:19 delivered repairs,13 unchanged groups,
one open journal boundary. Production input scope remains1873. Seven changed
production files since P13 Full. Mirror delta0points/0lines; global census
1340/799/1067/273 files,2250points/39345lines (32346deleted/6999added).
