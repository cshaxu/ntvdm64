# T490 S17 LFN core import and acceptance

## Question, scope and input

Owner admitted the cooperating COMPAT95 SYS extension, LFNCMP95 VxD and x86
VDD as one addon delivery. Main baseline is 2b178e5fe0bbd0a310cbcaf5700a492c4e471897.
Input was the local win95-lfn-adapter worktree at that HEAD plus uncommitted
LFN changes. The frozen byte inputs remain in build/t490-s17/import;
[source snapshot](source-snapshot.json) records their hashes. Builds consume
only main-tree sources. The side worktree has not been changed.

No Setup/CAB/COMMAND workflow changes, Microsoft mirror changes or original
guest modifications were imported. Addons publish only to assets/release,
not O:/WINNT or winnt.zip. Host images remain the S16 build. Test copies have
independent package identities; their identities are recorded in the receipt.

## Implementation and ownership review

COMPAT95 obtains the current PSP through the existing DOS AH51 service and
registers the VDD. LFNCMP95.386 converts guest strings with IFSMGR's existing
BCSToUni/UniToBCS services, validates request buffers and synchronously calls
the VDD. Protocol2 is one 1156-byte request; no new task queue is introduced.
The DLL uses the worker's existing compat_fs open/find facade; ntvdm64.ini
remains the only drive mapping configuration. Namespace updates resolve the
parent through that facade and pass a validated single leaf to native APIs.
The original short alias is preserved on rename; failure invokes rollback.
No host mapping algorithm or original DOS algorithm is copied into the addon.

File ownership transfers only after VDDAllocateDosHandle/VDDAssociateNtHandle
succeed. Subsequent close/exit remains original DOS JFT/SFT work. Enumeration
uses the existing demWOWLFN allocation/get/close services. These read
pusCurrentPDB: demlfn.c allocation records it, lookup checks it and original
DOS termination calls the existing search cleanup. They do not use the new
request PSP field. The synchronous call path has no newly added guest reentry.
Native mock-table tests alone cannot establish PSP correctness; actual Win95
child exit tests supplement them. This is not proof of arbitrary concurrent
DOS VM ownership, which is outside this bounded Win95 Win32 core acceptance.

## Final acceptance

All final positive tests used the published ordinary trio. Exact hashes,
parsed results, negative cases and unchanged mirror totals are in
[result.json](result.json). Raw evidence is retained under build/t490-s17.

| Surface | Evidence and result |
| --- | --- |
| Build/publication | Whole addon build and canonical publication exit0; all three published hashes equal the selected positive runtime inputs. Final fixture reconfiguration verifies removal of a redundant standalone experiment. |
| Registration failures | Real Win95 missing DLL, missing init export and rejected init each ran the witness with ready=0. Owned stages/processes cleaned. Native32 missing-worker-interface DLL loads rejected and unloaded. |
| Characters and paths | Seven file cases, guest ACP/OEM936 conversion oracle, Chinese/ASCII names and exact bytes pass. Absolute, relative, drive-relative and root-relative opens pass. Native malformed lengths/requests and unsupported inputs reject. Ordinary-driver runs do not claim diagnostic-only page-protection tests. |
| Files/directories | Create/open/write/seek/read/close/reopen, dispositions, sharing, no-inherit and JFT allocation rollback pass. Actual guest create/rename/attributes, old short alias, nonempty remove rejection and relative child creation pass. Native missing-parent rename rollback/handle counts pass. |
| Handles/searches | Real children hold a file and eight unclosed searches; normal ExitProcess36 and forced TerminateProcess99 release file ownership, permitting parent reopen. Enumeration multiple results/EOF/close pass. Native duplicate-close and32 failed search allocations show no native handle growth. This does not quantify all real-worker search allocations after exit. |
| Mapped drives | Actual C and D resolve to separate owned directories; identical Chinese names retain distinct C/D bytes, all eight Win32 assertions pass. Exact physical results were captured before cleanup. Relative paths remain on their mapped root. No claim of network/reparse or arbitrary multi-VM support. |

The witness exits its Win32 process, not Windows. Observer timeout is the
bounded cleanup mechanism for these runs and is recorded as such. Runner
exit0 does not replace assertion checks and is not a normal Windows shutdown.
All four final positive parsers and the mapping assertion passed independently.
This S does not certify installation, shutdown-to-DOS, or complete DOS7 LFN.
Unsupported operation/filter/time formats continue the original chain.

## Attempts retained and interpretation

The first sandbox build failed the trivial C compiler preflight with C1902,
before LFN source compilation. The same build passed under the normal host
token. A sandbox native alias operation failed; identical source/binary passed
under the normal host token. No product workaround was added for either.

The first real guest run passed file/path/directory checks but its normal child
CreateProcess failed; the old witness did not retain GetLastError. The witness
now records that error. The second run and final published-trio run both passed
normal and forced child cases. No production change explains the first failure;
its cause is unproven, and build/t490-s17/guest-first remains failed evidence.
Later success is not a claimed fix of that historical attempt.

Test-only additions preserve NTFS alternate names/timestamps while cloning the
existing isolated installation, record CreateProcess errors, and cover mapped
C/D contents and abandoned search handles. No second product configuration or
mapping implementation was introduced. Superseded DOS COMMAND research and a
duplicate native namespace experiment were not imported.

## Delivery and follow-up

Addon-only rules apply: targeted build, canonical addon publication, related
native/guest verification, governance, reviewed commit and push. No new Full
or host publication is needed. All13 host images and guest archive are unchanged.
Non-guest mirrors remain1417 files:878 byte-identical,1181 identical after
#error exclusion,236 different,1752 points/32666 lines; delta0 points/0 lines.
The remaining-difference inventory is unchanged. Subsequent Setup deployment
work requires its own admission; this S delivers the cooperating core only.
