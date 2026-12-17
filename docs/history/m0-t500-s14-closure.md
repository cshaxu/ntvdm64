# T500 S14 MLTITASK B2 delivery

The owner reopened T500 after [S13](m0-t500-s13-closure.md) to investigate a
flat VxD and VDD pair. [P1–P3](../etc/evidence/t500-s14.md) tested BOP 58,
IRQ lifetime, direct COMMAND callers and worker ownership. The owner
selected B2, retained a single VxD, excluded Fast BOP and polling, and
requested three parallel investigations followed by main integration and
joint review. The [seven S12 items](../etc/evidence/t500-reopened.md)
remain unapproved and outside this delivery.

## P4–P9 implementation

- The worker binds BIOS[B2]. The VxD encodes C4 C5 B2 op, preserving
  the [14 operation meanings](../etc/evidence/t500-s13.md) and guest
  7F80 API. B1 belongs to XP virtual_device_trap again. No EAX magic,
  ECX selector, second transport or additional exported function.
- CCPU consumes the instruction. At protected ring zero outside V86 the
  adapter reads the trailing word at CS base plus EIP minus two before
  checking the prefix at minus four. Invalid encodings use 100h, outside
  the byte range including diagnostic operations. No extra IP advance.
- Restore XP MS_bop_4 and bind the two existing COMMAND table entries
  after initialization. 08 checks for a DOS child, 0A enters COMSPEC
  without that check. Both use one V86 entry and CCPU CALLF. Unhandled
  requests continue to cmdExec or cmdExecComspec32. Slot 09 is unchanged.
  The two adapters buy a concrete boundary at the existing service table,
  with no MLTITASK dependency in the XP dispatcher.
- Keep worker ownership of session, execution, frontend RPC and CPU
  access. A forwarding DLL would still require private host access.
  Remove the unused frontend accessor. Share the publication status
  decision and preserve retirement, completion and busy precedence.
- Keep ICA locking, VDD IRQ reservation, VPICD and physical EOI.
  The invalid line replaces a separate open flag. Ready gates delivery
  until registration. Asserted tracks the physical interrupt. Published
  and consumed distinguish late arrivals from acknowledged work. EOI
  and reset can reassert without consuming a publication.

## P10 joint review

Three reviewers revisited B2, COMMAND and IRQ independently. The main
review included mode rejection, alternative encodings, command fallback,
late publication and reset. The production pair retains specific B2,
COMMAND and IRQ support by owner decision.

| Review | Result |
| --- | --- |
| Architecture | One worker, one VxD, existing BIOS and service tables. No RPC client split. |
| Complexity | Decision token proxy 294 to 292 over the changed sources. This is a source count, not a measured McCabe score. |
| Defensive code | Remove duplicate signature routing and the open flag. Keep mode, format, ownership and exact serial checks. |
| File organization | 13 production sources and headers in place. No additional component. |
| Size | 4119 to 4136 lines, host +19 and VxD −2. Sixteen call sites save 144 instruction bytes. The aligned image remains 9344 bytes. |
| Performance | Timings in the [results](../etc/evidence/t500-s14-results.json) measure verification workloads. No throughput claim. |

The XP nt_bop.c raw groups move from 59 (+127/−116) to 58 (+124/−116).
Excluding proven error arms, 12 (+21/−10) become 11 (+18/−10).
X05126 shrinks and X05136 disappears. Both registers reflect the change.
The non-guest inventory after exclusions moves from 3097 to 3096 groups
and 33148 to 33145 changed lines. All 1746 guest files remain identical.

The line totals cover +73/−56 in .c, .h and .asm. The proxy counts
if, for, while, case, logical AND, logical OR and question marks after
stripping C comments and string literals. It does not measure assembly
branch complexity.

## P11 verification

The cached Ninja build, four focused CTest cases, CPU reset fixture
and both CPU suites passed. Full passed 38/38 without retries in
981.913 seconds with 1077 unit runs and 216 recorded outside selection.
Full used the identical 13-image package. Diagnostic experiments and
private desktop trials are separate from the Full count.

The mixed-version fixture used actual initialization encodings for
the old and new drivers on opposite bindings. Both left nonzero EAX
and ZF clear after TEST. The first 386 link used a stale library and
returned 14. Relinking after the 386 Full rebuild passed. No mixed
Windows boot or full second-CPU desktop matrix was run.

- Windows 3.1 diagnostic VMs passed 320 callbacks, negative API checks
  and both direct COMMAND paths in each VM. Retail 3.1 and 95 used
  verify-win95-editors with guest USER input and save witnesses. Both
  saved aaa and bbb with six mouse observations each. Win95 first
  saved two empty files. The unchanged repeat passed. Both Win95 exits
  were 1 so the exit value cannot explain the difference. The cause
  remains open. The editor assertions do not prove normal shutdown.
- The first 3.0 attempts used 3.1-only probes (NE 030Ah). Baseline and
  final pairs displayed the identical newer-Windows-required frame
  with the desktop probe. The primary Full gate disables multitasking.
  A separate copy of verify-guest-desktop-startup kept the driver
  selected and requested the existing ROUND30 fullscreen case (0300h).
- Private mapped 98 and Me copies used stageWin9x and the Win95 USER
  editor controller with C:\WINDOWS as destination. First probes timed
  out with the O drive missing the editors. The corrected copies
  included EDIT.COM, EDIT.EXE, QBASIC.EXE and their help files in
  the private O:\WINNT. Me saved both files and matched six mouse
  targets. The guest reached the safe power-off screen. The outer
  observer timed out at 300 seconds. This is a failed process-exit
  assertion even though the application data checks passed.
  The Win98 welcome dialog blocked the controller. The full welcome
  title from the installed executable matched the existing fixture
  option. The isolated retry saved both files, matched all six mouse
  targets and reached the safe power-off screen. Like Me, it failed
  the observer's process-exit assertion. Neither power-off frame is
  counted as a successful host exit.
- The independent Win95, 98 and Me API runs passed on ten staged
  components each. These tests verify paired startup and file operations.
  They do not require spontaneous host termination or exercise Setup.
  The official Full and paired tests above are separate from the
  experimental editor shutdown checks. No failed gate was waived.

## P12 delivery

The first private addon stage needed its seed manifest. The corrected
stage and final 26 addon hashes checked out. Only NTVDM.EXE changed
host input identity. All 13 images carry the new package stamp
E22F6FEE-0C7D-4F22-A59B-D45E3B0A03C0 in assets/release and
O:/WINNT/system32. The two manifests and 26 deployed hashes agree.

Replaced only PATCH/MLTITASK.386 in O:/W30, O:/W31 and the WINDOWS
directories of O:/W95C, O:/W98C and O:/WMEC after paired verification.
All five hashes match the published image. The 102 control file hashes
remained unchanged. No source installation was used as a scratch guest.
The two failed temporary stage retirements were cleaned by the verified
runtime tool after the users exited. T500 closes with S14. Retain the
S12 decisions and the trial limitations above for future review.
