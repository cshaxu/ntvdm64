# T495 S5 — TMRCMP98 addon delivery

Owner explicitly admitted the two components, unit tests, main-tree commit/push,
and win95-setup deployment for Win95 and Win98 on 2026-12-10. This is separate
from the concurrent FAT/LFN changes and from complete Win98 Setup acceptance.

## Architecture and provenance

Independently authored TMRCMP98.386 hooks VTD service 00050007; TMRCMP98.DLL
uses the existing BOP58 VDD mechanism and worker register exports. A private
16-bit code selector accommodates the original worker IP ABI. Host QPC is
converted into the guest's measured 1193180-Hz unit and anchored to original
VTD time. Original host timer.c, PIT port reads, IRQ0 and 55ms policy are unchanged.
There is no Welcome-name special case, forced positive timestamp, original guest
patch or new host interface. No third-party implementation was imported.

Initialization failures release acquired resources. System_Exit first unhooks
using the Win95/98 hook-chain header, then releases the VDD and selector. Failed
unhook retains the provider for remaining callers. The driver is static, not
hot-unloadable. Runtime source failures hold the last sample and are observable
through the driver's counter; elapsed time follows host QPC, not virtual CPU time.

## Verification

[Machine-readable receipt](t495-s5-tmrcmp98/result.json) records final released
hashes and unchanged frozen P8 host identity. Both components were built and
published to assets/release with source receipts and transaction hash checks.
Unchanged release images were copied byte-for-byte for the complete-manifest
transaction; this receipt makes no new validation claim for those components.
No addon was published into O:/WINNT or winnt.zip.

Published-image runs used separate physical runtime packages and private desktops,
C mapped to isolated copies under O:/tmp. Known COM1/2/4 prompts were ignored by
native probes. Win95 and Win98 FE both opened the actual TMRCMP98 device, reported
phase4, 1193180Hz, zero provider failures and 40 positive measured intervals.
Both original welcome pages rendered. Both followed the observed restart menu
and returned WIN_EXIT=255, with observer completion rather than timeout; this is
the existing restart-return convention, not a claimed zero guest exit code.
All owned workers ended. [Win95 data](t495-s5-tmrcmp98/win95.json) and
[Win98 data](t495-s5-tmrcmp98/win98.json) retain individual samples.

![Win95](t495-s5-tmrcmp98/win95.png)
![Win98](t495-s5-tmrcmp98/win98.png)

Two new unit groups passed: counter conversion/failure/overflow/repeated epoch
and real x86 DLL setter ABI; assembled VxD initialization, descriptor arguments,
registration/query/hook failures, rollback, flags/registers, diagnostic buffers,
unhook failure retention and idempotent System_Exit. Unit tests mock the far-call
external boundary; real selector/BOP execution is covered by guest runs.

Setup profile checks passed (build/tm98p/result.json). Four mocked-launcher
handoff cases passed (build/tm98-workflow2). The workflow fixture requires pending
WININIT.INI; the initial already-installed input lacked it and that attempt
failed as a fixture-precondition error. The corrected copied input explicitly
contains an authored pending-initialization fixture. This is script verification,
not another complete original Setup installation.

Earlier Win95 desktop-only observation did not load the driver because the copied
ROOT.DOS referenced the source install; it is not acceptance evidence. A Win98
mixed-dependency attempt was black and is also excluded. Final runs corrected
ROOT.DOS to the mapped guest Windows root and used the current published FATCMP95 dependency.

## Delivery boundaries

Non-#error mirror delta is zero. New source lives only in the two addon owners;
Setup scripts copy both release images and enable the VxD for both systems.
Full historical runtime regression, long-duration drift and suspend/resume were
not run. Equal adjacent counter values remain legal. No claim is made that every
raw PIT/IRQ consumer or all Win98 installation issues are repaired.
