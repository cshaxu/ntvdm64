# T490 S4 FATADD backend-failure import

## Question and inputs

Import only the FATADD failure-path change from neighboring commit fe3d46897,
against main33b39d5c7. The production ASM is copied from that exact Git object;
no Setup/CAB/DOSROOT, mapping-core or COMPAT95 change is selected. The source
is the project's independent addon, not an original guest or mirror change.
The owner explicitly requires addon-only targeted delivery, not Full, unless
one of the thirteen host components changes.

## Contract review

FATADD already owns all INT13/25/26 calls after successful installation and
rejects unconfigured disks instead of forwarding them. The change preserves
this interception scope when VDD registration/initialization fails. A FFFFh
sentinel prevents dispatch; INT13 returns AX=AA00h/CF=1 and INT25/26 return
AX=8002h/CF=1. Their existing RETF2 versus RETF stack conventions remain.
The INT2F presence query additionally exposes the handle in BX, so residency
is distinguishable from readiness. Existing query consumers select AX and
ES:DI/CX; none requires the old unchanged BX signature after return.

The unchanged original ISV_RegisterModule in nt_bop.c allocates at most10
slots and returns handles1..10, so FFFF cannot alias a real handle. It can
retain a registered module even when FatInit sets CF; that module remains
owned by the existing worker VDD lifetime. This import never dispatches it,
does not invent an unload/retry path, and does not change original VDD code.
FATADD's partial volume initialization already unwinds its owned allocations
and storage lock. A duplicate SYS queries presence before registration and
fails, whether the first instance is ready or unavailable. Retry after fixing
the input is by restarting the guest session, not loading a replacement SYS.

## Validation plan and observations

The existing authored DOS probe now requires resident/unavailable status,
all three vectors in the resident provider segment, exact not-ready results
for BIOS read/write and both DOS absolute I/O operations, and an unchanged
buffer sentinel. The normal case rejects unavailable status and retains its
two-volume file/sector/boot write assertions. The runner adds invalid-config
and duplicate-load variants; invalid configuration must produce INIT FAILED
from the real DLL. Failure cases must not create boot-state files.
The regular Full FATADD gate is extended with invalid-config and duplicate
cases for future Full runs; no Full is run for this addon-only delivery.

Initial native fixture invocation used build/t490-s4/native-state, which the
fixture correctly rejects at its path-ownership assertion before exercising
product behavior. Retry uses its existing build/private-drives/fat-check-
contract. Keep the failed attempt; it is not a production regression.
Build/publication and final targeted results are recorded in result.json.

## Boundaries

No claim of full writable FAT allocation, EDD, boot support, fresh Win95 Setup
or protection from every downstream handler is introduced. The source has no
fallback call on these three hooked paths, and the real guest verifies their
observable unavailable behavior. Existing Win95 natural exit1 is retained as
an explicit accepted boundary, never relabeled normal exit0.

## Final result

All six real DOS variants passed, as did the native retry, real Win95 DPMI
read/write witness and addon-publication positive/negative checks. Win95
reported its known exit1 boundary. Source ASM and rebuilt SYS exactly match
the selected neighboring Git blobs; the C DLL is unchanged. No Full was run.
The first governance pass rejected the active-heading spelling; the final
closure uses the required no-active-packet format and is checked again.
No runtime evidence is discarded or relabeled by that documentation fix.
