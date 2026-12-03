# Combo initialization owner audit

File54 in frozen S26 order; X07681 inserted29lines after original641.
Pinned XP path windows/core/ntuser/client/comboini.c, blob
fd0f1083974c4a740973985aa9265026e5fec7f2; original/current final SHA256
1d8e8fe34d6236316f2c445254113dd64720e86c43ca86f98fbe3f9b6d47ab8d.
The original prefix is untouched and the entire file is now byte-identical.
1point/29lines ->0. No #error or #line in this file.

The added wow_original_combo_info is autonomous, not an XP function. It reads
CBOX only after validating borrowed WND/client state and child identity, then
copies COMBOBOXINFO. Modern GetComboBoxInfo cannot read the recovered control's
state. B wow_control_get_combo_info acquires HWND/task/borrow scopes and invokes
the existing registered combo_info provider synchronously, preserving error and
releasing scopes in finally. Non-original HWNDs still use public USER. F entry
bridge and fixture provider both bind the same symbol with the same ABI.

Move the exact existing body/include to F's existing
src/wow32-dll/source/wow_control_extent_bindings.c. That owner already imports
and asserts CBOX/COMBOWND layout for its original-control metadata queries;
no new layout copy, algorithm, registration, callback or state machine. Its
existing product object is already in link-order. No direct B-to-C/F symbol
introduced. Source-shaped C layout imports stay in the outer owner. This is
correct placement of an autonomous appended function, not moving an original
algorithm or retaining equivalent unnecessary complexity under a shim name.
Moved body hash and bytes recorded by build/t485-s26/comboini/move.json.

54/99files source-reviewed;360/881initial rows plus13replacement points;
172whole delivered,4local,0approved,194pending,3measurement corrections,
521unreviewed. Non-mvdm713/28790,175byte-exact/35error-only/72differing out of282.
Cumulative actual reduction including local165points/4118lines; delivered
161/4086. File completion triggers P20 cached build, independent dual publication,
native control/lifetime coverage and actual guest controls, commit and push.
No Full until all99. Main/S25, guest and lib-nxvm remain untouched.

## P20 delivery and pause

[Receipt](p20-result.json): cached full build, independent dual13images/26hash
publication,40native controls, actual window-borrow combo-info lifecycle and
real Win16 control phases0-8/exit0 passed. Source hashes checked for all3101
mirror inputs. combo6/6 ->3/3; comboini1/29 ->0/0 byte-exact XP. Batch minus
4points/32lines, cumulative actual minus165points/4118lines. No original
algorithm changed; autonomous provider moved intact to its existing F owner.
54/99files;360/881original rows plus13replacement points;176whole restorations
verified,0local,0approved,194pending,3measurement corrections,521unreviewed.
Current non-mvdm713/28790:175byte-exact,35only-error,72differing of282.
Non-guest1355:817byte-exact,1109nonerror-identical,246differing,2082/35215.
Owner requests pause immediately after this small five-step delivery. No next
file started, no Full, no main/S25 integration or shared publication.

## Static combined-test import boundary

The direct window-borrow case first failed at link: restored P19 clres public
DialogBoxParamA/DialogBoxIndirectParamW definitions collided with USER32 import
thunks when worker and WOW32 were combined in one EXE. Production keeps those
modules separate. Weak /alternatename import-cell aliases did not solve it and
were withdrawn. Extend existing test-only wow_worker_static_imports with native
USER32 forwarders and two strong decorated x86 IAT cells in
wow_worker_native_imports.asm, using the existing MASM object builder. No
/FORCE:MULTIPLE, copied original algorithm or production change. Native dialog
calls still resolve from USER32; original provider symbols remain available.
Final window-borrow tests pass, including direct/message COMBOBOXINFO queries,
wrong-thread, invalid-size and cleaned-state refusals, dropdown and teardown.
Failed build logs retained beside retry2. The test-only change does not alter
the published DLL/EXE bytes or invalidate passed real guest controls.
