# T496 S6 P1 — shared IOS vectors

[Verification receipt](t496-s6-ios.json) includes the published driver hash,
pinned NTIO hash, negative cases, both CPU profiles and per-boot observations.

## Contract

All three IOS versions probe 0070:00B4/0106 via INT 2Fh AH=13h and later
exchange full pointers directly. Only 95/98 have the B0 fallback. Preserve
B0, keep one B4/106 pair and use it for reboot too. No probe-value or guest
version selection. IOSCMP95.386 owns a separate TSR table and needs no change.

The XP NTIO cdev pointer in BIOS data now selects the COMPAT95 entry after
ABI and chain validation. The driver follows the resident BIOS code segment,
saves the outer request on the stack and resumes native packet dispatch.
Private DS supplies CON input and PRN state. Other commands retain native DS
without the printdev store. Pending extended bytes stay per VM between calls.
The high byte of the restore vector overlaps the low byte of NTIO's setup
MULTITRACK word. The tested setup profile finishes DOS configuration first.
No support is claimed for later reconfiguration of that word or a different
NTIO ABI. BIOS_DATA itself is not globally redirected. No guest instruction,
XP mirror, host component or guest archive changed.

## Verification

Cached compat95 build. The generated publisher ran against an isolated
destination. Compared all other entries and installed only compat95.sys and
addon-manifest.json in assets/release, with matching hashes and backups.
No addon publication into the runtime. Candidate status retained.
The initial fixture needed an unsigned comparison and native strategy
transfer tests before executing the same code under the instruction runner.
The first release test reused a failed packet with count zero. Asserted XP
zero completion and reset the next request count. No driver change needed.

The machine fixture exercised a paired exchange, rejection with unchanged
BIOS and IVT, error completion, extended input, Ctrl+Break during INT 16h,
nested PRN, disk callback and reboot. The complete unit checkpoint passed
886 runs across SPC486 and SPC386. Suite times overlap. No Full run.

Separate compatibility checks used isolated copies at 49152 KiB and the
same released driver. The first pass used the frozen host runtime, the
second a diagnostic CPU to observe original IOS instructions. CHECK.BIN
contains the vector before and after, printer retry 0050h, ordinary 'a'
peek/read and extended 00 4D. These are pre-Windows device requests.
95 and 98 reported desktop handles 00A8h and 0124h. Me reached the protected
IOS exchange without the old IOS failure. No Me desktop witness. The prior
DOSMGR rejection remains the P2 investigation, not a new diagnosis inferred
from timeout. Bounded observation ended by cleanup, not natural shutdown.
