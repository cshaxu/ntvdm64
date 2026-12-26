# P133 - Windows 9x on the x64 dual-engine worker

The [matrix](matrix.tsv) covers three existing installations, five cases each.
All fifteen qualified with the same WHP worker, with no CCPU run or fallback.
Worker SHA-256 was
`f4a15d54801acb0779f7d5034cc6c8870e1f524d68a2e9d426041205807b7fbc`.
The first seven entries in the [attempt log](attempts.jsonl) are diagnostics.
The final fifteen have distinct names and ran once each. baseME
stopped during preparation because the Watcom linker was missing from
the local build cache. It had no worker activation. Raw logs and private
installation copies are excluded. The [observations](observed.json) include
the trace digests, CPU events and guest-side checks.

## Why W9XTIMER did not prevent the divide

The three SYSTEM.INI files register W9XTIMER.386. Its clock hook is
[VTD service 0005:0007](../../../../src/addon/win9x-drv/w9xtimer/386/w9xtimer.asm#L57).
The [P126 measurements](../p126/README.md) distinguish the calibration route
through VMM 0001:003F and VTD 0005:0001. The 0005:0007 counters stayed at
2003 on 98 and 1183 on Me across the observations. The driver is unchanged.

In the [old 98 mouse case](../p127/failures/qu98.json) the failure preceded
any mouse data. On the original worker, base98 reproduced that same divide
at 0028:C0375DC3 during a different workload. The calibration measured a
counted delay of 0x100000 iterations. The clock difference times 1000 became
the divisor. EDX and ECX were both zero. Three nominal 11 ms host waits
sampled the same remaining count, 0xD26B9, at C0375DA4. Host sleep did
not establish that the guest had serviced a timer interrupt.

The [VP loop](../p124/run.inc) now recognizes an immediate count followed
by an optional NOP and a long self-LOOP in the short block following a
timer-only PIC mask in a 32-bit privileged protected-mode context. It borrows
an unused virtual execution breakpoint for that instruction. It restores the
saved debug state on the matching exit and lets the normal interrupt path
acknowledge a pending hardware interrupt before continuing. Earlier builds
discarded the observation on a temporary PIC write inside an interrupt
handler. See clockME in the [diagnostic records](diagnosis.json).
The worker neither changes the guest code or clock nor intercepts the
divide to replace its result. Neither a guest name nor a fixed guest
address selects the path. The ten 98/Me runs all recorded vector 0x50
at loop entry with the original ECX, with no divide exception.

This is a scoped CPU40 experiment. It depends on the instruction pattern
and an available debug slot. The elapsed-time condition is checked between
event waits, so 125 ms is not a hard deadline. Concurrent guest debugger
use and other delay idioms are outside this matrix.

## Separate shutdown observations

* **Me mouse.** The earlier three USER receipts, the failing diagME run
  and the current quME run have identical mouse bytes. In diagME a modal
  guest error blocked shutdown after release. FAULTLOG.TXT grew by 583
  bytes. KERNEL32 at BFF71367 read [EDX+0xC] with EDX zero after a module
  table lookup for index 0x1F. The recorded return addresses were BFF7A3C4
  and BFF6EBA1. In another run the input sequence took over six seconds and
  shutdown succeeded. The mouse fixture now yields for five guest seconds
  after the actual release, as in the audio fixture, then checks the same
  Progman window and sends WM_NULL before calling ExitWindows. This verifies
  a responsive running desktop. Immediate shutdown during startup remains
  unqualified. The process responsible for the empty entry is unproven.
* **98 timed API.** The [old failure](../p127/failures/qa98.json) included
  correct LFN bytes, zero API errors, no divide and no launcher return.
  The old trace does not identify the reason for the absent return.
  The separate base98 divide occurred before any receipt. Two diagnostic
  runs also exited successfully without the new shell handshake. The timed
  fixture now closes its data receipt before waiting for a registered
  Internat Indicator and sending WM_NULL, using the same offline Run-key
  check as the mouse fixture. In qa98 the window already existed when the
  receipt was written. In qaME the receipt preceded the Indicator window,
  demonstrating why completion of the file API cannot signal desktop
  readiness. This evidence does not establish a unique cause for
  the old timeout.
* Both probes compare the complete private FAULTLOG.TXT before and after
  the run, preserving any new fault locally even on timeout. The six checks
  observed no changes. Normal guest return remains mandatory. No observer
  timeout was extended and no dialog was dismissed.

## Reproduction

Use a dedicated short Windows checkout named whp and the prerequisites in
[the WHP overview](../../README.md), including the existing installed
O:\W95C, O:\W98C and O:\WMEC profiles and the O:\WINNT base files.
Use the repository's guest build tools including NASM and Watcom wlink.
With an empty build directory, from the checkout root run

```cmd
research\whp\rebuild.cmd
tools\build-fixtures.cmd x64 observation-tools
python research\whp\windows\p133\run.py
```

The runner stages one worker and the x64 VDDs. It reuses the P127/P132
observers serially on private copies. Leave O:\tmp\WHP4C4 and the
guest/package slots free. Run with --verify for retained raw outputs.
The recorded run used three sequential batches with the same stage and
the same acceptance checks. The consolidated command is for future runs.

Startup audio is capture-only. The other twelve cases require normal
return. Private C/D checks require reads and writes on both drives plus
the 95 reset count or direct APM shutdown on 98/Me. Combined runs include
two fullscreen round trips, keyboard input, two WAV/MIDI cycles, driver
receipts and 65,566 mapped bytes. Only the private 98/Me combined copies
select Roland MPU-401. This does not qualify the default Yamaha mapping,
fresh Setup, arbitrary timing conditions or production deployment.
