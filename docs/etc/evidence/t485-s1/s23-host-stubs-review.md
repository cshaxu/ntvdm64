# S23 P79 host stubs audit

Ordered file319: src/mvdm-host/softpc.new/host/src/stubs.c.
Pinned XP blob568c16a3f40649c3df57b04bedb38a786114241d; raw SHA256
4fbdb473938bd4ee6a449257bea5ba160cacbf1c9d3d137f5763fbd627f36b2d.
[Point proof](s23-host-stubs-points.json).

## Original-first review

X06156-X06163 are layout-only mappings, not functional requirements. Restore
the original retained layout and blank excluded spans; preserve all eight
original conditional exclusions. No retained function, declaration or data
is removed. X06155 is the existing vdm.h declaration dependency: the original
cpu_createthread signature uses PVDM_TIB. Product-command comparison in
build/t485-s23/p79/without-vdm.log fails C2081 and related parse errors;
with-vdm.log exits0. Explicitly consuming the existing ABI header avoids
copying its type or introducing a shim. No circular adaptation requirement.

The two later sound additions are also reviewed, not omitted from scope.
src/compat/sb_pcm.c::softpc_sb_pcm_wake raises CPU_SIGIO_EVENT. CCPU normal
and HLT boundaries consume it through host_sigio_event. The added declaration
and mvdm_sb_pcm_service call deliver DspServiceTransfer on the CPU executor.
Restoring the empty original body loses this notification and refill work.
This is the existing accepted modern audio boundary, not a new algorithm.
[Original delivery evidence](../win95-softpc-sound-result.json) and
[lifecycle review](../win95-softpc-sound.md) retain their own package identities.
The direct C-to-B call is inward; no outward provider, new queue or state.
Moving the same call into a new wrapper would not reduce adaptation complexity.

All three residual blocks remain pending owner decision. They include their
needed line mappings, but diagnostic positions are not the retention rationale.

## Local result and verification limits

Nonerror11points/12lines becomes3points/6lines: -8points/-6lines.
Raw19points/295lines becomes47points/480lines because excluded spans now retain
original physical layout rather than compacted #line replacements. Excluded
bodies are not new retained code; nonerror counts remain byte-sensitive.
275 matching retained original lines have correct diagnostic mappings;
eight exclusions and all selected source tokens are unchanged.

Full product build/publication/tests are pending for P79, after file320 is
fully handled. The header comparison is compilation evidence only. Last
delivered count318/429 and Full checkpoint310 remain unchanged. Local global
counts1340 files,797 byte-identical,1007 nonerror-identical,333 different,
2927points/40089lines. Delivered cumulative reduction5360points/6984lines;
including this unvalidated layout candidate5368points/6990lines.

## Final P79 delivery

Cached build0, dual26 hashes and Full32/32 passed on the final package.
[Receipt](s23-p79-result.json) supersedes local pending-delivery status above.
320/429 delivered; global2914points/40067lines; batch-21points/-28lines.
