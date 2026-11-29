# T485 S20 closure

LFN support is verified through the original XP DOS INT21/71 and WOW KERNEL
entry points. [P1](s20-p1-lfn-oem.md) fixes the counted OEM host binding;
[P2](s20-p2-lfn-concurrency.md) extends the shared independent guest probe
and adds the permanent guest-lfn Full gate. No original guest was rebuilt
or modified. [Final receipt](s20-final-result.json).

Actual coverage includes long directory/file creation, write/read identity,
rename, exact non-ASCII enumeration bytes, EOF18, missing-file2, closed-handle6,
two live search handles per worker, concurrent DOS/WOW workers and cleanup.
The real non-ASCII run uses CP437; the fixture accepts CP437/850. This is not
universal code-page qualification or arbitrary in-worker multitasker coverage.
Both x86/x64 counted OEM unit contracts cover capacity, allocation, empty input,
terminator distinction and conversion errors.

Runtime2 cached full build and dual publication pass; all26 host hashes match
assets/release and O:/WINNT/SYSTEM32. Final-package Full is27/27 across two
runs: eleven completed gates retained from the interrupted first supervisor,
sixteen remaining gates passed in the bounded resume. The initial supervisor
disappeared during WOW observation without a terminal receipt; its cause is
not attributed. No completed gate was rerun, no product code changed between
runs, and no interrupted gate was counted as passed. The receipt preserves
individual evidence identities and the resume runner's source identity.

Full retains real Win3.1 standard/enhanced and Win95 desktops, fullscreen
round trips, SOL Options, original WINOLDAP/native launch, DOS4GW/NESticle
rendering and Escape interaction, input, command, RPC and lifecycle gates.
Win95 normal-exit remains its approved boundary. The earlier simultaneous
cold-broker launch failure remains unattributed; established-broker concurrent
LFN is proved, cold-broker startup repair is not claimed.

Self-review: the OEM fix extends the existing conversion owner, preserving
call shape, allocation and failure contracts. The shared COM/NE probe avoids
duplicated operation logic. Its bounded file barrier exists only in tests;
no product queue, lifecycle state machine, filename special case or new mirror
adaptation was added. All original XP guest and archive bytes remain unchanged.

Non-guest census remains1340 total,801 byte-identical,812 identical after
error exclusions,528 different,8192 points/45674 lines. P2 delta is zero in
all fields. Migration remains159/159 directories; T485 remains active for
S21 audio and S22-S25 mirror-diff audit. Win95 restart-to-DOS remains queued
outside this T.
