# S23 host input and interrupt layout review

Fixed XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89 raw objects.
[Point proof](s23-host-input-layout-points.json) records every original ID, object,
hash, raw/nonerror delta and mapping check. Original guest is unchanged.

| File | Nonerror before | After | Raw before | After | Exclusions | Mapped original lines |
| --- | --- | --- | --- | --- | --- | --- |
| nt_hosts.c | 16/17 | 1/2 | 16/78 | 17/92 | 6 | 382 |
| nt_input.c | 1/1 | 0/0 | 2/4 | 1/4 | 1 | 104 |
| nt_inthk.c | 7/7 | 0/0 | 14/27 | 9/20 | 7 | 184 |
| nt_keycd.c | 5/9 | 2/4 | 10/341 | 11/642 | 5 | 598 |
| nt_lpt.c | 47/47 | 0/0 | 94/194 | 50/194 | 47 | 651 |

## Complete-file conclusions

All meaningful selected source is unchanged. Restored original physical layout
eliminates repeated numeric mappings; original proved exclusions remain under
their original conditions, with no invented guards. Raw excluded whitespace
may increase raw changed lines; primary nonerror counts retain all mappings.
No function, declaration group or data table is newly omitted or relocated.
No layer dependency or callback ABI changes.

- X05813: SetupConsoleMode original preserves QuickEdit. MvdmGet/SetConsoleMode in compat/console_services.c:542-561 and NTCON console_frontend.c:412-417 preserve actual native mode without normalization; host_disable_stream_io only adds WINDOW/MOUSE flags. With initial QUICK_EDIT, original retains native selection interception. Single EXTENDED_FLAGS/clear-QUICK_EDIT expression is the native input boundary; no alternate path or new state.
- X05834: KeyMsgToKeyCode ordinary Scan1ToKeynum has133 BYTE entries. Original > admits scan133 and indexes one byte past array. >= rejects it. Existing actual-object keycode fixture --boundary sets adjacent byte sentinel and verifies rejection; no helper or table rewrite.
- X05835: KeyMsgToKeyCode enhanced Scan1ToKeynumExtended has84 BYTE entries. Original > admits scan84 and indexes one byte past array. >= rejects it; same actual-object strict boundary witness. Preserve all original table values and conversion algorithm.

Three residuals are evidence-backed pending decisions, not owner-approved.
QuickEdit evidence is a current-source/native API contract counterexample,
not a new physical-click observation. Array evidence is explicit bounds and
existing actual-object sentinel tests, to be rerun on the final object.
Historical T483 r1146-r1150 and r1170-r1172 corroborate, not replace, this review.

Batch76/81 to3/6, net-73/-75;73 original register points restored locally.
Cumulative reduction5095/5856; global3200/41223. Source-reviewed296/429,
5889/7321 initial points;1432 unreviewed. Delivered291 until this batch finishes.
Pending807; approved0; no unfinished investigation in these five files.
Next file nt_mem.c; last Full290,next300. Build/publication/tests pending.

Final review also removes the unnecessary inserted blank before#line242.
The intermediate package/test attempt remains evidence, not final identity.

## Final delivery

[Receipt](s23-p67-result.json): cached full build0, dual26 hashes, Product8/8,
actual keyboard/input object contract plus both strict array boundaries, CCPU
monitor/DPMI cases and frontend-handoff source check passed. Original mappings
1919/1919 agree;66 exclusions unchanged;3086 hashes reconcile, guest1746 exact.
Initial incomplete build launcher is retained as a failed attempt, not a pass.
Delivered296/429;5889/7321 initial points reviewed; pending807,approved0.
Non-guest1340,byte797,nonerror-identical996,different344,3200/41223;
deleted33223/added8000. Batch-73points/-75lines; cumulative-5095/-5856.
Last Full290,next300. No fresh full desktop/audio claim in this targeted batch.
