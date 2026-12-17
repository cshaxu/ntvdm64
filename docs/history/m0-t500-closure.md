# M0 T500 closure

Closed after S6 on main. No successor admitted. The [original proposal](m0-t500-proposal-host-addon-guest-coupling-001.md)
led to the [dependency decisions](../etc/evidence/t500-audit.md) and
[build and lookup inventory](../etc/evidence/t500-inventory.json).
The [whole-system review](../proposals/proposal-whole-system-architecture-performance-001.md)
can reuse these boundaries after checking for new producers and selection changes.

## Results

- S1 reconciled 2295 host candidates and 13 published targets. The edge
  list is a reachability aid. No mass deletion of unselected sources.
- S2 kept the registered COMMAND entry and XP fallback. S3 traced all
  20 private B1 selectors. Both released drivers together consume 19.
- S4 retained six DEM bindings. The three addon VDDs have 31 named
  worker lookups including shared names. S5 confirmed the SP3 INT 73h
  pairing and generic environment and NIDDB handling.
- S6 removed the unused private B1 selector 16 and confined translated
  input injection to the observer. DOS/BIOS keyboard input uses 17.
  Previously untracked third-party callers of the private 16 format
  would receive invalid function. No change to documented public exports.
  XP mirror and guest delta zero. Existing retained points X05134,
  X05136 and X00338 together account for +4/-2 lines.

## Final Large delivery

[Receipt](../etc/evidence/t500-results.json). Cached build and both
destinations verified for B5AB2EDD-0A52-4DAD-9F8E-78EBD65CC62F.
Only the ntvdm.exe input changed. Matching 13/13 files in assets/release
and O:/WINNT/system32, with identical manifests. The owner confirmed
dual publication except when installed files are in use. No process
was closed for publication. Full passed 38/38 on the first attempt
in 910.758 seconds including 1078 audited unit runs under the selected
386 and 486 profiles. The checkpoint lists 216 outside selection.
Unit preparation 2130 ms, cached build 233172 ms, execution 126754 ms,
elapsed 284510 ms. Concurrent phases overlap. Full includes Win3.0
enhanced, Win3.1 standard and desktop audio, Win95 desktop audio,
W9XCORE, W9XFAT and guest LFN. It runs only NetAPI in the redirector gate.

Additional private packages were independently stamped. Checked all
13 input hashes per package against the corresponding published manifest.
Actual DOS async read and write callbacks passed. On installed copies
of Windows 95, 98 and Me, the public API witness passed Unicode I/O,
short-path reopen, enumeration, attributes and deletion with unchanged
source hives and INIs. The addon instruction tests cover Win16 routing.
No live Win16 Setup, physical keyboard, NEC or real network adapter claim.

## Editor evidence

The supplementary legacy Win3.1 and Win95 diagnostic runs both timed out.
Both had two prompt readers, one native admission, one original service 08h
dispatch and one application screen. Under [T492 DOS re-entry](../etc/evidence/t492-s1/s6-shared-classifier.md)
EDIT.COM stays in DOS. The legacy controller waits for two application
screen producers before sending the exit sequence. No second application
trace was expected from DOS. Kept both failures and documented that
limitation without loosening assertions or changing the timeout.
The Win3.1 production USER test verified two separate saved contents
and six menu click receipts. The Win95 production USER default timed out
before the first mouse receipt, with two empty files, on both the prior
B29125FB package and the new host.
Enabling only the existing exact Welcome title option (bbb6d3ad) on
the new host passed both files (aaa and bbb) and six click receipts.
The option controls focus in the private copy. No inference about an
arbitrary modal window or physical USER input. Win95 observer exit 1
is recorded, without claiming normal shutdown. Win3.1 returned 0.
The additional runs do not change the Full denominator.

## Cleanup boundary

All T500 processes joined. No new O:/tmp names remained. Reviewed and
removed build/t500-final and its three private-drives FAT outputs
(14e24fd0-8419-4d00-90e7-7a235d12c5b5) using Clear-BuildOutput.
Inventory covered 13351 files and 969496765 bytes. Preserved stable caches.
The global residual check still reports 12 pre-existing paths. These
block global cleanup because this task does not own the earlier evidence,
handoff files, shared copies or installations. Observed logical bytes
under build at handoff follow.

| Pre-existing owner or scope | Paths and bytes |
| --- | --- |
| Me staging | me-stage1-1214 97908472, me-stage2-1214 6732539821, volme 2432048933 |
| T495 and S17 | s17-handoff 12387, s17p5-audit 1462329, t495-s17-p139-nxvm 351491293, t495-s17-p96-joint 543899 |
| T496 | t496-s12-p1 157311378, t496-s8 56822251, t496-s9 3096975 |
| Shared or unknown | private-drives 931606, dem-jft-review.patch 5937 |
