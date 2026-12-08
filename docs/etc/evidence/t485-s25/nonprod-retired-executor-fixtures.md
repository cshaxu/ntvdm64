# P28 retired executor and T198 fixtures

35 files were removed after matching their working-tree bytes to the frozen inventory and locating their remaining references. A separate file-by-file list below records what each fixture exercised. These were projections of removed contracts, private record layouts or temporary observations. No production sources, build graph, guest bytes, or archive receipts changed in this work.

- The [T312 closure](../../../history/m0-t312-consolidated-history.md) explicitly retired the former machine executor, former #UD ingress, and its former transaction model. The actual CCPU/SAS composition retained the live bindings. The deleted tests assert the old storage and action ABI, including field offsets and synthetic range, payload and validation behavior. Their record types and action decoders have no selected implementation.
- The [T198 S121 closure](../../../history/m0-t198-consolidated-history.md#m0-t198-s121-closure-fixture-only-dem-lifecycle-ledger) records a fixture-only ledger. The removed test constructed synthetic service and record inputs.
- The T198 FastRead attempt fixtures recorded diagnostic attempts against the old provider. The current [selected CPU fallback check](../../../../test/mvdm-host/dos/verify-dem-source-contracts.mjs) checks original slow-path selector, fallback sequence, and selected source. [DEM directory reset](../../../../test/integration/dem_directory_reset_test.c) exercises current selected BOP entries. Restoring old counters would recreate test-only behavior outside the current contract.
- Current production-bound checks for CPU exceptions, DPMI, XMS, real guest startup and COMMAND remain selected. In particular the DPMI Xmem failure projection, actual memory-transition probe and XMS boundary fixture retain their own semantics. The retired Xmem adapter's synthetic machine allocator does not model the current selected provider.
- Source/build reference scan verified that only internal references remained. Existing historical evidence stays indexed. This file records source verification and removal only. Runtime results are attributed to the owning P28 verification batch.

Paths below are relative to `test/integration/fixtures`.

| DIR | File | Retired contract |
| ---: | --- | --- |
| 559 | `bulk_result_transaction_test.c` | Historical single-range bulk-result preflight and overflow rejection; removed provider header. Missing tracked provider(s): bulk_result_transaction.h line1. |
| 560 | `controlled_stop_service_test.c` | Historical controlled stop real-mode terminal IP/result shape; removed owner header. Missing tracked provider(s): controlled_stop_service.h line1. |
| 561 | `cpu_delta_abi_test.c` | Historical CPU register delta mask preflight with width/valid bits; removed owner header. Missing tracked provider(s): cpu_delta_abi.h line1. |
| 562 | `cpu_state_abi_layout_test.c` | Historical detached CPU state POD size/register-validity validation; removed owner header. Missing tracked provider(s): cpu_state_abi.h line3. |
| 563 | `exception_abi_layout_test.c` | Historical exception ABI layouts and resume/fail publication; removed owner header. Missing tracked provider(s): exception_abi.h line4. |
| 564 | `guest_gather_read_action_test.c` | Historical multi-span gather reads shape/range reject; removed provider header. Missing tracked provider(s): guest_gather_read_action.h line3. |
| 565 | `guest_range_test.c` | Historical end-inclusive guest address bounds/overflow utility; removed provider header. Missing tracked provider(s): guest_range.h line1. |
| 566 | `guest_read_action_test.c` | Historical bounded single guest-read action V1 preflight; removed provider header. Missing tracked provider(s): guest_read_action.h line3. |
| 567 | `guest_write_abi_test.c` | Historical guest write preflight guest address/target capacity; removed owner header. Missing tracked provider(s): guest_write_abi.h line3. |
| 568 | `host_transaction_abi_test.c` | Historical mechanical host transaction ABI test uses missing prefixed support headers and `.c`; remaining renamed helpers are detached too. Missing tracked provider(s): support/runtime_host_transaction_abi.h line3,  |
| 569 | `initial_state_abi_test.c` | Historical initial register and payload admission snapshot, range validation; absent owner. Missing tracked provider(s): initial_state_abi.h line1. |
| 570 | `initial_state_action_test.c` | Historical startup snapshot to one action/initial field state conversion; absent owner. Missing tracked provider(s): initial_state_action.h line1. |
| 571 | `initial_state_catalog_test.c` | Historical startup catalog fixed byte/range availability threshold; removed data owner. Missing tracked provider(s): initial_state_catalog.h line1. |
| 572 | `instruction_window_abi_test.c` | Historical instruction window evidence extent/remaining bytes check; removed synthetic ABI. Missing tracked provider(s): instruction_window_abi.h line3. |
| 573 | `machine_composition_test.c` | Historical machine composition injection into old executor; current selected native CCPU seam differs, removed machine composition header. Missing tracked provider(s): machine_composition.h line3. |
| 574 | `machine_mechanical_action_decline_stub.c` | Historical mechanical action decline-only link stand-in; mechanical_action.h owner removed, no caller. Missing tracked provider(s): adapter-mvdm-host-out/softpc/mechanical_action.h line1. |
| 575 | `machine_profile_abi_test.c` | Historical profile/admission, accepted observation ranges and conditional resume IP contract; removed machine profile. Missing tracked provider(s): machine_profile_abi.h line4. |
| 576 | `mechanical_action_abi_test.c` | Historical synthetic mechanical action layout fixed size; removed old architecture provider. Missing tracked provider(s): adapter-mvdm-host-out/softpc/mechanical_action.h line2. |
| 577 | `multi_write_abi_test.c` | Historical staged multi-write bounds and overlap validation; removed synthetic ABI owner. Missing tracked provider(s): multi_write_abi.h line2. |
| 578 | `multi_write_transaction_test.c` | Historical machine result + multi-write atomicity preflight; removed synthetic ABI owner. Missing tracked provider(s): multi_write_transaction.h line2. |
| 579 | `observation_transaction_abi_test.c` | Historical observation/write transaction preflight for max memory and descriptors; removed owner. Missing tracked provider(s): observation_transaction_abi.h line4. |
| 580 | `pending_action_test.c` | Historical bounded guest dispatch pending-action shape; removed owner. Missing tracked provider(s): pending_action.h line1. |
| 581 | `session_resource_abi_test.c` | Historical resource record validates handle/reservation masks; removed old runtime object model. Missing tracked provider(s): session_resource_abi.h line1. |
| 582 | `startup_plan_abi_test.c` | Historical startup plan validating CPU state, guest write extents and stack offset; all named public headers absent. Missing tracked provider(s): cpu_state_abi.h line3,  |
| 583 | `startup_snapshot_abi_test.c` | Historical startup snapshot guest buffers and identifier ranges; removed header/interface. Missing tracked provider(s): startup_snapshot_abi.h line4. |
| 584 | `startup_snapshot_evidence_test.c` | Historical snapshot static evidence write-out ABI/content; removed provider. Missing tracked provider(s): startup_snapshot_evidence.h line4. |
| 585 | `t198_s121_dem_lifecycle_ledger.c` | Historical T198 temporary DEM ledger implementation; header gone, only synthetic end-to-end replay source remains. Missing tracked provider(s): t198_s121_dem_lifecycle_ledger.h line1. |
| 586 | `t198_s121_dem_lifecycle_ledger_test.c` | Historical T198 temporary DEM lifecycle replay shape, private record counts and selector values; header gone. Missing tracked provider(s): t198_s121_dem_lifecycle_ledger.h line1. |
| 587 | `t198_s23_fastread_attempt_ledger.c` | Historical T198 fastread diagnostic ledger implementation; header gone, no current build caller. Missing tracked provider(s): t198_s23_fastread_attempt_ledger.h line1. |
| 588 | `t198_s23_fastread_attempt_ledger_test.c` | Historical T198 fastread attempt/retry structured record test; header gone. Missing tracked provider(s): t198_s23_fastread_attempt_ledger.h line1. |
| 626 | `support/dpmi_xmem_record_adapter.c` | Historical DPMI xmem mechanical adapter over old ordinary RAM reservation/machine provider; both headers gone and no linked current consumer. Missing tracked provider(s): adapter-mvdm-host-out/softpc/ordinary_ram_reservation.h line3,  |
| 627 | `support/dpmi_xmem_record_adapter.h` | Support-only public header for detached row626 DPMI mechanical adapter; retire coherently, no independent XP behavior.  |
| 628 | `support/host_service_contract.h` | Support-only retained historical host service contract name beneath row630; original prefixed include not preserved, no runnable current user.  |
| 629 | `support/host_transaction_abi.c` | Detached local host transaction implementation still includes a deleted prefixed legacy header; its only test names also deleted prefixed source. Missing tracked provider(s): runtime_host_transaction_abi.h line1. |
| 630 | `support/host_transaction_abi.h` | Detached transaction ABI helper references deleted CPU/guest/host-ABI headers; cannot rebuild compatible control merely by correcting names. Missing tracked provider(s): cpu_state_abi.h line6,  |
