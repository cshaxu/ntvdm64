# Original RMM through an external driver

Owner-directed side delivery, 2026-12-02. Question: can Win95's registered
original RMM.PDR run on NTDOS without changing its disk image or applying
runtime instruction patches? This record does not replace the active packet.

## Result and implementation

Yes within the tested file-backed profile. RMMCOMP.386 is an independently
authored static VxD. It hooks VMM Exec_Int through Hook_Device_Service,
recognizes the original RMM metadata query pair, and supplies a private
empty DOS7 block-device view. Other callers chain unchanged. The original
RMM code, NTDOS CDS and SFT are not written by this driver. VMM still performs
its normal service-call dispatch/resolution; this is not a runtime binary
patcher. The old patch95 prepare-rmm utility remains for historical tooling,
but the production APPLY path no longer invokes it.

Original RMM: 13221 bytes, SHA256
`209F29406247807C4193BFC443661A003B69F9391C11BB0B4E4F8A60AEFBE2B0`.
Released RMMCOMP SHA256:
`3151FE168015C6A25CFDC1475AB9646D3F90F88D312B64724B3E0D39B62BA3C7`.
The source/build receipt is in the addon manifest. See the component README
at `src/addon/rmmcmp95-386/README.md` for offsets, lifetime and diagnostics.

Microsoft's [VxD service documentation](https://www.pcjs.org/documents/books/mspl13/win/w3ddkvxd/)
describes Hook_Device_Service. Local original RMM instructions and the NTDOS
layout were inspected read-only to establish the caller and data contracts;
no original source or code body was imported into the addon.

## Evidence

[Machine-readable receipt](rmm-original-driver.json) retains exact host
package hashes, four runtime results, original/adapter identities, query
witnesses, environment and owned background process exits. Build/test cwd
was the repository root. Raw stdout/stderr and attempt scripts are under
`build/rmmcompat`; final runtime used its `runtime-final.ps1`. The reusable
parameterized entry is `test/integration/rmmcompat_runtime_test.ps1`, with
InstallRoot, OutputRoot and PackageRoot arguments. Its native preflight
requires private-desktop and wave-output; the later entrypoint refactor was
syntax checked, while the equivalent concrete four-case run was executed.

| Check | Observation |
| --- | --- |
| Actual NASM instructions under Unicorn | Valid view; wrong function/caller/VM chains; page guard; consumed pairing; original caller bytes unchanged |
| DOSONLY 0, multitask 0/1 | Desktop/mode witness passes; 0803 and AH52 counts each 1 |
| DOSONLY 1, multitask 0/1 | Desktop/mode witness passes; 0803 and AH52 counts each 1 |
| Original file identity | Unchanged before/after all four runs |
| Disabled-addon control | Desktop still passes, API witness all zeroes |
| APPLY/UNAPPLY | Original RMM and unrelated RMM/KRNL backups unchanged; no new RMM backup |
| Configuration | All four profiles, repeated toggles and original INI restoration pass |
| Failure paths | Unsupported RMM rejected; unsupported VMM rolls back; command safety passes |
| Publication | Seven-driver manifest, source/build receipts and publication preflight pass |

Concrete fixture receipts: `build/RP02` for profile generation,
`build/RR03` for apply/unapply, `build/RM01` for four installation profiles,
`build/rmmcompat/publication` for publication, `fail-vmm2` for rollback and
`final-d*-m*` for runtime. The normal existing Win95 exit-code-1 boundary
was accepted in every run; normalExit is false, not silently reported true.
The no-addon control demonstrates that desktop startup alone does not prove
the old RMM patch was necessary in this copy. Positive query witnesses and
the instruction/data tests establish that the new adapter actually ran.

Earlier attempts are retained: run1/run3 failed package preconditions before
guest acceptance; run4/run5 were positive prototypes. The first profile
fixture exceeded the PIF path budget; RP02 uses a shorter owned path. The
first apply roundtrip exposed CMD nested-quote handling in the new hash
check, fixed before RR03. The first optional VMM failure fixture passed a
slash-form path to CMD COPY and did not exercise rollback; fail-vmm2 passed
after path normalization. These attempts are not final passes.

## Delivery boundaries and hand test

Production APPLY now verifies the original RMM hash before mutations,
installs RMMCOMP and always enables it through WIN.CMD. APPLY and UNAPPLY
never modify RMM or consume an older RMM backup. Existing patched user
installations are not silently migrated. VMM32, private SETVER and mouse
preparation remain; this is not an entirely unmodified Win95 installation.

The isolated O:\tmp\r95 copy is retained for owner testing through
O:\tmp\r95\PATCH\WIN.CMD; its owner record is `build/rmmcompat/copy2`.
The user's O:\WINDOWS installation was only read. No addon is installed into
`O:\WINNT`. The tested host snapshot is package
`3EDF4825-4AB6-41B4-B025-E29F384E4CDA`; concurrent main-session host publication
is separate and is not claimed as this run's tested snapshot.

Manual acceptance remains pending. Raw DOS7 disks, other RMM revisions,
audio playback, application stress, hot reload and normal Win95 shutdown
are not established by these startup witnesses. The private view deliberately
advertises no block devices; it does not emulate missing raw-disk services.

## Owner-requested naming update (2026-12-03)

The current component is `src/addon/rmmcmp95-386`, source `rmmcmp95.asm`,
VxD name RMMCMP95 and released file `assets/release/rmmcmp95.386`.
`build.cmd` without arguments uses the shared cached build/publication pipeline
and updates the addon manifest; an explicit output filename only builds and
copies that file. Win95 launcher and its tests use the new filename. The
publisher removes the retired RMMCOMP.386 release alias after successful
replacement. Historical receipts above retain their original names/hashes.
The owner initially requested no commit or push, then authorized a local
commit after review on 2026-12-03. Push remains excluded.
Naming verification logs are retained under `build/rmmcmp95-rename`.
