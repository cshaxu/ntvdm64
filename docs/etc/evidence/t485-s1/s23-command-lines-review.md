# S23 command-file re-audit

Reference: XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
Original objects and hashes are registered in s22-files.csv.

Owner rejects diagnostic line drift as a retention reason and requires all
already reviewed files be re-audited: restore original code whenever doing so
does not break MVDM integration on the modern host. The initial claim that
cmd.h's eight line directives and cmddisp.c's final directive must remain is
withdrawn. These are not pending owner decisions.

## cmd.h: X00027-X00034

Before8points/8lines. Recover the complete original retained text and original
physical line positions. Within each of nine already excluded bodies, retain
its existing #error and enough blank lines to occupy the original body's line
extent. Remove all eight external #line directives. Original guards and live
alternatives are byte-identical at their original line numbers; the #error
directives are unchanged. This changes neither supported selection nor the
failure of deliberately selecting an excluded configuration.
After0nonerror points/0lines. This is exclusion-only, not byte-identical.

## cmdconf.c: X00035-X00038

X00035 adds system_root.h and line12 mapping,2lines. X00037 replaces the
system-Windows-directory query by NtvdmGetWindowsDirectoryA,1removed/1added.
The complete caller stores achSysRoot then generates the guest SHELL path
around original645, as well as COUNTRY and startup paths. Restoring the
original query targets the modern host installation instead of the standalone
package containing the original COMMAND. compat/system_root.c derives the
root from the loaded executable and provides the existing directory-shaped
buffer/length contract. C consumes a B API; no task knowledge moves inward.
These two residuals therefore have an actual modern-host integration reason,
not merely a source-line rationale. Keep them pending owner disposition.

X00036 and X00038 redundantly set line182 and line788. Remove both; compare
every remaining source line's bytes and logical number before/after, including
the excluded error locations. All match. Before4points/6lines, after2/4.

## cmddisp.c: X00039-X00041

Before3points/3lines. Restore original retained bytes at original physical
line positions, keep the sole excluded DBG body's existing #error plus its
original line extent, and remove all three line directives. Every nonexcluded
line is byte-identical to XP at its original physical line; no dispatch logic
or conditional selection changes. After0nonerror points/0lines.

## Reproducible checks and accounting

The raw-object reconstruction uses only the previously proved excluded-body
ranges, not a new exclusion mask. Assert exact original bytes outside those
ranges, identical physical positions, equal original/current line counts and
unchanged #error text/count. Proof is in
build/t485-s23/excluded-line-slots-proof.json. cmdconf's line-counter proof
separately verifies unchanged remaining bytes and logical numbers.

Completed8/429 initial differing host files,41/7321 initial points;
27 functional/ABI/boundary residuals pending,0 approved retains,14 restored
points (one resource-format point and13 command-line points). Initial
unaudited7280. Cumulative reduction14points/33lines; non-guest current total
1340files,802byte-identical,815nonerror-identical,525different,
8189points/45636lines. This batch delta0/0/+2/-2/-13/-13.
Do not call exclusion-only files byte-identical or claim runtime retesting.
This batch changes no functional token or input binding. The installed P1
package remains unchanged; mandatory ten-file/S-closure delivery still applies.

## cmdexec.c ongoing review: X00052

Removed the redundant `#line 432`. Reading the fixed XP blob
`7a04bd1489d810e2ee4f034817e368a61c630244` as raw bytes gives
20 points/95 lines before and19 points/94 lines after, without exclusions.
Every remaining non-directive byte and its logical diagnostic line is
identical before/after. Proof: `build/t485-s23/cmdexec-redundant-line.json`.
This is a local, nonbehavioral restoration, not a completed-file audit or
a delivered product change. The whole file remains under review; no build
or publication has been started for this partial-file change. X00052 is
removed from the live point list; other IDs are stable and current physical
positions are updated.

## cmdexec.c local precondition simplification

The next local edit changes the complete-file comparison from20points/95lines
at entry to20points/75lines. It has not been built, published or runtime-tested.
X00052 remains eliminated; deleting the redundant post-capture error branch
splits X00059's alignment, recorded as X08204 at original line555. Thus this
edit reduces20 diff lines, not20 source lines and not one net diff point.
Original object:7a04bd1489d810e2ee4f034817e368a61c630244.

Removed repeated failure branches for INTERACTIVE selection, post-capture
command/environment getters, EXECUTE selection and bounded command replacement.
Concrete provider evidence is in compat/mvdm_command_native_child.c:
capture_locations sets active only after all reads succeed; copy_guest_command
bounds command_bytes to124 including the converted CR; getters return embedded
arrays; INTERACTIVE has no further input requirement; EXECUTE accepts exactly
that bounded tail; replace_command accepts the MAX_PATH-bounded buffer already
checked by cmdExec. No thread is started between capture and these operations.
The installed provider table is fixed by ntvdm_command_initialize and
compat_command_install rejects replacing it. The successful path contains no
finish/unbind/dispose call; termination escapes the current call rather than
continuing it. Session disposal requires zero registered threads. The session
cancellation/completion helper definitions have no production call sites in the
current source search. These are local preconditions, not promises that arbitrary
callers of the reusable provider can ignore failure.

Guest capture failures, bad COMSPEC, the terminating-NUL MAX_PATH check,
CreateThread rollback and CreateProcess failure remain. The boundary APIs and
their validation remain unchanged for other callers. No guest bytes or #error
regions change. The new #line555 maps the original blank before chDefaultDrive;
it repairs diagnostic mapping after the justified simplification and is not a
reason to retain any removed branch. Existing command_capture coverage includes
successful capture, immutable snapshots, service selection and MAX_PATH cases;
that historical coverage is not recorded as a pass for this new source.

The worker-side snapshot-failure guards and remaining point dispositions are
still being checked against the real thread/command-wait chain. This record
does not close the file or the ten-file checkpoint.

## cmdexec.c complete source review, final local state

Supersedes the intermediate sizes above:20points/95lines to15points/65lines,
net minus5points/minus30lines. All equal XP lines have their original logical
line numbers; no error exclusion exists in this file. Raw XP LF is retained.
Evidence: build/t485-s23/cmdexec-final-source-proof.json.

The native-thread snapshot guards are also removed: lib-win32/thread/thread.c
invokes the entry only after successful owner binding. The preceding
GetNextVDMCommand(INCREMENT_REENTER_COUNT) takes the dedicated BasepSetReenterCount
branch in non-mvdm/base/win32/client/vdm.c; it does not deliver or replace a
command. The captured inputs remain active until this function finishes them.
Original handle declarations and conversion/CreateProcess control flow are
restored. The reusable capture API keeps its general validation.

X00044/X00047/X00048/X00049/X00052 are fully restored. X00051 is consolidated
with X00050, not counted as a restored functional point. X00059 splits into
its error conversion and X08204 ownership/mapping fragment. Remaining15points
are pending owner disposition based on the following explicit boundaries.

| Point | Necessary boundary or repair |
| --- | --- |
| X00043 | Thread entry binds host context and cleanup; process binding supplies local standard handles and registered product launch; raw thread lacks TLS owner. |
| X00045 | Local 12-byte snapshot storage replaces an expired guest mapping across native thread entry. |
| X00046 | Reads the captured three guest standard handles into native-thread storage before original FETCHDWORD processing. |
| X00050 | Finishes captured request inputs after CreateProcess consumed them and before child resume permits reentry; adjacent line directive maps original line393. |
| X00053 | Original GetVDMAddr pointer cannot escape a bounded guest mapping into the detached thread. |
| X00054 | Thread receives no guest pointer; standard handles are retrieved from owned snapshot. |
| X00055 | CreateThread failure must release active capture so the next command can capture; original count and console rollback remain. |
| X00056 | COMSPEC launch captures environment and handles before thread/reentry; original synchronous guest address is not an asynchronous host pointer. |
| X00057 | Passes owned COMSPEC command storage to cmdExec32 instead of stack-local storage. |
| X00058 | Captures guest tail/environment/handles through actual SAS leases before native-thread execution; retains original124-byte CR validation and write. |
| X00059 | Capture can fail on real guest memory access as well as malformed tail; propagate actual error rather than always BAD_FORMAT. |
| X08204 | Getters select stable owned command/environment arrays; directive maps following original line555 after capture replaces original guest loop. |
| X00060 | Bad COMSPEC must release active capture or later capture is rejected as already active. |
| X00061 | Original strict greater-than permits length MAX_PATH then strcat writes NUL out of bounds; >= rejects that exact case and releases capture. |
| X00062 | EXECUTE service preserves guest command semantics at product launch boundary; bounded replacement copies stack Buffer into owned state before thread entry. |

Source review is complete; build, dual publication, final-package Full and
commit/push remain outstanding. The tenth reviewed file triggers that Full
checkpoint. No prior fixture pass is claimed for this new source.

### Independent provider contract check

Existing native fixtures pass167 capture assertions and74 per-request launch
assertions, including distinct child exit codes65/66, one-shot launch and
handle rollback. Exact fixture hashes and logs are recorded in
`build/t485-s23/p5/contract-result.json`. These executables exercise the
providers, not the modified cmdexec.c entrypoints; they do not replace the
required final-package Full or turn the local source change into a delivery.
The first cached build attempt returned0 but concurrent side-session audio
diagnostic changes invalidate its use as a final production build.

## cmdkeyb.c: X00063 modern-host bindings

Pinned XP blob aa28a9333f45a68771fb0f2b767844a54efeeaed; original SHA256
6cde7edabd66b4db618ec0cbeac3f943cd259c82f90fe4b529d8a42eb979bd67; current
80ef34736d842ea160b6c91a3042eca0baf53fe183cbdb5112eba6cd5a13120a.
Raw-byte comparison has only the five-line insertion before original line20:
1point/5lines before and after; delta0/0; no excluded branch. All remaining
original bytes are unchanged and #line20 restores their original mapping.

The original cmdGetKbdLayout and LocateKDF use GetSystemDirectory for KB16.COM
and KEYBOARD.SYS. On this host neither System32 nor SysWOW64 has KB16.COM;
the published O:/WINNT/SYSTEM32 copy exists. The existing package-directory
binding therefore serves an actual modern-host media boundary. Removing it
would send these original file lookups to a directory without the guest tool.

The Registry binding has a separate product requirement, not a claimed missing
Windows key: Architecture Rules item21 requires NTVDM.REG overlay values to
precede the admitted read-only host baseline. This host does have DosKeybCodes
00000409. Original direct Reg calls would bypass package overrides and
AlternativeKDFs, not simply become equivalent native reads. The existing
shadow provider open_section snapshots admitted host keys, while its query
path checks local values before host_value. cmdkeyb uses that provider for
DosKeybCodes, DosKeybIDs and WOW AlternativeKDFs. No keyboard algorithm is
replaced. The existing s45_cmdkeyb_shadow_fixture covers configured/absent/
malformed inputs and package KDF capacity; it is supporting coverage, not
a new runtime pass claimed by this source-only review.

Disposition: evidence-backed pending owner decision for the unchanged one
point. Two typed binding headers plus the local GetSystemDirectory remap
retain both original call sites. Replacing calls individually scatters the
same boundary; moving the remap into a new header only moves complexity.
No source edit is made. The line directive is accounting attached to the
necessary integration insertion, never an independent retention rationale.

## P5 final delivery evidence

The joint production source above was built by cached full build (exit0),
dual-published as build/side-sound-dma/runtime2 (26 installed hashes match),
and passed all28 Full gates on that final package. The initial invalidated
build and two preflight failures remain recorded; no passed gate was repeated.
[Joint receipt](s23-p5-result.json) supplies source identities, all gate results
and current population/delta. cmdkeyb adds only source-review documentation.
The audio application lifecycle follow-up remains open.

## P7 cmdmisc.c whole-file candidate

Original blob1d366e5e078eafa7b38cb67074e9cb2deacbe6bf. Source review covers
X00064-X00071. Local candidate:8points/93lines to6points/27lines; cmdenv.c
1/2 to3/16, total point delta0 and line delta-52. Not delivered yet.
`build/t485-s23/p7/census` measures all originals; `line-proof.json` confirms
zero mismapped unchanged original lines in both files. Guest is unchanged.

X00065 retains MAX_PATH+1 storage: original declared68 bytes but the same
function advertises261 bytes to GetNextVDMCommand. srvvdm.c validates against
that advertised capacity and copies CurDirectoryLen; original small storage
is not safe for admitted longer current directories.

X00066's62-line rebuild derives from older OpenNT GetWowKernelCmdLine; XP
cmdenv.c::cmdGetInitEnvironment already constructs the initial OEM environment.
The historical root projection requirement is real (kernel31/ldboot.asm
reads SYSTEMROOT and appends SYSTEM); the old separate reconstruction is not
required by it. Candidate moves the existing projection to the completed
XP initial buffer before the size query/copy. Original COMMAND rdata.asm
queries with BX0, allocates and recalls SVC_GETINITENVIRONMENT. ULONG temporary
retains projected size until checking total with COMSPEC below32KiB, then
commits WORD length. Original allocation/copy/retry owns the flow. Host
environment is untouched; only WOW's initial guest block is projected.
GetWowKernelCmdLine is restored at X00066, eliminating duplicate allocation,
transform and later capacity negotiation. No algorithm is copied into a shim.

X00064 retains only guest_location.h; environment header moves with its
consumer. X00067-X00070 retain bounded SAS-backed directory writes: sim32.c
returns the mapping of the starting linear address, not a contiguous lease
for arbitrary guest pages. ccpusas4.c acquire/release performs the ranged
copy. The two explanatory comment lines are removed, no new path is added.
X00071 is removed by keeping the original excluded-body line extent with
#error and empty slots; the original condition and subsequent line positions
remain unchanged. Diagnostic mapping is not a reason to retain this point.

Cached full build started as PID22336, build/t485-s23/p7/build.cmd/log and
build-exit.txt. After build: dual publish, final-package WOW startup/root and
DOS directory/COMMAND regression, synchronize final ledgers, commit and push.
Until those pass these are candidate measurements, not new delivered counts.

### P7 final verification

Cached full build exited0; final runtime was dual-published and26 installed
hashes matched. Existing authored Win16 directory probe passed both ordinary
and additional4096-byte environment runs, returning the relocated package
Windows/system/kernel paths. Real native EDIT screen, Ctrl+Q return, CMD echo,
DOS MEM and launcher completion passed. No original guest rebuilt or changed.
[Receipt](s23-p7-result.json) records source/package identity and full census.
X00066 and X00071 removed from active points; X08217-X08218 register the
smaller sole initial-environment hook. Remaining six cmdmisc points and two
new cmdenv points stay pending owner disposition. The scope has one original
environment lifecycle, no new queue/state machine/provider dependency.

## P8 accumulated nonbehavioral DEM line recovery

dem.c original3b31fa4e16cd888591b03c20db83f0f95898e998:4points/6lines becomes
2points/4lines. X00073/X00075 are removed by eliminating an already redundant
directive and keeping the original excluded-body line extent. Both #error
directives remain. X00072/X00074 remain pending as one typed package path
provider and its call. demmisc.c::demLoadDos appends NTDOS.SYS to the selected
directory and opens it. Actual System32/SysWOW64 lack that file; the published
package contains it. NtvdmGetSystemDirectoryA derives the loaded image's
package and preserves caller capacity/error shape. No extra lookup path or
new adapter is proposed; diagnostic lines alone do not justify retention.

dem.h original60f9b29496dfa7115643c9e685dd4d013e4ea1d4:6points/6lines becomes
0/0 after exclusions. X00076-X00081 removed. Reconstruct original source then
replace only each validated excluded body with its same #error plus blank
line slots. All other original bytes are preserved, including conditionals.
`build/t485-s23/p8/line-proof.json` verifies both files' unchanged original
lines have correct logical positions. No active code or binding changes.
These eight point/eight line reductions accumulate under the owner's format
rule; no independent runtime pass or publication is claimed yet.

### Four following DEM files

In DIR order demdasd.c12/12, demdisp.c2/2, demerror.c4/4 and demfile.c6/6
all become0/0 nonexcluded differences. X00082-X00105 are removed from the
active point list; none were necessary functional adaptations. Restore original
bytes outside validated DBG exclusion bodies and retain each original body
extent using its existing #error and blank slots. Original conditionals,
active algorithms, diagnostic positions, line endings and EOF are preserved.
The source proof and pinned blobs for the last three are recorded in
build/t485-s23/p8/dem-format-proof.json; the unified census2 verifies all four.
Total local P8 reduction is32points/32lines in six files. No extra runtime
claim: these are accumulated nonbehavioral changes, pending next delivery.
Current non-guest1340files,801 byte-identical,819 nonerror-identical,521different,
8164points/45567lines. Guest1746 remain byte-identical. Review18/429files,
105/7321initialpoints; initial unreviewed7216. Next file demgset.c4/31.

## P8 demgset.c complete source review

XP blob3d93465b80f86cac35a3b820c9d16577ca763d16;4points/31lines becomes
4points/27lines. X00106-X00109 remain pending with concrete evidence:
NTVDM.REG BootDir is consumed by demGetBootDrive (existing S45 fixtures);
INSIGNIA Device_Init operation6 receives CDS address/size and submits it to
VMM AddInstanceItem. Original demSetDosVarLocation only retains SFT data,
not a later CDS query. Retain numeric DOSWOWDATA registration and resolve
its live far pointer through SAS, not a retained mapped host pointer.
Original msinit.asm patches the full CDS far pointer before this SVC.
Remove the zero-segment substitution; a zero segment is not permission to
borrow the registration segment. Existing directory fixture now verifies
that distinction. Preserve failed DOSWOWDATA/CDS reads and epoch rejection.
Registration overwrites location and both epochs together. The pre-call
clear is redundant: failed context validation also prevents query; an
existing valid registration requires no new allocation before overwrite.
Remove that clear and its comment, retaining explicit lifecycle clear API.
X00108 corrects a demonstrable original bug: filesystem-name NUL padding
writes the volume label. A label ABCDEFGHIJK with filesystem NTFS would
lose label characters4-7 while the filesystem tail remains NUL. The fix
writes the filesystem array, without changing API or error handling.
No #error exclusions; existing #line564 preserves unchanged original mapping.
No second path or transferred complexity. Cached build PID15776 started;
final-package verification and publication still pending at this record.

### P8 delivered verification

Cached full build exited0. Dual publication has26 matching hashes. Rebuilt
directory-state fixture passes, including zero-segment far pointer, failed
reads, session isolation and epoch expiry. Final-package Win16 directory
probes (normal and4096-byte enlarged environment) and real EDIT/COMMAND
return all pass. All ledger hashes and unchanged demgset logical lines
verified. [Receipt](s23-p8-result.json). Batch delta-32points/-36lines.
No Full repeated; twentieth completed file triggers the next Full checkpoint.

## P9 demhndl.c twentieth-file review

Fixed XP blob76259e7f80d39a4d20c169c1cc8a0244463a931e. Nonexcluded
16points/62lines becomes13/54. X00123-X00125 restored: original null
preprocessor directive/blank line and DBG body extent; retain the same
#error condition with empty excluded slots, removing extra #line.
X00112/X00116 remove adaptation comments; X00115 restores original DWORD
spacing. No read/write/error/ownership behavior changed.

X00110-X00122 retain a single SAS-backed buffer boundary. The rebuilt real
CCPU low-page test maps adjacent DOS linear pages to noncontiguous physical
pages: SIM32 direct memcpy returns wrong bytes; SAS lease returns the expected
four bytes. Final test prints DOS_LOW_PAGE_ALIAS_COUNTEREXAMPLE_OK. This is
an address-contract counterexample, not a claim of application corruption.
GetVDMAddr maps only the first address; Win32 read/write requires a contiguous
range. Existing lease acquisition preserves untouched bytes on short reads.
Write seek/truncate/disk-full/error/success exits all release this allocation.
Original named-pipe extended-error writes and broken-pipe EOF remain.
No speculative error-code repair or new fallback.

Source proof verifies unchanged original statement mappings. One pre-existing
closing brace at XP309 maps308; no executable statement mapping changes and
no extra adaptation is justified by that brace. DBG original code is excluded
from this mapping comparison. All13 remaining points are pending; restored3
are removed. No new queue/state/provider dependency and no guest change.
Cached build and dual publication pass; core page test passes. Full PID18968
is running; final Full pass is not yet claimed.

### P9 final verification

Cached full build0, dual26 publication hashes, rebuilt CCPU page counterexample
and final-package Full28/28 pass. One Full run; no retries. Actual NESticle
menu and Escape interaction, Windows desktops, SOL Options, media and all
selected lifecycle gates pass. [Receipt](s23-p9-result.json). Fresh census
reconciles all3086 measured ledger hashes/statistics; guest1746 byte-exact.
P9 delta-3points/-8lines; cumulative delivered audit reduction54/159.
Current global1340/801/819/521,8161points/45555lines. S23 remains active.

## P10 remaining DEM files

Ordered review21-25 covers demioctl.c, demlfn.h, demmisc.c, demmsg.c,
and demsrch.c. X00126/X00128/X00129 are restored: preserve existing
#error and original DBG body extent, remove standalone line directives.
Each becomes0/0 after exclusions; no guest or active logic changes.

X00127 demlfn.h remains1point/2lines. Production demlfn uses default cdecl
(no /Gz). Its actual object imports _RtlAnsiStringToUnicodeString@12 and
_RtlOemStringToUnicodeString@12, while local _DemUnicodeStringToAnsiString
and _DemUnicodeStringToOemString are cdecl. Original unannotated source
conversion pointer would use caller stack cleanup against stdcall targets.
Keep the single NTAPI annotation; changing the whole unit convention would
also change local APIs. No new shim. Actual evidence:
build/t485-s23/p10/demlfn-symbols.txt and production build.ninja flags.

demsrch.c16points/39lines becomes5/19. X00130/X00131/X00138/X00139/X00140
remain, with necessary line correction moved into existing insertion ranges.
X00132-X00137/X00141-X00145 removed. Original conditions/error bodies stay
excluded. Original nonexcluded statement mappings verified.

Functional necessity: FileFindLast can reach end while an unconsumed buffer
remains. Reclamation closes the handle and discards that buffer; keeping the
end status would suppress reopening. Restore success only for normal end with
a remaining successor, preserving other errors. On reopen the original slow
FileFindReset seeks the last returned name/index. If that file was deleted,
it cannot locate a surviving buffered successor. One bounded name/index hint
retains only the first unconsumed entry and retries only the original terminal
not-found statuses. Mismatched/missing hint does not guess a successor.
The existing dem_directory_reset_test directly includes production demsrch.c,
uses real filesystem/NtVdmControl, and covers six scenarios, double close,
resource counts and error returns. This is provider evidence, not a guest
INT21 claim. Final-package guest LFN test supplies separate execution evidence.

All four edited source units retain identical executable tokens. Combined
local reduction14points/23lines; review25/429files and145/7321initialpoints.
Cached build and fresh census running; no new delivery pass claimed yet.

### P10 final verification

Cached full build0; dual26 hashes match. Actual directory reset test115
assertions/0failures; final-package DOS and WOW LFN operations pass, including
OEM name identity, EOF and cleanup. [Receipt](s23-p10-result.json). All3086
measured ledger hashes and census values agree. Original guest1746 byte-exact.
Full is not repeated after P9 checkpoint. P10 delta-14points/-23lines,
cumulative delivered audit reduction68points/182lines; source review25/429.

## P11 initial DPMI files

data.c fixed XP324beba1456cb37f9d9ca461a23158cf50e5d34d:3/38 to1/32.
X00146/X00148 removed by preserving DBG body extent and moving final mapping
inside the existing CCPU insertion. X00147 retains GDT/LDT numeric bases
and final DOSX IDT descriptor query; explanatory comments removed.
Actual original dxboot.asm MoveDscrTables moves tables and frees low memory;
NSetSegmentDscr later publishes SEL_IDT (pmdefs.inc88h). DpmiInitIDT holds
the earlier mapped address. CCPU protected entry must consume the final
descriptor, not that freed source. Separate GDT/LDT images also preserve
fixed GDT0040 and process LDT free-entry semantics; current writers are
dpmiselr.c, readers modesw.c/dpmiint.c. No duplicate descriptor algorithm
or extra provider introduced. Existing exhaustive descriptor-limit fixture
covers unpublished/moved/undersized descriptors and all raw limits.

debug.c3/3 to0/0: X00149-X00151 removed; all original nonexcluded bytes
restored with original DBG guard and retained #error.

dpmi32.c7/18 to4/8. Restore original _X86_ fast-BOP guard and comments,
retaining only DpmiGetFastBopEntry call substitution. The existing wrapper
returns zero ES/BX/DX for CCPU; original GetFastBopEntryAddress consumes
NT kernel VDM context and has no CCPU fast-entry provider. CCPU descriptor
binding remains at original DOSX initialization. Kernel DpmiInfo.Flags
path stays excluded, while original CurrentAppFlags/RegisterSize remains.
Early IntelBase and three interrupt hooks must be enabled for CCPU, which
runs on x86 but does not use the original native monitor; actual guest
ownership remains checked by existing dpmiint dispatch, not here.
Remove redundant #line and recover excluded body extent. Original unchanged
statement mappings verified. Remaining X00154/X00155/X00156/X00158 stay
pending owner decision; X00152/X00153/X00157 are removed. No new branch,
queue, state machine or outer dependency. Guest binaries/source unchanged.

Review28/429files,158/7321initialpoints. Local reduction8points/19lines;
current non-guest1340/801/823/517,8139points/45513lines. Cached build and
fresh census running; final package verification is still pending.

### P11 final verification

Cached full build0; dual26 hashes match. Descriptor-domain fixture passes
including exhaustive raw limit comparison; real DPMI monitor boundary61cases
pass. Final-package Win16 probe executes directory APIs and exits; actual
NESticle menu pixels and Escape hide/restore pass. [Receipt](s23-p11-result.json).
All3086 measured ledger hashes/census values agree; guest1746 byte-exact.
P11 delta-8points/-19lines, cumulative delivered audit reduction76/201.
Current1340/801/823/517,8139points/45513lines; review28/429files.
