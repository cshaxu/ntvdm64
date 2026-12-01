# S23 P102 XMS review

Fixed XP SP1 raw objects. Original guest unchanged. Per-file layout proofs
retain original conditional guards and #error, with exact mappings of selected
original lines. Diagnostic mapping is an editing obligation, not a reason to
retain semantic differences. Final delivery verified; see the delivery section below.

## xms.h

XP blob `dc92802711f66b3cf5c74a87d42a84313ccf7625`. Nonerror 7/7 ->0/0; raw 14/26->7/24.
All 7 standalone line directives removed; 115 original nonblank
selected lines map exactly. Exclusions unchanged, selected tokens identical.
No new semantic adaptation or pending decision. Delivered by P102 with final-package verification.

## Batch scope and current totals

Four complete files reduce nonerror17points/48lines to6/38 (-11/-10).
All selected non-directive tokens are unchanged, all original excluded guards
and #error retained. xmsdisp.c uses original #if DBG (not MONITOR).
The complete selected-line mapping checks cover438 lines across the four files.
All3086 source ledger hashes match the current worktree;1746 original guest
files remain byte-identical. Global non-guest1340files:799byte-identical,
1067nonerror-identical,273different;2250points/39347lines,
deleted32346/added7001. Cumulative reduction6046points/7734lines.
429/429 files and7321/7321 initial points reviewed and delivered. Pending decisions1372 after the reconciliation below; source review does not approve retention or
close S23. Unrelated repository cleanup changes remain outside this batch.

## xmsa20.c

XP blob `d52aa1d489e939b62970c5b67e4d28ef6599cd3e`. Nonerror 2/2 ->0/0; raw 4/28->4/44.
All 2 standalone line directives removed; 67 original nonblank
selected lines map exactly. Exclusions unchanged, selected tokens identical.
No new semantic adaptation or pending decision. Delivered by P102 with final-package verification.

## xmsblock.c

XP blob d88b7c3cf7dc6a69823401fa47e377d9518411fb. Nonerror7/38->6/38;
raw8/40->7/40. X07319 standalone line correction is eliminated;210 retained
original lines have exact mapping. Selected tokens and the i386 exclusion are
unchanged. Other six points remain pending, not automatically approved.

The zero-size anchor is independently required by original guest himem4.asm
AEMGotHandle: after XMS_ALLOCBLOCK, zero AX branches to out-of-memory. The guest
allocates a distinct handle record then stores the returned base; zero-size
storage is not allocated. Original LockExtMemory later returns that base. This
is a host/immutable-guest contract, not inferred from a test's chosen constant.

The 12-byte descriptor and data spans can cross page mappings. Original
GetVDMAddr/Sim32pGetVDMPointer/c_GetLinAdd translates one address; adding offsets
to that host pointer does not follow a second guest page. Base-plus-address
RtlCopyMemory also bypasses SAS device-memory paths. Current ccpusas4.c checks
overflow, access permissions and physical spans via xtrn2phy before its original
SAS copies. The retained XMS body uses this existing provider, original
FETCHDWORD descriptor parser and c_sas_move_bytes_forward. Zero transfer does
not validate/dereference data spans. Failed access uses the already approved
ERROR_INVALID_ADDRESS/TerminateVDM path before reporting success. Header additions
only declare these actual services; no implementation is moved into a shim.

Existing evidence is reused after checking current providers: S9 P11 actual
allocation138/move8 assertions and real guest XMS; S23 SAS review's actual CCPU
page/device provider tests. The seam-only move fixture alone is not evidence of
full product shutdown. This batch final build/publication/Full passed.
See [prior XMS evidence](../t485-h-repair/s9-p11-final-headers-xms.md) and
[SAS review](s23-sas-review.md). Pending rows record each of the six distinct
boundaries. No source reason depends on diagnostic line preservation.

## xmsdisp.c

XP blob `c044159ad6d5c619f0cb1cb94a2bd1266f704970`. Nonerror 1/1 ->0/0; raw 2/8->2/10.
All 1 standalone line directives removed; 46 original nonblank
selected lines map exactly. Exclusions unchanged, selected tokens identical.
No new semantic adaptation or pending decision. Delivered by P102 with final-package verification.

## Delivered side-change reconciliation

The final per-file-to-pending check found ten missing rows from the already
delivered Win95 sound commit ec0f49b70. This is registration repair, not a new
source change or a new reduction. Existing file/global census already includes
these bytes. The original7321-point audit population is not renumbered.

- c_main.c remains47points/195lines. Nine omitted blocks are appended as
  X08280-X08288; existing X00836 grows from7 to8 registered lines for its
  host_sigio_event declaration. Total registration correction is9points/30lines.
- sndblst.h remains1point/1line. X08289 records command0x36, consumed by the
  existing nt_sbdsp.c MIDI UART decoder. Its deletion leaves that selected
  command undefined; this is a declaration/consumer binding, not a second
  MIDI implementation.
- nt_eoi.c remains1point/5lines, separately owner-approved X08203.

The CPU source/fixture review confirms that original operand-sized sequential
IP update executes before the branch decision. With a32-bit code segment,
16-bit operand override and an untaken branch above64KiB, that truncates the
fall-through address. The delivered shared macro retains the existing branch
workers and separates sequential EIP from their taken-target width. Its nine
blocks cover the shared helper, near/short/loop callers and two SIGIO consumers;
the latter use the existing event bit and host provider at normal/HLT executor
boundaries. RESET remains first. Removing both consumers leaves background
audio notifications unconsumed; directly executing device work in the notifier
would restore the observed stream-lock/ICA-lock inversion.

The current source hashes equal the delivered sound receipt. Its real CCPU
2304-case width/direction/taken/count matrix and SIGIO reset/coalescing/reassertion
tests are reused within their recorded scope; they are not newly run P102 tests.
Original guest media remain unchanged. See [sound evidence](../win95-softpc-sound.md)
and [sound receipt](../win95-softpc-sound-result.json). Playback acceptance does
not automatically approve every residual mirror difference: all ten new rows,
and the expanded declaration row, remain pending owner retention decisions.

After reconciliation,1372 pending rows represent1368points/6420lines. Adding
approved IRQ X08203 gives exactly the current host1369points/6425lines across
1073files. Row count is not difference-block count: historical consolidated
rows may represent zero or multiple current blocks. No numerical subtraction
between differently aligned metrics was used to manufacture a source delta.


## Final delivery verification

Cached full build0, dual26 hashes, XMS allocation138/0 and move8/0, and
final-package Full32/32 passed. All3086 source hashes were rechecked;1746
guest files remain exact. [Receipt](s23-p102-result.json) preserves package,
file proofs, each gate and the registration reconciliation. No Full gate was
rerun merely for documentation changes. S23 retention decisions remain open;
completion of the ordered review is not approval to retain the pending rows.
