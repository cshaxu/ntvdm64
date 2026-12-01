# Win30 fullscreen text: ROM and UMB boundary

Owner requests fixing actual O:/W30 enhanced-mode fullscreen text corruption.
This S23 repair does not advance the ordered mirror-audit cursor.

## Cause and evidence

Pinned XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89 contains both
read_video_rom's32KiB rounding and selected sas.h EGA_ROM_END=C5000.
InitUMBList therefore exposes C5000..C7FFF as allocatable UMB despite that
range belonging to the declared/checksummed ROM. Original sas.h blob:
9351b491b2e5cc017beac6dc2d1d379fc3adcbd9.

Plain DOS worker30244 already showed checksum199 and DOS data in that tail.
W30 and W31 captured identical physical ROM hashes. Original W30 V86MMGR
checks the ROM checksum and proceeds to page probing on failure; captured
IPs802057DE/80205853 match its initialization file offsets7A08E/7A103.
Its mapping caller8002502C also matches V86MMGR. W30 then remaps C3000,
making the linear font source partially blank. Actual W31 retains identity
mapping through Console/CAF/window/fullscreen, with all256glyphs correct.
This is not a claim about every W31 configuration or retail x86 XP.

Detailed procedures and captures: build/t485-s23/win30-text/win31-comparison.md,
initial-map2/watch.log, initial-callers/result.json, v86-init.bin/txt and
plain-rom-bytes/result.json. Debug-register tracing affects timing; raw stack
words are not a complete validated unwind.

## Repair and validation

Only selected EGA_ROM_END becomesC8000. No new conditional, font-read path,
system-specific exception, original guest change or diagnostic line shift.
Existing actual nt_umb object fixture now checks the ROM reservation and
rejects C5000 VDD allocation without a SAS mapping callback. Baseline:
4244checks/3failures; fixed:4244/0. Its SAS seam records requests, not guest
execution. Logs: umb-before/after-build.log and umb-before/after-test.log.

Final published plain-DOS capture passes: checksum0, all13936padding bytes
retain C5. Only offsets2/5 differ from input ROM, as expected from original
length/checksum initialization. See plain-rom-after-bytes/result.json.

## Delivery and accounting

Cached full build0; dual publication0,26byte comparisons. Runtime:
build/t485-s23/win30-text/runtime2. Published worker SHA256:
64cd0458e53aaf45ffc59610621858ab0c0e5767728483de430a11e8626e36b7.
This initial publication retained the then-published Run16; the subsequent
owner-directed launcher rollback and final publication are distinguished below.
First staging rejected a non-build-owned launcher before publication; retry
used a hash-identical build copy. Final-package actual W30 validation passes:
O:/W30/PATCH/WIN.CMD, enhanced mode, DOSONLY0, INSIGNIA on, multitask off;
original DOS prompt -> CAF KVM fullscreen -> Alt+Enter windowed COMMAND ->
Alt+Enter KVM fullscreen. Both fullscreen captures have zero blank visible
glyphs; the windowed screenshot was visually checked. C3990/C4000 now map
to physical C3990/C4000, and all256 VGA glyphs match physical and linear ROM.
See fixed-win30-frames, fixed-win30-windowed, fixed-win30-return,
fixed-roundtrip-result.json and fixed-win30-rom/rom-comparison.json below
build/t485-s23/win30-text. The first roundtrip collector failed with a missing
__file__ after delivering the first Alt+Enter; the retry resumed from that
windowed state, then verified the return. It was a probe setup failure, not
a product pass or failure. Repaired-package Full has now passed Win31 standard
and enhanced desktop/mode/normal-exit gates using O:/w31 as its source. Win95
desktop also passes with its previously accepted nonzero-exit boundary; this
is not a new claim of normal Win95 exit. Full completed32/32 with exit0. [P90 receipt](s23-p90-result.json)
records the final package, all gates and census. The commit containing this
record is the repair delivery; unrelated worktree changes remain separate.

Owner subsequently requires the full five-step delivery for this repair.
Reuse the completed cached build, dual publication and valid tests after
checking their package/input identities. Run the remaining Full gates against
this repaired package; P89 Full used a different worker and is not blanket
acceptance for this repair. Preserve failed attempts and retry only failed or
unexecuted gates when the source and package remain unchanged.

sas.h nonerror0/0 becomes1point/2lines, raw65/1130 becomes66/1132;
14exclusions unchanged. X08279 records necessity and residual revisit under
standing small-fix approval. Local global totals versus delivered P89:
1340files,798byte-identical,1051nonerror-identical,289different,
2311points/39427lines. Ordered S23 remains400/429delivered,29remaining.

## Final verification

Full32/32 passed on the repaired package, including DOS4GW/NESticle,
DOS/WOW audio, Win31/Win95 WAV and MIDI, real desktop gates and lifecycle
checks. Cached build and dual26 publication were reused after final hash
checks; unchanged passing gates were not rerun. The earlier load_font
source-parameter candidate was superseded and never applied. The final
repair reserves12KiB previously exposed as UMB, rather than adding another
font access path. Original #error boundaries and #line mappings are unchanged.

## Concurrent launcher rollback

During Full, the other session withdrew its temporary --type=win16 feature
and published build/run16-type-rollback/runtime, package
26B8AB09-2BB9-4C26-8DB2-855C0F18A62C. The final source has no Run16 changes
relative to HEAD. The earlier retained launcher did contain that temporary
feature; keeping a prebuilt launcher alone did not isolate the concurrent work.
Do not attribute the original Full32 run to the replacement launcher.

All12 other images have identical code/data sections; differences are confined
to package resource stamps. Preserve the Full32 worker/guest evidence and
supplement it with final-launcher Product8/8 (including Console17, Window17
and WOW frontiers) and launch-options22/22. Final dual26 hashes are recorded
in the P90 receipt, together with both manifests and section comparisons.
No full-suite rerun was performed. Other sessions' cleanup edits are preserved.
