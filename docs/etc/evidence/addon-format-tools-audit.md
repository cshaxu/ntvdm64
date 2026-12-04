# Generic addon format tools: INI delivery and audit

Owner direction (2026-12-03): small composable utilities own one format and
expose generic reading/writing. Installation, relocation and driver selection
belong to callers. Audit is of the main worktree, including unpublished work.

## INI delivery

INI now exposes list/get and set/append/delete/comment/uncomment, with one
parser and fresh-candidate writer. No root replacement, filename matching,
network mode or Windows-version operation remains. The shared CMD driver
policy is copied by Win30/Win31 Setup and Win95 launch packages. Fixture
preparation/removal scripts and the in-progress WINPATH INI consumer were
updated to use the generic interface. No PowerShell runtime was added.

Source SHA-256: F06328C6ACCC18C3644B633E52AD8A2833D0CC50FDA5545ADF4E07435057A2F1.
Released INI.EXE SHA-256: 743CA8F6FC22F3987221A71881B74E000B8665688B4B9666B7A5D81FE01D164D.
Only the INI utility entry and image were published; other utilities remain
at their prior released versions. These edits are not committed by this session.

Verification:

- MSVC AMD64 C11 /W4 /WX build passed in the stable addon cache.
- 54 actual CLI checks, including byte preservation, empty inline-comment
  values, CR/LF/CRLF, duplicate keys, UTF-8 BOM, CP936, distinct CP932 names
  with ASCII-looking trail bytes, unrepresentable text, malformed encoding,
  existing-output refusal and retired-operation refusal.
- Separate CMD driver policy install/select/remove, duplicate-target
  deduplication and ambiguity refusal, real .work-directory cleanup passed.
- Win30 and Win31 Setup/profile matrices and Win95 four-profile generation
  passed with Setup/run16 shims; these are configuration tests, not boot tests.
- Final released INI and the actual installed run16 completed all four Win95
  APPLY/select/UNAPPLY round trips, including real original SETVER execution,
  exact SYSTEM.INI restoration and preservation of existing unrelated input.
  Windows itself was not booted by this test.
- WINPATH calls its sibling INI via list/set and preserves comments, duplicate
  occurrences, prefix boundaries and mixed endings; undo restored exact bytes.
  This does not accept the unfinished REG/GRP/LNK migration implementation.

Local attempts and results are in build/ini-redesign. Final native receipt is
final-native3.log; package generation cmd-profiles30/31/95.log; actual Win95
roundtrip win95-roundtrip4.log; WINPATH integration winpath-ini.log. Earlier
failed attempts are retained. They include the withdrawn PowerShell policy,
CMD quoting, long PIF fixture paths and a test selecting an unpackaged run16
from assets instead of the installed runtime. Final successful attempts use
CMD policy and the installed runtime. Documentation and relative-link gates
passed before this report; rerun after adding the report.

## Audit findings and cleanup boundary

| Tool | Actual current boundary | Required cleanup |
| --- | --- | --- |
| INI | Generic field reader/editor after the above rewrite. | Keep installation/path policy outside it. |
| GRP | Published show plus replace-root --root; the latter guesses ownership from a matching target basename. Unpublished work adds another explicit from/to relocation operation. No general per-item writer exists. | Remove both migration interfaces; expose item field reads/writes. Put selection and path transformations in callers. |
| LNK | Published show/create/update with a bounded classic-local-link serializer. Unpublished work adds replace-root across target/directory/icon and clears relative path. | Withdraw the migration command. Use explicit field updates. Narrow update behavior so changing an unrelated field does not gratuitously rebuild target identity. |
| PIF | Published show/create/update plus replace-root across program/directory/config/autoexec. | Remove replace-root and compose existing field operations. Keep extension validation and checksum maintenance in PIF. |
| REG (unpublished) | SystemRoot-specific root query and whole-registry string-root replacement, not a generic registry interface. | Replace these with key/value enumeration, query and explicit value writes; caller owns SystemRoot selection and relocation. |
| HASH | SHA-256 of any supplied file; no Windows installation/filename matching. | No policy cleanup identified. |
| SZDD | Encodes arbitrary input bytes into a literal-only SZDD stream; no executable inspection or patching. | No policy cleanup identified. Its compression efficiency and single-format limits are separate from policy leakage. |

The GRP and LNK migration additions are this session's own unaccepted work,
not existing released capabilities. They must not be shipped as the generic
interfaces. WINPATH remains an explicit application-level migration coordinator.
Its pending REG/GRP/LNK work is not accepted by the INI receipt above.

Confirmed callers to migrate together: tools/win31-path/APPLY.CMD,
tools/win95-path/Apply-Win95Path.ps1, tools/rebase-guest-paths.cmd and
src/addon/winpath-exe/winpath.c. Format-specific tests also directly invoke
replace-root (grp_tool_test, pif_root_update_test and the DOS4GW fixture).
Do not remove an operation before providing and updating its callers.

Format-specific offsets, tags, checksums, character encodings, PIF extension
versions and link identity structures are legitimate format ownership.
An unsupported format variant is a documented capability limit, not grounds
to add a hidden installation fallback. Preserve unselected content where
possible and refuse unsupported edits rather than silently discard data.

## Follow-up in progress

Source work now removes GRP, PIF and LNK root-replacement entry points;
WINPATH selects fields and computes replacement values. Win31/Win95 CMD
wrappers and the guest-copy preparation scripts have been updated in the
worktree. The release manifest and published PIF/GRP/LNK are not yet updated.
The initial audit above is retained as the pre-change finding. Generic field
and isolated WINPATH tests pass, but LNK preservation, complete package
integration and final publication remain under review. REG remains deferred
by the owner and its current specialized implementation is not a completed
generic registry tool.

## Verification checkpoint

The build-owned staging publication `build/ini-redesign/pubstage` completed
with ten drivers and ten utilities. Image SHA-256 hashes and utility source
hashes match its generated manifest. It is not the production release.

Using those staged files, `test/addon/path95/verify-relocation.ps1` passed on
read-only copies of the current Win95 SYSTEM.DAT and USER.DAT: equal-length
replacement, reverse comparison, no-op identity, existing-output rejection,
unequal roots, truncated hives, raw text preservation and rejection of hive
bytes as text. This is bounded compatibility evidence for the existing REG
prototype, not an acceptance of a general registry editor.

The updated GRP tests cover explicitly selected fields, no-op byte identity,
other-tag preservation, checksum, malformed command pointers and pre-existing
temporary-file protection. PIF rejects unknown/duplicate/missing options and
has a selected legacy code page; LNK retains original target structures when
changing an unrelated field. The Win30/Win31/Win95 configuration matrices
passed with the staged current format tools and run16 shims. The migration
coordinator has separate isolated Win31 and Win95 apply/undo checks. These
fixtures do not establish complete guest runtime acceptance.

Current outstanding work: final shared-release publication must wait for the
other main-worktree host build/publication window to finish; the source still
contains PATH31/PATH95 components and their complete retirement needs a
consumer and manifest sweep. The owner deferred REG redesign. Do not treat
these checkpoint tests as completion of that separate work.

Win101/Win203 package regression was repeated with the final staged PIF:
`win101_setup_cmd_test.ps1` passed for both 101 and 203 with the run16 shim,
including apply/unapply, Setup orchestration, generated PIFs and valid/invalid
launcher choices. Earlier attempts exposed test-runner empty-argument and CMD
quoting errors; the repaired runner uses PowerShell 7 standard native argument
passing and explicit CMD input redirection. These are host orchestration tests,
not execution of the original Windows applications.

## Addon delivery (final P26 correction)

This final section supersedes the intermediate unpublished/ten-utility and
PATH31/PATH95-retirement checkpoints above.

The addon publisher completed into `assets/release`: eight utility images and
ten driver images match the release manifest; utility source hashes also match.
The superseded PATH31.EXE and PATH95.EXE are absent. The separately authored
REG.EXE remains a migration prototype; its generic redesign is explicitly
deferred and this receipt does not assert general registry compatibility.
The publisher did not touch the 13 host images.

Final release-image checks passed: GRP fields/tags/checksum/malformed input,
PIF OEM and CP936 read/write and rejection, LNK unchanged target structure,
WINPATH Win31 and Win95 CMD apply/repeat rejection/modified-file refusal/undo,
and Win101/Win203/Win30/Win31/Win95 profile scripts with run16 shims. Win95
registry tests use owned copies and are not Windows boot validation. User-facing
manual Windows execution remains separate. Detailed outputs are under
`build/ini-redesign` and the named test sources under `test/addon`.

The first P26 Full attempt exposed a real GRP parser omission before guest
startup: copied W30 MAIN.GRP, W31 STARTUP.GRP and Win95 groups contain valid
zero-offset item slots. Fixed XP Program Manager `pmgseg.c:165` skips these
slots and `convgrp.c:172` converts only nonzero entries. The generic GRP tool
now accepts empty slots without renumbering them or dropping item tags:
`count` reports slots, `get` returns an empty value, `set` rejects the absent
item, and `show` skips it. WINPATH itself required no source change. The path
preparation CMD now reports the failed operation and input file. Owner and
pre-existing-candidate checks remain intact.

REG was also moved from `src/addon/reg-exe` to
`src/addon/tools-exe/reg`. The final CMake source/header identities and both
relative common-header includes follow that location; no REG algorithm was
changed. Earlier failed configure/compile logs remain under
`build/t485-s27/p26/rebase-investigation`; `build-final2.log` records the
corrected cached all-addon build and `publish-final.log` the successful
publication. `final-identity.json` verifies all 18 addon image/primary-source
hashes and all 36 aggregate source inputs, including the five private/shared
headers. All 16 other pre-existing release files were unchanged, including
the 13 host images. PATH31.EXE and PATH95.EXE remain absent.

The final INI correction selects only active entries for ordinary `get`,
`set` and `delete`. Explicit occurrence selection, `list`, `comment` and
`uncomment` retain their commented-entry access. This resolves the mismatch
where a commented mouse declaration could be mistaken for the active driver,
or a commented backup could make one valid active declaration ambiguous.
The final published native verifier passed 68 checks plus driver duplicate
handling and work-file cleanup. GRP field/tag/malformed-input/checksum tests
now also cover empty and sparse groups; all passed. With the formal release
images, WINPATH relocated fresh copies of all 16 groups from O:/w30, O:/w31
and O:/WINDOWS successfully (`field-final.json`). Original installations were
not modified. The helper negative regression passed with exact operation/file
diagnostics and preserved the existing candidate; its owned temporary copy
was removed (`helper-negative2/result.txt`).

The final Win95 active-mouse receipt is
`build/t485-s27/p26/active-mouse-final-result.json` (actual wrapper exit 0).
It covers commented-only and duplicate-active rejection without mutation,
four DOSONLY/multitask profiles, preservation of two commented declarations
while changing the middle active occurrence, original SYSTEM.INI hash
restoration on unapply, original RMM retention, and foreign payload rejection.
Its actual SETVER invocation uses short physical staging; the staging and
owned copies were removed. WIN.CMD execution in this fixture still uses the
run16 shim: this is not Win95 boot/audio acceptance. The receipt's source and
input hashes match the current files. Earlier long-path staging failure and
inherited expected-rejection exit status remain documented, not misreported
as product defects.

Final published SHA-256:

- GRP.EXE: `5F86397A6713BB25337EB8E2C36D21F9292DD16EE50A9FD12E1E115C96321C3C`
- INI.EXE: `CD255D90BA8B8B9D016F4CA37636812420C1B110AC839CC16A3E514B7944B805`
- REG.EXE: `FDBE351672B48C5FB3B0F5AE9AEC62F73A12E397146602781B0D0064E95D8528`

Actual Windows startup and audio verification is recorded separately by the
P26 Full runner. Its remaining 24-gate receipt is
`build/t485-s27/p26/remaining/completed-gates.json`; the eight Windows-specific
retry gates were still running when this addon report was updated. Neither
the configuration shims nor the 16-group relocation checks stand in for those
runtime gates. No fresh Full was started for this documentation update.
## Final P26 verification and policy-script name

The policy script's final source is tools/common/drvcfg.cmd and its deployed
name is DRVCFG.CMD. Its SHA256 remains
1487B58C09957A1D4B995FFE3DB5ABBEA2767E285EC29E3A1D818D61F0F374BA,
byte-identical to the former Configure-Drivers.cmd. All active references were
updated. Win30 nine-profile, Win31 seven-profile and Win95 four-profile plus
mouse negative checks passed with wrapper exit0. The first two fixture paths
exceeded the original PIF field capacity; their failures and the short/long
control remain preserved, not attributed to a product regression.
See build/t485-s27/p26/drvcfg-rename/result.json for final input hashes and
owned-stage cleanup. Windows launch in these configuration fixtures is a shim.

Separately, the actual final host package passed all33 Full gates, with26 dual
publication hashes matched: build/t485-s27/p26/full-consolidated.json. Initial
GRP staging failures are retained. Win95 exit1 remains the approved boundary,
not normal exit0. The pending Win101/30/31 UNAPPLY ownership cleanup remains
a subsequent S27 batch; it is not claimed fixed here.
