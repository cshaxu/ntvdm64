# S23 GVI complete-file review

P56 starts at ordered file251 after P55 delivery0ee0fac07.
Fixed XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89 blob
03e403b6db22fd6956c828de76b48f331fc2d969 is the original input.
[Point evidence](s23-video-gvi-points.json) preserves the21 original stable IDs.

gvi.c had21 nonexcluded points/21lines, all numeric#line insertions around
the21 previously proved excluded original branches. Restore original byte
positions by preserving the original excluded extents as blank lines after
their#error. No original condition is added or changed; all meaningful code
and directives match the prior source after removing numeric mapping lines.
Every nonexcluded byte and original position now matches XP. This is layout
restoration, not a function move, feature removal or provider change.

Maintained census functions report0 nonexcluded points/0lines,21 exclusions
and0 unresolved mappings. Raw unmasked diff is23points/116lines versus
42points/103lines: excluded branch extents change alignment; these unmasked
figures are separate from the primary nonexcluded21/21 to0/0 reduction.
The original#error branches remain; line mapping follows physical original
positions without additional#line. No residual requires owner decision.

Review251/429;4192 ordered+7coupled=4199/7321 initial points examined,
3122unreviewed. Pending662, approved0 unchanged. Local whole-population totals
1340files,797byte-identical,972nonerror-identical,368different,
4745points/42961lines (33241deleted/9720added). Local cumulative reduction
3550points/4118lines; delivered P55 remains3529/4097.

Verification is exact source/layout comparison and maintained per-file census,
not new runtime acceptance. This mechanical-only file accumulates with the next
complete file under the existing rule. P55 Full32/32 is historical evidence,
not a new P56 delivery. Guest source/media and architecture bindings unchanged.

## File252: v7_ports.c

XP blob96a2130f8e41fa3aeba9ed845b3bdab8ca8752e7. Original SHA256
7abc5b3922bff2321225493b5aa91f1edb866d3e345cb4a208964cccc306b875;
final local SHA256 b65977a40aa87e44ab0ae1fd01961e954c299ac0ee9312534d672b6a2395e8b1.
Restore eight numeric#line insertion points X04193-X04198/X04200-X04201
by matching original physical positions. Preserve the original SEGMENTATION
conditional and its one proved#error exclusion. Meaningful source tokens and
the existing function bodies are unchanged. Nonexcluded9points/10lines become
1point/2lines (-8/-8); the remaining replacement is at original/current679.
Raw unmasked final comparison is2points/14lines, reported separately.

X04199 retains the one-line draw_v7ptr condition replacing get_chain4_mode()
with get_256_colour_mode() alongside get_seq_chain4_mode(). Responsibility:
hardware pointer coordinates follow scanout scaling. Original limitation:
SR4 changes the CPU address aperture independently of graphics-controller
256-colour scanout; V7 FC separately selects sequential display. Reusing the
CPU aperture bit can move the displayed pointer despite unchanged scanout.
Current original providers were checked in gvi.h, egagraph.h, vga_prts.c and
the V7 FC handler in this file. Concrete negative-control evidence is retained
in docs/etc/evidence/historical-audits/mvdm-audit/t483-remaining-reaudit/r0941-r0942-v7-ports-review.json,
R0942: extracted actual draw_v7ptr,32 cases, original6 errors/current0;
disabled-pointer case passes. The independent SoftPC controller comparison
is supplementary, not this product's runtime acceptance. R0941's unrelated
historical transition repair is not reintroduced into the XP file.

The replacement is already a single condition operand, with no extra state,
provider, guard, or algorithm. Full restoration is contradicted by the above
negative control; no smaller equivalent source correction was identified.
X04199 remains pending owner disposition, not approved. No new compilation or
guest execution is claimed for this mechanical-only cleanup.

Current review252/429 (177 remaining);4201ordered+7coupled=4208/7321initial
points examined,3113unreviewed. Pending651audit+12audio=663; approved0.
P56 locally restores29 points/29lines across two complete files; no unresolved
investigation within these files. Delivered cumulative reduction stays3529/4097;
including local changes it is3558/4126. Current nonguest population:
1340files,797byte-identical,972nonerror-identical,368different,
4737points/42953lines (33241deleted/9712added). Guest files remain unchanged.
Next file is v7_video.c. Batch compilation/publication/tests/commit/push are
pending; last delivered Full checkpoint is250, next260.

## File253: v7_video.c

XP blob286b4218d83e98da5d1a6cd688314ae510ddaa0d; original SHA256
d7a42d240c51ad83b58182a86ea7073f748810c0a07dc17d20ba9a3ab36b3651;
local final0d629a3557d65eeebaa52042763955888b87142b263d43ab6232a217c932f910.
All17 points X04202-X04218 examined. Restore15 complete mapping-only points;
retain X04210(+1/-1) and reduce X04214 from3 added lines to2. Nonexcluded
17points/22lines become2points/4lines (-15/-18); raw unmasked6points/24lines.
All four original conditional#error exclusions remain. Meaningful source is
unchanged. Original physical positions are restored until the necessary
mouse notification; one#line464 resumes exact original mapping afterwards.

X04210 masks bit7 for the V7 predicate, matching the original later mode
extraction and screen-clear flag storage. video.h is_bad_vid_mode masks bit7;
is_v7vga_mode does not. BL E7 therefore incorrectly rejects legal mode67
with preservation requested. The original macro definitions remain unchanged.
Historical exhaustive256-value domain evidence in
docs/etc/evidence/historical-audits/mvdm-audit/t483-remaining-reaudit/r0943-r0946-v7-video-review.json
records16 incorrectly rejected preservation requests. The one operand mask
is the minimal existing repair; no extra state or replacement algorithm.

X04214 is a single mouse_video_mode_changed(video_mode) completion call.
ega_set_mode forwards V7 work and immediately returns, bypassing its own
later mouse completion notification. The direct BIOS6F entry also reaches
this V7 function. mouse_io.c's existing provider updates current_video_mode,
mouse_ega_mode and VirtualX/Y; its selected VM refresh remains owned there.
Without this call, V7 setup leaves that mouse state stale. Restoring the XP
omission cannot supply the missing completion through the separate INT10
mouse entry. This is a concrete source-chain failure, not a newly reproduced
guest test. The original provider and synchronous ownership remain intact.
Both residuals remain pending, not approved; no unresolved point in this file.

Review253/429,176remaining;4218ordered+7coupled=4225/7321initialpoints
examined,3096unreviewed. Pending653audit+12audio=665;approved0.
P56 local reduction44points/47lines across3files,44 fully restored initial
points and1 partially reduced residual. Global1340/797/972/368,
4722points/42935lines (33241deleted/9694added). Cumulative reduction3573/4144
includes local changes; delivered remains3529/4097. No new build/publication/
runtime/commit claim; mechanical-only batch continues to vga_mode.c.

## File254: vga_mode.c

XP bloba545e2e407a1c8a25666d7120e3424c5ab4a9baa, original SHA256
56895920930e023f46ecebe22639b0462c920b4b4a25a0908fb8137b22d6e1e8;
final0cb8a9a7bb56cbf747a7507b13234cb9f374dbeb3dac9b2cc2fbe38bd27e6bed.
X04219-X04284 comprise66points/84lines. Restore63 mapping-only points to
original physical positions; retain three single-line functional replacements
X04278/79/80 at487/492/519. Final3points/6lines (-63/-78), raw38points/470lines.
All28 original#error exclusions preserve their conditions and extents;
meaningful source unchanged, zero unresolved exclusion mappings.

Responsibility is VGA display stride and plane wrap, not CPU aperture selection.
The current gvi.h/egagraph.h state accessors, vga_prts.c SR4/GC5 providers,
V7 FC state and gvi.c recalc_screen_params still match the source chain in
artifacts/mvdm-audit/t483-remaining-reaudit/r0947-r0949-vga-mode-review.json.
Its extracted original chooser negative controls independently show:
X04278 restoration gives packed stride160 instead of640; X04279 restoration
gives planar stride160/length32000 instead of80/16000; X04280 restoration
misses wrap at start49664 plus length16000 beyond65536. The original ordinary
chain2 case remains160. These are preserved source-derived controls with
explicit getter state, not newly run BIOS/guest acceptance.

Each correction is already one existing condition operand, with no new
state, callback, guard or algorithm. The required scanout responsibility,
original failure and minimal specific source corrections are distinguished;
all three residuals remain pending owner disposition. No unresolved point.
No other function or declaration is omitted outside the proved exclusions.

Review254/429,175remaining;4284ordered+7coupled=4291/7321initialpoints,
3030unreviewed;pending656audit+12audio=668,approved0.
P56 local reduction107points/125lines across4files;107 complete point
restorations and one partial residual reduction. Global1340/797/972/368,
4659points/42857lines (33241deleted/9616added). Cumulative reduction3636/4222
includes local work; delivered remains3529/4097. Exact layout/source proof
passed, delivery pending. Next ordered file vga_prts.c.

## File255: vga_prts.c

XP blobc75cc93797c12f197b273c8813d3dacb1171d9da; original SHA256
57a3318256a0b9392329fd4afada8b9926b32345c4262f08c3f3324b65d291f2;
final0b026809b28354e7db64c654f48870a0d63993c60745212d51002da3c22ce2f7.
X04285-X04411:127points/146lines become2points/6lines (-125/-140).
Restore125 complete mapping-only points. All35 proved original#error branches
and original conditions remain; meaningful tokens unchanged. Raw92points/862lines
is separate from the nonexcluded metric. One numeric#line639 remains after
the added cursor predicate; original two-line comparison replacement uses its
original extent, so its redundant#line1488 is replaced with a blank line.

X04292(+2/-0) preserves cursor_off in do_new_cursor's final visibility check.
Original shape branches otherwise set visibleTRUE despite the stored hide bit.
X04327(+2/-2) compares the full cursor control byte: the original five-bit
scanline comparison misses02->22 and leaves the stored hide bit clear.
Concrete retained negative controls and8388608 equivalence cases are in
artifacts/mvdm-audit/t483-remaining-reaudit/r0950-r0953-vga-ports-review.json.
Restoring either original point yields visible1 for the hide request, while
the retained pair stores34 and visible0. Current CRTC-A -> do_new_cursor ->
base_cursor_shape_changed still implements that chain. Host presentation
consumes the resulting visibility; no additional state or renderer is added.
These are existing extracted-function controls, not new guest acceptance.

Both residuals are minimal operands and remain pending; no unexplained omission
or unfinished investigation within this file. Restoration125points is local,
not delivered. Review255/429,174remaining;4411ordered+7coupled=4418/7321,
2903unreviewed. Pending658audit+12audio=670;approved0.
P56 local reduction232points/265lines; global1340/797/972/368,
4534points/42717lines (33241deleted/9476added). Cumulative3761/4362 including
local work; delivered3529/4097 unchanged. Next file vga_vide.c.

## File256: vga_vide.c

XP blob22d60c7b0a432be45940623723fc5da9c2cf1409, original SHA256
9828bd882bcc99021605becf586fd2d9c71b43d1b3e2bbfc80f6f6e06cc3a267;
final606ee993d36bc6b91fdd9d0c53c951f2fd80e4266e3b81a9300d77eea055a3cf.
All15 points X04412-X04426 are numeric#line insertions. Restoring original
physical layout removes all15points/15lines. All15 proved original conditional
exclusions remain. Every nonexcluded byte and position matches XP; meaningful
code unchanged. Raw unmasked20points/186lines is separately recorded.
No residual, no additional omission or unresolved investigation.

Review256/429,173remaining;4426ordered+7coupled=4433/7321initialpoints,
2888unreviewed;pending670,approved0. P56 local reduction247points/280lines,
247 fully restored points and one partially reduced residual. Global nonguest
1340files/797byte-identical/973nonerror-identical/367different,
4519points/42702lines (33241deleted/9461added). Cumulative reduction3776/4377
includes local changes; delivered3529/4097 unchanged. No new runtime claim;
next file video.c, last Full checkpoint250 and next260.

## File257: video.c

XP blobfe51b40385ee122c42bef3edf8ef9c97bd6eb478; original SHA256
90bf0cf3f869903e6b24e0402c8b29c7d89b50a1c3ceb77e92e06f121f73a40f;
final4c7c264471e6b71ce2177137f3019c6ca28ec848fee0c9570e528ce46a82cb1e.
X04427-X05009:583points/632lines become16points/32lines (-567/-600).
Restore567 mapping-only points and remove redundant mapping lines within
seven retained replacements. All63 original#error exclusions remain; the
three existing SAS-selection guard adaptations remain explicit differences,
not newly excluded originals. Meaningful source tokens unchanged. Original
positions resume after the one added macro via#line177; no other numeric#line
is needed. Raw unmasked130points/2056lines remains separate.

Residual groups, all pending owner disposition:

- X04456 and X04551/X04605/X04619/X04620/X04655/X04704/X04723/X04749/
  X04776/X04843/X04861: one mode-table macro and11 text address/bounds uses.
  BIOS dispatch reads the caller's BDA via SAS, while physical regeneration
  bounds track hardware mode programming. Original cached B0000/B8000 bounds
  can therefore select the wrong caller aperture. Existing11 actual-expression
  negative controls in docs/etc/evidence/historical-audits/mvdm-audit/t483-remaining-reaudit/
  r0954-r0969-video-review.json fail restored originals for stale caches and
  pass equal-cache cases; current calls use the original vd_mode_table/SAS.
  Current BIOS reads, physical-cache assignments, text dispatch and SAS chain
  were checked. No second mode table, memory algorithm or VM state is added.
- X04651 initializes down-scroll screen_updated toFALSE. The source path with
  source below get_screen_base skips assignment then reads it during move/fill;
  historical actual-source MSVC C6001/C4701 supports this definite assignment
  defect. It matches upward-scroll's initialization. No UB test executed.
- X04744/X04771/X04838: current tools/build/worker/profiles.cmake profile6
  selects MONITOR/X86GFX/MVDM_STANDALONE_SAS_VIDEO for this translation unit.
  The original MONITOR/GISP branches require unavailable direct video pointers
  and are explicitly#error-excluded. The extra standalone condition selects
  the existing original SAS/CCPU branch, including getVM translation. Simply
  restoring these guards selects#error, not a viable modern-host binding.
  Keep the existing one-line guard edits; do not change whole-unit MONITOR
  selection or create another video implementation to reduce three points.

Historical controls are bounded source/expression evidence, not new guest
acceptance. Each residual already uses the original provider with minimum
operand/initialization/guard change; no unexplained omission remains outside
proved exclusions. Source proof passes, delivery pending.

Review257/429,172remaining;5009ordered+7coupled=5016/7321initialpoints,
2305unreviewed;pending674audit+12audio=686,approved0. P56 local reduction
814points/880lines,814 full point restorations plus partial residual reductions.
Global1340/797/973/367,3952points/42102lines (33241deleted/8861added).
Cumulative4343/4977 includes local; delivered3529/4097 unchanged.
Next file video_io.c; no new build/publication/runtime/commit claim.

## File258: video_io.c

Restore X05010/X05011 numeric#line insertions at original28/96. Nonexcluded
2points/2lines become0/0; both original SEGMENTATION/NEC_98 exclusions remain.
No semantic token change, no residual or omitted unexcluded unit. All original
nonexcluded bytes and positions match. Fixed XP blob and before/after SHA256
are recorded with the maintained per-file measurement in the linked point JSON.
This is source/layout verification only, not a new runtime or delivery claim.

Review258/429,171remaining;5011ordered+7coupled=5018/7321initialpoints,
2303unreviewed;pending686,approved0. P56 local reduction816points/882lines.
Global1340/797/974/366,3950points/42100lines (33241deleted/8859added).
Cumulative4345/4979 includes local work; delivered3529/4097 unchanged.
Next differing DIR file is host/inc/cfpu_def.h; exact files between are skipped.

## File259: host/inc/cfpu_def.h

XP blob3a9ee41d883447f2e24ff74f981caaddffa000a9. Nonexcluded16points/46lines
become14points/24lines (-2/-22). Restore X05024/X05027 completely and reduce
mapping fragments in the12 type-layout points X05012-X05023. Keep X05025/26
CRT status/clear changes. The linked point JSON records exact hashes and
realigned point kinds; delete blocks from field relocation are not removed
fields. All six type bodies retain exactly the same field tokens and ABI.

Actual x86 MSVC /MT /O2 known-byte controls in
docs/etc/evidence/historical-audits/mvdm-audit/t483-remaining-reaudit/r0970-r0984-cfpu-review.json
independently fail each original FP32/FP64HI/FP80SE/FP64/FPU_I64/FP80 layout.
fpu.c interprets FPH through FPHOST and consumes the extended and integer
fields directly. Original field order is not little-endian host ABI; moving
conversions into each consumer would duplicate work and increase diff.
The same evidence shows original exception queries return7 with clean status0,
and original clear changes masked8001f to80000. Existing _statusfp queries and
clear-plus-mask preserve host traps while original FPU code owns guest status.
These are concrete ABI/CRT controls, not new guest execution.

Layout corrections remain necessary, but per-field diagnostic mapping is not
a reason to retain their extra#line directives. Treat each changed type as
one adapted unit, retain its original line extent, and restore all unchanged
surrounding original positions. Two original#error exclusions remain, zero
unresolved mappings. No new algorithm or architecture dependency. All14
residual points remain pending; no unfinished investigation in this file.

Review259/429,170remaining;5027ordered+7coupled=5034/7321initialpoints,
2287unreviewed;pending688audit+12audio=700,approved0. Local P56 reduction
818points/904lines; global1340/797/974/366,3948points/42078lines
(33241deleted/8837added). Cumulative4347/5001 including local work;
delivered3529/4097 unchanged. Next file host/inc/error.h.

## File260: host/inc/error.h and checkpoint

XP blobbd7272bd33a2d9b3fe0f8c931ec75653cdbc8cd8. X05028/X05029 are the
two numeric#line insertions; restore original layout, retain both excluded
conditional branches. Nonexcluded2points/2lines become0/0; raw6points/16lines.
All nonexcluded bytes/positions and meaningful tokens verified against XP.
Hashes are in the linked point JSON. No residual or unresolved investigation.

Review260/429,169remaining;5029ordered+7coupled=5036/7321initialpoints,
2285unreviewed;pending700,approved0. P56 ten-file local reduction820points/
906lines; global1340/797/975/365,3946points/42076lines
(33241deleted/8835added). Cumulative4349/5003 includes local; delivered
3529/4097 unchanged. Full checkpoint260 is now due; build/publication/tests/
commit/push are pending. Preserve unrelated Win30/addon work in the tree.

## P56 delivery in progress

build/t485-s23/p56/build.exit and publish.exit are0. Publication.json verifies
all26 destination image hashes. Initial Full preparation failed before any
product gate: shared console-startup-observer.exe could not be replaced
(LNK1104). Preserve full.failure and observer-build.log. The already compiled
observer object was successfully linked to the P56-owned output by
link-explicit.ps1. full-owned.ps1 initially had a literal newline escape and
failed parsing before execution; its stderr is preserved. Corrected
full-final.ps1 reuses the prepared isolated runtime/cache and executes
unrun gates with that owned observer. No product rebuild or
other-chat process termination was performed. Full results, final census,
receipt and commit/push are not yet complete. Governance preliminary exit0;
repeat the governance check after final receipt/state updates.

Final census260 completed0: all3086 source hashes checked against current tree;
1746 guest originals remain byte-exact. Primary nonguest totals match the
per-file rollup3946points/42076lines. All26 published image hashes rechecked.
Full-final passed guest-media, then all three desktop gates stopped at native
preflight: private-desktop=1, wave-devices=0, compatible-wave-devices=0,
midi-devices=1, missing=8. No guest startup was executed by these blocked gates.
The owner was asked to restore RDP audio redirection. This is measured endpoint
absence, not a diagnosis of a product startup failure.

full-remaining uses the same gate bodies with a build-owned selection wrapper:
skip the already-passed guest-media and eight endpoint-dependent gates
(three desktop, guest-audio, Win31/Win95 WAV/MIDI). Skipped gates are not added
as passes. Its23 remaining gates are running; only missing/failed gates will
be retried after endpoint recovery. Preserve full-final failures and selection
metadata; no complete Full rerun or silent audio exclusion is authorized.

Owner then confirmed RDP reconnection. environment-connected.txt reports
private-desktop1, wave-devices1, compatible-wave-devices1, midi-devices1,
missing0/resultready. Existing remaining-gate process was still alive; an
owned background continuation waits for that exact PID/start identity to end,
rechecks capabilities, then starts full-endpoints (only the8 unpassed
endpoint-dependent gates). This avoids concurrent cleanup against the same
isolated runtime/cache and does not rerun the completed gates.

full-remaining finished0,23/23 passed, including NESticle rendered-menu and
Escape checks. Together with prior guest-media this is24/32, not Full success.
Immediately before the8 endpoint gates, the automatic continuation correctly
stopped: environment-before-endpoints.txt again reports wave-devices0 and
missing8; environment-now.txt independently confirms it. No endpoint gate was
started and no product failure inferred. The owner was asked to keep RDP audio
redirection connected; package is now free for immediate retry when ready.
The standalone pending-decision CSV was reconciled at final review from662
to700 rows: all38 P56 residuals present, all820 restored IDs absent, no duplicate
IDs. Earlier prose counts were correct but that table had lagged; now synchronized.

Owner reconnection retry: environment-user-reconnected.txt reports all required
capabilities ready. full-endpoints PID30624 passed Win31 standard (74990ms),
enhanced (111778ms), and Win95 (121732ms), bringing consolidated passes to27/32.
Win31 exits normally; Win95 retains the approved exit1 boundary. The guest-audio
gate then failed before starting its guest: audio-output-observer had not
created its ready marker within5000ms. Its output/error files were empty,
and the post-failure endpoint preflight still passed. Four later gates were
not executed by this fail-fast run.

Independent native control in build/t485-s23/p56/audio-start-control recorded
readyMs10744, elapsedMs13381, exit0 and both expected tones. This proves the
five-second startup deadline can kill a healthy observer on this environment;
it is not guest playback acceptance. The existing shell-hook runner now allows
30000ms for startup, distinguishes early observer exit, and records readiness
latency. Playback, spectral, guest and cleanup assertions are unchanged.
full-audio-retry PID25156 selects only guest-audio and Win31/Win95 WAV/MIDI;
all prior27 passes and failed attempts remain preserved. Product images and
mirror source remain unchanged by this test-only correction.

Final retry finished0: guest-audio155081ms, Win31 WAV101078ms,
Win31 MIDI103790ms, Win95 WAV113942ms, Win95 MIDI114800ms, all passed.
The consolidated32 unique required gates pass on the unchanged13-image package;
the failed observer-start attempt is retained, not overwritten. This does not
claim physical speaker output or change Win95's accepted exit1 boundary.
The [P56 receipt](s23-p56-result.json) verifies all3086 mirror hashes and26
published images, records every attempt, and carries the full census/delta.
This delivery restores820points/906lines across10 files, no algorithm or ABI
change;38 residual points remain pending owner disposition. Governance and
commit/push are finalized with this record; unrelated addon work is preserved.
