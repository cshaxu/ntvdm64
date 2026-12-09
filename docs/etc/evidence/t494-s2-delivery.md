# T494 S2 source-boundary delivery

## P1 independent native image error conversion

`src/lib-win32/process-image/native_image.c` now resolves the historical
API name against the loaded system NTDLL on metadata query failure. This
keeps A independent of the same-named C1 conversion in NTVDM. It preserves
the system loader/error contract and leaves C1 conversion available to its
original callers. The static import collision and isolated provider proof
are recorded in the [source audit](t494-s1-source-closure.md).

Non-excluded mirror delta: 0 points and 0 lines. Guest source and media
were unchanged. The cached full build completed for x64 and x86, followed
by dual publication of package `3A6EFE42-C317-4447-90B7-728685872A39`.
The two manifests and all 26 installed/repository image digests matched.
Changed build inputs: run16, NTSRV, NTCON, NTVDM, NTVWM, Hook32 and Hook64.

The targeted product verification reused an exact host snapshot from the
published package in a build-owned source tree with private runtime copies.
The maintained audited unit checkpoint passed 597 runs in 121.996 s.
Native GUI routing passed in 19.898 s and NTVDM export ordinals passed.
Two setup attempts failed before starting gates: one used the raw worker
cache as the stamped comparison input, and one passed an installed root
where the native fixture requires a build-owned staging source. Both were
corrected in the evidence inputs, with the same product package retained.
