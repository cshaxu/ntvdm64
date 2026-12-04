# T490 S12 — skip ScanDisk by default

## Scope and owner acceptance

The owner reported that O:/pwin95/PATCH/SETUP.CMD stalled after Esc and Enter.
The installed script matched the repository. Earlier S9 installation acceptance
used --skip-scandisk and therefore did not establish the default disk-check path.
Investigation began, but the owner explicitly changed the requested remedy to
"请你帮我setup.cmd跳过scandisk". S12 consequently delivers default /IS, not a
change to the ScanDisk, guest or FATADD implementation.

After the selected manual-test script was updated, the owner reported
"卡死问题已经修复" and requested closure, commit and push. This is manual
acceptance that the reported installation stall is resolved with the selected
skip behavior. It is not evidence of an attributed or repaired internal
ScanDisk defect, nor a new complete two-stage installation acceptance.

## Changes

- tools/win95-setup/SETUP.CMD initializes its arguments to /IS. Existing
  --skip-scandisk callers remain compatible; no argument is needed by users.
- The README describes the new default. No /IW or other new skipped check
  was added.
- The existing profile test now requires /IS for both the default and explicit
  option and retains invalid-option refusal and generated-file assertions.
- O:/pwin95/PATCH/SETUP.CMD was updated directly. Its SHA256 matches the
  repository: 676ACE2174604CE65FA2593A8D2EBA83FFBFD879C975B18A143773A97F44F9B4.
- The local assets/release/win95-setup.zip was rebuilt with PACKAGE.CMD.
  No addon/tool package was published into O:/WINNT. The original guest
  archive, host components and addon binaries are unchanged.

## Verification

test/integration/private-drives/verify-setup-profile.ps1 passed with output
build/t490-s12/profile: default and explicit /IS, actual generated PIF,
automatic host media path and invalid-option refusal. No guest is launched
by this test. On the owner's actual media, SETUP.CMD --prepare-only followed
by PIF.EXE show confirmed PROGRAM=O:/pwin95/SETUP.EXE and ARGUMENTS= /IS;
the raw inspection is build/t490-s12/manual-profile.txt.

Repository package inputs and the ZIP entry are checked against the delivered
script. The [receipt](result.json) records hashes and manual acceptance.
Only related checks are required for this script-only change; no host build,
Full rerun, mirror change or original guest modification occurred.

The earlier diagnostic run was stopped only within its recorded owned process
scope when the owner selected the skip behavior. The independent O:/tmp/n750
session was not touched. Raw diagnostic records remain under build/t490-s12;
they do not constitute a confirmed root cause.

S12 closes with P1. T490 remains open. Unrelated Win31 performance documents
and their shared-index additions remain outside this delivery.
