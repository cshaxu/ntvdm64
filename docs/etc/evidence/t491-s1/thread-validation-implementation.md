# Initialized thread validation simplification

## Change and ownership

Applied the [verified candidate](thread-validation-candidate.patch) to src/compat/thread_start.c after the previous frozen-package Full terminated. Base46234d091. Keep entry validation inside the not-initialized branch to preserve error precedence; initialized requests use the existing lib-win32/thread/thread.c validation once. There is no new validator abstraction, owner state, API, allocation or mirror change. Production delta one B file+4/-7; test fixture+15/-0 adds four permanent checks before/after initialization. The original five repairs remain independent.

## Work and costs

The [candidate contract and optimized assembly](thread-validation-candidate.json) establish for N initialized valid creations: B entry-null classifications4N→0, B count additions3N→0; generic validation, owner queries, allocation and native CreateThread counts unchanged. Setup remains O(1); both inspected x86 /O2 create_bound bodies allocate16bytes local stack, persistent storage unchanged. Invalid initialized inputs may now query the owner before generic rejection; the exhaustive diagnostic adds25 such lookups across25 rejected combinations. No invalid input reaches native creation. This cold-path cost is disclosed rather than hidden behind the normal-path reduction.

One paired diagnostic process run took1226.2003ms baseline and1037.709ms candidate, each including seven native threads. It is not sufficient timing evidence for acceleration and was concurrent with Full. Actual owner/session verification after application took984.809ms in the initial direct fixture invocation; this is test execution time, not guest latency. No whole-application speedup is claimed. The repair is retained for proven redundant-work reduction and simpler ownership of validation.

## Verification

[Implementation receipts](thread-validation-implementation.json). The applied file is byte-identical to the validated candidate. The maintained verify-thread-start-boundary runner passes all four targets, including the real shared owner/session and cross-DLL test entry. It covers initialization, four bind rejections, all original entry ABIs, explicit native exit, CPU release-before-unbind, suspended child retained through join, terminal/ordinary/exception cleanup and actual redirector entry/shared binding. The redirector fixture still substitutes its initialization implementation; it is not evidence for a real active named-pipe/DLC shutdown. Permanent regression assertions verify null entry and void-entry-with-parameter return ERROR_INVALID_PARAMETER both before and after initialization, while a valid pre-initialization entry retains ERROR_INVALID_STATE.

Complete independent tools/build.cmd x64/x86 cached product build exits0. The changed thread object/library and NTVDM relink; VdmTib nonoverlap passes. No O:/WINNT or main-tree cache/publication changed. The previously completed35 distinct gates validate package FAA6EA91-5B69-4437-AA22-36057B75A015 at production9c82862ab, not this later repair. New-package dual publication is now recorded in the receipt:60CF7C57-5C01-484C-9D4D-AE11E04CE0BB,26 file hashes verified; only NTVDM input bytes differ from the prior package. Applicable new-package Full and remaining V-01 actual complete-paint timing are still required before overall closure.

## Final package Full

The new six-repair frozen package60CF7C57-5C01-484C-9D4D-AE11E04CE0BB completed one uninterrupted Full invocation, exit0, all35 distinct gates passed. [Post-run receipts](thread-package-full.json) retain each gate, both manifests, launch command and log identity. All26 staged images still match saved hashes. This supersedes the pending new-package Full status above, but does not close T491 or establish end-to-end performance. Win95 keeps its recorded known exit1 boundary. Stable/menu/complete-paint repeated measurement and remaining conditional task dispositions are still separate.
