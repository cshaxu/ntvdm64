# P136-P143 pristine NXVM executor trial

Base 31e165bd08, comparison tree 30a2351d7e. Keep the dual CCPU40 and WHP
worker. The imported executor links but cannot take over DOS through the
public interface tested here. Windows qualification on NXVM is blocked.

## Reproduction

From this checkout on x64 Windows with WHP enabled, run in order.

```bat
research\whp\rebuild.cmd
research\whp\rebuild.cmd probes
pushd build\p124
python qualify.py dos dosvga ccpu input
set PROBE_ENGINE=ccpu40
python verify.py --default
set PROBE_ENGINE=
popd
research\whp\nxvm\verify.cmd observe
research\whp\nxvm\verify.cmd compare
```

P136 rebuilt both engines. The [qualification](evidence/qualification.tsv)
covers the existing WHP DOS, DPMI16, VGA and EDIT input paths and CCPU40 VGA.
Separate CCPU40 DOS checks also passed. The reference executable was
2,183,680 bytes. The observer executable was 2,250,240 bytes.

## Import and execution boundary

P137-P138 use 86 unchanged blobs from NXVM
785daa10bed02e20de71759c1004c6889b7933c5. C/H lines are 7,773 in
src/x86-core-base, 4,502 in src/x86-core-whp and 4,735 in test/x86-core-whp.
The build uses the checkout's src/lib. Five upstream MSVC cases and two
local tests passed. MinGW-only tests were not run. See [receipts](evidence/receipts.txt).

P139-P140 compare the first BOP observed in eight real DOS launches with
a separate NXVM VP started before the original worker VP. The replay copies
low memory excluding VGA and starts at 0070:0000 with reset state. It does
not restore all CPU state or write back to SoftPC. The uninstrumented copy
returned LIB_STATUS_UNSUPPORTED (3) eight times. In a second disposable
copy a diagnostic INT 6 handler captured 0070:0472 eight times. At precisely
that address the existing worker handled C4 C4 50 (BOP_DOS). Standalone
NOP completed, while UD2 and the same BOP both reached guest INT 6.
Reason 99 is an untouched observer sentinel on failure. An earlier attempt
after starting the original VP returned status 5 even for NOP. Concurrent
VP operation remains unqualified.

The reset and capture contract in src/x86-core-base/executor_interface.h
does not provide full register round trips. The exception path in
src/x86-core-whp/executor.c and management.c handles SMM without a general
host BOP callback. The machine memory map also needs a way to share SAS
storage. Before replacing the current adapter, require a public host exit
with resume, register import/export and a shared mapping lifetime. Check
BOP completion, IRQ delivery and DPMI on that path before P142 Windows
3.x, 95, 98 and Me or VDMBOOT. None of those boots is claimed for NXVM.

## P141 and P143 measurements

[Five rotating runs](evidence/samples.tsv) of VGATEST.COM include service and
worker startup. Median seconds were 1.4025 for CCPU40, 1.4384 for existing
WHP with batching and 5.3608 for WHP with ccpu(97) batching removed.
Keep batching. The standalone NXVM MMIO experiment took 44.396 ms for
64,002 calls (128,000 bytes written and 64,000 read). It has no comparable
DOS startup or display workload.

No new production adapter or tracked mirror changes. Harness and build
files add 317 lines plus four net lines in the P124 verifier. Generated
observer instrumentation is test-only. The existing WHP run.inc and mm.inc
remain 503 and 80 lines. Comparing tracked mirror sources to the existing
x64 build copies with SequenceMatcher on lines, autojunk disabled, gives
47 raw hunks (+61/-45) over seven p34 files and p124 cpu.c and demsrch.c.
Separately the pre-existing p57 IHPE to IUH projection across 34 generated
video files gives 7,847 hunks (+8,127/-8,127). These build-only differences
predate this trial and are separate from the repository mirror ledger.
