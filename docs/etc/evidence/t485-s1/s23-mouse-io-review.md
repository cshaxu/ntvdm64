# S23 mouse_io.c whole-file review

Ordered file222, fixed XP SP1 object
`51547e36d6b55391b0941d79fb59b43e91184eaf`, original relative path
`Source/XPSP1/NT/base/mvdm/softpc.new/base/keymouse/mouse_io.c`.
Entry nonerror395points/650lines. The original object, before/after hashes,
stable point identities and final measurements accompany the batch record.

## Restored original units

Restore original spacing and source positions around existing original
excluded branches, removing redundant numeric #line fragments in one pass.
Preserve the saved-painter dispatch as a complete functional unit; do not
move its algorithm into another component to make this file look smaller.

The old VESA omission at XP1798-1820 unnecessarily removed an entire original
unconditional code unit and introduced a non-original MONITOR condition.
Restore its original comment, condition, braces and harmless local declaration.
Only XP1817-1818 remain omitted: SwitchToFullScreen(TRUE) and its return.
The selected host has no implementation of that physical NT fullscreen
provider (nt_fulsc.c excludes the monitor implementation); its declaration
alone is harmless. Current mouse_video_io instead reaches its existing
default INT10 dispatch to ega_video_io/video_io or the installed guest vector.
Restoring the early return alone would bypass that CCPU dispatch. No stub,
new provider, or new exclusion condition is introduced. This corrects the
overbroad retention in the earlier S7 P6 review.

Restore the original EGA geometry-restore comment at XP5916 while preserving
the proved movement of restoration outside the conditional draw region.
Do not treat diagnostic line offsets as evidence for retaining any adaptation.

## Remaining functional groups, original positions

| XP positions | Concrete responsibility and original limitation | Minimal retained implementation |
| --- | --- | --- |
| 109,3144,5352,5378,5563 | Host Console/window handoff changes the cursor drawing owner. nt_mouse's input drain calls mouse_pointer_route_changed before leaving its active route; unconditional original host early return prevents CCPU software positioning, while drawing on the inactive route leaves stale guest pixels. | Existing B route predicate and one C notification entry using existing display/update/erase functions. No new queue/state machine. |
| 224,1247 | BIOS mode and last emulated mode disagree after VDD text restore. Actual hardware text state must override that disagreement; a value cached only at INT33 misses VDD transitions without another INT33. | Derive jap_mouse from existing hardware/BDA state, remove its obsolete assignment. |
| 1735 | v7_video.c and ega_vide.c call this mode-change entry directly. It mutates current_video_mode and mouse context, but is not itself a device BOP that performs the original NIDDB swap. virtual.c selects the active virtual byte and swaps the existing instance. | Call existing virtual_swap_instance before touching instance-owned mode state; no separate VM tracking. |
| 1817-1818 | Physical NT fullscreen BIOS service is not present in the selected CCPU software-video closure; returning without that service bypasses normal INT10 processing. | Omit only the unavailable call and paired return, retain the rest of the original unit. |
| 2450 | host_os_mouse_pointer writes cursor_status.position; cursor_update subsequently copies cursor_position back to cursor_status. Without this bridge, the original software painter overwrites the newly supplied host coordinates with stale state. | Copy the returned position into the existing cursor_position at the host input boundary. This is not reset logic; the earlier S7 P6 description was inaccurate. |
| 2709,3018,3064,3378,5352,5376,5479 | Original NTVDM guards exclude software painting/shape update intended for the native monitor path. This product selects CCPU40; nt_mouse's native display/erase/mode-change callbacks have empty bodies. | Enable existing original software paths for the selected CCPU profile. No new drawing implementation. |
| 3384-3389,5427-5438 | host_mouse_in_use is true for input, but its host graphics/display callbacks are no-op providers. Choosing that branch would bypass the original software mask/painter. | Skip only those native-painter branches for CCPU40; retain original alternatives. |
| 2728,2730,2742-2756,6746 | The original global saved register and condition-mask slots are overwritten by nested guest callbacks. Their return then restores the wrong invocation. | Existing guest SS:SP frame holds the register/mask snapshot; paired push/pop preserve the original callback return route. No host-global callback stack. |
| 5363-5365 | host_mouse_set_position is not a passive paint notification: nt_mouse writes newF4x/newF4y and sets bFunctionFour, causing next input to consume an absolute-position request. Calling it on every software repaint feeds scaled coordinates back into input. | Keep explicit INT33 positioning; omit only the repaint feedback call and guard. |
| 5498-5556,5633,5658,5784,6045,6184 | Display mode/page may change after saving a cursor background. Recomputing painter/page at erase time writes that saved data to the wrong video surface. | Save existing painter kind/address when drawing and consume save_area_in_use once, dispatching to the same original erase implementation. |
| 5758-5759,5915-5920 | EGA drawing temporarily scales geometry. The draw path can be skipped or alter the mode predicate, so restoration conditional on the later predicate or on successful drawing leaves scaled state behind. | Snapshot the predicate for this call and restore temporary geometry outside the draw-success block. Original comment restored. |
| 6765 | Selected CCPU BOP dispatcher has already advanced IP. The original monitor-style HOST_BOP_IP_FUDGE(-2) starts the callback two bytes early. | Set the supplied offset directly; retain original CPU30 exclusion, no alternate dispatcher. |

These groups are bug fixes or explicit modern-host integration boundaries,
not approvals to retain every line of a historical adaptation. The original
functions, declarations and unused saved-register assignments remain; mere
lack of a consumer is not a reason to delete original source.

## Evidence and verification limits

Current source providers are mouse_io.c, mouse_io.h's source/destination
point_copy contract, nt_mouse.c's host_os_mouse_pointer/input drain and
position/painter providers, virtual.c's virtual_swap_instance, and direct
video-mode callers in v7_video.c/ega_vide.c. They establish the actual selected
call chain rather than a dependency on the adaptation itself.

Reused behavior evidence:
[Win31 original transition investigation](../m0-t481-s16-win31-mouse-transitions.md),
[CCPU callback IP evidence](../m0-t404-s3-p12-native-console-mouse-interaction-audit-001.md),
and [P49 saved-page counterexample](s23-p49-result.json).
The earlier [S7 review](../t485-h-repair/s7-p6-mirror-diff.json) is historical
input, not blanket retention proof; its VESA omission and position-copy
explanation are corrected above.

Actual-source fixtures in test/mvdm-host/softpc.new/base/keymouse verify
hardware mode transitions without INT33, saved text page and painter identity,
and EGA geometry restoration. test/integration/observation/fixtures/mouse_callback_reentry.c
projects the production entry/return and verifies nested register frames.
Their mocked memory/devices do not replace a final-package guest roundtrip.
Build, publication, focused runtime results and final census remain pending
until recorded by this batch; old passing runs are not final-source passes.

The content comparison against the batch starting file proves that all other
nonblank/non-#line text, including existing functional adaptations, is unchanged.
The only removed #error marker belongs to the invented VESA condition; original
excluded branches remain. Equal-text line checking has three ambiguous matches:
the original cursor_undisplay closing brace matches the newly added notification
brace, an EGA closing brace matches the adjacent moved brace, and setIP(offset)
matches the excluded CPU30 copy. Direct enclosing-unit review resolves their
actual mappings (XP5559,5919,6765); they are not reasons to add code differences.

## Complete-file source counts

[Stable IDs, hashes and census](s23-mouse-io-points.json):395points/650lines become46points/193lines, net-349/-457. Existing original exclusions82; the removed83rd marker was the invented VESA condition. Raw byte diff is191points/1787lines; restoring blank extents in excluded bodies can increase that raw auxiliary line count, while the required nonerror measurement falls. No unresolved exclusion mapping remains.

Progress222/429 files,3043/7321 initial points including five coupled points;4278 remain. Pending579, approved0. Batch local reduction375points/483lines; delivered cumulative remains2102/2550 until package gates pass. Global1340files/797byte-identical/954nonerror-identical/386different,5818points/44046lines; deleted33246/added10800. Final package validation pending.

## Final P51 delivery

[P51 receipt](s23-p51-result.json) records cached full build0, dual26 hashes, source3086/guest1746 identities, UUID-only isolation, actual-source mouse mode/restore/EGA/callback tests and real Win31/Win95 fullscreen roundtrips plus NESticle graphics. Earlier local/pending wording describes the pre-validation checkpoint. Batch restores375points/483lines; cumulative delivered2477points/3033lines. S23 continues; no S closure or fresh Full claimed.
