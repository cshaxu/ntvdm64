# M0 T495 S11 closure: invocation-owned C-VID locals

The owner expanded the initial research request to production implementation,
including sinit011..013, and full five-step delivery. The34 generated rule files
replace1062 malloc/free lifetimes with per-invocation LocalStorage arrays while
preserving SAVED/CopyLocalIUH and continuation borrowing. No clearing, ABI, Compat,
control-flow repair, pool, allocator framework or runtime switch is added.
Mirror source changes are+1096/-2124, net-1028. Tests are+75/-1.

[Report](../etc/evidence/t495-s11-cvid-local-storage.md) includes every file,
source/continuation audits, pinned SoftPC comparisons and all performance samples.
Device comparisons cover both SPC386/SPC486; all320 sums/data hashes agree.
The final34-file SPC486 Win95 experiment completes24 samples in eight processes,
base/stack/stack/base per colour mode. At640x480 the fixed500-FillRect/500-BitBlt
workload's host median is11.42s to4.04s in256 colours and6.05s to2.58s in16 colours.
All eight guest processes naturally exit1; all24 logical pixel checks pass and
193280 rendered RGB pixels agree after a common cursor mask. These are bounded
private-desktop workload results, not a general Windows or host scanout speedup.

Cached build, dual publication,866/866 units and Full36/36 default integration
gates pass. Units include both CPU profiles and39 generated accessor pairs over
four values. Package3A4EC1AC-6984-403B-B4ED-BCD99FF15E20 matches26 published hashes.
The recorded Full continuations reuse the same raw inputs; private control
identities prevent broker collision. Failed initial attempts, an extra MIDI retry,
invalid early benchmark clocks and diagnostic-only input trials remain explicit.
No product repair or assertion relaxation was used to turn those retries green.

The frozen S11 full census adds2158 non-error mirror points/3220 changed lines,
with all50 pre-existing points retained. Original guest1746/1746 is unchanged.
At d950e49fb delivery,248 unrelated source newline changes were preserved and
excluded from that commit and package. The owner then included their audit in
S11: all248 were pure LF-to-CRLF deviations from byte-identical XP originals.
They are restored to exact HEAD/upstream bytes. The supplementary commit records
the audit, not unnecessary source differences; all26 package hashes still match
and the accepted source/test baseline is unchanged.

The1120-file permitted source copy inventory remains unchanged. All owned probes,
short runtime stages and disposable build/t495-s11 copies are removed after
concise evidence retention; persistent caches and unrelated work remain.
Scoped commit/push completes S11. T495 remains open.
