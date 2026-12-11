# T495 S11: invocation-owned C-VID locals

## Scope and state

The owner expanded the original bounded investigation to production changes in
sevid000..030 and sinit011..013 and authorized full five-step delivery.
Baseline is 5ffdef881; final published package is
3A4EC1AC-6984-403B-B4ED-BCD99FF15E20. Publication and all 866 unit executions
passed. All36 default Full integration gates now have passing final-code receipts,
including sequential continuations. The final34-file guest application comparison also passed;
[closure](../../history/m0-t495-s11-closure.md) records delivery and cleanup.

## Actual path and lifetime

The x86 product links original-softpc-cvidc.lib. The product map resolves
S_2153_Unchained1PlaneByteFill and S_2087_RdMode0Chain2ByteRead to its generated
objects. The maintained fixture dispatches through actual generated video rules,
GDP bindings and SAS. Baseline assembly contains the heap calls being removed.
The x64 companion processes do not execute this x86 rule implementation.

All 1,062 LocalIUH allocations are malloc, paired with their own free. The34 files
contain27262 constant local-index uses, checked against each owning rule. All1062
LocalFPH allocation guards remain constant-false zero-size placeholders. No calloc
or new clearing is introduced. Each crules invocation now reserves LocalStorage
with that file's actual maximum IUH count. IUH remains 32 bits. Ordinary entries
save the prior LocalIUH, bind the local array, then restore CopyLocalIUH.
Continuation entries keep borrowing the live caller's array. The pointer is not
returned or transferred to asynchronous ownership. Recursive ordinary entries
have separate arrays; the existing static saved pointer is not made thread-local
or used concurrently under a new execution model.

The conservative intra-rule graph contains 446 continuation transfers, no positive
call cycle, and a maximum seven-transfer path. This is not a bound on the entire
nested rule/callback stack. Assembly frame reservations and exact capacities are
in device-results.json. Arrays have at most 12 IUH (48 payload bytes); stack-backed
address escape to synchronous callees can prevent sibling tail calls, so compiled
frame costs and runtime regression remain relevant. Actual31-file MSVC listings show432 baseline jumps to crules versus0 candidate jumps, and5019 versus5445 calls. Maximum candidate local reservation is56 bytes; the longest observed seven-transfer chain is not a complete program bound. No unrelated control-flow
repair, LocalFPH cleanup, ABI, GDP or Compat change is included.

Example code shape (capacity varies by file):

```c
IUH LocalStorage[12]; /* Invocation-owned locals; continuations borrow the caller's frame. */
/* ordinary entry retains its existing CopyLocalIUH = LocalIUH; */
if (48 > 0) LocalIUH = LocalStorage;
/* original operations and continuation calls */
LocalIUH = CopyLocalIUH; /* no heap free */
```

## Measured evidence and limits

The device experiment uses actual stack arrays, explicit archive member replacement
and the same MSVC optimization flags. The measured candidate replaces 31 sevid
files; sinit was unchanged in those measured binaries. Do not attribute these
measurements to a final 34-file application benchmark. Both SPC386 and SPC486 use
base/stack/stack/base ordering, five repetitions per operation, one million accesses
per repetition, UNCHAINED and CHAIN_4 modes, byte/word reads/writes: 320 samples.
Every sum and full plane-data hash agrees. All samples, min/max and medians are
preserved in [device results](t495-s11-cvid-local-storage/device-results.json).

SPC486 median nanoseconds/access, baseline to stack: UNCHAINED byte read
117.0391 to 23.6202; word read124.88585 to33.1732; byte write163.58745 to65.28985;
word write206.57575 to104.2353. CHAIN_4 byte read119.27415 to21.66305;
word read130.0687 to28.41755; byte write120.14745 to36.4168;
word write136.42535 to48.65795. SPC386 also improves in each measured operation.
These are device dispatch costs, not guest application or presentation timings.
Host load was not exclusively controlled; use recorded spread rather than a
promised speedup. The separate guest experiment below measures both colour modes.

Baseline executable is2414080 bytes, 31-file candidate2391040, final34-file
published executable2388992. Final .text is1739594 versus1761930 bytes, a22336-byte
reduction. Package UUID resource stamping also changes non-code bytes.

The complete unit checkpoint passes866/866, including both CPU profiles, new
finite source invariants with negative controls, and39 original generated
initialization setter/getter pairs over four values with GDP guards. Existing
video rule, mask, SAS and mode checks remain. The final compiled accessor fixture
passes after correcting a test-only void-pointer arithmetic error.

## SoftPC comparison

Read-only reference sevid delivery27146290 and sinit deliveryda2cf240 use the same
LocalStorage design, capacities, guard shape and ownership. All34 capacities agree.
SoftPC has262 explicit clear ranges inherited from its former calloc behavior;
NTVDM has none and must not import them. SoftPC supports a different pointer-sized
IUH/GDP ABI; NTVDM retains32-bit IUH and existing GDP layout. Existing continuation
and prior repair differences are not mechanically imported. No SoftPC build or
runtime dependency was introduced. Within the admitted storage transformation no
additional project-neutral structural difference needs removal; provenance comments
and inherited code outside that transformation remain local. Its reported15.10s to8.20s result is not ours.

## Change inventory

Production mirror changes:34 files,+1096/-2124, net-1028. Compat0, public ABI0.
Tests:+75/-1 (new46-line finite source test; existing real fixture+29/-1).
The point ledger adds2204/removes46 lines (2158 new records,46 relocated old
locations); pending-decisions adds2158 lines. Registration: two mirror ledgers, this evidence/index, CURRENT and final
release manifest/assets. The package includes13 host binaries, not new components.

| File | IUH capacity | Heap pairs removed | Added/deleted | Net |
| --- | ---: | ---: | ---: | ---: |
| sevid000.c | 9 | 31 | +32/-62 | -30 |
| sevid001.c | 9 | 31 | +32/-62 | -30 |
| sevid002.c | 12 | 32 | +33/-64 | -31 |
| sevid003.c | 12 | 32 | +33/-64 | -31 |
| sevid004.c | 12 | 32 | +33/-64 | -31 |
| sevid005.c | 12 | 32 | +33/-64 | -31 |
| sevid006.c | 12 | 32 | +33/-64 | -31 |
| sevid007.c | 12 | 32 | +33/-64 | -31 |
| sevid008.c | 12 | 32 | +33/-64 | -31 |
| sevid009.c | 6 | 32 | +33/-64 | -31 |
| sevid010.c | 12 | 32 | +33/-64 | -31 |
| sevid011.c | 12 | 32 | +33/-64 | -31 |
| sevid012.c | 12 | 32 | +33/-64 | -31 |
| sevid013.c | 12 | 32 | +33/-64 | -31 |
| sevid014.c | 12 | 32 | +33/-64 | -31 |
| sevid015.c | 12 | 32 | +33/-64 | -31 |
| sevid016.c | 12 | 32 | +33/-64 | -31 |
| sevid017.c | 9 | 32 | +33/-64 | -31 |
| sevid018.c | 9 | 32 | +33/-64 | -31 |
| sevid019.c | 10 | 32 | +33/-64 | -31 |
| sevid020.c | 10 | 32 | +33/-64 | -31 |
| sevid021.c | 11 | 32 | +33/-64 | -31 |
| sevid022.c | 11 | 32 | +33/-64 | -31 |
| sevid023.c | 11 | 32 | +33/-64 | -31 |
| sevid024.c | 11 | 32 | +33/-64 | -31 |
| sevid025.c | 11 | 32 | +33/-64 | -31 |
| sevid026.c | 11 | 32 | +33/-64 | -31 |
| sevid027.c | 11 | 32 | +33/-64 | -31 |
| sevid028.c | 11 | 32 | +33/-64 | -31 |
| sevid029.c | 11 | 32 | +33/-64 | -31 |
| sevid030.c | 11 | 23 | +24/-46 | -22 |
| sinit011.c | 1 | 20 | +21/-40 | -19 |
| sinit012.c | 1 | 32 | +33/-64 | -31 |
| sinit013.c | 2 | 29 | +30/-58 | -28 |

Pinned XP census a2f6d7c93aa4f11efc51147566d5961c59a8ef89:
non-guest population1418 unchanged; byte-identical885 to857;
non-error-identical1178 to1150; differing240 to268; residual points1777 to3935;
residual lines32705 to35925. The increase is2158 points/3220 changed lines,
not the net source line count. All50 pre-existing points in these34 files remain;
46 locations move. New entries X08394..X10551 record the approved optimization.
Original guest1746/1746 remains byte-identical; unresolved census entries0.

## Attempts that are not acceptance evidence

The first archive replacement retained duplicate old members and is invalid;
subsequent explicit member lists removed them. Early printf benchmark logs lacked
samples; only measured* runs provide timing evidence. Full's first invocation
used an incomplete build-cache path and stopped before gates; the corrected
13-component frozen cache is used subsequently. Guest performance first stopped
at PIF editing because configuration paths exceeded the legacy field; no guest
application result came from that attempt. Two Full gates encountered a live
shared broker after publication; those were environmental refusals, not product
regressions. FATCMP95 Win95 initially timed out. The original-code control passed, and final
code with the original fixture input also passed on sequential continuation. A
separate root-file-seeding diagnostic still timed out; it is not a fix and was
not imported. The extra MIDI-only variant initially missed the rendered waveform;
its sequential continuation passed. No product change was made for these retries.
WOW continuation uses a distinct private package identity with all13 raw build
input hashes equal to the published package. All original failed receipts remain.

The first drawing probe imported ordinal13 from KERNEL instead of USER; its guest
timing is invalid and is not used for conclusions. That self-authored probe was
corrected against the original local USER export table and the series restarted.
An earlier long-PATH environment failed before drawing; the controlled series
uses a small explicit native environment. The owner authorized temporary O:/tmp
runtime staging after the long build-root shell string was rejected; installation
copies, probe sources and logs remain under build. Temporary stages are removed.

## Real Win95 drawing comparison

The final34-file SPC486 candidate and original baseline use the same companion
components and copied installation input. Native environments are small and equal;
package identity is fresh for each owned short runtime. Sources and installation
copies stay under build; the owner explicitly authorized short O:/tmp runtime
staging and immediate removal. The original1120-file drivec95o inventory is intact.

Each mode runs base/stack/stack/base, each process performs three samples. All24
samples are retained, including first rounds; none are discarded as warmup.
Each sample is500 FillRect calls over(32,32)-(560,400), then500 SRCCOPY overlapping
BitBlt calls of512x352 from(32,32) to(48,48), using a solid logical RGB(255,0,0)
brush. USER ordinal13 supplies guest GetTickCount; closed BG/BM/CV files provide
host performance.now observations at20ms polling. Host times include that file/
polling boundary. Startup/shutdown times are excluded from the measured interval.

Actual guest caps are640x480,8x1 for256 colours and1x4 for16 colours. Every sample
returns logical red at(100,100). All eight guest processes naturally exit1; no
worker is killed to obtain successful completion. All eight drawings are preserved
as losslessly encoded PNGs. Raw BMP hashes remain in the data. A210-pixel hourglass
appears in some captures at(314,230)-(326,251); a common32x32 rectangle at(304,224)
is excluded for comparison, not an arbitrary per-image mask. The other193280 RGB
pixels are identical in every capture and render(252,0,0). The original unmasked
hashes and failed whole-image comparison are retained in the investigation record;
the differing cursor is not misreported as a drawing defect.

All timings below are seconds; n=6 per variant/mode. Total is the median of each
sample's combined duration, not the sum of separate medians.

| Colours | Variant | Fill median | Blit median | Total median | Total range | Sample stddev |
| --- | --- | ---: | ---: | ---: | --- | ---: |
| 256 | base | 3.42 | 7.85 | 11.42 | 9.42–12.90 | 1.44 |
| 256 | stack | 1.63 | 2.19 | 4.04 | 2.11–4.12 | 0.79 |
| 16 | base | 1.84 | 4.16 | 6.05 | 5.85–6.81 | 0.43 |
| 16 | stack | 0.91 | 1.60 | 2.58 | 2.23–3.13 | 0.34 |

256-colour total falls11.42s to4.04s;16-colour total falls6.05s to2.58s. This is
this fixed private-desktop GDI workload, not a blanket Windows speedup. The spread
is material, host activity was not exclusively controlled, and no confidence
interval or minimum guaranteed gain is claimed. Guest timer samples and every
host sample are in [complete performance data](t495-s11-cvid-local-storage/guest-performance.json).
[256-colour baseline](t495-s11-cvid-local-storage/f256-0-base.png),
[256-colour candidate](t495-s11-cvid-local-storage/f256-1-stack.png),
[16-colour candidate](t495-s11-cvid-local-storage/f16-1-stack.png).

The private frontend surface is observed; native DWM/monitor scanout cost is not
isolated. Application performance under SPC386, Win98 or other resolutions/fullscreen
is not measured. SPC386 and SPC486 device tests and CPU units both pass. Unlike the
adjacent SoftPC result, this project's16-colour workload improves; different engines
and workloads prevent transferring either project's percentages to the other.

## Delivery and residual boundaries

Full36 default integration gates and866 unit executions pass. Extra standalone
MIDI succeeds on its recorded sequential retry. Both publication locations match
all26 hashes. [Full receipts](t495-s11-cvid-local-storage/full-summary.json) retain
failed attempts and private identity/raw-input equivalence. Required build107.245s;
unit preparation19.669s, build147.394s, execution115.506s, wall238.670s (overlap).

The full mirror census describes the frozen S11 source/package. Later248 source
files acquired unrelated working-tree newline differences; they are excluded from
the d950e49fb commit, package and validation claim. At that delivery they were
preserved for separate review. The owner subsequently included their review in
S11; the follow-up below restores exact original bytes.

Whole nested callback stack bounds and arbitrarily deep recursion remain unproven;
no thread-safety improvement is claimed for the original SAVED pointer. No guest
binary is changed or rebuilt. No retained experimental allocator, instrumentation,
source-transform build path, runtime switch, memory pool or fallback is introduced.
Final ownership cleanup is recorded in
[cleanup](t495-s11-cvid-local-storage/cleanup.json); persistent build caches and
unrelated work remain. Scoped commit/push completes S11; T495 remains open.

## Owner follow-up: audit of248 newline changes

The owner explicitly requested review and disposition as part of S11. Every one
of the248 files was byte-identical to the pinned XP SP1 object in d950e49fb.
The uncommitted edit only converted LF to CRLF; normalized content, EOF presence
and logical line numbers were unchanged. These were new formatting deviations,
not original-format restorations or functional fixes. Their origin was not
established and is not attributed to another session.

The mirror rule requires original bytes, so all248 files were restored to the
exact HEAD/upstream bytes after checking their incoming hashes for concurrent
changes. [Per-file proof](t495-s11-cvid-local-storage/newline-audit.json) includes
original blob/path and before, incoming and restored SHA-256 identities.

| Full non-guest population | Incoming working tree | Restored |
| --- | ---: | ---: |
| Files | 1418 | 1418 |
| Byte-identical | 609 | 857 |
| Identical after supported #error exclusions | 902 | 1150 |
| Different after those exclusions | 516 | 268 |
| Remaining diff points | 4183 | 3935 |
| Changed lines | 67689 | 35925 |

This removes248 points/31764 changed lines from the uncommitted tree. Relative
to d950e49fb, source and mirror commit delta are both0: the original accepted
S11 census is restored exactly. Both existing registers contain0 entries for
these files, so no valid difference or retained decision is removed. Guest
1746/1746 remains byte-identical; the census has0 unresolved mappings.

All source now matches d950e49fb and all26 published component hashes still
match. Its866 unit executions and Full36 results remain the applicable evidence.
No new runtime test, build, package publication or performance claim is made;
this follow-up commit contains audit/status evidence only. See the
[verification](t495-s11-cvid-local-storage/newline-verification.json) and
[cleanup receipt](t495-s11-cvid-local-storage/newline-cleanup.json).
