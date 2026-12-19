# T501 S15 Compat necessity pre-study

For the [proposed S15](../../proposals/proposal-mvdm-native-host-services-001.md#s15-compat-necessity-audit).
Side research during S13, HEAD f88af3dea plus uncommitted changes. No
production edits, admission, publication or final acceptance. Recheck
against the accepted S14 revision. All 414 input hashes matched the S13
graph h and the live Compat tree at the end of the experiment.

## Coverage and limits

Local evidence is in `build/t501-s15-prestudy/`. The hashed files.csv
covers 414 files, 41468 lines and 1802649 bytes excluding README.
The families below route review by filename. They are not ownership
proof. Headers are counted once alongside implementations.

| Family | Files | Lines | Function records |
|---|---:|---:|---:|
| WOW including page domain | 192 | 22029 | 769 |
| VM, console, guest, CPU | 144 | 13308 | 578 |
| Base, RTL, VDM and network | 36 | 2132 | 80 |
| Other shared bindings | 42 | 3999 | 88 |

audit.py consumes build/s13graphh and scans src, test and tools.
functions.csv records 1515 tagged definitions with ranges, prior map and
call evidence. definitions.csv records 5199 grouped entries including
1786 macros, 1384 prototypes, 493 types, 23 externs and 1513 function
groups. These inventories overlap. references.csv records lexical
sites including tests and tooling. It excludes recognized declaration
lines, so distinguish a missing token from an unused function.
decide.py emits decision.csv. Of the 1515 records, 8 have projected
substitutions, 7 are held for console tests, 18 for registry locking,
29 for provider publication, 4 for callback ABI and 3 for ordinals.
101 further forwarding candidates need argument and boundary review,
103 require indirect reference tracing and 1242 have no demonstrated
substitution. This is a complete tagged inventory and a targeted
semantic review, not proof of necessity for all 1515 functions.
softpc_xt_storage.c supplies verbose storage. wow_common_dialog_calls.c
generates native calls by macro. Neither is empty despite zero tags.

## Eight projected folds

Paths below are relative to src/compat unless otherwise stated. Each
range refers to the input, before other deletions. No C1 or C2 edit.

| File and original lines | Consumer and alternative | Net B lines removed |
|---|---|---:|
| console_services.c 369-373 | Give input_operation at 317 the tagged entry name and external signature. Route 363 and 367 through it. Keep receipt and live input handling. | 5 |
| console_services.c 798-801, include/console_services.h 20 | console_legacy.c 235 calls ntvdm_console_prepend_keys_tagged with NULL receipts. | 5 |
| console_transport.c 66-70, include/console_transport.h 29 | src/ntvwm-exe/presentation.c 390 calls ntcon_worker_prepend_keys_tagged with NULL receipts. | 6 |
| wow_user_borrow_scope.c 390-393 | Promote borrow_window at 382 to the existing WINAPI enrolled-window entry. Retain once and update 407, 583 and 852. | 4 |
| wow_user_object_bindings.c 202-206 | Promote refresh_graph_owned at 174 to the existing WINAPI payload entry. Route 199 through it, preserving exclusive ownership and finally. | 5 |
| wow_window_client_state_bindings.c 55-59, include/wow_window_client_state_bindings.h 52 | At 126 use wow_window_client_capture_name_buffer with NULL scratch and zero capacity. Keep allocation and error handling. | 6 |
| wow_edit_state_bindings.c 114-117, include/wow_edit_entry_bindings.h 66-67, include/wow_edit_state_bindings.h 7-10 | At wow_edit_entry_bindings.c 187 call wow_control_original_provider()->finalize inside the existing terminal scope. Preserve the lifetime contract in the surviving declaration. | 10 |
| wow_user_registration_state.c 260-263, include/wow_user_registered_callbacks.h 10 | At wow_edit_entry_bindings.c 9 and 138 use the B registration provider's edit_callbacks_ready member. Preserve short-circuit order. | 5 |

Total 36 function lines, six declarations and four attached comment
lines. The exact projection saves 46 physical lines (41468 to 41422),
no source files. Restating comments at the surviving owner may reduce
that physical saving. No new provider, export, cross-layer import or
replacement body is needed. The NTVWM call site is line-neutral.
Three net test lines are separate. Remove the obsolete batch mock and
redirect the native console and WOW creation tests to the same parameter
combinations. The local projection.diff contains all 19 file edits.
Inspect it before use. Run git apply --check again on the accepted tree.

## Verification

project.py materializes only temporary variants. MSVC /Brepro compile
and DUMPBIN external symbol checks of 24 original/projected pairs
covering 12 basenames passed without new warning codes in trial.csv.
Includes worker SPC386 and default x86, WOW32, x64 worker and frontend
commands with repeated fixture targets. The Edit entry now references
wow_registration_provider_current. Confirm its owner in every final
link, including fixtures. This sample did not link the whole package.

batch.py rebuilt the affected controlled queue fixture and the two
Console objects, using the actual 17-object fixtures-x86 graph and
existing worker-base library. The fixture includes console_legacy.c
directly. Initial directory enumeration picked stale test/app objects
and produced LNK1169. Selecting only Ninja inputs fixed the experiment.
batch.txt records exit 0, pressure, mouse and relative motion (1000
records each), scanless text, expansion, receipt and lifetime checks.
No product matrix or live WOW session ran here. Before merging run the
selected layer gates, native console input and title handoff, Win16
creation, borrow and graph reentry, Edit teardown and callback checks.
Check both profiles and link maps. Reconcile tests with exported names.

## Exclusions and higher-value follow-up

- console_services.c 361-364, 406-415, 417-430, 577-592, 594-601,
  747-753 and 761-767 total 66 body lines. conapi.h redirects these
  APIs into native-console/console_client_test.c after line 44.
  See 272-315, 643-663, 688-788 and 816. Direct removal could silently
  exercise host functions instead. Check generic A/W expansion and
  nt_graph.c 1044/1115, nt_fulsc.c 303/2830. Keep the operation codes
  where other publishers use them. Zero credited.
- Do not merge the three legacy binders in wow_bitmap_bindings.c,
  wow_edit_native_bindings.c and wow_task_profile_binding.c blindly
  into immutable_binding.h. Conflicting registration returns
  ERROR_INVALID_PARAMETER in wow_task_profile_fixture.c 117. The shared
  helper reports ERROR_ALREADY_INITIALIZED. Never replace registration
  with a B-to-C1 import. Keep callout ordinals 266/267 and page-domain
  link publication ordinal 182. Revisit only with ABI approval.
- S16 should trace the object flow across wow_window_words_binding.c
  785-914, mvdm_softpc_wow_page_domain.c 1910-2083 and 2834-2992,
  and wow_user_borrow_scope.c 704-848. Compare actual fields, lock
  transitions, stale generations and retirement. Share one validated
  snapshot only if reentry and guest addresses remain correct. These
  ranges total 608 lines under review, not savings. Preserve original
  task init, retire and terminal windows at wow_user_task_lifecycle.c
  457-605, 1614-1692 and 1725-1796.
- S17 should compare mvdm_shadow_registry.c 663-735, 790-899 and
  1591-1659 for a shared enumeration cursor with distinct NT and Win32
  result conversion. Preserve the overlay, recursive lock and macro
  dispatch at 1669. Host registry access alone cannot supply guest
  isolation. Check cells_operation at console_services.c 627-738
  across A/W, clipping, transport capacity and partial replies.
- S18 should retain the existing Win16 direct-memory and undo
  counterexamples before replacing Edit. S19 should keep the relative
  path ABI conversion in base_classifier_path.c until a 12-byte caller
  record can safely consume the modern 16-byte result. No whole-file
  removal is verified by this study. Do not count review spans as cuts.
