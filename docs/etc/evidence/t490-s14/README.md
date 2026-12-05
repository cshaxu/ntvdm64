# T490 final audit and delivery

Owner admission: after S13 acceptance, run the final audit and full five-step
delivery before closing T490. Baseline main is 410719a3f. This S14 packet makes
no planned production or original-guest change. The unrelated Win31 performance
documents remain outside its owned scope.

## S disposition review

| S | Final capability and evidence | Supersession or boundary |
| --- | --- | --- |
| S1 | [Directory mapping integration](../t490-s1/integration.md), [receipt](../t490-s1/result.json) | Host namespace integration; not a claim of DOS7 filesystem completeness. |
| S2 | [FATADD productization](../t490-s2/review.md), [receipt](../t490-s2/result.json) | Initial configuration/persistence model superseded by S9. |
| S3 | [COMPAT95 version service](../t490-s3/review.md), [receipt](../t490-s3/result.json) | Original EXEC owns process version; initial FATADD launcher configuration superseded. |
| S4 | [Unavailable FATADD backend](../t490-s4/review.md), [receipt](../t490-s4/result.json) | Not-ready interception remains; fresh session required to retry. |
| S5 | Installation predecessor inherited by [S8](../t490-s8/review.md) | S8/S9 actual installation evidence is authoritative. |
| S6 | [Generic CAB](../t490-s6/review.md), [receipt](../t490-s6/result.json) | Old runtime destination retired by S11. |
| S7 | [Cursor-neutral text transfer](../t490-s7/cursor-repair.md), [receipt](../t490-s7/cursor-result.json) | Earlier hide/restore and fallback were superseded; owner accepted final repair. |
| S8 | [Selective cabinet replacement](../t490-s8/review.md), [two-stage installation](../t490-s8/p2-installation.md) | Only three changed CABs backed up; remaining 26 unchanged. Unsafe continued replacement refused. |
| S9 | [Session-owned FATADD](../t490-s9/README.md), [receipt](../t490-s9/result.json) | Memory-only boot sectors; real file writes persist. Full35 and real installation/relaunch evidenced. |
| S10 | [Single Setup entry](../t490-s10/README.md), [receipt](../t490-s10/result.json) | Direct host paths; no installation-media question, INSTALL.CMD or PATCH/DATA tree. |
| S11 | [Runtime publication boundary](../t490-s11/README.md), [receipt](../t490-s11/result.json) | O:/WINNT and guest ZIP exclude authored addons/tools; old destination receipts are historical. |
| S12 | [Default ScanDisk skip](../t490-s12/README.md), [receipt](../t490-s12/result.json) | Owner accepted /IS remedy; no claim of an internal ScanDisk repair. |
| S13 | [CPU40 video synchronization](../t490-s13/README.md), [receipt](../t490-s13/result.json) | Existing selector reused; targeted pixel/native tests and subsequent owner acceptance. |

The independent Windows95 restart-to-MS-DOS capability remains a queued task.
Known Win95 exit1 is not relabeled normal exit0. Setup stage2 desktop/startup
acceptance is not proof of BIOS reboot or shutdown. These boundaries do not
create a hidden unfinished S inside T490.

## Final verification and delivery

Cached full build and dual host publication passed. Package
4A8AAB73-D078-4262-93C5-5C04AB6B5544 has26 matching published hashes in
assets/release and O:/WINNT/SYSTEM32. All13 host build-input hashes match S13;
[build identity](host-build-equivalence.json) records the comparison. Full ran
on the existing independent-identity isolation of this package, not S9 results.

All35 required gates passed across the retained first26, next8, and final
Win95 MIDI single-gate control. See [receipt](result.json). No passed gate was
repeated. Native WAV was initially absent; owner restored RDP audio. Win95 MIDI
then had an initial startup timeout, an MCI play error2 and a first-tone stall.
All three failures remain recorded. Owner reported RDP disconnects during this
sequence; causality is not proven. No product or test acceptance change was
made. The final same-package run passed8 MCI operations, two reopen rounds and
500/1000Hz render observation; [MIDI result](win95-midi-final.json). Win95 exit1
remains the accepted boundary, not normal0. Render capture does not certify
physical speakers or process-exclusive audio.

Raw logs and input identities remain in build/t490-s14/full, full-remaining,
full-midi-retry, full-midi-retry2 and full-midi-stable. Owned runners terminated
and their installed-system copies were cleaned by the existing ownership
cleanup. Full coverage includes Win30 enhanced, Win31 standard/enhanced,
Win95 desktop/fullscreen, FATADD, DOS/WOW audio, Win31/95 WAV/MIDI, SOL Options,
DOS4GW/NESticle, console, RPC and lifecycle gates.

Final audit found stale addon-manifest input hashes introduced by S11's
publication guard changes. Canonical tools/publish-addons.cmd refreshed them;
[all20 addon binaries are unchanged](addon-equivalence.json). The
[package audit](package-audit.json) verifies20 complete addon input/image
records,23 Setup ZIP members, no authored addons in O:/WINNT and no packages
directory. Publication guards and all73 original guest ZIP members passed.
No host/guest source was changed. S14 mirror delta0 points/0 lines; current
non-guest totals1417 files,878 byte-identical,1181 identical after evidenced
#error exclusions,236 different,1752 points/32666 lines (26384 removed+6282
added). Guest1746/1746 retains its byte-exact baseline. Residual inventory is
retained, not emptied by closure. Unrelated performance work stays outside
this commit. Final documentation governance and reviewed commit/push complete
this packet; [T closure](../../../history/m0-t490-closure.md).