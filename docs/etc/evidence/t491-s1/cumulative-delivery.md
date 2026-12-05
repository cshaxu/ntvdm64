# T491 cumulative isolated delivery

## Inputs and publication

Cumulative production repair9c82862ab, review headf3091e236. The complete independent x64/x86 build passed before staging. Two independently staged packages under build/t491-delivery/package-a and package-b use identity FAA6EA91-5B69-4437-AA22-36057B75A015. All13 host images agree between locations and all26 file hashes match their package manifest. [Receipts](cumulative-delivery.json). This is separate from O:/WINNT and main publication.

The comparison cache freezes staged identity-bound images plus the explicit control fixtures. The initial Full attempt uses the maintained Invoke-ProductVerification runner, XpGuestMedia, owned-console mode, explicit independently copied WOW reference outputs and an owned short DOS4GW fixture. Original O:/w30, O:/w31, O:/WINDOWS and O:/WINNT fixture files are read-only copy sources; execution uses owned copies. The source guest directories are not publication destinations. Latest main and local COMPAT95 hashes agree at2925CC0789E495B2BA62B6047E368D5502856A9BB69249948DA36F9EFCDA5048. No IOSCMP95.SYS dependency is added.

## First Full attempt and correction

Six gates passed: guest-media, win30-enhanced, win31-standard, win31-enhanced, win95 and compat95-version. Win95 passes the existing known non-normal-exit boundary; no shutdown repair is asserted. The next gate, fatadd, failed before its runtime tests because the release manifest recorded an obsolete tools/build/addon/CMakeLists.txt hash. All gate records, elapsed/cleanup times and the exact failure are preserved in the receipt. Those times include setup, observation and cleanup; they are not performance A/B.

The addon build script is unchanged relative to T491's main base. Rebuilt fatadd and fatadd-vdd in the independent cache. FATADD.SYS equals the existing release file byte-for-byte, SHA256 FDE3545BC99B0EAC547B463731B6BAAFB6EDDE059A6DAF45140FE61DD832A297. Every recorded FATADD and FATADD-VDD source input matches except the one stale FATADD script hash. Therefore the only release metadata change is that one hash, +1/-1 line, from3e4a22e8297e33055a179fc891b35854cdf45681a18220bafa55de00db4df807 to698d429bc629474417ad35fbce3c238f0571ea1a2212b61c4799ba45927fc990. No source, driver binary or host package binary is replaced.

The rebuilt FATADD.DLL has a different hash; it was not substituted and no byte-equivalence claim is made for it. The existing released DLL and its recorded source hashes remain unchanged. This correction does not upgrade any prior acceptance label or erase the failed Full attempt.

## Continuation and remaining acceptance

A second invocation requests exactly the remaining29 named gates, starting at fatadd, with unchanged frozen host packages. It is a continuation across explicit gate records, not a claimed single uninterrupted35/35 pass. Completion and cleanup must be recorded before V-01 acceptance. At this record's creation the continuation is still running. Full alone does not satisfy outstanding complete-paint timing or conditional task contracts.

This round adds no production runtime work or state, changes no time/space complexity and claims no new speedup. Its benefit is a reproducible cumulative delivery and correction of a false stale-input failure backed by an actual identical rebuild. Existing mapping/publisher cost improvements retain their own bounded benchmarks. Production mirror points/lines added0; the manifest receipt is adaptation-owned release metadata, not a mirror-code change.

## Completed diagnostic cleanup

After verifying the resolved owned directory and absence of processes executing from it, removed the parked event diagnostic package and five intermediate binary/archive files:93 files,13739091bytes (13.10MiB). [Cleanup receipt](event-package-cleanup.json). Source projections, candidate patch, link input hashes and measured results remain. Current cumulative Full packages and short DOS fixture remain live inputs and were not removed.

## Second attempt follow-up

FATADD now passes its native, DOS positive/negative and Win95 checks (gate197758ms plus514ms cleanup). guest-lfn then stops on a missing build/.ninja/fixtures-x64/logon-environment.exe before guest execution. Built the existing x64 logon-environment target successfully and started the remaining28 gates in full-rest2 with the same host package. The second attempt's gate records are retained in the receipt. Seven distinct gates have passed so far; this is still not Full acceptance. No product binary changed to address this fixture preparation failure.

## Completed frozen-package verification

The third invocation terminated exit0. [Complete aggregate receipts](cumulative-full-completed.json) prove35 distinct required gates passed across the three invocations, with both earlier preparation failures retained. The final28 requested gates exactly match the28 passing gates in that invocation. The runner verifies identical13-file runtime identity at completion; an independent post-run check confirms all26 published files in package-a/package-b still match their saved hashes. This is complete gate coverage for the frozen five-repair package, not a single uninterrupted run or closure of T491. The subsequently applied thread-validation repair has not been staged or Full-verified by these results. Stable menu and complete-content/native-paint performance endpoints remain open.

## Six-repair follow-up

The later initialized-thread-validation repair now has its own successful dual-package Full: package60CF7C57-5C01-484C-9D4D-AE11E04CE0BB,35/35 distinct gates in one invocation, exit0,26 post-run hashes unchanged. [Current receipts](thread-package-full.json). Earlier interrupted five-repair invocations remain historical evidence, not the current acceptance status. Performance endpoints and all-task closure remain open.
