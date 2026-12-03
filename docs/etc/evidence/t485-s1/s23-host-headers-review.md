# S23 host header original-layout review

P57 follows delivered P56 97c89b6e7, Full32/32. Continue the existing DIR
cursor; do not restart the audit. Fixed XP SP1 raw Git objects and the P56
checkpoint260 census supply before identities/exclusions. All measurements
include newline/EOF/#line and exclude only proved original error bodies.
The [point record](s23-host-headers-points.json) preserves initial identifiers,
hashes, restorations, residual decisions and measured counts.

## File261: softpc.new/host/inc/host_cpu.h

XP blob1d4ef6f9ba04bbeff5e68ec329c1fa50ceb90828; original SHA256
2a5b8bc3a6d6cccdb2639f777be34f62b595ffbfe5c7ab7656fd41b194d3270c.
Before4e37b3392c33f03dd9bedfb93a7799713708d6969f7cafbd2239521395398e81;
after45250242a8bbe5ca1cebb6c9f4e5ba119278d30efce5990ea24d7880bf996cd0.
Nonerror11points/15lines ->3points/4lines, reduction8/11.
Raw19points/204lines ->21points/334lines: original line slots restore blanks
inside eight already excluded bodies; this raw expansion is excluded-body
layout, not a new functional adaptation. All eight error texts unchanged.

Restore the full original physical-line layout, removing all numeric #line
fragments. Every nonblank, non-line-directive source line retains its prior
order and text. Eight line-only points disappear. X05031 and X05032 now express
only the low/high byte swap; X05037 is one omitted macro with its original
line slot retained. All declarations and selected original code remain.

Necessity is not inferred from current adapters. The current original
base/support/ios.c generic_outw assigns temp.X then outputs byte.low followed
by byte.high. io_define_outb/io_define_out_routines install that fallback.
The retained x86 probe in docs/etc/evidence/historical-audits/mvdm-audit/t483-remaining-reaudit/
r0985-r0993-host-cpu-review.json measured65280/65536 mismatches with original
big-endian byte layout and0 with the present overlay. Only those two fields
are reordered; no new I/O algorithm or alternate register implementation.

The same evidence records an actual C2054 when restoring the host_simulate
macro. Current cpu4.h still includes host_cpu.h before cpu4gen.h; the latter
does not override host_simulate. Current nt_cpu.c defines the direct original
host_simulate function; macro expansion corrupts that definition. Keep only
that macro omitted, rather than deleting other unused declarations/macros.
The previously restored declarations produced173 equal non-debug COFF sections
and relocations across ios/nt_cpu/stubs. These are reused historical negative
controls, not newly executed tests or a claim that P56 built this layout.

Mechanical source identity and original physical-line alignment pass via
build/t485-s23/restore-host-cpu.py; independent maintained census functions
report3/4 and8 recognized exclusions with no unresolved mapping. No new ABI,
binding or algorithm; accumulate under the format-only batching rule.
Three residual points remain pending owner disposition, not approved.

Progress261/429;5040 ordered initial points plus7 coupled=5047/7321,
2274 unreviewed. Pending691audit+12audio=703; approved0. Delivered restoration
4349points/5003lines; local8/11; combined4357/5014. Current nonguest totals:
1340files,797byte-identical,975nonerror-identical,365different,
3938points/42065lines. Guest1746 unchanged. Last delivered Full checkpoint260;
next270. This file is locally reviewed/restored, not yet built or delivered.

## File262: softpc.new/host/inc/host_def.h

XP blob071804128d605731ac46fe325b21b07626d0479e, SHA256
539e747884cfff6a355b40eb45b6c170f4ab5fcf8ef574461912deb4ba6a8101.
Before7108a678210b1d35fc9a23c0cd1fb25404a3bfe03c208821520f2a15176a4ebc;
after380b1b67686a77aa864e97664aaa839c4806efb57fd27118611e43ce05c61990.
Nonerror9/11 ->2/4, reduction7points/7lines; raw11/21 ->6/14.
Five excluded bodies/error texts unchanged; original line slots restore every
selected declaration and remove seven line-directive points. Meaningful source
lines are identical before/after; no new functional or ABI modification.

X05041 remains the CPU40-aware CpuH selection. Original MONITOR CpuH selects
the old cpu.h pointer ABI, rather than the current cpu4.h CCPU macros.
docs/etc/evidence/historical-audits/mvdm-audit/t483-remaining-reaudit/r0994-r0997-host-def-review.json
records actual video.c compile failures and, with pinned cpu.h supplied,
28 missing pointer providers across71 archive indexes. getVM was found and
explicitly excluded from that count. The current worker graph retains
CPU_40_STYLE/CCPU and the video MONITOR profile; no new pointer provider exists.
X05049 omits original global CPU_30_STYLE, preserving its line slot. Restoring
that define activates the excluded CPU30 branch in xt.h; actual C1189 is in
the same record. This is the admitted software CPU boundary, not permission
to reintroduce a retired hardware monitor profile. Two minimal residuals stay
pending; no new callbacks, dependencies or conditional frameworks.

Progress262/429,5049ordered+7coupled=5056/7321;2265unreviewed.
Pending693audit+12audio=705,approved0. Local15points/18lines restored;
delivered4349/5003; combined4364/5021. Global1340files,797byte-identical,
975nonerror-identical,365different,3931points/42058lines. Guest1746unchanged.
Source/layout checks pass; no new build/runtime/delivery claim.
P56's38 residual rows were also corrected from stale local-delivery wording
to delivered97c89b6e7/Full32; their pending owner-decision state is unchanged.

## Files263-265: host_hfx.h, host_inc.h, host_rrr.h

Each file was entered, inspected and completed separately in DIR order. The
only nonerror differences are inserted numeric #line directives. There is no
functional adaptation or omission outside the registered excluded bodies.
Restore original physical-line slots, retaining every selected original byte
and each error directive. No selected macro, include, declaration or type
changes; no new branch or shim. Exact blob and before/after SHA256 identities
are in the linked point record, with independent raw/nonerror measurements.

| File | XP blob | Nonerror before/after | Error bodies | Global after |
| --- | --- | --- | --- | --- |
| host_hfx.h | 82e56a761b0a45c1b8f4841093647b3f51a30fa3 | 2/2 ->0/0 | 2 | 3929/42056 |
| host_inc.h | f81478912081ce78ac950d5344740d7b64ef37f2 | 1/1 ->0/0 | 1 | 3928/42055 |
| host_rrr.h | 39b34e5f6dba7b6cabc79294ce5f5ba64406b4dd | 1/1 ->0/0 | 1 | 3927/42054 |

The HFX file retains only original condition scaffolding and excluded-body
slots; its raw3points/432lines include those excluded bytes, not adaptation.
host_inc.h retains original CRT/Windows includes and temporary NT typedef
aliases; raw2/2 remains solely an exclusion replacement. host_rrr.h retains
error codes and mouse-menu string declarations; raw1/2 is its exclusion.
No residual decision remains in these three files. Source proofs assert all
nonblank/non-line-directive lines unchanged and exact original physical extent.
These are mechanical proofs, not a newly built product or runtime pass.

Progress265/429,5053ordered+7coupled=5060/7321;2261unreviewed.
Pending705,approved0. Local19points/22lines restored across5 files;
delivered4349/5003; combined4368/5025. Global1340files,797byte-identical,
978nonerror-identical,362different,3927points/42054lines. Guest1746unchanged.
Last Full260,next270; next file266 is host/inc/insignia.h.

## Files266-270: remaining header layout

Each file completed separately in DIR order. All listed differences were
single-line numeric #line insertions; full-file comparison shows no additional
nonerror functional differences. Restore original physical line slots without
altering source tokens or error directives. The point JSON retains fixed XP
blob/SHA identities, exact before/after hashes and each point's disposition.

| File | Initial points | Nonerror before/after | Exclusions | Raw after | Global after |
| --- | --- | --- | --- | --- | --- |
| insignia.h | X05054-X05060 | 7/7 ->0/0 | 7 | 8/36 | 3920/42047 |
| nt_cga.h | X05061 | 1/1 ->0/0 | 1 | 1/8 | 3919/42046 |
| nt_eoi.h | X05062 | 1/1 ->0/0 | 1 | 1/8 | 3918/42045 |
| nt_event.h | X05063-X05064 | 2/2 ->0/0 | 2 | 2/4 | 3916/42043 |
| nt_fulsc.h | X05065-X05072 | 8/8 ->0/0 | 8 | 15/152 | 3908/42035 |

insignia.h preserves all selected basic types and ANSI/non-ANSI declaration
macros. nt_cga.h preserves dimension constants. nt_eoi.h preserves IRQ/EOI
prototypes and PIC constants. nt_event.h preserves keyboard/mouse/event
declarations. nt_fulsc.h preserves video state offsets, structs, constants and
functions. No provider, ABI, dispatch or full-screen behavior changes. Existing
excluded configuration bodies stay excluded. Original physical extent and
all nonblank/non-line-directive lines compare equal to the prior source;
maintained census functions resolve every exclusion and report0 residuals.

Progress270/429,5072ordered+7coupled=5079/7321;2242unreviewed.
Pending705,approved0. Ten-file local reduction38points/41lines;
delivered4349/5003; combined4387/5044. Global1340files,797byte-identical,
983nonerror-identical,357different,3908points/42035lines. Guest1746unchanged.
Checkpoint270 cached full build started PID30952; no delivery/runtime pass
claimed yet. Initial inline launcher quoting failed before starting a build;
file-based launcher corrected it, preserving the recorded failure. Dual
publication, Full, census, governance and commit/push remain to complete.

Build PID30952 exited0. Census PID31164 exited0:3086 measured files,
unresolved0, host3027points/9113lines plus non-MVDM881/32922; guest1746 exact.
Publication PID11964 exited0, all13 images copied to both destinations with
byte comparisons, manifest updated. Full now runs against the isolated copy
of this new package; no prior P56 runtime result is reused as a P57 pass.
The owned P56 observer is reused unchanged (source has no worktree changes),
avoiding the previously observed shared executable replacement conflict.
Its executable/source hashes are saved in P57 observer-inputs.csv.

## Final P57 delivery verification

Cached build0 and dual26 hashes passed. The same final package completed
Full32/32 in one run, exit0, including Win31/Win95 desktop/fullscreen and
WAV/MIDI, DOS/WOW audio, SOL Options, lifecycle and real NESticle menu.
Win95 exit1 remains the accepted boundary, not normal0. All3086 source and
ledger identities match; guest1746 exact. Five residuals remain pending owner
decision. The [receipt](s23-p57-result.json) records package and gate identities.
Non-guest1340/797/983/357,3908points/42035lines (33241deleted/8794added);
P57 delta0/0/+8/-8,-38points/-41lines (deleted0/added-41).
Cumulative delivered reduction4387points/5044lines after this commit;
checkpoint270,next280. S23 remains active,159files still to review.
