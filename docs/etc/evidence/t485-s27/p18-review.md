# S27 P18 DIR93-112 review

Twenty complete files reviewed in DIR order. No source change; all current
mirror hashes match the P17 census. Existing approvals retain their scope;
this review grants none. The one additional nt_mem point relative to admission
is the already delivered P8 correction, not a P18 change.

## Per-file decisions and scale

Each row remains unchanged. Specific original mechanism, actual provider and
consumer, failure premise and minimal alternative are recorded in the linked
group reports, rather than inferred from existing tests or diagnostic mapping.

|DIR|File|Before points/lines|After points/lines|Delta|Evidence|
|---|---|---:|---:|---:|---|
|93|src/mvdm-host/softpc.new/base/video/vga_mode.c|3/6|3/6|0/0|[Review](p18-dir093-097.md)|
|94|src/mvdm-host/softpc.new/base/video/vga_prts.c|2/6|2/6|0/0|[Review](p18-dir093-097.md)|
|95|src/mvdm-host/softpc.new/base/video/video.c|16/32|16/32|0/0|[Review](p18-dir093-097.md)|
|96|src/mvdm-host/softpc.new/host/inc/cfpu_def.h|14/24|14/24|0/0|[Review](p18-dir093-097.md)|
|97|src/mvdm-host/softpc.new/host/inc/host_cpu.h|3/4|3/4|0/0|[Review](p18-dir093-097.md)|
|98|src/mvdm-host/softpc.new/host/inc/host_def.h|2/4|2/4|0/0|[Review](p18-dir098-102.md)|
|99|src/mvdm-host/softpc.new/host/src/config.c|1/2|1/2|0/0|[Review](p18-dir098-102.md)|
|100|src/mvdm-host/softpc.new/host/src/copy_fnc.c|1/2|1/2|0/0|[Review](p18-dir098-102.md)|
|101|src/mvdm-host/softpc.new/host/src/nt_bop.c|13/33|13/33|0/0|[Review](p18-dir098-102.md)|
|102|src/mvdm-host/softpc.new/host/src/nt_cga.c|6/33|6/33|0/0|[Review](p18-dir098-102.md)|
|103|src/mvdm-host/softpc.new/host/src/nt_cpu.c|2/4|2/4|0/0|[Review](p18-dir103-107.md)|
|104|src/mvdm-host/softpc.new/host/src/nt_emm.c|7/66|7/66|0/0|[Review](p18-dir103-107.md)|
|105|src/mvdm-host/softpc.new/host/src/nt_eoi.c|1/5|1/5|0/0|[Review](p18-dir103-107.md)|
|106|src/mvdm-host/softpc.new/host/src/nt_error.c|4/8|4/8|0/0|[Review](p18-dir103-107.md)|
|107|src/mvdm-host/softpc.new/host/src/nt_event.c|37/143|37/143|0/0|[Review](p18-dir103-107.md)|
|108|src/mvdm-host/softpc.new/host/src/nt_fulsc.c|11/45|11/45|0/0|[Review](p18-dir108-112.md)|
|109|src/mvdm-host/softpc.new/host/src/nt_graph.c|17/159|17/159|0/0|[Review](p18-dir108-112.md)|
|110|src/mvdm-host/softpc.new/host/src/nt_hosts.c|1/2|1/2|0/0|[Review](p18-dir108-112.md)|
|111|src/mvdm-host/softpc.new/host/src/nt_keycd.c|2/4|2/4|0/0|[Review](p18-dir108-112.md)|
|112|src/mvdm-host/softpc.new/host/src/nt_mem.c|4/11|4/11|0/0|[Review](p18-dir108-112.md)|

## Root review and outcome

Rechecked the separate VGA CPU aperture and scanout registers, original BDA
text selection, little-endian FPU representation and status-vs-mask semantics,
actual pointer/byte units in fwd_word_fill, V86 PE addressing, DLL ownership,
thread join ordering and the real cross-thread input queue. The latter is not
a synchronous callback replaced by a redundant queue. Original hardware VGA
takeover cannot supply the current software window/console presentation.
The QuickEdit and array-bound changes have concrete native-input/array contracts.
No harmless original function/declaration deletion was identified in this range.
Existing #error and #line remain untouched; neither supplies retention proof.

Batch147points/593lines unchanged. Review112/237files,812/1809initial
points;125files remain. Global1407nonguest,871byte-identical,1178identical
after exclusions,229different,1735points/32922lines. Cumulative net-74/-174.
Six production files since P15 Full33/33. Guest1746 remain exact.

P17 cached build, dual publication and targeted tests remain the product evidence;
no unchanged-source rebuild or runtime repeat is performed. This batch updates
stable point coordinates and source necessity records. [Receipt](p18-result.json).
