# S23 P66 graphics review in progress

Ordered file291 is softpc.new/host/src/nt_graph.c. Fixed XP blob
c23e8c4069f3fce478dfa6cf0b77f9fc1061a6a9 is the input; original SHA256
04d2d0046f8b9e4a96f149e02cabf005be941e21a7918aeab6fb80f6eedcbf50.
[Point proof](s23-host-graph-points.json) retains the182 initial IDs and the
current17 residual groups. This is not completed-file or delivery evidence.

Initial nonerror182points/339lines contains165 independent numeric mapping
blocks and17 source groups. Restore original physical layout within the59
existing excluded original arms, retaining their conditions and errors.
The mechanical stage preserves all meaningful source tokens and verifies1887
retained original-line mappings, with zero mismatches. It yields17/164.
Raw differences are separately111points/1464lines; excluded blank extents
explain why raw line count rises while the primary nonexcluded count falls.

Remove three duplicate declarations in the appended provider: video.h already
declares disable_stream_io; nt_cursor_size_changed is declared and defined in
this translation unit; nt_fulsc.h declares both Console state variables.
Remove their adjacent empty line and the final numeric mapping with no
following original code. The local primary result is17points/159lines,
net-165points/-180lines. No guest, interface shape or runtime algorithm changed.

## Remaining whole-file investigation

Do not classify the following as approved retention merely because the current
adapter calls them. The17 residual groups still require complete caller and
provider evidence, including whether existing original behavior can replace
the adaptation:

- Header binding and DAC/pointer declarations; publication dirty marker.
- Text publication helper and flush/tick integration, blocked tick, route and
  configuration publication, paint completion and palette publication.
- Video7 packed painter selection and width, two six/eight-bit DAC conversions.
- Cursor fullscreen early-return deletion.
- Original-video provider: palette refresh, local route, flush/pause,
  frontend route synchronization and copied font/cursor snapshot.

Current inspected owners: compat console_graphics.c batches complete copied
frames; console_text.c captures text/configuration; mvdm_softpc_text_video.c
uses an immutable synchronously bound C provider. Original gfx_updt.c calls
host start/end update and has several draw_v7ptr call paths; those must be
compared against the added end-update call, not assumed equivalent or redundant.
Existing video7 painter, blocked-video-tick and text-video fixtures are relevant
tests, not independent proof that every current source difference is necessary.

Main and pending ledgers remain synchronized: this file's17 groups are marked
investigating in the main ledger, not admitted to pending decisions. Prior
pending787 rows remain unchanged. Delivered completion remains290/429, with
P65 Full32/32 on its recorded inputs; no P66 build, publication, runtime pass,
commit or push is claimed. Finish the entire file before the next build.

## Residual source conclusions

Current-source review now covers all17 groups. Historical T483 controls are
corroboration, not current runtime passes: r1122-r1145 under
artifacts/mvdm-audit/t483-remaining-reaudit. Their relevant contracts were
rechecked against current C and B providers, not accepted from comments.
C imports only original peers and B headers; B callback binding retains the
existing immutable provider and synchronous owner. No new outward dependency.

| Point | Current residual (-/+) | Necessity and minimum |
| --- | --- | --- |
| X05627 | 0/6 | Original Console has no copied-frame transport to a separate frontend. B owner headers provide real void/int APIs; DAC is declared by vga_prts and selected by v7_ports. Historical omission controls report C4013/C2065; current providers verified. Narrow existing declarations, no shim. |
| X05634 | 0/2 | gfx_updt consumes Videodirty_total before publication. One completed-paint notification is distinct from guest dirtiness; deleting it loses updates, unconditional publication copies fonts/cells on idle ticks. |
| X05698 | 0/10 | One shared completed-text publisher joins timer and mouse flush; original local Console cannot transfer fonts/cells/CRTC to separate frontend. Existing B snapshot transport is used, not a second renderer. |
| X05699 | 0/6 | Software text route must rearm original update_alg and publish completed cells on mouse flush; original physical fullscreen cannot render this independent Window. Graphics still follows original repaint/readiness path. |
| X05702 | 0/4 | Existing CNTRL_VDMBLOCKED guards frontend ownership while original event thread is suspended; route synchronization selects copied Window versus Console. Removing guard allows painting after handoff; bounded actual-body fixture covers it. |
| X05703 | 0/3 | STREAM_IO writes characters only, not downloaded VGA fonts or palette; configuration message carries these to native frontend before handoff without changing original stream mode. |
| X05714 | 0/2 | EGA/VGA timed repaint consumes guest dirty state before copied publication. This branch needs the shared publication helper; mode-settle branch must not publish. |
| X05719 | 0/2 | CGA/MDA timed repaint is a separate original branch, not reached through EGA publication. It uses the same helper after the original update. |
| X05721 | 0/3 | Copied complete DIB must not be captured between body paints; begin/end bracket source writes. Marks completed text paint independently of already-consumed original dirty count. |
| X05722 | 1/5 | B begin-update removes saved software pointer before body paint. Original partial gfx_updt redraw is conditional on intersecting pointer, so an outside-pointer dirty rectangle otherwise leaves pointer absent. Redraw through original controller then release capture depth; no second cursor model. |
| X05734 | 1/1 | Original gvi byte scanout uses sequential chain4 independently of CPU chain4. For80 columns it supplies640bytes; original conjunction can choose doubled/interleaved painter for CPU-chain4=false. Keep single condition correction, not CPU banking changes. |
| X05752 | 0/3 | Packed painter emits one pixel per source byte; original generic256-colour width computes1280 for80columns while gvi yields640. Select get_bytes_per_line only for this existing painter; same allocation path. |
| X05760 | 3/3 | Original v7_ports C1 selects8-bit DAC with maskFF. BYTE(64*4)=0 instead of64;255 maps252. Preserve existing six-bit scaling and use original DAC width in three channel expressions. |
| X05761 | 3/3 | Attribute-indexed palette loop has the same8-bit producer; retain original attribute/blink/index selection, correct only each channel scaling as above. |
| X05762 | 0/2 | Text may have no live GDI palette after original closeGraphicsBuffer deletes/zeros it. Copy already-resolved set_the_vlt colours to B palette storage; dropping it leaves stale/no text colours. Do not duplicate DAC algorithm. |
| X05787 | 2/1 | Modern CCPU FULLSCREEN is software Window, not hardware VGA. Original early return skips DIB allocation/resizing consumed by original painters. Reuse remainder of graphicsResize; no alternate allocator. |
| X05806 | 0/93 | C provider reads original EGA/PCDisplay layouts and selects original update_alg. Six operations supply copied fonts/cursor, palette resolution, route/locality and flush/pause to B synchronous callbacks. No guest pointer crosses to frontend; absence of original server/shared VGA makes copy boundary necessary. Removed three redundant declarations and EOF line mapping; do not move C private layout into B. |

Source audit291/429;5813/7321 initial points reviewed,1508 remaining.
Pending804 (prior787 plus17); these are not owner-approved retains.
This batch is layout plus redundant declarations; final build and related
video tests remain required before delivery. Source evidence is not a new
rendering pass. The test projection now starts at the first actual provider
function, not at a removed duplicate extern. It extracts the same function
bodies and uses existing fixture declarations. No original guest change.

## Final delivery

[Receipt](s23-p66-result.json): cached build0, dual26 hashes and seven related
provider/source checks passed. Original Console graphics allocation observation
returned2/error87 (unsupported); it is not counted as a pass. The initial
runner stopped there; only unexecuted checks resumed, preserving text pass.
No new guest acceptance or Full claim; next Full checkpoint300.
Mechanical intermediate proof is1887 mapped original code lines,59 unchanged
exclusions. Final removes three duplicate declarations and inert EOF mapping.
Nonerror182/339 to17/159 (-165/-180); raw190/1067 to111/1459 because restored
original excluded spacing changes raw alignment. Excluded regions are not
hidden in nonerror metrics. All3086 source identities reconcile, guest1746 exact.
Completed291/429; reviewed5813/7321,remaining1508; pending804,approved0.
Global3273/41298 (-165/-180); cumulative reduction5022/5781.
