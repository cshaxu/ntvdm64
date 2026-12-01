# S23 P94 Clipboard mirror review

Ordered file413/429 is src/mvdm-host/wow32/wuclip.c, fixed XP SP1 blob
2659506ee7be917625f0c5fd42a1441757f1b671. Its original SHA256 is
e1b5e40bf73784e8a2b13e93fea65710e7cc910ea26c2043fd467e44110e6124.
Before SHA2564f7949ffb22afda7be53bdc75974f0357dfa631cd7ec969d8edb8c41123637a0;
after6395415f9d8a4856e8d6a854047bceabd340afb3da2ed9b6b690fdeec133bf76.

## Restoration and measurement

Nonerror differences23points/90lines become17/75: -6points/-15lines.
Raw byte-sensitive differences24/101 become20/89. No newline normalization
or ignored line directives are used. The one unsupported original DEBUG arm
still contains its error; original-length layout replaces its trailing line
correction. All932 retained original nonblank lines map exactly. Required
corrections accompany functional differences, not separate retention claims.

The complete original W32ConvertObjDescriptor function is restored byte for
byte, including its original function-table call, failure return and unused
lazy-load branch. The already-present OleStringConversion table now starts
with the existing wow_ole_convert_descriptor provider. Its declaration moves
from the replaced body to the header area; the original table's generic
ULONG procedure field uses the selected x86 stdcall shape. No conversion
algorithm, new entrypoint, registration owner or state is created. This is a
static binding of the same provider that the old replacement called directly.

The selected WOW DLL entry bridge already binds ConvertObjDescriptor to that
B provider during process attach, before a guest request can execute; attach
failure prevents normal use. The provider retains its existing one-time ACP
table initialization and original C1 conversion. Nothing changes its lifetime.

X07216 remains pending at the new table binding, rather than being incorrectly
counted as fully eliminated. Six standalone line-only points are consolidated
or removed: X07198,X07200,X07202,X07205,X07214,X07215. Original blank lines and
comments outside the supported exclusion are preserved.

## Residual necessity and minimal choices

| Points | Responsibility and concrete boundary | Minimal retained choice |
| --- | --- | --- |
| X07194 | Public handle/provider declarations have exact pointer/return/calling-convention contracts. | Explicit existing services; no implicit C function declarations. |
| X07195-X07197 | ChangeClipboardChain requires native HWNDs, not guest low-word identities. Invalid nonzero input cannot become the valid NULL operation. | One shared resolver and two local operands. |
| X07199,X07201 | Native Clipboard owner/viewer may be foreign or retired; raw low-word truncation can alias another guest window. | Existing full-identity/generation lookup, no new aliases. |
| X07203-X07204 | OpenClipboard has the same identity boundary; modern USER does not call the historical WOW cache-retirement callback. | Resolve the native operand; on success only, reuse existing epoch/owner callback and original W32EmptyClipboard. |
| X07206-X07208 | Conversion failure is not delayed rendering; rejected copies do not transfer guest ownership. | Keep original conversion, check its result and native acceptance before cache publication. |
| X07209-X07211 | Metafile-picture rejection must not publish the guest cache or leak the call's native allocation/metafile; original unconditional guest-handle return falsely signals success. | Common failed-transfer cleanup and success-only result conversion. |
| X07212-X07213 | Viewer insertion and predecessor return cross both native/guest identity directions. | Existing shared resolver and inverse generation lookup. |
| X07216 | System OLETHK32 expects unavailable legacy WOW callbacks; the original algorithm is already hosted by C1. | Bind the existing original table and restore the entire original wrapper. |

The full handle consumer/provider chain is WU32 thunk -> public USER handle
resolver -> existing owned-object table or committed shared window view ->
modern USER; reverse results validate full identity and generation. The
unaltered page-domain fixture covers zero/sign extension, same-low-word
collision, external observed-window roundtrip and withdrawal after retirement.
Its actual production-provider checks passed in P93's class lifecycle run;
those providers and assertions are unchanged here. The original generic
HWND32 carrier remains available to original USER logic but is not a full
native public HWND. These are ABI/identity boundaries, not a claim that the
existence of an adapter alone proves necessity.

## Original controls and retained real evidence

The fixed XP WU32SetClipboardData body runs in the existing controlled-format
fixture with real HGLOBAL allocations and controlled conversion/acceptance:
30cases,12failures. It caches/returns rejected guest handles and turns failed
nonempty conversion into NULL delayed rendering. Current source passes30/30.
The six formats cover text, HDROP, both metafile-picture formats and both OLE
descriptors; NULL-input delayed rendering is retained. Controlled metafile
identities are not proof of real GDI conversion or live Clipboard transfer.

The complete fixed XP OpenClipboard/CloseClipboard functions also run against
the existing epoch fixture:27assertions,9failures,0cache clears. The current
functions/provider pass56assertions,0failures,6clears, including failed open,
same-process preservation, foreign replacement and reentrant retirement.
These controls use test-owned providers, not the user's Clipboard. Exact
sources, commands and original/current logs are in build/t485-s23/p94.

The [prior OLE investigation](../m0-t478-s38-clipboard-caret-investigation.md)
contains actual original USER16 descriptor requests, the system OLETHK32
null-callback execute fault, the unavailable registration contract, and
successful original C1 conversion after bounded binding. It specifically
disproves a missing-DLL assertion: the DLL and export exist, but their legacy
process callback environment is absent. This valid evidence is reused;
the obsolete replacement of the whole W32 wrapper is not retained.

The controlled-boundary runner still expected24cases although its existing
fixture already contained six conversion-failure rows and reported30. The
runner expectation is corrected to30; no assertions or cases are removed.

## Delivery state

Cached full build0, dual26 publication, final-package Product8/8, both actual
Win16 OLE descriptor rejection/forward/reverse/ownership checks and the
corrected controlled-boundary runner passed. [Receipt](s23-p94-result.json). No Full rerun is
claimed; next ordered checkpoint is420. Original guest remains unchanged.

413/429 audited and delivered,0local,16unreviewed. Initial7216/7321points
examined,105unreviewed;1299residual decisions pending.
Cumulative reduction6004points/7702lines. Global1340non-guest files:
798byte-identical,1058nonerror-identical,282different,2292points/39379lines
(deleted32350/added7029). All3086 source hashes reconciled;1746guest exact.
