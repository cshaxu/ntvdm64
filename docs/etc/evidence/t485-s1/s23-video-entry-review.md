# S23 video entry complete-file review

P55 continues DIR files241-250 after P54 delivery08a04e91d. Fixed XP SP1
a2f6d7c93aa4f11efc51147566d5961c59a8ef89 raw blobs remain the reference.
[Point identities](s23-video-entry-points.json) record source hashes,
initial stable IDs, restored IDs and residual scope.

| File under softpc.new/base/video | Before points/lines | After | Delta |
| --- | --- | --- | --- |
| ega_dmmy.c |1/1|0/0|-1/-1|
| ega_mode.c |3/3|0/0|-3/-3|
| ega_prts.c |93/93|1/2|-92/-91|
| ega_read.c |76/83|1/8|-75/-75|
| ega_trcr.c |1/1|0/0|-1/-1|
| ega_vide.c |117/129|1/13|-116/-116|
| ega_writ.c |55/59|1/4|-54/-55|
| egawrtm0.c |38/45|4/8|-34/-37|
| egwrtm12.c |51/63|10/20|-41/-43|
| gfx_updt.c |277/359|58/138|-219/-221|

The first two files restore all nonexcluded bytes at original positions.
All three retain their original conditional frameworks and1/3/22 existing
#error exclusions respectively. Excluded original body extents use blank
lines so that redundant external numeric #line fragments can be removed.
Complete meaningful code/directive comparison remains identical. No EGA
mode/port algorithm, data table, function implementation or binding changes.

X03466 remains pending: ega_prts.c calls SetMarkPointers(0); the selected
CPU_40_STYLE/C_VID branch in egacpu.h maps this to direct setMarkPointers.
The actual ev_glue.c definition is GLOBAL void with one IUH argument.
evidgen.h declares a Video structure member, not that direct function.
The original unprototyped call therefore does not describe the selected
provider's return type. The existing one-line void declaration is retained
next to original declarations, with one #line restoring the following
original line369. No new shim, condition or state is introduced. Line-number
drift is not the reason to keep the declaration; the direct provider ABI is.

The first automatic whole-file candidate for ega_prts.c was rejected before
writing because its complete-code comparison detected that declaration.
The revised candidate preserves it and passes the full comparison. No claim
is made that removing it was compiled or tested successfully.

ega_read.c restores the original layout around 25 unchanged exclusions.
X03567 retains explicit IU32/IU32/void return types on the three C_Evid
read declarations and the direct void setReadPointers(IUH) declaration.
The original implicit-int declarations conflict with the provider definitions
in base/cvidc/ev_glue.c:398,420,464 and the typed READ_POINTERS fields in
base/inc/cpu_vid.h:87-91. SetReadPointers maps to the direct void provider
at ev_glue.c:511 through egacpu.h. The minimal adaptation changes declaration
types in place; it adds no shim, header, state or algorithm. A single #line
maps the following original line385. All meaningful code is unchanged from
the prior product source; 75 redundant numeric-line fragments are removed.
This is source ABI evidence, not a claim of a newly run negative compilation.

ega_trcr.c restores original positions around its one existing EGA_DUMP
exclusion and removes the redundant numeric #line. All nonexcluded bytes and
positions match XP. Its zero-difference proof and unchanged hashes for the
other 3085 census files permit exact reuse of the preceding census totals.

ega_vide.c retains X03660, the virtual VGA CRTC height binding. Historical
commit c3df64bdf0ec31d4760d5434c5b8129b5d2bc373 contains scanline292.json:
the uncorrected font BIOS used physical height481 and changed virtual VDE399
to479. Its scanline294.json records the corrected399-to399 transition with
320 callback checks and normal Windows exit. The exact records are preserved
in this review's point evidence, distinguished from new-package acceptance.
Current gvi.h still obtains get_screen_height from PCDisplay, so restoring
the physical-cache read does not remove the original defect. The retained
12-line synchronous port sequence reads the current VM's VDE/overflow/control,
restores the selected index, and retains the original multiplier and rounding.
Moving the read into the global display macro would change physical consumers;
a separate helper would merely relocate this small adaptation. No new state,
condition or provider was introduced. Its one mapping directive and 42 original
exclusions remain valid. All other meaningful source is unchanged; 116 line
fragments are removed. Full-population recount is required at batch delivery.

ega_writ.c retains X03757: the original fill_word_ev_glue declaration uses
IU8 whereas its actual ev_glue.c:205 implementation and cpu_vid.h:55 w_fill
table contract use IU16. Restoring IU8 would restore a conflicting function
type for word fills. The direct SetWritePointers macro maps to the void
provider at ev_glue.c:574, requiring the existing explicit declaration.
Both fixes remain adjacent to the original declarations with one #line310;
no helper or alternate path is introduced. Its 16 original exclusions are
unchanged. Complete meaningful-code comparison passes; 54 diff points and
55 line-directive lines are removed, including an obsolete #line600 followed
immediately by #line861. Retention is based on ABI, not diagnostic line drift.

egawrtm0.c retains X03812/X03813/X03814/X03828, four existing CHAIN2
addressing corrections. ega_writ.c:749-766 assigns these byte/word routines
to bios_ch2_byte_wrt_fn/bios_ch2_word_wrt_fn for copy/general CHAIN2 modes;
they are not justified merely by being compiled. With the selected CPU40
four-plane storage, CPU offsets0,1,2,3 map to plane byte offsets0,1,8,9.
The original two-plane calculation would map them to0,1,4,5; an odd word's
second byte likewise needs +8 rather than +4. The existing generated C_Evid
path and display layout use the selected four-plane representation. Commit
151c01c1c748354f40d61fdb9c251e3bbca8b016 records the joint CHAIN2 change;
its broad qualification is historical context, not new isolated proof for
each of these four routines. Each retained difference is one expression
replacement, without any new condition/helper/state. The 14 original
exclusions and all meaningful code remain unchanged by this batch; original
layout restoration removes 34 points/37 numeric-line lines. No unsupported
branch is restored or silently excluded under a new condition.

egwrtm12.c retains ten corresponding mode1/mode2 CHAIN2 corrections
(X03858/X03860-X03862/X03870/X03872-X03876). The caller at
ega_writ.c:770-780 explicitly binds its byte/word writers for those modes.
Four even-offset calculations and six odd-word second-byte lane positions
must agree with the selected CPU40 representation described above. Each
residual replaces one arithmetic expression; no helper or new condition is
needed. Original layout and two trailing spaces are restored around them;
all meaningful code and 11 original exclusions remain unchanged. The census
uses raw bytes, so the remaining ten replacements count as20 changed lines.

gfx_updt.c retains 57 CHAIN2 address/stride replacements and X04119's
existing bitmap-marker selection. The stable IDs and before/after positions
are recorded individually in the point register. Dirty text comparisons,
wrapped/split/ordinary text refresh, cursor-attribute fetches, CGA CHAIN2
graphics scans and up/down scrolling all consume the same four-plane backing
store. gvi.h's get_chain2_screen_ptr maps four-byte logical groups onto
eight-byte physical groups while preserving low lane bits. A USHORT walker
therefore advances4 rather than2 and an IU32 walker advances2 rather than1;
row and reverse-comparison offsets must use that same stride. Restoring only
the old walkers would read or overwrite font/unused lanes instead of the next
character/attribute. Scroll width conversion retains logical width while its
pointer distance now spans the doubled storage. These are local arithmetic
adaptations to original algorithms; moving them to a parallel implementation
would not remove the dependency or simplify it.

X04119 replaces the original CHAIN2-graphics assertion with SetMarkPointers(4).
ev_glue.c's existing case4 selects unchained byte/word marking and the CHAIN2
string marker; reverting to an assertion leaves the previous marking mode
instead of selecting the bitmap provider. The historical joint import is
151c01c1c, not new acceptance evidence. No new marker or state is added here.
All 70 original exclusions and complete meaningful source remain unchanged;
219 redundant line points/221 lines are removed. Only residual adaptations
remain pending; full-package verification follows this complete-file review.

Raw-byte-sensitive census:1340 non-guest files,797 byte-identical,
971 nonerror-identical,369 different,4766points/42982lines
(33241deleted/9741added). Batch reduction636points/643lines. Guest1746 remain
exact. Review250/429, initial points4171 ordered+7coupled=4178/7321,
3143unreviewed; pending662, approved0. Local cumulative reduction3529/4097;
delivered reduction remains2893/3454 at P54.

These are complete-file local layout restorations, not a new product delivery.
Checkpoint250 cached build completed0; dual26 publication passed. Complete
census confirms the totals with zero unresolved exclusions. The first Full
attempt passed media and Win31 standard/enhanced; Win95 timed out without the
required guest handshake. Native desktop/audio preflights were ready both
before and after failure, so this is not classified as an RDP prerequisite
failure. PID11952 runs only the28 unexecuted gates; the Win95 failure remains
open. Input comparison in build/t485-s23/p55/win95-input-comparison.json
confirms the same SYSTEM/USER hive candidates, startup files and two probe
binaries as P54's successful full-remainder case. A valid14-byte WINDOW.BIN
exists (nonzero guest HWND244 and rectangle44,44,536,311); FULL.RUN and later
handshakes are absent. Thus this is a window-to-fullscreen handshake failure,
not evidence that Win95 never started. The observer currently combines its
initial marker wait, surface wait and first W key into one boolean; retained
logs do not yet distinguish which failed. The maintained observer now records
these three stages using its existing performance timeline, automatically
enabled for fullscreen roundtrips. No timeout or input semantics changed;
the shared executable has not yet been rebuilt while the tail owns it.
Retained file times narrow the initial-readiness hypothesis: P54 command-line
record17:01:19.311703Z and WINDOW.BIN modification17:01:37.252081Z differ by
17.940378seconds; P55's19:09:42.159334Z and19:10:02.209338Z differ by
20.050004seconds. The initial marker wait is fixed20seconds while the case
budget is150seconds. File times are indirect timing evidence, not proof of
the exact wait entry/exit. The diagnostic retry now supplies that evidence:
win95-retry/runtime/386-dosonly0.observer.txt records guest-window observed=0
at elapsed/wait20000ms; neither graphics-surface nor window-key-w was entered.
The initial readiness wait now receives the remaining declared case budget
(150seconds here), preserving all downstream surface/input/roundtrip checks.
No product or guest code changed. PID30756 failed linking the occupied shared
observer before guest execution. Two owned-link preparation attempts also
produced no executable and are not runtime evidence. The fixed MSVC linker
with explicit SDK/CRT library paths produced the owned observer successfully;
PID14732 runs win95-owned3 with that executable and the corrected wait budget.
the initial and diagnostic failures remain recorded. Other31 passing gates
are not rerun; the changed branch is exclusive to fullscreen roundtrip startup.
The final win95-owned3 run passed: initial guest-window readiness took28703ms,
then graphics-surface and W delivery succeeded immediately. The actual witness
records window-input/fullscreen-text/returned-window-input/second-fullscreen/
same-window all1; matrix passed with the existing known Win95 exit1 boundary.
Combined with the initial3 passes and tail28 passes, final-package Full32/32
is complete without rerunning passing gates. Cached build and dual26 hashes
passed; commit/push remain pending. Checkpoint250 validation is complete.
The next file is gvi.c after checkpoint delivery. S23 remains active.
