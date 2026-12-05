# M0 T490 closure — mapping, FATADD and Windows95 Setup

Owner requested final audit and big five-step closure after S13 manual
acceptance. S1–S14 are closed; the [S disposition audit](../etc/evidence/t490-s14/README.md)
retains each capability, predecessor and superseded configuration.

Cached full build passed. Package4A8AAB73-D078-4262-93C5-5C04AB6B5544 is
published to assets/release and O:/WINNT/SYSTEM32 with26 matching hashes.
All35 required Full gates have passing evidence from this package's isolated
runtime. The first26 were retained; only outstanding gates were run after RDP
audio recovered. Three failed Win95 MIDI attempts remain recorded; stable
same-package MIDI acceptance finally passed8 MCI calls, two reopen rounds and
500/1000Hz output. No source/test changes or relaxed assertion made it pass.
RDP disconnects were reported, but their causal role is not claimed proven.
[Final receipt](../etc/evidence/t490-s14/result.json).

Final audit refreshed stale addon-manifest build-input hashes through the
canonical publisher. All20 addon images remained identical;23 Setup ZIP
members and73 original guest ZIP members passed identity checks. Authored
addons/tools are absent from O:/WINNT and winnt.zip. No packages publication
is restored. Runtime publication includes only the host/original guest scope.

S14 changes no production source, ABI or guest: mirror delta0 points/0 lines.
Non-guest totals1417 files,878 byte-identical,1181 identical after evidenced
#error exclusions,236 different,1752 points/32666 changed lines. Original
guest1746/1746 retains its byte-exact baseline. Residual-diff inventory remains
intact. S13 video/cursor manual acceptance and targeted evidence are retained.

Known Win95 exit1 is not normal0. Setup installation acceptance does not
certify BIOS reboot/shutdown. Windows95 restart-to-MS-DOS remains a separate
queued capability. S12 skips ScanDisk; it does not claim an internal ScanDisk
repair. Unrelated performance documents are preserved outside this closure.
Final documentation governance, reviewed commit and push complete delivery;
no next task is admitted automatically.
## S15 owner-directed follow-up

The mapped-D installation exposed a gap in the old automatic host-volume scan. [S15](../etc/evidence/t490-s15/README.md) replaces it with the explicit host installation directory prompt requested by the owner, matching Win31 Setup. Final script/profile checks and package/deployment hashes pass; the owner's installed PATCH is repaired without repeating installation. Tools-only delivery leaves host Full35/35 and mirror totals unchanged. Earlier S14 closure did not establish this mapped installation workflow.


## S16 owner-directed follow-up

Run16 now accepts only --wait as a launcher option; the guest path query was removed. Win95 Setup prompts for the host installation directory without a machine-specific example. Cached build, dual publication and final-package Full35/35 passed, preserving the first MIDI timeout and subsequent passing retry. See [S16 evidence](../etc/evidence/t490-s16/README.md).

## S17 owner-directed LFN core import

The cooperating COMPAT95 extension, LFNCMP95.386 and LFNCMP95.DLL are imported
and published together to assets/release. Native contracts, unavailable-provider
cases and real Win95 file/path/character/directory/handle/search/mapped-drive
checks passed on the final trio. All owned stages were cleaned. The observer
uses bounded timeout cleanup; this is not normal Windows shutdown acceptance.
No Setup/CAB/COMMAND workflow, host image or guest binary changed. Mirror delta
is0 points/0 lines. Addon-only delivery rules apply; no new Full was run.
[S17 review and limitations](../etc/evidence/t490-s17/review.md) and
[receipt](../etc/evidence/t490-s17/result.json) preserve inputs and attempts.
No subsequent S is automatically admitted.

## S18 automatic LFN deployment

The S17 trio now deploys and removes through win95-setup. The owner-requested
original XP COMMAND.COM replaces its PRECOPY1.CAB member;4 changed cabinets
are backed up and25 remain original. Targeted package/deployment/recovery
and actual installed-Win95 LFN checks passed; no host/guest source changed.
[Review and qualification boundaries](../etc/evidence/t490-s18/review.md).
No Full or repeated complete installation is claimed for this tools-only S.

S18 was reopened at owner direction to retire ZIP/PACKAGE and installed-Windows
REMOVE delivery. Direct tools deployment/profile checks pass; media UNAPPLY
remains. The linked S18 review records this superseding delivery boundary.

## S19 shared original DOS/LFN time semantics

LFN enumeration reuses the existing original worker dempLFNConvertFileTime
and guest AX71A7 instead of importing a second date algorithm. Cached build,
dual host publication, native contracts, real Win95 time equality and LFN
file/directory/path/lifecycle checks passed. Final-package Full35/35 combines
six initial and29 retry passes. Initial CreateProcess and FATADD exit timeouts
remain recorded; unchanged-code retries passed, without proven attribution.
No mirror or original guest changes: delta0 points/0 lines. Addons remain in
assets/release, not O:/WINNT or winnt.zip. See the
[review](../etc/evidence/t490-s19/review.md) and
[receipt](../etc/evidence/t490-s19/result.json).

S19 P2 fixes the test runner's disabled-driver control across WIN.CMD profile
regeneration and synchronizes three source hashes in two provenance records.
The prior runner fails the actual configuration regression; six final cases
pass. No product code/binary changes and no Full rerun. The S19 review/receipt
retain the targeted evidence and explicit no-guest-execution boundary.

S19 P3 completes the owner-requested fresh patched Win95 installation: actual
first stage, installed WIN.CMD second stage, real Program Files long directory,
localized DOS shortcut commands and return to desktop. One extra shutdown
third-option check (DOSONLY=1, NTVDM64 enabled) returned an interactive DOS
Console; four profiles and Windows re-entry are not claimed. Test-only input
and witness-drive corrections retain original product and guest semantics.
The requested new cached build/dual publication/Full checkpoint passed35/35
on package72AE6E7F-EE5C-409A-A2CD-5CF842ADDDC5, using21 initial plus14 targeted
continuation passes. The first Window-17 partial-input timeout is preserved.
All26 publication hashes match and13 source-input hashes are unchanged.
Native CMD mapped-CWD and original startup observations are retained in TODO,
not claimed fixed. [P3 receipt](../etc/evidence/t490-s19/p3-result.json).


## S20 final owner-directed closure

All four actual-install profiles returned to interactive DOS. DOSONLY=1 bare
WIN re-entry passed with either driver setting; DOSONLY=0 bare WIN exited255
and remains an owner-accepted boundary, not a fixed defect. EXIT returned to
Windows in the owner's DOSONLY=0/driver-on test and an isolated follow-up.
The owner requests no change to original environment semantics or surrounding
configuration and explicitly closes S20 and T490.

[Final S20 evidence](../etc/evidence/t490-s20/closure.md) records the original
source contract, runtime evidence, limits and cleanup. The
[archived scope](m0-t490-s20-dos-restart-scope.md) is not pending work.
P2 changes documentation only: unchanged product/guest, mirror delta0 points
and0 lines, existing final S19 Full35/35 reused without rerunning.
CURRENT returns to intermission; no next task is automatically admitted.

## S21 mouse callback ordering repair

Owner reopened T490 on2026-12-05. A pending mouse IRQ could reenter the consumer
after physical EOI, letting RELEASE finish before its preceding PRESS. The
six-line guard respects the existing callback suspension under the ICA lock;
queued input remains untouched until the original resume/EOI path delivers it.
No new queue/state, synthetic release, guest change or lib-nxvm modification.

Cached full build and dual publication passed for package
10EEA8C1-7F6C-4226-9F8F-8CBF4E3E9817; all26 hashes match. Full36/36 actual gates
passed through recorded targeted continuations. DOSONLY0/1 each passed six
rapid and one held calculator click, with actual7777777 output and released
button states. Native removal of the guard fails the focused regression.
Initial environment and harness failures remain in the receipts; normalized
input testing is not claimed to be raw RDP coverage. Win95's approved exit1
boundary remains. Non#error mirror delta0 points/+6 lines; no original guest
or archive change. [S21 review and receipts](../etc/evidence/t490-s21/review.md).
S21 and reopened T490 close with P1 delivery; no next task is admitted.