# T490 S20 P2 — owner-directed final closure

## Decision and inputs

The owner explicitly closes S20 and T490 and requests no repair to original
logic or surrounding configuration for this case. This is disposition of the
remaining limitation, not a claim that every re-entry command succeeds.
The unchanged product is S19 package72AE6E7F-EE5C-409A-A2CD-5CF842ADDDC5.
Tests used O:/drived/windows/PATCH/WIN.CMD and its C/D mappings.
Original guest binaries were neither edited nor rebuilt.

## Results

| DOSONLY | NTVDM64.386 | Shutdown to interactive DOS | Bare WIN |
| --- | --- | --- | --- |
| 1 | on | Passed | Fresh Windows desktop |
| 1 | off | Passed | Fresh Windows desktop |
| 0 | on | Passed | Exit255; accepted unchanged |
| 0 | off | Passed | Exit255; accepted unchanged |

The owner manually passed EXIT returning to Windows in DOSONLY=0/driver-on.
A subsequent isolated check also observed a fresh desktop and Welcome with the
same worker alive. EXIT was not separately repeated in the other three rows.
[Original matrix](actual-install-review.md) and its
[receipt](actual-install-result.json) retain all startup/control limitations.

The idle prompt is guest COMMAND, not a persistent host CMD child. Original
 tcode.asm handles EXIT through check_command and d16_exit/reent_exit.
DOSONLY=0 ordinary commands take SVC_CMDEXEC with cmd /c routing; DOSONLY=1
uses direct DOS execution. EXIT and WIN therefore exercise different paths.

Three DOSONLY=0/driver-on diagnostic runs found TerminateVDM reached through
the environment-error dialog, after cmdGetNextCmd observed
cmdCreateVDMEnvironment returning FALSE. Replaying a saved SET deletion reached
cmdSetEnvironmentVariable's missing-variable FALSE return. An extracted-function
probe returned delete-present=1, delete-again=0 and delete-absent=0 while
preserving KEEP=1.

Fixed XP SP1 object a2f6d7c93aa4f11efc51147566d5961c59a8ef89,
Source/XPSP1/NT/base/mvdm/dos/command/cmdenv.c, has the same deletion contract
and fatal caller handling. This establishes original source behavior, not a
reproduction on original XP. Its interaction with project environment
preparation is accepted without modification.

WIN.CMD is not being rerun by WIN.COM: environment preparation replays saved
AUTOEXEC SET entries. The exact failing variable was not captured, nor was
final executable resolution proved before preparation failed. Do not claim
that WIN.COM began execution or name an unproved variable. The driver-off
matrix failure was not independently traced through every internal site.

## Evidence and cleanup

Raw evidence remains under build/t490-s20:
- actual-install: original four-row matrix.
- reentry-investigation/exit-desktop.before.ppm: successful EXIT desktop.
- win-failure/exit-trace.log: termination and environment-error call chain.
- win-env/trace.log and disasm.txt: environment-creation failure branch.
- win-env-final/trace.log and env-contract.log: setter failure and extracted
  function checks. findings.txt preserves the investigation's original limits.

The n169, n239 and n25E cleanup receipts report scopeStopped and stageRemoved.
The earlier EXIT runtime was also cleaned. No user process or shared install
is terminated or altered for this closure.

## Verification and delivery

Documentation-only batch; no rebuild or publication required. Reuse final S19
Full35/35 (21 initial and14 targeted continuation passes) on the unchanged
package. This is not a new Full run; prior failures remain recorded.

Non-guest mirrors remain1417 files:878 raw-byte identical,1181 identical after
evidenced #error exclusions,236 different,1752 points/32666 changed lines.
All batch deltas are0. Guest remains1746/1746 byte-exact; archive73 members.
Documentation governance, relative links and whitespace checks gate this commit.
No further repair is queued for this scope and no next task is admitted.
