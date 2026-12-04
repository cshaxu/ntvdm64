# T490 S8 P2 actual installation acceptance

P1's native CAB and script verification did not prove a new installation.
S8 was reopened. On 2026-12-04 the final published package completed all
three phases below. [Receipt](p2-result.json) preserves input identities,
phase verifiers and independent runtime identities.

| Phase | Actual result |
| --- | --- |
| Original first-stage Setup | FileCopy and Detection passed, RootFilesRenamed OK, Restart passed. SETUP.CMD returned 0 and automatically installed target PATCH; 791 Windows files retained. |
| Original second-stage initialization | WININIT consumed INI into matching BAK, renamed COMMCTRL and combined VMM32; original DMFirstTimeSetup recorded COMPLETE. Explorer desktop and a fresh Win16 USER desktop handle were observed. |
| Ordinary subsequent launch | A new independent instance launched the installed WIN.CMD without pending WININIT work. Explorer appeared and the startup witness automatically produced a new USER desktop handle. |

Screenshots: [first-stage completion](p2-stage1.png),
[second-stage desktop](p2-stage2.png), [ordinary relaunch](p2-relaunch.png).
All three phase verifiers returned 0. The two later observation runners
returned 0 after their owned observers were stopped following acceptance;
this is bounded startup verification, not normal guest shutdown evidence.
The original second stage overwrote the witness startup entry, so its witness
was explicitly launched through the original Run dialog after Explorer appeared.
The ordinary relaunch generated its witness automatically. Previous witness
files were deleted before each new run, never reused as current evidence.

## Inputs and isolation

The source was an isolated copy of O:/assets/mswindos/pwin95, with an owned
copy of qualifying O:/w31 and a new C:/WINDOWS target. The setup payload was
extracted from the final assets/release/win95-setup.zip, SHA256
EFE2D2CD2D620F16E199A3FA1F217A0A66A2EF677980E3C8825456CEDE39BE33.
CAB.EXE was the final published
45B9F7F547740386F7EB0052E76D8F2120B885CC21B42BACE7BC22454FEA59E4.
Both published locations were rehashed. No product changed after P1.

All thirteen input host images in build/t490-s3/runtime matched release;
the existing staging tool then assigned a fresh package identity to each
test. Rebased identities and input hashes are recorded per phase. No shared
NTSRV was used. Every drive letter and FAT storage were isolated. Temporary
runtimes nA65, nC87 and nC2E were removed after retaining their stopped trees.
The source media, qualifying Windows and real installed systems were not changed.

The stage2 and relaunch selections were DOSONLY=0, multitask=0. Actual native
COM1/COM2/COM4 unavailable prompts were inspected for text and owning PID
before selecting their real Ignore buttons. This does not silently suppress
errors or prove other option combinations. Test input completed the original
installer dialogs; optional printer installation was canceled.

## Reusable test changes and attempts

Selected neighboring test sources from d89692b1f extend the existing private
drive runner and owned-window controller. The second-stage runner uses current
win95-setup paths and requires an explicit package source. The CMD build entry
builds independent test witnesses and the controller, not original guest code.
The existing stage1/stage2 verifiers provide the assertions. Harness build
and all three final verification exits are 0.

An initial O:/WINNT source attempt was refused by the staging tool before
launch; the accepted build-owned source replaced it. An initial witness build
lacked its companion wrapper source; importing that source fixed the build.
The final first-stage key controller returned 71 because the completed window
had disappeared before its after-frame; the original wrapper independently
returned 0 and retained-state verification passed. Early relaunch captures
returned 68 before a KVM window existed, and one captured the initial black
frame; neither was counted as desktop success. The final screenshot and fresh
USER witness establish the reported result.

Raw logs, local screenshots and retained trees remain at the paths in the
receipt. Only completion/desktop screenshots are committed; owner-supplied
installation-key input is not included. P1 build/publication and native tests
remain applicable to the unchanged product. No Full or host rebuild is needed
under the addon-only rule. Mirror delta remains 0 points / 0 lines.

S8's actual installation acceptance is now complete. T490 remains open;
no subsequent S is admitted by this record. Unrelated Win31 performance
documents are preserved outside this delivery.
