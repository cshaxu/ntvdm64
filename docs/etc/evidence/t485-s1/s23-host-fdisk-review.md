# S23 P65 fixed-disk layout review

The actual next DIR file is nt_fdisk.c (file289); P64's nt_floppy spelling
was a reporting error, corrected in Current and the linked P64 review. The
directly coupled nt_fulsc.c (file290) was already delivered by P64 and is not
counted again. This file completes the next ten-file checkpoint.

Fixed XP blob c97ca957724745fc3ea3fc177fdf41326e2ab94f, original path
Source/XPSP1/NT/base/mvdm/softpc.new/host/src/nt_fdisk.c. The
[point proof](s23-host-fdisk-points.json) preserves before/after hashes, raw and
nonerror scales, all four initial IDs and the retained-line mapping proof.

All four remaining nonerror points insert only numeric line directives at
original lines195,405,468,496. They fix diagnostic displacement caused by
compressed excluded bodies, not a functional defect or modern integration
boundary. Preserve the four existing original conditional/error exclusions
and restore original line positions with blank extents inside those bodies.
All selected tokens remain identical; retained original lines and mapping
are exact. No function, ABI, disk behavior or original guest is changed.

Nonerror4points/4lines becomes0/0. No residual adaptation or pending decision
remains in this file. Raw differences still include the four preserved error
exclusions; this is nonerror identity, not raw-byte identity.

Local global census:1340 non-guest files,797 byte-identical,993 nonerror-identical,
347 different,3438points/41478lines (33223deleted+8255added). Delta0 files,
0byte-identical,+1nonerror-identical,-1different,-4points/-4lines. Cumulative
reduction4857points/5601lines. Delivered completion remains289/429 until P65
verification/publication/commit/push; source review now covers290,5631initial
points with1690 remaining. Pending787 unchanged; guest1746 untouched.

Required checkpoint delivery: cached complete build, dual publication with26
hashes, Full including DOS/WOW and Win31/Win95 WAV/MIDI plus fullscreen
roundtrips, then commit and push. Missing environment capabilities are not
product passes; retain successful gates and retry only failed/unexecuted gates
for unchanged code and package. No new runtime pass is claimed here.

Cached full build completed0 and dual26 publication completed0. Initial Full
preserved guest-media pass but blocked three desktop gates at native WAV0
preflight. The remaining runner passed23 more gates without repeating passes.
Native recovery reports private desktop1/WAV1/MIDI1; eight outstanding desktop
and audio gates now run under build/t485-s23/p65/full-endpoints-process.json.
Initial failure evidence remains intact; no complete Full or Git delivery is
claimed while the retry is running.

The endpoint retry ended1 with five passes: Win31 standard/enhanced, Win95,
DOS/WOW guest-audio and Win31 WAV. Aggregate29/32 passes are preserved.
Win31 MIDI completed its guest operations but rendered frequencies did not
match the witness. P59 recorded the same installation boundary; the established
O:/w31-o SYSTEM.INI and SYSTEM/MIDIMAP.CFG hashes still match that successful
fixture, while current O:/w31 differs. The probe, media and observer match P59.
Only that MIDI gate will be retried with the established fixture; this cannot
claim a repair of current O:/w31. During Win95 WAV, the render observer returned
0x80070490 and native preflight again reported WAV0/MIDI1/private-desktop1;
the runner recorded environment-changed. Win95 MIDI was environment-blocked.
Both runners have exited. Remaining three gates await restored WAV output;
no source change, complete Full pass, commit or push is claimed for P65 yet.

## Final delivery

[Receipt](s23-p65-result.json): cached build0, dual26 hashes, Full32/32 passed.
All3086 source identities reconciled, guest1746 unchanged. Ordered completion
290/429,5631 initial points reviewed,1690 unreviewed; pending787 unchanged.
Next DIR file is nt_graph.c; next Full checkpoint300.
