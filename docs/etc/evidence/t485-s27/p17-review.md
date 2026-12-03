# S27 P17 ordered video and input review

DIR63-92: 30 complete files, 276 points/774 lines before, 213/636 after.
Six production files change; delta -63 points/-138 lines. This is mirror
scale against pinned XP, not source-file line count. All original exclusions
remain, with no new excluded branch. Guest source/binaries are unchanged.

## Decisions and evidence

The [C-VID review](p17-cvidc-review.md), [final recheck](p17-cvidc-recheck.md)
and [CHAIN2 contract](p17-mode1-review.md) separate actual SAS consumers from
registered but unused generated DWORD/string readers. Restore original dormant
functions instead of maintaining changes merely to satisfy direct fixture calls.
Keep registration checks and exercise actual SAS reads/copies in the existing
fixture. This does not claim every dormant generated function is operational.

CHAIN2 mode1 had a real producer/consumer mismatch: GC writes updated legacy
comp/dont-care values, while selected generated readers consumed stale Video
mask fields. Reuse the existing expanded-mask setters and select the actual
even/odd plane bytes in the existing scalar readers. No new state or path.
The oracle derives per-plane compare/care from GC values and memory bytes.

[Memory review](p17-memory-review.md), [input interfaces](p17-input-review.md),
[input lifecycle](p17-input-lifecycle-review.md), [video declarations](p17-video-review.md),
[ABI recheck](p17-video-recheck.md) and [display consumers](p17-display-review.md)
give the unchanged adaptations' actual callers, original mechanisms and minimal
host boundaries. Restored declarations do not alter x86 call slots or actual
table-provider types; selected product compilation passes. Original #line
insertions disappear with their entire restored declaration patches; the new
functional insertion preserves original mapping using #line898.

These linked reviews preserve their pre-implementation timestamps/status.
The final outcome and tests are recorded here and in the [receipt](p17-result.json).

## Per-file mirror results

|DIR|File|Before points/lines|After points/lines|Delta points/lines|
|---|---|---:|---:|---:|
|63|src/mvdm-host/softpc.new/base/cvidc/sevid000.c|63/136|28/62|-35/-74|
|64|src/mvdm-host/softpc.new/base/cvidc/sevid001.c|25/50|0/0|-25/-50|
|65|src/mvdm-host/softpc.new/base/cvidc/sevid004.c|3/6|3/6|0/0|
|66|src/mvdm-host/softpc.new/base/cvidc/sevid016.c|3/8|3/8|0/0|
|67|src/mvdm-host/softpc.new/base/cvidc/sevid017.c|8/24|8/24|0/0|
|68|src/mvdm-host/softpc.new/base/cvidc/sevid018.c|5/16|5/16|0/0|
|69|src/mvdm-host/softpc.new/base/cvidc/sevid019.c|3/6|3/6|0/0|
|70|src/mvdm-host/softpc.new/base/dos/emm_mngr.c|1/3|1/3|0/0|
|71|src/mvdm-host/softpc.new/base/inc/gvi.h|1/2|1/2|0/0|
|72|src/mvdm-host/softpc.new/base/inc/ica.h|1/2|1/2|0/0|
|73|src/mvdm-host/softpc.new/base/inc/mouse_io.h|2/6|2/6|0/0|
|74|src/mvdm-host/softpc.new/base/inc/sas.h|1/2|1/2|0/0|
|75|src/mvdm-host/softpc.new/base/inc/sndblst.h|1/1|1/1|0/0|
|76|src/mvdm-host/softpc.new/base/inc/timeval.h|1/2|1/2|0/0|
|77|src/mvdm-host/softpc.new/base/keymouse/keyba.c|24/81|24/81|0/0|
|78|src/mvdm-host/softpc.new/base/keymouse/keybd_io.c|3/11|3/11|0/0|
|79|src/mvdm-host/softpc.new/base/keymouse/mouse_io.c|46/193|46/193|0/0|
|80|src/mvdm-host/softpc.new/base/support/main.c|1/7|1/7|0/0|
|81|src/mvdm-host/softpc.new/base/support/terminat.c|1/3|1/3|0/0|
|82|src/mvdm-host/softpc.new/base/system/ica.c|3/13|3/13|0/0|
|83|src/mvdm-host/softpc.new/base/video/cga.c|1/3|0/0|-1/-3|
|84|src/mvdm-host/softpc.new/base/video/ega_prts.c|1/2|0/0|-1/-2|
|85|src/mvdm-host/softpc.new/base/video/ega_read.c|1/8|1/3|0/-5|
|86|src/mvdm-host/softpc.new/base/video/ega_vide.c|1/13|1/13|0/0|
|87|src/mvdm-host/softpc.new/base/video/ega_writ.c|1/4|0/0|-1/-4|
|88|src/mvdm-host/softpc.new/base/video/egawrtm0.c|4/8|4/8|0/0|
|89|src/mvdm-host/softpc.new/base/video/egwrtm12.c|10/20|10/20|0/0|
|90|src/mvdm-host/softpc.new/base/video/gfx_updt.c|58/138|58/138|0/0|
|91|src/mvdm-host/softpc.new/base/video/v7_ports.c|1/2|1/2|0/0|
|92|src/mvdm-host/softpc.new/base/video/v7_video.c|2/4|2/4|0/0|

## Verification and progress

Cached full build0; dual publication26 hashes; final C-VID/SAS vector fixture0.
Win3.0 and Win3.1 enhanced original guest tests each confirm window input,
fullscreen text, returned-window input, second fullscreen, same frontend window,
and normal Windows exit. Runtime is a fresh identity of published inputs.
Evidence: build/t485-s27/p17, census: p17-census. The original first failed
runner and fixture compilation are retained, not reported as product failures.
No Full repeat: six distinct production files since P15 Full33/33.

Review92/237 files, 666/1809 initial points;145files remain. Global1407 nonguest:
871byte-identical,1178 identical after exclusions,229different,1735points/32922lines.
Cumulative net reduction74points/174lines. Guest1746 files remain byte-exact.
Fully restored64 stable records are archived in the receipt; changed residual
points stay pending. Review/verification does not grant new retention approval.
