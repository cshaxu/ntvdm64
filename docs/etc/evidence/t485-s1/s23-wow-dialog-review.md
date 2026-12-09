# S23 P95 dialog mirror review

Ordered file416 is src/mvdm-host/wow32/wudlg.c, XP blob
e0ef7f22eb08db03413ca5ef65aa51ba7ba1872b. Complete-file review covers all six
initial differences, not just its declaration area. Nonerror6points/25lines
becomes5/23 (-1point/-2lines). No error arm exists. All1075 retained nonblank
original lines preserve original diagnostic mapping.

## Decisions by original point

| Point | Actual consumer and evidence | Minimum disposition |
| --- | --- | --- |
| X07220 | WU32DialogBoxParam consumes the exact three-field target and native entry; WU32IsDialogMessage consumes message cleanup. Original precomp lacks these modern boundaries. | Keep two explicit existing interface declarations and their mapping. |
| X07221 | DialogBoxIndirectParamAorW and pfnServerCreateDialog enter the existing B dialog scope and original C1 InternalCreateDialog. dlgbegin.c writes lpfnDialog through wow_dialog_host_set to native SetWindowLongA/W at DWL_DLGPROC. This setter does not decode a WOW procedure word. Modern USER requires an executable native DLGPROC; MarkWOWProc only encodes a segmented guest value. | Retain existing immutable native callback entry bound to W32Win16DlgProcEx. Replace separate field assignments with one initializer, reducing two diff lines. Keep allocation failure return before dialog creation. No new wrapper or state. |
| X07222 | ThunkWMMsg16 may create call-owned text mapping; native IsDialogMessage can raise before original normal unthunk. Cleanup reads the original input tag and ownership fields even if argument conversion failed early. | Zero initialization plus structured finally scope prevents reading uninitialized ownership and covers abnormal exit. |
| X07223 | ThunkMsg16 returns HWND, not a distinct success value: successful conversion may have HWND0. It separately records conversion success. Failed text conversion cannot be submitted to native USER as valid arguments. | Preserve explicit success check and original failure result0, rather than inferring failure from HWND. |
| X07224 | Standalone line correction only. | Consolidate with the adjacent required guard; point eliminated, no function change. |
| X07225 | Normal original unthunk consumes successful text mapping, but native exception bypasses it. wow_message_unwind16 releases only active input-owned text/COPYDATA, preserves last error, and does not replay output conversion. | Keep the existing synchronous finally cleanup. No queue, second ownership table or new lifecycle. |

The actual B provider is wow_window_procedure_entry.c. It copies the target
into an immutable worker-lifetime native entry; it does not retain the local
stack descriptor. Original W32Win16DlgProcEx remains the guest callback owner.
The initialized procedure field is immediately overwritten by the same original
MarkWOWProc encoding. Callback and wow_encoded values remain unchanged.

The actual message chain is WU32IsDialogMessage -> ThunkMsg16 -> ThunkWMMsg16
and its original parameter-map allocator -> native dialog provider -> normal
UnThunkWMMsg16; the finally calls the same ownership-aware release when normal
conversion did not complete. Reverting only the call-site cleanup would leak
the captured mapping on an exception; reverting the success guard would call
native USER after rejection. This is a concrete control-flow/ownership
boundary, not proof based only on existing adapter dependencies.

Existing test/integration/observation/wow_message_construction_fixture.c compiles the actual
current WU32IsDialogMessage body. Its three cases assert normal conversion,
native exception with zero remaining mappings, and rejected conversion with
zero native calls/result0. The selected Transaction runner also covers five
dialog callback cases and nineteen message allocation families. These are
controlled services, not real guest acceptance. The final-package SOL Options
test separately verifies real original guest dialog creation and callbacks.

## Verification and progress

Cached full build0, dual26 publication, Product8/8, message transaction and
actual original SOL Options child dialog/close/parent recovery passed.
Replacing only WU32IsDialogMessage with its complete fixed XP body in the same
fixture fails mapping lifetime and rejected-conversion assertions. The current
body passes. [Receipt](s23-p95-result.json). Source/mapping measurement is recorded in build/t485-s23/p95. No new
Full pass is claimed. The two preceding format files are included
in this same batch. Their combined delta with this file is -4points/-5lines.
416/429 reviewed and delivered,0 local,13 unreviewed. Initial7225/7321 points
reviewed,96 unreviewed. Pending1304; cumulative6008points/7707lines.
Global1340files,798byte-identical,1060nonerror-identical,280different,
2288points/39374lines. All3086 source hashes and1746 unchanged guest originals verified.
