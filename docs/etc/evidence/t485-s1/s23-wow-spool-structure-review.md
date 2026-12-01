# S23 P92 shell tables, spool and message structures

Complete ordered files403-410, following P91. XP objects are pinned by the
existing S22 file ledger. No original guest changes. Current proof root:
`build/t485-s23/p92`. Audit completion does not approve residual differences.

| File | Nonerror before | Nonerror after | Delta points/lines | Result |
| --- | --- | --- | --- | --- |
| wow32/wshltbl.h | 1/1 | 0/0 | -1/-1 | Original selected layout restored |
| wow32/wsocktbl.h | 1/1 | 0/0 | -1/-1 | Original selected layout restored |
| wow32/wspool.c | 2/6 | 2/6 | 0/0 | Two proved failure cleanups pending |
| wow32/wspool.h | 1/1 | 0/0 | -1/-1 | Original selected layout restored |
| wow32/wstbl.h | 1/1 | 0/0 | -1/-1 | Original selected layout restored |
| wow32/wstruc.c | 7/11 | 3/6 | -4/-5 | Layout restored; three message boundaries pending |
| wow32/wstruc.h | 1/1 | 0/0 | -1/-1 | Original selected layout restored |
| wow32/wsubcls.c | 1/1 | 0/0 | -1/-1 | Original selected layout restored |

## Layout and original units

No selected functions, declarations or data tables are omitted by this batch.
The original DEBUG_OR_WOWPROFILE, i386, NOTUSED, DEBUG and literal if0
conditions and their existing exclusion errors remain. The original
LF_FACESIZE compile-time error in wstruc.c is original source, not a project
exclusion. The measurement helper initially rejected that original error;
the existing original-error-aware helper resolves it without masking it.

Remove unnecessary line directives after equal-size replacements, or restore
original excluded-region spacing so selected original text naturally resumes
at its original diagnostic location. Diagnostic mapping is verified, not used
as evidence for retaining an adaptation. Remaining same-line DDE replacement
does not require an extra line reset. Selected nonblank tokens are unchanged.
The seven changed files verify18,64,59,17,1358,252,261 retained original lines.

Raw byte differences are not hidden: each small header changes2points/3lines
to1/2; wstruc.c changes11/99 to25/136; wsubcls.c changes2/67 to16/102.
The latter increases occur inside original excluded regions as spacing is
restored. Main nonerror counts above exclude only the evidenced original
branch bodies; newline, EOF and line directives outside those bodies count.
Per-file original object, SHA, raw/nonerror counts and mapping proofs are in
the seven `*-proof.json` files and the synchronized main ledger.

## Spool ownership: X07172-X07173

Actual chain: GDI OPENJOB -> WG32OpenJob -> native WINSPOOL OpenPrinter and
StartDocPrinter -> GetPrn16 -> LocalAlloc16 carrier. Only a successful carrier
allows later WG32CloseJob to recover and close the acquired native handle.
The original failed-StartDoc and failed-carrier paths free strings/DEVMODE,
but neither transfers nor closes that handle. Closing at the existing
acquiring owner is necessary; adding an outer owner or queue is not.
GetLastError is captured before closing, preserving the original failure code.

Existing real-body fixture: current72checks/0failures, original XP70/2.
The two failures are exactly failed-start and failed-carrier native leaks.
Loader failure fixture56/0. Native and Win16 providers are controlled fixture
boundaries; this does not prove a physical printer installation. Initial
negative extraction matched a call rather than Prn32's definition and failed
compilation; corrected declaration extraction alone was retried. Successful
current tests were retained. No production spool change.

## Message boundaries: X07179-X07181

Responsibilities, original limitations and minimal residuals:

- COPYDATA: actual getmsg16 callers CallMsgFilter/IsDialogMessage forward a
  native MSG. Original getmsg16 omits COPYDATA from the conversion branch,
  leaving guest segmented payload and sender unconverted. One condition
  routes it through the already existing ThunkMsg16 conversion/ownership path.
- DDE INITIATE: a nested failed WI32DDEAddInitiator can share the outer
  initiator window. Original unconditional WI32DDEDeleteInitiator removes the
  outer entry even though this invocation acquired none. Existing
  UnThunkWMMsg16 consults this invocation's ownershipFlags; replacing the
  direct deletion invokes the existing responsible cleanup, without new state.
- Plain messages: getmsg16 returns VOID; a valid thread message may have
  HWND0, so HWND is not conversion status. The full actual caller checks must
  reject failed payload conversions. Ordinary messages bypass ThunkMsg16 and
  therefore must explicitly report success through its existing result field.
  Removing caller checks would reintroduce forwarding failed conversions.

Complete current and original getmsg16 functions, with the actual DDE unthunk
case and controlled conversion provider, were compiled against native SDK
types. Current4/0; original4/3, corresponding to these three failures.
Successful DDE acquisition is released once in both versions. The fixture's
initial missing DDE header/MSG16 point field was corrected before successful
execution; initial compiler log remains. This is a function-boundary proof,
not a live-desktop claim or a new permanent production test framework.

## Delivery and progress

410/429 audited and delivered,19files and137initial points unreviewed.
7184/7321 initial points examined; pending1275. Batch reduction10points/11lines;
cumulative5996/7682. Cached full build0,dual26 hashes,Full32/32 pass on the
recorded final package. [Receipt](s23-p92-result.json).
Global1340non-guest files,798byte-identical,1057nonerror-identical,
283different,2300points/39399lines (deleted32360/added7039).
All3086 current hashes checked;1746 guest originals unchanged.
