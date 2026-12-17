# T499 S11 P5 — unilateral XP review

Which NT-only changes can be withdrawn without losing a guest behavior?
Start with [P4](t499-s11-p4-imports.md), NTVDM64 9a4d4f8e1, XP SP1
a2f6d7c93 and read-only SoftPC 18306b5d. The [receipts](t499-s11-p5-results.json)
retain the baseline coordinates and the timing samples. No peer source
enters product builds or tests.

## Scope and accounting

The comparison uses 471 shared originals and selected common branches.
Compare zero-context edits against XP, group overlapping original ranges
and separate matching replacements from disagreements. An insertion uses
the preceding XP line. A unilateral group describes a location. It can
have a functional counterpart elsewhere. Unpaired files are out of scope.
IDs below stay fixed at the starting projection in path and XP order.

| Measure | Before | After |
| --- | ---: | ---: |
| NT-only groups | 86 | 85 |
| SoftPC-only groups | 282 | 282 |
| Matching groups | 281 | 281 |
| Different overlapping groups | 23 | 23 |
| nt_sbdsp.c inventory | 39 (+277/-148) | 39 (+274/-147) |
| Non-guest XP inventory | 3102 / 33185 | 3102 / 33181 |

One production file, two lines removed. X08256 and X08258 remain.
The inventory now matches a closing brace and blank at XP 1427–1428
instead of the blank at 1399. That extra matching line saves an addition
and a deletion. Four fewer lexical lines include this effect. No registered
point retired. No changes to exclusions or diagnostic directives. The
existing line 1469 reset still precedes the original closing brace.
Both inventories contain 1384 non-guest files, 858 byte-identical,
1056 identical after exclusion and 328 differing. No baseline or
population change. For the two affected effective groups, exclude the
unchanged diagnostic directive in X08258 as in the P192 scope. The
pair falls from +16/-71 to +13/-70, still two points in one file.
No template change, omitted function or special alignment exemption.
Net since the pre-T baseline is +25 points and +180 lines.

## Withdrawal

N071 stored a second increment in DmaDataToDsp. XP stores it in
DspProcessBlock, which operates the WaveOut queue. SoftPC uses its own
active block processor there. The NT worker map lacks that function.
The only active readers of the copy request extra Sleep(0) calls above
80h and C0h while holding the DSP lock. The live increment still advances
address and count, reduces near the end and respects the position cap.
The unconditional yield remains. No legacy XP body or PCM submission
logic changed. This narrows the [P156 conclusion](t495-s17-p156.md).

The maintained fixture's 2048-byte case initially steps by 128, missing
both strict thresholds. In an isolated copy use 4096 bytes, zero previous
queries, step 256 and a controller count of 1FFFh. Compile the DSP object
before and after with the worker fixture flags, Ninja and ccache. Link
the same test and support objects for each pair. Keep the two initial
address checks. Poll 100000 more times in each direction, check the
wrapped address at 4095 minus eight, the pending completion and unchanged
interrupt count, then invoke completion and require one interrupt and
the final DMA address. All runs passed. Six alternating pairs per CPU,
two directions per executable. Median elapsed milliseconds across twelve
direction samples fell from 169.67 to 58.53 on SPC386 and 171.39 to
54.35 on SPC486. This isolates polling overhead under controlled PCM
progress. It does not measure playback quality, whole-game speed or
fairness under CPU contention.

## Protected reads

N027 and N028 retain X01091 and X01094. [P142](t495-s17-p142.md)
supersedes the earlier open question in P141. The packaged INSIGNIA and
MLTITASK do not register selectors. The former uses extension command
6 during initialization and legacy calls 3, 9, 0Bh and 17h. The latter
uses the extension signature. The legacy interface remains callable.
The current vm_device_bop in mvdm_vm_binding.c forwards EAX 1 through
mvdm_dpmi_binding.c to virtual_device_trap. Nonzero BX/CX set up the LDT.
The monitor test executes guest Device_Init, then a real ROM load after
a page fault. The XP narrowing mutations in P142 independently returned
78h instead of 5678h and 12345678h. SoftPC lacks the same registration
path. No claim that a stock Windows installation calls it.

## Other dispositions

Keep these groups at current scope. This is a consumer review with
existing controls, not independent negative testing of every line.

| Baseline IDs | Responsibility and reason direct XP restoration fails |
| --- | --- |
| 001, 003, 017, 025 | DPMI binding reads descriptors and transfers debug registers and pending resume state. The peer uses its own CPU facade. |
| 002, 005–006, 008–009, 011–013, 018–022 | Atomic consume/raise, restored reset and NT wake/cancel. Timer, keyboard, DSP and PIC share one word. Uncoordinated writes lose unrelated events. |
| 004, 010 | Service SIGIO both during HLT and normal execution. NT stubs dispatch the DSP service. |
| 007, 023–024 | Instruction completion and exception unwinding release the NT simulation frame. |
| 014–016, 030–031 | Refuse an absent vector and honor the DOSX hook before CPU delivery, including x87. |
| 026 | High physical addresses consult the NT mapping provider. |
| 029 | X01101. XMS uses range validation, DEM uses bounded copies, DPMI and redirector acquire and release memory, command bindings use per-VM locations. S4 measured the 16 MiB DOS read at 440 to 110 ms. This does not establish minimality of all 202 lines. |
| 032–033 | Install private CVIDC vectors, FLAGS and SAS for NT. The peer binds a smaller video facade. |
| 034–035, 051 | mouse_io needs saved cursor type and address across mode changes. |
| 036–037 | Reserve the whole 32 KiB ROM and match the long host_time definition. [P143](t495-s17-p143.md) records failures. |
| 038–045 | Preserve producer history through keyboard replies, delayed events and prefixes for NT console input. |
| 046–047 | Master Poll clears before acknowledgement. P4 showed IRQ4 lost on reversal. Peer order merits separate testing. |
| 048–050 | Controller reset delivers cancellations to EOI subscribers. The NT public interrupt export also requires the correct calling convention. |
| 052–053 | CPU40 already advances BOP IP and excludes CPU30. Reverting breaks guest return or selects unsupported code. |
| 054, 069, 079–080 | DSP and MPU reset must discard partial MIDI state. See P4. |
| 055–065, 067–068 | NT buffer selection and publication, block/refresh, fonts and palette. nt_graph invokes route synchronization. The standalone worker binds all three provider methods consumed by console_text and console_legacy. The peer owns different output surfaces. |
| 066 | The NT registration has a fixed backing extent. Keep the 80-column bound. |
| 070, 072 | Active PCM declarations and signed DMA movement. The peer performs the arithmetic at another location. |
| 073 | Unconditional FM activation blocks software refresh when unavailable. See [P149](t495-s17-p149.md). |
| 074–078, 081 | Preserve explicit mute on reopen and track successful WinMM writes without clobbering an external volume change. See [P1](t499-s11-mixer.md) and [P2](t499-s11-p2-midi.md). |
| 082 | Align and wrap real-time MIDI output in the NT short-message ring. |
| 083–086 | Apply master gain and prevent zero underflow. Removed locals belong to the same operation. |

One production file since P4 Full. Small delivery only. No new integration
run, guest change or SoftPC edit. Keep T499 and S11 open.
