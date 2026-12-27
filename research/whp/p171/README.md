# P160Ã¢â‚¬â€œP171 CPU40 fallback and performance evidence

Independent x64 research graph only. The production release and main branch
are outside this experiment. The measured build reused P159 launcher, DLLs
and probes. Build from a fresh research directory using P159 prerequisites,
then use these commands in the checkout root.

    research\whp\rebuild.cmd configure worker companions probes
    node tools/audit/verify-component-symmetry.mjs
    cd build\p124
    python qualify.py dos dosvga ccpu input corrupt ccpudos ccpuinput real protected ccpureal ccpuprotected
    python bench_dual.py

In an x64 MSVC shell at the checkout root, control.py links an isolated
96-instruction variant from the same graph. reference.py optionally relinks
the P149 model from commit 12031da8d9 with the current graph dependencies.
It needs that Git history. Neither variant replaces the active worker.

    python research\whp\p171\control.py
    copy build\p124\ntvdm.exe build\p171\large.exe
    cd build\p124
    python ..\..\research\whp\p171\measure.py compare control large 3 whp:vga

## P160Ã¢â‚¬â€œP164

The old outer timer included Python, product staging from WINNT and release,
worker replacement and teardown. It did not measure interpreter throughput.
bench_dual.py now records both invoke and total. The former includes RUN16,
service/worker initialization, the program, and exit. The measure.py rows
separate child preparation, invoke and total (seconds). Guest time is the
interval between two DOS-created files on the same volume, including DOS
file timestamp overhead. Zero in uninstrumented rows means unavailable.
The empty control measures marker overhead. No elapsed time was discarded.

before.tsv alternates the reconstructed P149 with the exact P159 worker.
P149 was relinked, not byte-identical to the historical binary. CCPU40
medians in milliseconds, four trials per image, rounded.

| Metric | P149 | P159 |
| --- | ---: | ---: |
| Short VGA total | 1380 | 1416 |
| Short VGA invoke | 1013 | 996 |
| Empty process total | 1307 | 1308 |
| Empty invoke | 939 | 938 |
| Integer marker interval | 472 | 476 |
| VGA marker interval | 270 | 248 |

One P149 sample had 4.356 s of preparation and 1.094 s of invocation.
The original 26.4% difference is not reproduced and its historical cause
cannot be assigned from aggregate timestamps. Both source projections
already checked single_step at DO_INST. Link maps and dumpbin show different
LTCG layouts (ccpu at 14007280 and 14151D30 respectively). No evidence of
a 26.4% interpreter penalty. Do not charge all timing noise to compilation.

## P165Ã¢â‚¬â€œP169

* The hardware engine uses the XP decoder for port and memory exits and
  #UD, including C4 BOP. No WinHvEmulation import, private BOP decoder,
  software port-width adapter or manual LODSD/STOSB register update remains.
  The A object depends on SDK headers only. The audit checks delay imports.
* The original zero argument still selects ordinary CCPU40. A negative
  budget enters exactly one instruction. Further iterations are allowed
  only for the bounded VGA subset at the already translated fetch pointer.
  The helper never advances guest registers. No independent opcode execution.
* The budget is checked at DO_INST, not within a repeated string operation.
  Hardware exits interrupt the batch via the existing SoftPC event map.
  The original P126 and P133 findings still apply to Windows calibration.
  VTD service 7 does not cover the observed service 1. Keep clock.c pending
  real 9x coverage. No changes to the guest drivers.
* P166, P167 and P168 TSVs record incremental smoke results. planes.tsv
  checks both P159 and P168. The historical mock tested a removed planar
  shortcut. Its code and old contract remain at dd844aa27b. The new unit
  tests cover instruction budgets, interrupt, event, debug and page stops.
  planes.asm checks 17 lengths x two address sizes per run with real DOS
  and DPMI16, VGA bytes, adjacent sentinels, AX, CX, SI and DI. This does
  not assert every old synthetic invalid-segment or translation case.
* after.tsv uses p171 for the intermediate 96-budget P169 build. budget.tsv
  compares that build with large, the final 1024 candidate, including a
  change from EFLAGS reconstruction to reading TF/RF. The separate control
  comparison isolates just the count. Final binary identity is recorded
  in qualification.tsv and dual.tsv.

## P170â€“P171

The final code uses 118 A lines, 375 F CPU lines, 9 startup lines and
12 interface lines (514 total, down 183, 14 above target). The physical
worker fell from 2,179,584 to 2,175,488 bytes. SDK registration, tests,
benchmark tools and these evidence files are outside the engine count.
There are no tracked edits to B, C1, C2, guest or template sources.
The build projections remain 36/-34/+40 in the nine-file sample,
10/-17/+21 in four ABI files and 125/-91/+125 in generated VGA units.
The callback receives the existing fetch pointer in the same DO_INST
projection. Equal counts do not imply byte-identical projection text.

Measured medians in ms (final.tsv, four alternating pairs). Normal uses
the unmodified short VGA program. The larger VGA variant repeats the fill
64 times. Use the guest interval only for the instrumented variants.

| Metric | P159 | Final |
| --- | ---: | ---: |
| CCPU40 normal total | 1461 | 1493 |
| CCPU40 normal invoke | 1039 | 1061 |
| CCPU40 integer guest | 379 | 413 |
| CCPU40 larger VGA guest | 264 | 260 |
| WHP normal invoke | 1103 | 999 |
| WHP larger VGA invoke | 3199 | 1479 |
| WHP larger VGA guest | 2243 | 489 |

compare.tsv holds three alternating pairs differing only in the VGA batch
limit. The 96 limit yielded 2219 ms, 1024 yielded 514 ms, a 76.8% reduction
in guest elapsed time. This isolates a bound on the number of instructions
before returning to hardware. It does not count individual VP exits.
The five separate final dual.tsv pairs measured 1134 ms WHP and 1158 ms
CCPU40 launch to exit, with total times of 1429 and 1538 ms respectively.
No general WHP speed advantage is implied.

The 11 cases include DOS BAT, COM, MZ, DPMI16, keyboard and mouse, EDIT,
the negative VGA probe and the new real and protected VGA exercises.
Windows guest installations, all L0 tests and VDMBOOT are unverified
here. In particular the retained 9x timing workaround needs guest coverage
after the I/O change. This is an experimental commit only.

The separate ten alternating integer pairs in integer.tsv produced guest
medians of 490 ms P159 and 475 ms final. Means were 459 and 454 ms. The
earlier four-pair difference did not persist. Both samples are retained.
