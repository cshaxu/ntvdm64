# clres.c ordered audit, in progress

File52/99, initial nonerror25points/3061lines, four error exclusions.
X07650(0removed/2added), X07651(0/9), X07652(0/2): fully restored locally.
Original precomp.h now resolves through the existing per-unit header search
path. Resource composition selects existing bitmap/menu bindings; dialog
composition still uses its existing control-client environment. No provider,
runtime algorithm, queue or state owner was added. Constants/types are now
retained in both profiles; no compiler evidence required their exclusion.
Existing bitmap fixture override remains confined to the resource header.

Three actual product-derived unit compile commands pass: resource-header,
dialog-header, bitmap-fixture-header (exit0 each). These are unit controls,
not the whole-file delivery or runtime acceptance. Four error arms unchanged.
The historical standalone bitmap-header fixture is not a selected production
consumer; its include profile will be checked when the file/test closure is
completed. All other file points remain unreviewed, not retained by default.

Local file25/3061 ->21/3048: minus4points/13lines. Three whole restorations;
one additional current-block reduction coalesces unreviewed X07655/X07656.
Do not count coalescing as another original restoration.

51/99files complete; file52 reviewed3/25.331/881original rows plus7replacement
points reviewed;162whole restorations delivered,3local,0approved,170pending,
3measurement corrections,550unreviewed. Non-mvdm719/29596 across73of282files;
nonguest2088/36021. Delivered reduction155/3299; including local159/3312.
Evidence: build/t485-s26/clres/{original.c,before.c,raw-diff.json,
compile-contexts.json,*-header.log,*-header.exit,header-measure}.

## DC, resource helpers and one-object composition

X07653 restores the exact GETINITDC/RELEASEINITDC definitions. Original
clglobal provides gfSystemInitialized (zero initialized; no selected setter).
The original false arm creates/deletes its display DC; the true arm borrows
and releases the screen DC. Existing NtUserGetDC public API binding supplies
GetDC, not a new DC owner. Removed B replacement macros. The native bitmap
fixture explicitly exercises both states; bitmap dimensions, nested/parallel
loads, GDI counts0->0 and failure cleanup all pass. Product state is unchanged;
fixture state is local test input. Three unit configurations compile.

X07654-X07656 restore SplFindResource/SplFreeResource and their original
comments. No selected host call site was found; retained original callback
table/globals satisfy real product linking. No new runtime route is enabled;
this is not proof that the legacy resource table now has newly wired callbacks.
The first restore experiment omitted a closing brace; helpers2 corrects that
range and compiles. Both split and merged actual product object links pass;
an earlier link setup selected a Ninja dependency label, corrected to .obj.

The single-unit composition compiles and links both retained resource and
dialog algorithms together. Existing finite bitmap provider is composed after
the dialog type environment; gpsi references in this file are confined to bitmap
functions. Remove the duplicate object and all resource/dialog selection frames,
including coupled EOF X07674. There is no second state or new runtime provider.
The bitmap unit test cannot link unused dialog dependencies just with /Gy;
that experiment was withdrawn. Existing ntvdm_source_projection now selects
the exact current bitmap prefix/body, tracks source changes and hashes, and
the unchanged production algorithms pass the fixture. This does not copy an
independently maintained algorithm or reintroduce product selection guards.

Final first192original lines are byte-exact. The extra join blank and redundant
line80 anchor are gone. All four original error arms remain. The temporary
scanner's ordinal-only DBG pairing became wrong after profile removal; exact
logical anchors now take precedence and match original1904-1919,3160,
4362-4364,4659-4672. The erroneous candidate measurement was never entered
in the ledger; no new measurement correction or restoration credit is claimed.

File25points/3061lines ->16points/3000lines: reduction9points/61lines.
Eight original points restored locally (first7 and coupled X07674); the
additional current-block reduction coalesces unreviewed X07660/X07661.
51/99files complete; file52 reviewed8/25;336/881original rows plus7replacement
points reviewed.162whole delivered,8local,0approved,170pending,3measurement
corrections,545unreviewed. Non-mvdm714/29548; nonguest2083/35973.
Delivered reduction155/3299; including local164/3360. No full batch build,
publication or guest acceptance yet: seventeen historical points remain here.
Evidence build/t485-s26/clres/dc-*, *helpers2*, *final2-link*,
unified2-final-link*, unified-fixture2*, prefix-measure.

## X07657 accelerator/resource group

Initial deletion404/addition1 is partly restored, not a whole restoration.
Original lines280-359 FindAccResource/AddAccResource and401-499 LoadAcc
are restored byte-for-byte. XP client/user32.def:571 explicitly exports
CreateAcceleratorTableW=NtUserCreateAcceleratorTable. A one-line binding
uses that existing public provider; no accelerator algorithm moved into B.
Original gpac and gcsAccelCache storage remains in clglobal.c. These restored
helpers do not introduce a new selected caller or callback initialization.

Full-group source compilation succeeds with three undeclared private calls;
actual product-object linking fails with public USER32 duplicates (LoadStringA/W,
CreateAcceleratorTableA, CopyAcceleratorTableA, DestroyAcceleratorTable), plus
missing NtUserCreate/Copy/DestroyAcceleratorTable and LoadStringOrError.
Keeping native USER32 ownership avoids recreating its private handle/cache
and string-loading closure. The three remaining ranges are tracked as X07657
(original193-279), X08297(360-400) and X08298(500-596), each with its line anchor.
They remain pending decisions, not approved retention or whole restoration.

A helpers-only control initially fails solely on HMValidateHandleNoDesktop:
the B bitmap header overwrote the existing retail UserAssert with assert.
XP w32inc/w32err.h:142-145 makes UserAssert empty outside DEBUG; selected
control-client explicitly rejects DEBUG. Make the bitmap default conditional
on no existing UserAssert, preserving standalone fixture assertions while
honoring the caller's original release environment. This removes the false
private-handle dependency without a new stub. Helpers-only compile/link pass;
the final production source with LoadAcc also compiles and links exit0.

Evidence: build/t485-s26/clres/accel-*.{log,exit}, process JSON records,
restore-accel-helpers.py, restore-loadacc.py and loadacc-measure. Initial
script preparation failed before compiling; PID35208 ended without a build.
Corrected controls have independent logs; failed full-group links remain.
Four error arms are unchanged; restored original ranges have exact logical
line anchors. Final batch build/publication/runtime acceptance is pending.

Current file18points/2823lines versus initial25/3061: minus7points/238lines.
Compared with previous local16/3000: plus2points/minus177lines, because
three actual public-API boundaries replace one wholesale deletion. No new
functional mirror lines; file-level points and lines both decrease.
File52 reviewed9/25;51files complete.337/881initial rows plus9replacement
points reviewed;162whole delivered,8whole local,0approved,173pending,
3measurement corrections,544unreviewed. Non-mvdm716points/29371lines;
nonguest2085/35796. Cumulative actual reduction including local162/3537;
delivered reduction remains155/3299. Partial X07657 adds no whole restoration.

Ledger synchronization also found eight pre-existing HEAD rows whose decision
text contained an unquoted comma. CSV rewriting now preserves the complete
text and quotes those fields; no prior disposition changes. An interrupted
rewrite was restored from this branch HEAD and all current file52 edits were
reapplied before verification. Final checks:3042point rows,173pending rows,
3101file rows, unique keys and no malformed fields. Current source hash matches
the fresh measurement; both restored ranges are byte-exact. See
build/t485-s26/clres/check-accel-record.py. This bookkeeping repair is not
counted as a mirror restoration or an additional reviewed point.

## X07658-X07661 dialog and cursor ownership

X07658(+1line anchor) and X07659(-42lines) are fully restored locally.
Exact original DialogBoxIndirectParamA/W compile and link with the actual
product objects without new bindings. There is no demonstrated reason to
omit them. Existing WOW caller wudlg.c continues through the admitted scoped
DialogBoxIndirectParamAorW provider; these native-shaped wrappers add no new
production call site. Evidence dialog-wrappers.exit/link.exit=0.

X07660 restores original807-1041 (235lines), including modeless creation and
resource dialog wrappers. The first compile fails on missing forward declaration
CreateDialogIndirectParamAorW, not on an unavailable algorithm. Restore the
original public/internal/windows/inc/winuserp.h:1282-1288 declaration in the
resource composition header. Creation-group2 compile and actual product link
pass. Remove redundant line807 anchor; no new provider, state or algorithm.

Remaining X07660/61 is the one current deletion1042-1542 plus line1543 anchor.
The original client calls NtUserCallOneParam(SFI__CREATEEMPTYCURSOROBJECT),
_SetCursorIconData and NtUserDestroyCursor; kernel/loadbits.c:26-45 implements
the first through HMAllocObject(PtiCurrent(),TYPE_CURSOR) and PtoH, including
process/public ownership. UnlinkCursor and DestroyEmptyCursorObject own the
original process/global caches and HMFreeObject. The selected WOW wcuricon.c,
wucursor.c and win95.c use modern public CreateCursor/CreateIcon/GetIconInfo
handles. Public APIs do not expose allocation of an empty object followed by
writing XP private CURSORDATA or its cache links. Recreating that ownership
would be a second USER object implementation, not a missing typedef repair.
The full restoration control also fails on the generated private dispatch ID;
this compiler failure alone is not the retention evidence. Original scf.lst:71
identifies its server owner. No guessed dispatch number or private ABI thunk
was added. Native public cursor wrappers remain with that same object owner.
X07661 is a separate historical range, not another physical difference block.

File25/3061 ->16/2545, reduction9points/516lines.51files complete;
file52 reviewed13/25.341/881initial rows plus9replacement points reviewed;
162whole delivered,10local,0approved,175pending rows (two share one block),
3measurement corrections,540unreviewed. Non-mvdm714/29093; nonguest2083/35518.
Cumulative actual reduction including local164/3815; delivered155/3299.
Four existing error arms unchanged; precise line anchors checked by fresh
creation-measure. Final full product build/publication/targeted runtime tests
await completion of all current-file points. No Full performed.

## X07662-X07664 resource helpers and native object boundary

X07662 partly restores LookupIconIdFromDirectory, LookupIconIdFromDirectoryEx
and CreateIconFromResource. The existing original RtlGetIdFromDirectory is the
real lookup algorithm, not an absent provider. The three-body control compiles
and product-links exit0. The full control initially lacks RTAG/FUNCLOG7; after
supplying original asdf.h and the retail no-op logging declaration in build-only
controls, compilation passes but linking reports duplicate native
CreateIconFromResourceEx and missing LoadCursorIconFromFileMap/ConvertDIBIcon.
The original acons.c file-map worker parses ANI frames and ultimately uses the
same private USER cursor objects identified above. The selected B private USER
boundary calls public CreateIconFromResourceEx instead of a second parser.
Residual ranges1624-1653 and1679-1727 are X07662 and X08299. The omitted full
API's native provider is not replaced; the original simple wrapper can remain.

X07663 corrects its logical-line anchor: line1920 inside #if0 was never executed.
Move it after #else as line1921. The same single nonerror diff line remains,
#error remains, and selected code now has the correct original logical location.
This is a correction with evidence, not a whole restoration or approval.

X07664 partly restores GetIconIdEx/LoadDIB and LoadBitmapA/LoadImageA. The
helper control initially fails only on four missing OEM constants. Select SDK
OEMRESOURCE for the resource unit (bitmap fixture inherits resource_flags),
and recover the original private default IDs109/115 from winuserp.h:1443/1449.
Actual helpers2 compile/product-link pass. The ANSI wrapper control also passes;
LoadBitmapA supplies zero dimensions/flags to the existing public LoadBitmapW
binding; LoadImageA delegates to unchanged native LoadImageW. No new parser,
cache, callback registration or selected caller is introduced.

The full public loader group compiles but product-link reports native duplicate
LoadCursorA/W, LoadIconW and LoadImageW, plus missing LoadIcoCur. LoadBitmapW
cannot wrap the existing LoadBmp->LoadBitmapW binding without self-recursion.
Original LoadBmp also owns private gpsi->oembmi, hIconSmWindows and calls
NtUserBitBltSysBmp (original2269/2278) for the USER server bitmap. LoadIcoCur
queries FindExistingCursorIcon (2873); ObjectFromDIBResource reaches the
original file-map/icon conversion owner. Public loading currently owns those
modern resources and caches. Importing their old private server state is not
an ordinary declaration restoration. Remaining four ranges are X07664,
X08300-X08302; all restored bodies retain original byte shape and line anchors.
Evidence: iconresource-public/all2, dib-resource-helpers2 and load-ansi-controls
logs/exit files, private original source paths, and load-ansi-measure. Earlier
failed input/declaration attempts remain; missing-object link failures after a
compile failure do not prove a separate linker defect.

File25/3061 ->20/2251: reduction5points/810lines. The additional splits expose
retained native boundaries around restored functions; neither total file points
nor total file lines exceeds its entry baseline.51files complete, file52
reviewed16/25.344/881initial rows plus13replacement points reviewed;
162whole delivered,10local,0approved,182pending rows,3measurement corrections,
537unreviewed. Non-mvdm718/28799; nonguest2087/35224. Cumulative actual source
reduction including local160/4109; delivered155/3299. Four error arms retained.
Whole-file cached build, publication and final targeted tests remain pending.

## Remaining ordered points and whole-file candidate

X07665/X07669/X07672 each retain one necessary logical-line anchor, moved
out of the unselected #error arm to after its #endif (3162/4366/4674).
X07666 restores no body: with original LR_GLOBAL/LR_ACONFRAME declarations,
the whole ConvertDIBIcon compiles and actual product link fails only at
CreateIcoCur. That is the private allocation/data boundary traced in X07660;
replacing it with public CreateIconIndirect loses original resource/cache
metadata and flags. Build-only convert-icon-control2 records the failed link;
its first attempt was a missing-declaration failure, not retention proof.

X07667(+3line anchors)/X07668(-1/+1 statement reorder) preserve a real alias
fix. Original #define upOldIcoCur ((UPOLDCURSOR)upbih) means assigning upbih=&Fake
before reading upOldIcoCur->abBitmap redirects the read to the stack-local
converted header. Read the original bits first, then redirect upbih. Three
anchors preserve original statement locations after the swap. Added a native
bitmap fixture case for old header dimensions16x16 and bits==input+14; final
runtime verification pending, not claimed from source reasoning alone.

X07670/X07671 restore WowServerLoadCreateMenu exactly, using the already
selected original CreateMenuFromResource. Real compile/link both pass. The
existing scoped B menu callback remains unchanged; no new caller or parser.
Residual original4461-4512 plus anchor4513 is one current difference, represented
by two historical rows. The remaining WowServerLoadCreateCursorIcon uses
LoadIcoCur/ConvertDIBIcon; its current B boundary reaches public
CreateIconFromResourceEx and LoadImageW. Do not copy the old private cursor
cache/allocator merely to recover this delegating body.

X07673 remains the original copy-image closure. CopyImageFromRes queries
FindExistingCursorIcon; CopyIcoCur uses NtUserGetIconSize/NtUserGetIconInfo to
obtain private module/resource identity, NtUserCallOneParam to allocate the
empty object and _SetCursorIconData/NtUserDestroyCursor to commit/roll back.
Its CopyImage/InternalCopyImage entries share that object owner. The public
modern CopyImage provider handles actual modern USER objects; no guessed
private structure or substitute cache was introduced. This is the same traced
allocation boundary, not a new vague missing-header justification.

All25historical file points are adjudicated, but batch delivery is not yet
complete. Current19points/2232lines versus25/3061: minus6points/829lines;
four original error arms retained. Logical anchors moved without adding lines;
whole restored functions remain byte-exact. Existing source projection tooling
now selects only bitmap conversion ranges for its native fixture, excluding
newly restored unused dialog/menu/resource functions; no independently maintained
copies or new projection parser. Production remains a single full resource unit.

52/99files source-reviewed;353/881initial rows plus13replacement points;
162whole restored delivered,10local,0approved,191pending rows (two pairs share
current blocks),3measurement corrections,528unreviewed. Current non-mvdm717/
28780; nonguest2086/35205. Cumulative actual reduction161points/4128lines;
delivered155/3299. P19 cached build, dual isolated publication and targeted
native/guest verification are next. Full only after99files.

## P19 real runtime correction

The first final-package Win16 control run timed out with no report. Same-token
P18 control passed all nine phases/exit0. P19 repeat read-only native window
snapshot recorded WOWEXEC access violation in WOW32 at713a8d50, module base
71350000; RVA58d50 lies inside restored LookupIconIdFromDirectoryEx (map entry
58cb0, next58da0). This API reached RtlGetIdFromDirectory without the scoped
bitmap context; unlike native USER32 it reads that context's display metadata.
The restored definitions replaced previously imported public USER32 providers.
The earlier assertion of no new selected callers for these wrappers was wrong.
Withdraw both lookup wrappers; keep CreateIconFromResource restoration and
native public lookup ownership. Do not introduce a second context just to keep
these wrappers. Evidence build/t485-s26/p19/guest-retry2-window.txt,
guest-controls/observer.txt,guest-controls-retry2/observer.txt,
guest-baseline-control/result.json and final link map. Final package rebuilt
and republished under p19-final before accepting runtime evidence.

Corrected file19points/2274lines, reduction6points/787lines. Current non-mvdm
717/28822; nonguest2086/35247. Cumulative actual reduction161points/4086lines;
counts of reviewed/restored/pending unchanged. Four error arms unchanged.

## P19 final delivery evidence

[Receipt](p19-result.json): cached full build, independent dual publication
(13images,26hash checks), bitmap/resource callers,40native controls and real
Win16 controls passed. Initial old-icon test expected height16; original
conversion correctly doubles it to32 for mask/image. Corrected test only;
input bits pointer assertion had already passed. Separately, restored public lookup
wrappers caused WOWEXEC access violation; same-environment P18 passed. Withdrew
those wrappers and rebuilt/republished the final package before all final tests.
clres25/3061 ->19/2274: minus6points/787lines. Ten whole restorations verified;
partial restorations remain in21decision rows for19current blocks. Four error
arms retained; anchors checked. Source52/99files,353/881initial rows plus13
replacement points;172whole restored verified,0local,0approved,191pending,
3measurement corrections,528unreviewed. Non-mvdm717/28822; cumulative actual
reduction161points/4086lines. All3101source identities checked. No Full or main
integration. Commit/push recorded by branch history.

## P47 final ledger reconciliation

A fresh raw-byte census confirms19 points/2274 lines, source unchanged.
X07660 and X07661 are one actual block (501 removed/1 added); X07670 and
X07671 are one actual block (52 removed/1 added). Full block scales now reside
in X07660/X07670. X07661/X07671 retain historical association only, with zero
points/lines, and are not additional residual decisions. This changes no source
or global census. Prior split records are preserved in
build/t485-s26/p47/ledger-reconciliation-before.json.
