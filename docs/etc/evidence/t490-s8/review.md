# T490 S8 Win95 Setup integration

## Scope and provenance

Owner request2026-12-04 admits the neighboring Win95 Setup patch package and
retires the standalone win95-launch directory. Main baseline fd2a5fb84;
source is clean codex/private-drive-mapping d89692b1f, specifically the
package developed in008015e6c/d89692b1f. Only selected operator scripts and
related tests are imported, not the neighboring branch or its host binaries.
[Receipt](result.json) records source/destination hashes. Existing released
FATADD/COMPAT95 and the owner-accepted S7 cursor driver remain unchanged; CAB receives the local replacement command described below.
No mirror, original guest or thirteen-host-component modification: delta0.

## Ownership and consolidation

One tools/win95-setup package owns media APPLY/UNAPPLY, PREPARE-CABS, SETUP,
installed INSTALL/REMOVE/WIN and PACKAGE. INSTALL and REMOVE preserve the old
interactive installed-system workflows; they are not the media APPLY/UNAPPLY.
SETUP continues synchronous original FORCEDOS/run16 execution and accepts a
fresh completed Setup log, matching source and unambiguous target before
calling INSTALL. The launcher still selects DOSONLY and multitask independently,
keeps INSIGNIA enabled, and schedules original WININIT only while its INI exists.
Guest ROOT.DOS paths and host CONFIG/AUTOEXEC paths remain distinct.

Retired directory consumers in test selection, sound, multitask and adapter
instructions now reference this single package. Historical evidence names and
external historical sound-fixture directories are not renamed. No kernel-file
inspection or instruction patches are added. CAB changes are limited to the
independent mouse replacement and corresponding catalog metadata in a media
copy, with adjacent original backups and verified restoration.

The old CRLF checkout exception is moved in .gitattributes. An initial LF-only
integration failed CMD label scanning; CRLF restoration and both complete
profile variants passed. This is a required checkout contract, not a host fix.
The existing command-safety fixture also needed a valid386Enh section and
correct refusal expectations for absent installation/removal metadata.

## Initial integrated candidate verification (superseded CAB writer)

Owned background commands/logs reside at build/t490-s8. Cached addon build
reported no work; original published images and addon manifest did not change.
PACKAGE.CMD selects24 members with SHA256 records, no original media or host
runtime. Native tar packages that directory as assets/release/win95-setup.zip,
also copied to O:/WINNT/packages/win95-setup.zip; byte comparison passed.
Package verification checks every source/release member, no unregistered files,
no old package, all eight CMD entrypoints and CRLF.

Passed on the integrated sources and current release inputs:

- Ordinary and mapped four-profile selection, repeated toggles, child status,
  invalid choices, incomplete FATADD refusal, original files preserved, removal.
- Six actual selector/helper input-copy cases with explicit launcher double.
- Real PIF setup generation, default/explicit scandisk option, wrong-source refusal.
- 45-file media copy:29 original CAB backups, corrupt-backup refusal before mutation,
  exact restoration, unrelated PATCH file and original source preservation.
- Retained real first-stage tree: deployment and pending/ordinary WININIT profile.
- Completion fixtures: fresh success, unchanged old log, copy/restart failure,
  wrong source and ambiguous target. The cloned D-drive fixture explicitly resets
  its old C-drive mouse configuration; this is fixture preparation, not product behavior.
- Installed preparation/removal plus refusal preserving owner files without metadata.

These targeted script checks do not simulate or claim a new guest installation.
[Inherited S5 receipt](inherited-s5-result.json) documents real original first-stage
copying, second-stage Explorer and ordinary relaunch on qualified Chinese upgrade
media. Its observed package identities and deliberately stopped sessions remain
historical. No normal guest shutdown, BIOS reboot, or arbitrary-media support
is inferred. Imported stage1/stage2 verifiers preserve that evidence contract.
No Full: this is tool-only delivery under the owner scope rule.

Initial failures are retained: restricted short-path creation, oversized fixture
PIF paths, LF CMD labels, and an already-prepared C-drive mouse reference in a
D-drive fixture. Only affected tests were retried. User installations/media
were not changed. Other-session Win31 performance documents remain uncommitted.

## Owner follow-up investigation (historical before final delivery)

At this checkpoint S8 was not closed. The owner correctly distinguishes the current29 changed
cabinets from the necessary replacement scope. The integrated package above
is a tested current candidate, not the minimized final delivery. Commit/push
is held while this new scope is investigated; no passed result is discarded.

Read-only CFHEADER/CFFOLDER/CFFILE inspection of the unchanged45-file media
finds the first replacement mouse in MINI1.CAB, folder1, size10672; the second
in WIN95_10.CAB, folder1, size7696. LAYOUT.INF is in PRECOPY2.CAB, folder1,
size54567. These are ordinary folder indices, not continued-file sentinels.
The original chain has many separate folders. Current CAB inventory retains
member/cabinet metadata but drops original folder identity, then pack() uses
one effectively unlimited FCI folder threshold and re-adds every extracted
member. Therefore whole-chain regeneration is an implementation choice, not
a consequence proved by these three members. Raw observations are retained in
[cabinet boundaries](cab-boundaries.json).

Three containing cabinets is not yet a proved final count: compression history,
folder continuation, output capacity and catalog bytes must also be considered.
A preservation writer must retain untouched compressed blocks and original
chain relationships, or rebuild only the affected folder closure. Merely
skipping backup copies while overwriting regenerated cabinets is prohibited.
No such writer or minimized result is claimed in this P's current evidence.
## Final local replacement and closure

CAB.EXE `replace` is a generic operation, distinct from full `repack`. After
FDI validates/extracts the source chain, byte-identical inputs are no-ops. For
changed ordinary members, FCI compresses only replacement members into one
independent folder. The containing CAB receives that folder and a reordered
CFFILE table. Original CFDATA bytes, compression metadata, first/last folder
continuations, set identity, cabinet indices and filenames are preserved.
There is no installer/member-name special case in C. Format reference:
[Microsoft MS-CAB](https://download.microsoft.com/download/4/D/A/4DA14F27-B4EF-4170-A6E6-5B1EF85B1BAA/%5BMS-CAB%5D.pdf), sections 2.1–2.4.

The tradeoff is retaining obsolete compressed bytes inside the three modified
CABs and allowing those CABs to grow. This is flat-media preparation, not a
fixed-capacity floppy distribution. Continued replacement members and a
single-folder through-CAB are explicitly refused; there is no whole-chain
fallback. Existing repack behavior remains available for other callers.

PREPARE-CABS uses replace for all three sets. APPLY hashes every resulting
CAB before mutation, builds one changed-file list, and backs up/replaces only
that list. Recovery validates all recorded originals/current files first.
Qualified media: only MINI1.CAB, WIN95_10.CAB and PRECOPY2.CAB change; the other
26 remain byte-identical. Existing compressed streams in all modified CABs
are separately compared byte-for-byte. All extracted members are checked
against original content except the two mouse replacements and catalog.
The exact member count is recorded in the final receipt.

Final canonical cached addon build and dual publication cover CAB.EXE and
win95-setup.zip. Published-package tests cover generic multiple replacement,
no-op identity, spanning refusal, old pack/repack continuation, all media
members/streams, three-backup restoration, corrupt backup and changed-current
refusal, unrelated PATCH preservation, source preservation, and 24-member
package identities. Earlier unaffected profile/completion evidence is reused;
no new guest installation or Full is claimed. Native tests use the final
published binary; source newline normalization was completed before that build.
Only CAB.EXE changes among the 20 addons; the 13 host images, original guest
and mirrors are unchanged (mirror delta 0 points / 0 lines).

[Final receipt](result.json) retains prior candidate evidence and final hashes.
Raw logs and extracted inputs remain under build/t490-s8; source media is
read-only. P1 addon delivery is complete; S8 remains open for final-package real installation. Unrelated performance documentation remains
outside this delivery.
## P2 reopening: real installation required

The owner rejects S8 closure without actual two-stage installation on the final
published package. P1 native CAB and script tests remain valid but are not that
acceptance. CURRENT reopens S8 P2. The admitted harness is selected from neighbor
d89692b1f, with current package paths and no dependency on its built runtime.
A fresh isolated package identity, all-letter directory mapping and original
pwin95 media copy are used. The thirteen input host images match the currently
published images; the setup payload is extracted from the final published ZIP.
Do not treat a running observer, successful extraction or historical S5 desktop
as a passed P2 installation. [P2 actual installation](p2-installation.md) now
records successful first stage, second stage and ordinary relaunch on the final
published package, with screenshots and fresh guest witnesses. This completes
the acceptance missing from P1 and permits S8 closure.
