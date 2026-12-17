# M0 T500 S15 worker VM ownership

The owner reopened T500 from [S14](m0-t500-s14-closure.md) to remove
parallel payload ownership and simplify dedicated support. Three parallel
reviews covered frontend lifetime, commands and VM I/O. Main integrated
the changes and checked their conclusions against production callers.
[Measurements and file identities](../etc/evidence/t500-s15-results.json)
use eef5f881a as the parent.

## P1–P4 ownership and completion

A running enhanced Windows task can have many DOS VMs. Each can run a
native console command and pass its console to descendants. The worker
has one active task context for this registration path. Its existing
frontend registry can hold all these VMs directly. A second simultaneous
task namespace in that worker had only a synthetic consumer. The registry
does not create a guest VM or track every DOS program.

Removed the payload identifier from registration, RPC and NTSRV. Protocol
68 requires paired host images. The authenticated connection scopes VM
numbers, and the process-lifetime incarnation distinguishes delayed work
from a reused number. Frontend instance and generation still identify the
actual channel. Test VM zero separately from the wake service's nonzero
VMM handles. No task wrapper or current-task lookup API was added.

Registration and retirement mark the entry busy before dropping the lock
for broker calls and joins. Close invalidates all entries and reselects
after each wait. A blocked retirement allows other VMs to make progress.
The executor owns retirement after child wait or cancellation, including
partial registration with a returned identity. It joins callbacks before
freeing providers. A failed join remains fatal. Cancellation no longer
retires twice or interprets a missing entry as success.

## P5–P9 scope

- ICA covers lookup and posting within the existing transaction. Only
  callers that read the serial request it. B2 operation 2 still reads it.
  Entry points called independently retain their own synchronization.
- The 72-byte frame, 64-byte directory and 20-byte descriptor use the CPU copy
  operation. They fit one existing copy chunk, with the same SAS lease
  and release path. Keep address translation for guest instructions
  and the bounded variable-size screen lease.
- Peek and consume one key under ICA across conversion. Failed conversion
  leaves the record queued. Keep atomic batch return and queue capacity.
- Drop the worker executor accessor, redundant close and forwarding
  functions. The continuation witness uses worker exit rundown. Only
  the snapshot entry exposes command capture.
- Keep display snapshots. Reusing mutable display storage across the
  guest write would require extending its lifetime or holding ICA longer.

## P10 review

| Area | Finding |
| --- | --- |
| Architecture | One worker registry, no parallel task namespace. Guest B2 and XP unchanged. |
| Complexity | Changed production C and headers have 1,936 → 1,876 branch tokens after removing comments and strings. This is a proxy for branching, not a function-level complexity score. |
| Defensive code | Removed repeated retire, optional sequence plumbing and nested locks. Kept remote identity, lifetime, memory and cancellation checks. |
| File organization | Removed vm_host.c and vm_host.h and the archive input. vm_frontend.c owns the registry and its entries. |
| Size | Production tree +156/−420 including its README. Changed C and headers 6,538 → 6,275 lines. Tests +221/−157. |
| Performance | 20 frontend process runs passed in 61–123 ms each, mean 72.4 ms including startup under concurrent verification. No application speedup claim. |

## P11 Large verification

The first x86 build exposed a Windows-only BOOL in a portable declaration.
The internal flag now uses int. Cached Ninja x64 and x86 builds passed.
The six focused CTests passed. The frontend fixture passed, as did the
294-check RPC fixture with zero handle delta outside the sandbox after
an invalid-handle exit inside it. A preliminary timing wrapper expected
exactly 234 checks and rejected a successful 231-check run. Synchronous
pipe completion skips three pending-I/O assertions. The repeat used the
fixture's pass marker and exit status.

All 13 images and both manifests were checked against the staged package
235BCB10-8582-47D6-996D-124CAC58D83B at assets/release and O:/WINNT
(host images under system32). Five installed PATCH/MLTITASK.386 hashes
matched the release in W30, W31, W95C, W98C and WMEC. No installation
needed an update. No XP source, guest image or addon changed.

The first Full completed 23 gates and recorded two failures. The monitor
test executable dated December 15 still used the earlier protocol. Its
TaskSnapshot call returned 1722. Rebuilding monitor-rpc-test.exe through
the x64 monitor Ninja graph restored the RPC checks, including rejection
of obsolete protocol. The Win95 FAT probe wrote its private boot marker
but the desktop observer timed out. Environment checks were ready before
and after. The first Node runner remained after emitting its exception
and writing timings. It was stopped after checking its command, parent,
completion and absence of children.

The target-list run completed the other 15 gates against the identical
host package. It also repeated the audited unit checkpoint by default.
Each checkpoint passed 1,077 runs over spc486 and spc386, with 216
outside this selection. Count the unit gate once. The Win95 FAT observer
recorded a real exit with the gate's accepted code 1. The first timeout
remains unexplained. Combined coverage is 38/38 in 1,116.387 and
573.752 seconds. Neither attempt alone qualifies as a complete pass.

## Private guest checks and the updated installations

Windows 3.0 enhanced mode with MLTITASK selected on a private copy
passed window input, fullscreen, window input and fullscreen again in the
same window. Windows 3.1 passed two concurrent VM checks with 320 callbacks,
API negatives and real 54:08 and 54:0A calls using a separately linked
diagnostic host. Retail 3.1 saved aaa and bbb through EDIT.EXE and EDIT.COM
with six guest mouse receipts.

S14 and S15 both timed out in the 90-second Win95 editor comparison.
Other early S15 trials exited with empty files despite correct mouse
coordinates. A 180-second diagnostic also timed out. Another instrumented
run showed the editors and saved both files, but verification detected
an external change to the source W9XCORE.386. Exclude that run. Replaying
the frozen old source also produced empty files.

The concurrent [driver revision](../../src/addon/win9x-drv/w9xcore/sys/README.md)
2f8968b80 changed W9XCORE, the Win95 setup scripts and their profile
test. It did not change the host, MLTITASK, RPC, CPU or XP inputs.
The owner requested verification with the latest copies. Preserved short
names in new copies of W95C, W98C and WMEC. Checked the two core images,
MLTITASK and WIN.CMD against each installation and the published files
or source script. Repeated the five affected gates on the same host
package. Both core checks, FAT, Win95 desktop audio and guest LFN passed.
The FAT observer now reported exit 0. The three updated API probes passed
and removed their runtime stages. These checks cover installed profiles.
They do not certify a fresh Setup or a reboot cycle.

The latest 95 installation first timed out. A second run showed exception
0E in VMM(01) + 00002974 at 0028:C0003974 while prompt B was starting
EDIT.COM. The native EDIT.EXE was still alive. Surface samples 12, 18 and
25 shared SHA-256 D555208428738A481EFD396D1D6C93897DCE2A0FE7C035920364541D514A959D.
A separate private desktop observer sampled NTCON every three seconds.
S14 on the same updated installation reproduced the empty-file symptom.
A paired S15 run with the unmodified 90-second test saved aaa and bbb,
matched all six mouse targets and exited with code 0. The S14 replay
using the earlier fault's exact short path also passed.
The S15 replay on that path timed out with the DOS editor still open
and no matching blue screen. Of four updated S15 Win95 editor attempts,
one passed, one showed the fault and two other runs timed out. The two
S14 attempts gave one empty-file result and one pass. This establishes
successful multi-VM operation but leaves the intermittent failures open.
The blue screen cannot be attributed to either revision from this evidence.
The editor test does not certify normal Windows shutdown.

S15 closes the ownership change with cumulative Full coverage and this
explicit stability limitation. The [S12 exceptions](../etc/evidence/t500-reopened.md)
remain unapproved. No new addon-specific host interface was added.
