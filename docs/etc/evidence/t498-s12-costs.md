# T498 S12 — Execution costs and validation

Independent tree d51b5abb1, [plan](../../proposals/proposal-execution-efficiency-001.md).
T497 S18–S24 are historical main-tree samples. They do not certify this tree.
Read the seven JSON files matching docs/etc/evidence/t497-s{18..24}-p1-result.json.
Sum unit.elapsedMs once per record, attempts[0].ElapsedMs for first integration,
and subsequent ElapsedMs and PreparationMs separately. Count successful Gate
names per package. Values below are milliseconds, rounded only in prose.

| S | Unit | First integration | Retry | Retry preparation | Failed gate |
| --- | ---: | ---: | ---: | ---: | --- |
| 18 | 326466 | 564326 | 479195 | 37823 | win31-standard |
| 19 | 336022 | 626163 | 269955 | 34517 | win95-desktop-audio |
| 20 | 349186 | 607271 | 0 | 0 | none |
| 21 | 306130 | 599316 | 0 | 0 | none |
| 22 | 289701 | 593890 | 0 | 0 | none |
| 23 | 284529 | 648058 | 268195 | 34613 | win95-desktop-audio |
| 24 | 297804 | 639697 | 248830 | 32408 | fatcmp95 |

All 11 integration receipts omit units after their separate checkpoint.
263 gate attempts include four failures. Each package has 37 distinct successes
and zero repeated successes. Retries cover failed and unreached work.
Retry elapsed sums to 1266.175 s, including 139.361 s preparation. Neither
number is a savings estimate. Investigate recurring audio failures separately.
The independent tree renamed several gates during driver consolidation.

## First candidates

- [Integration runner](../../../tools/audit/Invoke-ProductVerification.mjs) selects
  fixture builds by suite, prepares control inputs and only later validates
  OnlyGates. Reject invalid selections before launching builds. Trace positive
  dependencies before moving setup behind gate selection. Preserve missing
  input failures for consumers. Compare one audio retry with Full.
- [Unit checkpoint](../../../test/support/unit/verify-audited-unit-checkpoint.mjs)
  writes start and finish snapshots for eight lanes plus a final sorted result.
  Profile coverage recomputation before changing crash-visible progress.
  S24 secondary native CPU build took 61963 ms against 9298 ms execution.
  Inspect fixture target overlap and cache writers before parallel runs.
- Keep the four existing integration branches and nested desktop/audio split
  as the baseline. Model the unit lane dependencies separately. The alternate
  CPU has a separate worker cache but shared fixtures still need proof of
  isolation. Record critical path, CPU and peak scratch use per comparison.
- At T/S/P boundaries share the evidence index and immutable input identities.
  A qualifying closure Full already satisfies a coincident file checkpoint.
  T497's 30-file exception does not apply to T498. Record Codex tool-call and
  polling overhead separately when available. Historical traces are incomplete.

No deletions, waived gates, altered concurrency or measured speedup in this
initial sample. The inventory below groups cases by their executing lane.

## P2 — Reduce preparation

| Caller | Previously | Current contract |
| --- | --- | --- |
| Private drive setup and observation, WOW timeline | 14 command files invoked MSVC outside the graph | Same public commands and output names, native targets in the architecture graph. Four consumers share three path objects, saving nine duplicate compilations in one clean graph. Selector test macros remain private. |
| Clipboard, mine, message and shell fixtures | Combined DLL compilation and link | Six custom compile actions use the launcher. Link retains its exports and import library. |
| Tool bootstrap and Win95 instruction tests | Ninja without the launcher | Repository cache for native C and C++ including the machine fixture. |
| Unit target batches and integration probes | Separate unit graph shortcut and repeated integration configuration | One locked fixture graph per architecture. Check cache digest, options and tool selection. Reset omitted probe options. Ninja checks source and included definitions. |
| Full or selected retry | Control preparation even for unrelated cases | RPC requests client, bootstrap and monitor. Native GUI needs the GUI probe and monitor. Session isolation needs monitor. Only version negatives build and stage five variants. Only console, window and mixed batch need G7. |
| Test scheduling | Support, CTest, then addon alongside remaining host tests | Support first, then addon alongside the serial host chain starting at CTest. Join before final reporting. Retain both CPU profiles, negatives, guest and device coverage. |

Two consecutive forced-configure / receipt-reuse pairs used the same 15
x86 targets under concurrent load. All four ended with Ninja reporting no
work. Wall times in ms were 37937 / 18421 and 69265 / 10913. This compares
configuration cost only. A separate 104-action build and replay took
54627 / 13325 ms. Rebuilding HOSTPAIR after removing its test outputs
recorded a direct ccache hit. The NASM-only Win31 profile completed 21
steps without requiring MSVC. The OLE provider map built OLEHOST.DLL,
then a normal two-target batch reconfigured without the provider.
An unknown gate failed before input resolution or evidence allocation.
Build hygiene passed 29 assertions. No test case was deleted.

## P3 — Scheduling and scope

The [requirements table](../../../test/environment-requirements.json)
maps named cases to devices. Preserve four integration branches and the
existing desktop/audio combination. A timing sum over parallel branches
overstates wall time. The host chain and addon share a join after support.
The first checkout run included cold objects. Process-tree CPU totals and
peak temporary storage were not instrumented, so no CPU or peak space
saving is claimed. The original 13 release images match their committed
manifest. Independent local link inputs differ in all 13 hashes. The
isolated package is a fresh build and cannot certify the historical release.

## Consolidated S12 receipt

2026-12-15, independent T498 branch on 411fba826. Run tools/build.cmd
with VS2022, x86 SPC486 and x64, then build the control probes and stage
the 13 locally linked inputs with stage-system32.cmd and assets/winnt.zip.
Package AA6192C8-99A0-4FA2-B982-85FE9620B951. No product source, release,
guest installation or shared publication change.

Run node test/support/unit/verify-audited-unit-checkpoint.mjs with a fresh
output root. 1076 passes, 200 outside selection, 1514089 ms wall time.
Summed build and execution costs overlap across lanes. The longest chain
was support followed by host work, with addon overlapping CTest. The new
order moves addon earlier but the old overlap could also hide its entire
cost. No end-to-end scheduling improvement is inferred.

| Lane | Runs | Wall ms |
| --- | ---: | ---: |
| test-support | 43 | 4327 |
| ctest | 168 | 267418 |
| addon | 34 | 115490 |
| native-contracts | 200 | 176017 |
| host-objects | 278 | 338305 |
| cpu-ctest-spc386 | 168 | 163597 |
| cpu-native-spc386 | 106 | 512126 |
| cpu-host-spc386 | 79 | 52074 |

After the machine-fixture launcher change the addon lane passed all 34
groups again. Replaying the final unit build entry with the four recorded
fixture lists (34, 12, 51, 33 targets) found no work. The secondary profile
used the updated entry. No change to assertions, CPU selection or binaries
under test was needed. Unit receipt SHA-256 d02670d367ce6443953f0c91bf5fba0d3348f1618391d6003bc272eaaaff689b.

Run node tools/audit/Invoke-ProductVerification.mjs with --suite Full
--skip-unit-tests 1 --xp-guest-media 1 --full-deadlines 1 --window-owned-console 0,
the staged runtime, matching native paths, x64 observers and monitor RPC,
and default read-only O:/W30, O:/W31 and O:/W95C/WINDOWS. The second call
selected only the ten outstanding gates with --only-gates. Both runtime
manifests were identical. SHA-256 4ca7d7e0dfb619605cd02a406573bd10cc2a9c5ec31366a284c5c3b07b0df457.
First run 502513 ms including 28188 ms preparation. Retry 312737 ms
including 7547 ms preparation. Retry staged no control-inputs. Different
case selections preclude a direct speed comparison.

| Gate | First result and ms | Retry result and ms |
| --- | --- | --- |
| guest-media | passed 11387 | — |
| native-monitor | passed 10791 | — |
| console-input-batch | passed 16618 | — |
| ntvdm-export-ordinals | passed 640 | — |
| rpc | passed 21427 | — |
| ntvdmd-live | failed 29927 | passed 25980 |
| native-gui | passed 19906 | — |
| version-negatives | passed 2484 | — |
| guest-audio | passed 56219 | — |
| wow-frontiers | passed 67392 | — |
| strict-dir | passed 12374 | — |
| win30-enhanced | passed 102791 | — |
| Console-17 | passed 48846 | — |
| modern-edit-return | passed 44150 | — |
| win31-desktop-audio | failed 76803 | passed 117595 |
| cooked-return | passed 40766 | — |
| Window-17 | passed 45947 | — |
| rapid-relaunch | passed 5327 | — |
| interactive-relaunch | passed 8037 | — |
| session-isolation | passed 10160 | — |
| win31-standard | passed 75870 | — |
| retirement-wiring | passed 31827 | — |
| keyb-tsr-exit | passed 7254 | — |
| nested-window-handoff | passed 7392 | — |
| dos4gw-nesticle | passed 20802 | — |
| w9xcore-sys-version | passed 87925 | — |
| w9xcore-sys-xms | passed 23510 | — |
| win95-desktop-audio | failed 222231 | passed 179855 |
| w9xfat | passed 147385 | — |
| guest-lfn | passed 15772 | — |
| dos-install-drivers | — | passed 43565 |
| dos-redirector-netapi | — | passed 19028 |
| dos-vdd-devices | — | passed 22156 |
| patch-relocation | — | passed 10823 |
| mixed-batch-hooks | — | passed 37637 |
| wow-native-launch | — | passed 13777 |
| wow-sol-options | — | passed 16966 |

27 initial passes, three failures and seven unreached. Ten retry passes,
37 distinct successes. Timing receipt SHA-256 values in order are
93da628341c3cc419da9f8db8bc5e845bb0e46b23a0a17acc5ad5b5f78703920 and f249778775636a5ad483a28e7cf447ba88193329f8715627056caf0268af1008.

- Live VDD rejected a broker whose identity could not be read. Keep the
  ownership check. The failure did not recur. Its cause remains unproven.
- Win31 desktop audio failed preparing inputs at native CMake configure_file.
  Two unlocked writers shared build-tools. Route bootstrap and guest-tree-copy
  through the same locked graph. Four concurrent requests succeeded. The
  exact interleaving was not captured. This changes preparation only, with
  unchanged templates, product, test logic and previously successful outputs.
  The retry exercised preparation and both Windows desktop audio gates.
- Win95 desktop passed its desktop witness but missed the MIDI 500/1000 Hz
  sequence. Retry passed without threshold or guest changes. No product fix
  is claimed.

No explicit process-interruption experiment or paired cold Full runs.
Cache invalidation was tested with invalid receipts and option transitions.
Retain immutable result identities and the failure history above. Cleanup
inventory comprised 6071 files, 151588337 bytes across the three owned
scratch roots before removal. This is final occupancy, not a peak.
