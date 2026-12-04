# T490 S10 — one Win95 Setup entry

## Request and scope

The owner requested a new S to integrate INSTALL.CMD into SETUP.CMD, remove
the DOS-visible media-directory question, avoid a DATA directory, and follow
win101/203/30/31-setup's direct host-path convention. Baseline: S9 P1
`801c8c135`. This is a setup-package and test-caller change only; no host
component, addon binary, original guest or mirror code changed.

## Implementation

- Source PATCH/SETUP.CMD derives its media directory from its parent. Its
  optional arguments are `--skip-scandisk` and `--prepare-only`; no path query
  or ntvdm64.ini interpretation occurs in this installer.
- The original installed-Windows configuration body is now one subroutine
  in SETUP.CMD. The normal installation handoff calls it directly. Existing
  installation tooling calls `SETUP.CMD --install`, with optional target,
  payload and DRVCFG arguments. No separate INSTALL.CMD ships or executes.
- Generated CONFIG.NT, AUTOEXEC.NT and SETUP.PIF are under the existing TEMP
  directory. Required driver/tool payloads and the installed WIN.CMD template
  remain flat beside SETUP.CMD; no DATA directory was introduced. UNAPPLY.CMD
  remains the distinct recovery operation. Its INSTALL.CMD filename is only
  historical cleanup, not a dependency or delivered file.
- Fresh-completion checks remain: changed SETUPLOG, matching source, successful
  copying/restart, one target and required WININIT inputs. Mouse selection,
  reference metadata, driver configuration and failure reporting are retained.
- All active INSTALL.CMD callers now use the integrated entry. Isolation-only
  drive rebasing belongs to the test harness, not product Setup. The mapped
  stage1 runner exposes an owned native drive under the same guest letter;
  stage2 accepts that retained letter. Those runner changes were source/parse
  reviewed, not claimed as a newly completed interactive installation.
- An affected launch test still required FATADD.INI from before S9. It now
  checks that a complete SYS/DLL pair launches without private configuration;
  the missing-DLL refusal remains covered.

## Verification and limits

Raw evidence is under `build/t490-s10`; the compact [receipt](result.json)
records exact results and publication identities.

| Check | Entrypoint / evidence | Result |
| --- | --- | --- |
| Native PIF generation, automatic media, scan option, invalid option | test/integration/private-drives/verify-setup-profile.ps1; profile-final | Passed; no guest execution |
| Integrated installed preparation, pending WININIT and ordinary launch profile | test/integration/private-drives/verify-launch-init.ps1; launch-2 | Passed against a copied retained S9 stage1 tree; original executable hashes unchanged |
| Completed log, unchanged log, failed copy/restart, wrong source, ambiguous target | test/integration/private-drives/verify-setup-workflow.ps1; workflow-2 | Passed with a launcher fixture; not a real install |
| Dynamic four-profile generation and failures | test/integration/win95_launch_profile_generation_test.ps1; modes-2 | Passed; launcher fixture |
| Four driver combinations and restoration | test/integration/multitask/win95-launch-modes.ps1; driver-modes | Passed |
| Missing files and removal safety | test/integration/win95_launch_command_safety_test.cmd; command-safety | Passed |
| Packaged APPLY/UNAPPLY, member identities and corrupt-input refusal | test/integration/private-drives/verify-setup-media.ps1; media | Passed; 3 CABs changed, 26 preserved byte-for-byte; source unchanged |

S9's actual two-stage guest installation remains historical evidence for S9.
S10 does not claim a newly executed two-stage guest installation or Full.
Under the owner tools/addon-only rule, verification is restricted to changed
scripts and their callers. Thirteen host components and all payload binary
hashes are unchanged, so no host rebuild or Full was run.

## Delivery

Correction: the owner rejected the O:/WINNT/packages destination after this
delivery. [S11](../t490-s11/README.md) deleted that copy and permanently forbids
tools/addon publication into the runtime. Use tools/win95-setup/APPLY.CMD;
the following hash receipt records history, not the current allowed destination.

The package is built by tools/win95-setup/PACKAGE.CMD. Its ZIP is published to
assets/release/win95-setup.zip and O:/WINNT/packages/win95-setup.zip. The receipt
records matching SHA256 and archive membership. Source script hashes are
checked against package contents. No user installation was rewritten.

Mirror delta: **0 points / 0 lines**. Unrelated Win31 performance documents
and their four shared-index links remain outside this delivery.
