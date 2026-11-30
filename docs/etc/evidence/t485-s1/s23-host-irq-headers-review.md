# S23 P48 host and interrupt header review

## Scope and exact originals

Ordered files191-200, X02196-X02230; delivered P47 3e8ec0cdf is the base.
Read fixed XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89 raw Git blobs.
[Per-file proof and dispositions](s23-host-irq-headers-points.json) records
original paths/blobs/hashes, current preimages and final raw census.

|File in softpc.new/base/inc|Before points/lines|After|Existing error bodies|
|---|---|---|---|
|hfx.h|1/1|0/0|1|
|host.h|3/3|0/0|3|
|host_com.h|2/2|0/0|2|
|host_lpt.h|2/2|0/0|2|
|host_nls.h|1/1|0/0|1|
|host_sas.h|2/2|0/0|2|
|hunter.h|1/1|0/0|1|
|ica.h|9/10|1/2|8|
|idetect.h|2/2|0/0|2|
|ios.h|12/12|0/0|12|

The nine pure-layout files contain26 numeric line additions, no functional
adaptation. Restore original physical positions and remove those additions;
keep every existing error body in its original conditional arm. Nonexcluded
bytes now match original positions, including EOF and LF. All nonblank,
non-line text is unchanged. No declarations, functions, constants or macros
are newly omitted. Existing excluded bodies are not re-audited or expanded.
ica.h similarly removes8 line additions; its existing8 exclusions remain.

## X02213: original interrupt enum versus old ICA macros

Responsibility: the real CCPU interrupt entry must receive its declared enum
values. Original cpuint_c.h defines CPU_HW_RESET=0 and CPU_HW_INT=2.
Original ICA's old !CPU_30_STYLE arm instead defines CPU_HW_INT as macro0.
c_main.c includes CpuH and then ica.h; c_cpu_interrupt switches on both
CPU_HW_RESET and CPU_HW_INT. Restoring only the original ICA condition in
the supported CPU_40_STYLE+CCPU row substitutes0 for the hardware case,
colliding with reset. This is an actual original-profile integration boundary,
not a dependency introduced solely by an autonomous adaptation.

Using the exact c_main FLAGS from the production Ninja graph, compile the
current source and a build-owned copy whose sole include substitution points
to the same ICA header with the original guard. Control exit0; original-guard
exit2, error C2196 case value0 already used at c_main logical4718. The source
is not linked or published as a candidate. Evidence:
build/t485-s23/p48/{ica-compile.cmd,ica-compile-process.json,control.log,
control.exit,original-guard.log,original-guard.exit,ica-original-guard.h}.
The candidate contains no guest changes. Existing unrelated compiler warnings
occur in the control too and are not asserted to be this failure.

Minimal choice: keep the original macro definitions and one additional
!defined(CCPU) conjunct at the original guard;1point/2lines (one deletion,
one addition). No per-consumer undef, duplicated enum, renamed CPU symbol,
new shim, CPU30 build selection or interrupt algorithm change. The eight
unnecessary line directives are removed, while the guard occupies the same
original physical line. All selected logical lines remain correct. This
residual is evidence-backed and pending owner decision, not approved retention.

## Accounting and delivery

35initialpoints/36lines become1point/2lines: net34points/34lines removed.
Main register removes34 restored IDs and updates X02213's position/status.
Pending502 becomes503; approved0, unfinished0. Other source hashes and raw/
nonerror/exclusion counts unchanged. Ordered review200/429 files,
2230ordered initialpoints+5coupled=2235/7321;5086 remain.
Delivered reduction1711points/2128lines; local34/34 pending final delivery.
After delivery cumulative1745/2162; source review is not product delivery.

Non-guest1340files,797byte-identical,937nonerror-identical,403different,
6550points/44917lines (deleted33275,added11642). Delta versus P47:
files0,byte0,nonerror-identical+9,different-9,points-34,lines-34,
deleted0,added-34. Guest1746 remain raw XP originals. Original exclusions,
line corrections and remaining source difference are independently identified;
no normalized count replaces this byte-sensitive total.

This200-file checkpoint requires cached full build, dual publication/hash
checks, Full32, governance, commit and push. At source-review time these are
pending; prior Full cannot prove the new package. All desktop/roundtrip,
DOS/WOW audio and Win31/Win95 WAV/MIDI gates remain selected, with actual
Win95 RMM/SB/MIDI retained. Win95 exit1 remains the accepted historical
boundary, not normal0. Original guest media/source are not changed/rebuilt.

## Final checkpoint

[P48 receipt](s23-p48-result.json) records cached full build0, dual26 hashes, source3086/guest1746 identities, UUID-only isolated test derivation and Full32/32. The ten-file restoration at the ten-file checkpoint is delivered by the commit containing that receipt. Earlier pending wording above is the pre-validation checkpoint; no test failure is hidden or counted as success.
