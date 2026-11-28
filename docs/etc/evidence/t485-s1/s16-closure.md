# T485 S16 closure audit

S16 completed:33/33 directory batches, final runtime16 Full25/25 passed.
[Final receipt](g031-g033-result.json) records cached build,dual32 publication
hashes,71 media identities and the complete final gate results.

## Source scope

G001-G033 covers896 frozen entries. The
[closure inventory](s16-closure-inventory.json) verifies every original path:
511 retained-path entries,72 relocated entries,313 retired entries. Five
duplicate mappings converge on original XP paths, leaving578 unique raw XP
files. One separately admitted cleanup.inc dependency is also raw XP.
The actual directory set contains exactly579 files,with no extra or missing
paths. All retained files match both SHA256 and Git blob identity at fixed commit
a2f6d7c93aa4f11efc51147566d5961c59a8ef89. No guest adaptations remain in
this cohort. Every old path no longer serving a retained target is absent.

The per-directory G001-G033 receipts distinguish before/old/XP identities,
relocations and obsolete generated products. Missing-path review retained
original language messages, source tools and mouse source at their XP owners;
it did not merely delete everything absent at the same pathname.
No original guest was rebuilt or patched. Original build metadata is retained
as source, not treated as an instruction to rebuild historical guest images.

## Runtime and delivery

The package now uses the original XP inputs from winnt.zip. Directory receipts
record original source and deployed media separately: SP1 source binary where
appropriate and approved SP3 originals for runtime dependencies. No original
binary is altered to accommodate the host. P10 corrected the previously stale
COMMAND/core archive attribution; its failure history is retained.

G003-G017 receipts cover actual BACKUP,DEBUG,EDLIN,EXE2BIN,FASTOPEN,MEM,
KB16,NLSFUNC,QBASIC,SHARE and ANSI boundaries where runtime media changed.
GRAPHICS,LOADFIX,SETVER and the device data retain verified originals.
Unchanged historical source tools are verified by raw identity and consumers,
not unnecessary runtime rewrites. Tests distinguish authored probes from media.
The final closure delivery uses runtime16 and the existing Full set. Win95's
approved normal-exit boundary remains; desktop success does not prove that exit.

## Host mirror accounting

S15 end:1340files/801byte-identical/812nonerror-identical/528different/
8191points/45674lines. S16 end:1340/801/812/528/8192/45674.
Delta:0/0/0/0/+1/0. P16 alone changes none of these counts.
Git-tree comparison with S15's81f12713b25010b6d5f57b26a0e0eea96ea93e02
finds only nt_event.c among non-guest mirror source changes, plus a component
README. Its hash matches P10's20a7cc40807da0157d84717ac35be572ed0b5fe719e04d9f2f668e769e0dfdb8.
That delivered host TSR fix completes ExitVDM before Console cancellation;
both positive normal exit and explicit frontend-loss1067 were validated.

## Continuation

Overall95/159 directory batches are complete. Admit S17 G034-G048 under
the standing continuous-execution authority.
The [working plan](../../operations/m0-t485-h-repair-plan.md) retains S17
G034-G048 (15 directories,186 frozen entries), S18 G049-G075, S19 G076-G097
and S20 package/capability closure. No later scope is dropped. T485 remains
active; S17 cannot be claimed complete by these source preparations.
