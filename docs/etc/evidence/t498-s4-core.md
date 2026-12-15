# T498 S4 — protected-mode candidate

Base a6c851486a. Keep the ten released images through S9. The prototype
is never staged into assets/release. The RMM, IOS and PDB assembly inputs
select a shared descriptor only for W9XCORE. Rebuilding each standalone
image with tools/build-addon.cmd gave the [S2 bytes](t498-s2-baseline.md).
PublishTransaction.cmake refreshed the three source digests from the
checked build.inputs.json, release-candidate.json and build.sha256 receipts.
The other published fields and every binary were unchanged. Ten-image
comparison passed.

## Reproduction

Use NASM -f obj -I src/addon/win95-drv/ on
src/addon/win95-drv/w9xcore-386/w9xcore.asm. In an owned directory under
build use w9xcore.obj and link with the PDB producer's response file
substituting w9xcore for pdbcmp95 throughout. Compare the result to
D068AAC2FE73281FFB34859893507F4858FBCA6DE7B8CEDEDE2A9A81C5FBE0CF.
An earlier single-file composition emitted redundant segment attribute
warnings. The checked-in direct includes avoid these and reproduced the
exact guest-tested bytes. Size 9779 vs 4734 + 5000 + 9544 = 19278.
Map _LTEXT 0xC89, _LDATA 0x28D, non-preloaded _RCODE 0x74, export
w9xcore_ddb at 2:0. File sizes do not imply resident page savings.

A single critical event calls RMM then IOS and tail-dispatches to PDB.
Each returning call costs four transient bytes. The two 10041h hooks
retain distinct predecessor slots. Later events go directly to PDB.
A repeat with incomplete readiness stops. A fully ready repeat leaves
the chain alone. Failed registrations stop through VMM's existing fatal
service. No general unregister operation for the already published live
chain was demonstrated. This does not simulate recovery by clearing
pointers. The existing real_init and page list remain in _RCODE.

Run node test/addon/verify-units.mjs --output-root build/t498-s4-units.
34 groups passed in 77469 ms, including original PDB and merged core.
The initial test build rejected signed/unsigned comparison under /WX.
An explicit unsigned count fixed the fixture. The merged instruction
case exercises the real-mode tests, allocation and nine registration
failures, intermediate RMM and CurrentPDB data, hook order, diagnostic
selectors, repeat after readiness and incomplete later initialization.
The simulated ready mask for later events is not guest evidence.

## Installed tests

Use the [S2 API runner](t498-s2-baseline.md) and host with S3 P2 SYS.
In the private drive only, replace the three adjacent file arguments
and three on= settings in PATCH/WIN.CMD by w9xcore.386. Replace the
RMM device line with that entry, remove the IOS and PDB device lines,
assert no old drivers selected, copy the candidate into PATCH. Keep the
remaining launch order. The witness ran before the runner retired each
private stage. Passing receipts include the mapped capacity check, exact
Unicode file contents and deletion. No shutdown assertion.

| Installation | Request / success deltas | LFNAPI.BIN SHA-256 |
| --- | --- | --- |
| W95C | 16 / 13 | 802B1415BEE59E2273E395060458DBD00C729CCB8F1A55B8EDDD15A2FD25CFF8 |
| W98C | 23 / 20 | F31E76E8F60F5CAD0A8B42DBE6EAA31921AE62DEA4EE5A35149CA370CDE50C1F |
| WMEC | 21 / 18 | 5A1619836B061A718FDEBA67DDC8902D86DD8EDCE446CC045155585ACBC184F8 |

Win98 counts varied from 21 / 18 at S2. Counters include ambient activity.
Win95 used the same two frame-qualified display prompt responses as S2.

For direct diagnostics use win31_startup_contract.asm with W31_INSTALL
set to the guest Windows directory. In the disposable fixture include win95-driver-witness.inc
after InitApp succeeds and exit via INT 21h AX=4C00h immediately afterwards.
Run both the original and -DW9XCORE=1 builds as W9XDIAG.EXE at the guest drive root in WIN.INI.
Check a fresh 60-byte W95DRV.BIN under PATCH. The ordinary build queries
7FE1h, 7FE2h and 7FE3h separately. The new one looks up 7FE3h once per
query and selects RMM and IOS with EAX 7FE1h and 7FE2h. PDB status uses
zero, operations use one. The separate RMM witness has the same opt-in.

The original and candidate probes hash to
50B39F22B11D2976D5328E8FDC3171473408D3F01FE97900E63D84EA547C4517 and
9919DE70EC9E44B0DAA9457FB44D6D1C77D056628040FBF5A4B9439713098944.
Every completed probe reported RMMC, TSRA and PDBP, RMM counts 1/1,
one IOS publication and PDB ready 63 with zero fault. Win95 PSP call
counts were 1866 and 1895, Win98 4209 and 3741. The first 13 dwords
matched within each pair. The last two include the variable PSP count
and a non-result register. Me returned 7998 calls on the candidate.
The Me standalone control instead stopped at the same 0E screen as
[S3](t498-s3-p2.md) with no diagnostic receipt at 180 seconds.

Me timing control used a private x86 launcher, SHA-256
165E0947DF353DC61795684037F3B39EB00B043221D8C44FBF52134A2B2A0B93.
It requests Sleep(15000) before WinExec of the same probe. MS LINK
defaulted the subsystem version. The old set timed out at the identical
0E screen. No proof the launcher reached WinExec on that trial.
The merged probe also produced no receipt before timeout.
No causal claim. All eleven private stages were removed and protected
input hashes matched. The candidate is still gated on DOS box teardown,
intermediate registration parity in guests, Me failures and package tests.
The three independent VxDs remain the only published selection.
