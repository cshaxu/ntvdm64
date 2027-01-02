# Recovering the dual CPU research branch

Use the [fresh checkout recipe](../README.md#rebuild-the-current-research-binaries).
The repository supplies the experiment and its tests. A licensed Windows
installation, original private media and machine-specific configuration
are separate inputs for interactive testing.

## History and scope

The first parent follows the locally rebased work through c9a63b9578.
The old remote tip cb04a93ef2 (P134) remains reachable as a merge parent.
All 400 paths in its research/whp tree survived the rebase. Keep the later
build graph and evidence on the first parent. For the exact old files use
`git show cb04a93ef2:research/whp/rebuild.py` or check out that revision
separately. That revision had additional host source dependencies.

The old W9XFAT page split belongs to 8c2814723f. T521 retired W9XFAT
(c6cb258ecd), the W9XLFN VDD (44ea57ae82) and the source-built NTVDMD
(b2c8bfd128). Reinstating those historical targets would mix incompatible
layouts. The debugger context test exercises the worker's x86 register image.
It does not qualify the retail x86 DLL for use inside an x64 process.

808bc8028a records the six pending files and the focused checks. The CPU
keeps the real-mode IDT on a normal exit and selects the IVT on initial
entry or return from protected mode. The instruction budget only ignores
a masked hardware IRQ in its local yield decision. The pending bit stays
owned by the event loop. Port batches re-enter the existing interpreter.
The boundary test compiles the selected implementation fragments with
controlled inputs. It cannot establish end-to-end interrupt timing.

## Evidence and exclusions

* [Input ledger](inputs.sha256) identifies 175 previously local files.
  The [selection register](../../../docs/etc/evidence/whp-originals/decisions.tsv)
  distinguishes byte-exact records, derived evidence and omitted inputs.
  Projected P34/P124 sources are regenerated from Git. Machine-specific
  launch scripts, raw logs, screenshots and memory captures are not build
  inputs. Historical directories and disk contents are not prerequisites.
* [Win95 observations](win95.tsv) summarize 36 setup event streams. Spans
  measure first to last log record, not time to a usable desktop. A dash
  means no observation. A recorded exit of 0xffffffff is not a success.
  See [P184](../p181/README.md) for the separate unresolved 0E failure.
* [Trace counts](trace.tsv) summarize four logs. Samples are neither a
  boot count nor a performance comparison. The [whp187 ledger](whp187.tsv)
  preserves 64 gate records from a historical package. No full result for
  whp188–191 was recovered.
* The diagnostics directory records source differences against c9a63b9578,
  with local paths normalized. The e9 and w24 variants compare against
  engine.c. These are alternate experiments for inspection, not cumulative
  patches. Do not apply them to a production worker.
* ABI inventories cover [worker mirrors](abi/workermirror.md),
  [worker adapters](abi/workerother.md), [WOW mirrors](abi/wow32mirror.md)
  and [WOW adapters](abi/wow32other.md). They summarize a syntax-only
  migration review. No WOW32 or VDMREDIR x64 port is claimed.

## Independent build check

A fresh local clone of ed6d6b88d8 with no test.ini, previous outputs or
toolchain archive rebuilt the worker and companions using MSVC 19.43.
The WHP machine test opened and closed two partitions. The batch, IDTR,
debugger and VDMFAT checks passed. All six NASM outputs matched the
recorded SHA-256 values. The P124 through P134 archive checks passed.
The original guest was neither rebuilt nor modified. No runtime was
published, no private guest session was replayed and no Full product
acceptance is implied.
