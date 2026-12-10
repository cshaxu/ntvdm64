# T495 S5 P8 — physical RAM backing and quick-event calibration

## Scope and evidence

The owner approved the minimal repair and its +3-point/+11-line non-error
mirror increment on 2026-12-09. Base is
661741139ce3ee04df713e6a868ef95f4bce8afc. This P does not close S5 or claim
completed Windows 98 installation. Original guest files and media are unchanged.

Original SMARTDRV releases its XMS cache and reports physical address110000,
length800 KiB units (2 MiB), through INT2F AX4A10/BX9. The original XMS/suballocator
then really decommits that backing. Win98 subsequently uses the physical pages
without reacquiring a host XMS allocation. Independent PDE/PTE inspection
agrees with CCPU translation. Another original VMM probe reads physical1000000
before any corresponding XMS allocation. Keeping freed XMS alone is insufficient.
The original XP allocation path is not asserted to be faulty for its DOS
contract; supporting a complete guest operating system exposes the missing
physical-RAM lifetime boundary. Research inputs and observations remain in
build/t495-owner-01/ownership-findings.md, events11/15/18.json and fault15.bin.
Research runs with incorrectly linked diagnostic objects are explicitly excluded
there. Their results are not formal package verification.

## Production design

Compat's existing physical mapping owner now backs ordinary RAM for its lifetime.
Original XMS/suballocator allocation bits, failure results and reuse ordering stay
unchanged. Only owned ordinary RAM retains backing after logical decommit;
external allocations retain native behavior. EMS pool creation transfers its
range into the existing section/placeholder mechanism. Failed creation restores
backing; normal destruction restores ordinary RAM. EMS page release still
removes aliases, and subsequent page allocation remains zero-filled. Requests
crossing into the EMS pool are rejected. Teardown releases all owner resources.
There is no global VirtualFree replacement or additional allocator/state machine.
The cost is earlier Windows commit-budget consumption for configured RAM;
allocation failures remain explicit, and pages need not be eagerly touched.

The existing CCPU quick-event macro counts elapsed ticks even when the event
countdown is zero. The existing CVIDC calibration provider reads and clears that
counter on the CPU thread. HLT uses the same macro. The original XP qevnt
averaging, conversion and overdue-event algorithm is unchanged; remaining
cpu_heartbeat is not substituted for elapsed work. No lib-nxvm change is made.

## Mirror and inventory accounting

Pinned source: XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
Raw bytes, newline, EOF and #line remain included; only evidenced original
#error branches are excluded. No new exclusion is introduced.

| File | Before points/lines | After points/lines | Delta |
| --- | --- | --- | --- |
| softpc.new/base/ccpu386/c_main.c | 53/201 | 56/211 | +3/+10 |
| softpc.new/base/cvidc/ev_glue.c | 4/86 | 4/87 | 0/+1 |
| Compat implementation and tests | not mirrored | not mirrored | 0/0 |

Global non-guest population:1418 ->1418; byte-identical885 ->885;
identical after exclusions1178 ->1178; differing240 ->240;
points1774 ->1777; changed lines32694 ->32705. Guest1746/1746 byte-identical.
Current census reports zero unresolved exclusion masks. Before totals use the
same current population with this P's measured increment removed, consistent
with the prior S4 final census. Main and pending inventories retain all remaining
points, including the three approved additions X08391–X08393. Approval does not
remove a residual from the pending inventory.

## Maintained verification

The physical-mapping unit exercises initial ordinary RAM, post-free data and
writes, cross-EMS rejection, two owners/aliases, mapping queries, repeated EMS
release/zero reallocation and restored backing after pool destruction. Its
lifetime companion releases initially committed arenas and checks failure,
reuse, double-release and handle balance.

The existing CCPU event-consumer fixture extracts the actual macro/getter and
checks countdown1/7, zero-countdown1000 ticks, read/reset and HLT progress.
The actual qevnt-object fixture checks calibration using supplied elapsed input
alongside its original queue/reentry/allocation-failure assertions. These tests
claim their bounded source/object contracts, not complete guest installation.

Delivery: cached x64 and SPC486 full builds exited0. The 13-image package was
published to assets/release and O:/WINNT/SYSTEM32; all26 hashes were verified.
The [machine-readable receipt](t495-s5-memory-timing-result.json) records the
package, source hashes, commands, units and four passing integration gates.

Maintained units:575/575 host/support cases passed, followed by26/26 addon
groups, totaling601/601. The initial addon attempt overlapped independently
edited LFNCMP95 tests and failed; that failure remains recorded. Only that
lane was retried after its source was frozen. The independent addon changes
are excluded from this P8 commit and must receive their own delivery.

DOS4GW/NESticle, WOW SOL Options, Win3.1 and Win95 desktop/audio gates passed.
The desktop/audio gates cover WAV, MIDI, fullscreen roundtrip and retirement.
Win95 retains its documented exit1 boundary; it is not reported as normal0.
Selected gates are not an unfiltered Full. No completed Win98 installation
or S5 closure is claimed. Verification setup failures (missing fixture/native
identity arguments) were resolved in build-owned runner configuration before
any test verdict; no product modification was needed.

## Final-package Win98 boundary run

Package5D152A15-CE26-4567-AE1F-AFC3B851D747, worker SHA256
BF20B2727FE930DC3E0A5622C1909526739601C01F6365A0ECA395A1CE404E75,
ran a fresh copy of O:/drivec98 as O:/tmp/w98p8, with the previously
verified research PATCH configuration. No guest executable was altered.
The original installation remained untouched. The isolated package was n1A6.

The worker remained alive through the 300000ms observation and reached the
[graphical installation background](t495-s5-memory-timing-win98.png).
Observer result is timeout, termination marker0x53504354; runner exit0 means
cleanup succeeded, not guest completion. This confirms progress beyond the
previous native access-violation boundary, but does not prove Setup completes
or that all later Win98 compatibility issues are repaired. The package and
owned installation copy were removed after saving evidence. Raw records:
build/t495-s5-p8/win98/{runtime.json,result.json,observer-owner.txt}.
