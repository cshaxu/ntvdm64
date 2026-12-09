# S24 P38 integrated side-session review

Owner explicitly requested auditing and committing all other-session changes,
and confirmed those sessions stopped editing. This expands the delivery batch,
not the count of S24's 36 active dispositions or seven machinery reductions.

## Reviewed groups

- Repository housekeeping: obsolete root entrypoints, retired test/integration/setups,
  archived proposals and 250 byte-identical historical evidence aliases.
  Each alias was checked against the surviving working-file SHA256 and both
  HEAD Git blobs. All 250 match. Historical facts remain indexed; no original
  mirror, guest media or winnt.zip is removed or changed.
- Test baseline maintenance: XP ABI/layout assertions and selected-provider
  fixtures replace stale OpenNT extraction tests. The old extraction scripts
  remain explicitly historical. The latest full selected-fixture run is
  build/xp-observation/e5a98502-c5c7-4244-ba0d-9f7e88e12d63; all ordinary
  fixture exits are zero. Input terminal exit91 is the asserted negative case,
  not an unreported failure. Earlier desktop-error5 attempts are retained.
  Current registration-slot and original USER export checks passed again.
- Addons: compat95 -> compat95-sys is a layout move; seven non-document files
  match their old Git blobs. Independent KRNLEXEC and SFTCON retain DOS file
  and original Windows-kernel bytes, and replace the retired patch30/patch31
  utilities. KRNLEXEC's bounded structural recognition, one-shot flag cleanup,
  original result flags, temporary stack and file/handle release were reviewed;
  SFTCON limits markers to live local CON entries and refuses conflicting data.
  Prior real-guest, synthetic instruction, rollback and copied-media/profile
  results are linked by the side-session delivery records. Fifteen released
  addon source/output identities were rechecked against the current manifest.
- Package integration: Win30/31/95 use released drivers, preserve unrelated
  kernel backups, and retain the existing interactive choices. The shared
  Full selector now stages the newly required driver inputs; its omission
  explained the initial pre-launch failures. CMD profile validation puts the
  permitted space last in its delimiter list to avoid a parser diagnostic.
- Documentation: mark the older SFTCON header-patching package as superseded
  by KRNLEXEC. Keep the original intermediate evidence, rather than rewriting
  it as evidence of the newer package. Remove the generated Python bytecode
  file from the source tree; it is not a deliverable.

## Validation and unresolved acceptance

S24 cached full host build and dual13 publication passed; all26 deployed hashes
match. Full is continuing with an explicitly reconciled gate ledger. Win95
startup/fullscreen, WAV/MIDI, guest LFN and native/DOS audio passed. The original
Win31 source moved twice during testing; a dedicated source copy now prevents
further input drift. On that newer source, standard mode passed; enhanced mode
performed both window/fullscreen transitions but returned255 on exit twice.
That is a FAILED normal-exit gate, not an approved boundary or S24 closure.
Remaining Full gates are run without erasing valid prior results.

Evidence: build/t485-s24/closure, including attempts.md, ledger-audit.json,
addon-identity-audit.json, compat95-move-audit.json, publication.json,
registration-surface.json and user-profile.json. The records
[repository cleanup](../repository-cleanup.md),
[KRNLEXEC](../krnlexec-release.md) and
[SFTCON](../sftcon-setup-release.md) retain their detailed scope and limits.

No lib-nxvm, mvdm-host, non-mvdm, mvdm-guest or winnt.zip changes are included.
The containing P38 commit integrates this reviewed batch. S24 final Full is still incomplete; the failed enhanced-mode exit is not waived.