# P144-P149 CPU40 dual-engine build

Independent WHP research branch, baseline 9104535057. All changes are under
research/whp. No main branch build, release package or NXVM source changed.

## Reproduce

From an empty research build layout on x64 Windows with WHP, MSVC and the
existing DOS fixtures, run from the checkout root.

```bat
research\whp\rebuild.cmd
research\whp\rebuild.cmd probes
cd build\p124
python qualify.py dos dosvga ccpu input corrupt ccpudos ccpuinput
python bench_dual.py
```

The build invokes audit_dual.py and the 34-group plane test. From an x64
developer prompt the projection audit can also be run from the checkout root.
A fresh graph exposed an obsolete worker.lib dependency for the debug DLL.
The worker step now stages Ninja's ntvdm.lib for the companion link. The
clean graph was retained, then worker, companions and probes completed.

## Execution contract

CPU40 keeps its register storage, nested simulate frames, setjmp recovery,
event queue, BOP handling, interrupt state and interpreter. The selected
execution path changes only at the worker boundary. engine.inc declares the
shared lifecycle and batch entry points. run.inc dispatches normal execution
to ccpu(FALSE) or the existing WHP loop. Only the WHP VGA fast path enters
the interpreter with a finite budget. Native interpreter execution retains
the zero-budget path. Both WHP DLLs are delay imports verified with dumpbin.
No test was run on a machine missing WHP. The WHP timer thread is stopped
and joined before thread, emulator and timer resources are released.
VP cancellation and teardown are serialized.

Ninja now compiles and links the dual worker once, including search, CPU
and video. The optional P139/P141 probes can still build separate diagnostic
objects. Only their engine header staging changed. NXVM was not exercised.
The existing x64 trial remains constrained to low addresses and the original
launcher experiment. This is not the production build or a general x64 port.

## Projection ledger

Tracked C1, C2, guest and template deltas are zero. Raw line comparisons
use the P143 SequenceMatcher method. These are build projections, separate
from the XP repository ledger. Values are hunks / removed / added.

| Group | P143 | P149 |
| --- | --- | --- |
| Nine host files | 47 / 45 / 61 | 37 / 36 / 40 |
| Additional ABI files | 10 / 17 / 21 | 10 / 17 / 21 |
| Generated S units | 7847 / 8127 / 8127 | 125 / 91 / 125 |

The additional ABI group covers dosdef.h, evid_c.h, ev_glue.c and vglob.c.
The original timer now uses two inline x64 arithmetic functions in the
projected ntrtl.h. DPMI uses the original atomics and VDM_TIB assertions
live in the projected ABI header. The remaining nine-file differences
cover CPU entry and batching, four-byte DOS search cookies and host pointer
arithmetic, lengths, dialog pointers and memory fills. Projected compat
headers, generated definitions and the Ninja graph are outside those counts.

MSVC and clang-cl rejected 32-bit static initializers for 64-bit function
addresses. Each generated S unit now keeps its host-width initializers,
selects IUH once in the inline register code and retains 91 host-width
external declarations in total. There are no per-dereference rewrites.
The VGAGLOBALSETTINGS pointer layout still requires __ptr32.

## Measurements

| Stage | WHP DOS | WHP VGA | CCPU40 VGA | WHP interactive |
| --- | ---: | ---: | ---: | ---: |
| P136 | 7.149 | 1.392 | 1.367 | 6.693 |
| P146 | 7.295 | 1.397 | 1.272 | 6.525 |
| P147 | 3.323 | 1.218 | 1.154 | 6.017 |
| P148 | 3.369 | 1.184 | 1.157 | 6.043 |
| P149 | 3.311 | 1.207 | 1.159 | 6.271 |

[Final qualification](qualification.tsv) includes DOS commands, BAT, COM,
MZ and DPMI16 on both engines. Both input cases returned 39 and saved
the exact whptest line with CRLF in EDIT before exit 0. First CCPU input
trial failed after reaching EDIT because the test required a WHP VP log.
The CCPU test checks its own engine marker now. WHP retains its VP check.
Different readiness checks make the interactive times unsuitable for
direct engine ranking. Single suite timings include startup and machine load.

[Five alternating VGA rounds](dual.tsv) returned 42 throughout. Medians
were 1.2815 s WHP and 1.1768 s CCPU40. WHP took 8.9% longer on this test.
Prior P141 medians were 1.4384 and 1.4025 s on a different run. No causal
speedup is inferred. Worker size rose from 2,183,680 to 2,187,264 bytes.
Engine source (run.inc, mm.inc, engine.inc) grew from 583 to 647 lines.
VDMBOOT, Windows and full production gates remain separate follow-up work.
