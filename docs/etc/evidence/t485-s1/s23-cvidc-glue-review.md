# S23 P37: CVIDC glue complete-file review

Ordered file136, ev_glue.c, initial X01746-X01750,5points/102lines.
Pinned XP blob05086a140387bde01378f305c11f7680a2e7372a has SHA256
8f2df0c490691d343f3767be746ee1125689f310956774b6f26b71e39838c057,
also the original hash in the earlier r0489-r0494 review. Reuse valid earlier
controls; do not treat their historical product result as current acceptance.

## Per-point decisions

- X01746: selected CHAIN2 string adapter and explicit binding declaration.
  Original sevid001.c::UnchainedMarkString adds its second parameter to the
  start, shifts both endpoints by2, and marks inclusively. Direct substitution
  therefore marks an extra group at a boundary and does not suppress empty
  spans. The adapter converts the actual byte span and restores jccc arguments;
  original sevid001 retains bitmap/bounds ownership. The existing independent
  byte-span fixture covers parity, zero length and the final aperture byte.
  Earlier432 marker controls found scalar wrappers unnecessary and removed them;
  do not restore those wrappers. This remains a minimal integration adapter,
  pending owner decision, not an alternative bitmap algorithm.
- X01747: actual gfx_updt.c CHAIN2 path selects markset4. Original ev_glue.c
  handles0-3 only, leaving earlier pointers unchanged on4. Prior simple mode
  consequently fails to populate the required EGA dirty bitmap. Retain the
  one selector arm using original byte/word and adapted string providers.
  Historical startup/marker controls and current real-provider assertions
  distinguish necessity from merely asserting the adapter's presence.
- X01748: original main calls CPU initialization, allocates Gdp, then calls
  setup_vga_globals. Original localfm defines zero-initialized Cpu/Sas/Video;
  c_cpu_init resets CPU/thread state, not these vector addresses. Original
  accessfn dereferences these vectors. The earlier actual-library no-binder
  control exited21 with four startup checks false; the binding variant passed.
  Retain one synchronous initialization call, with no new callback/state owner.
- X01749: remove the standalone diagnostic reset by restoring original
  nonexcluded layout around the existing non-PROD exclusion. No functional
  rationale for this independent difference exists.621 matched original
  nonblank lines retain their exact logical positions after the complete edit.
- X01750: retain selected provider assembly; reduce redundant declarations and
  remove added explanatory comment blocks. egacpu.h already declares C_Video
  and includes original evidgen.h declaring Video. The generated selected
  original SAS declaration block already declares Sas. Remove all three local
  duplicates without copying declarations elsewhere. Retain CPU/SAS type
  inputs and the actual c_sas_overwrite_memory prototype.

## X01750 provider necessity and minimum

The CpuPrivate object stores addresses in the original vector ABI, not another
CPU state. Public/private slots are generated from original c2cpusad metadata,
then assigned to existing CCPU providers. Sas overwrite is used by original
accessfn and supplied by original CCPU SAS; leaving its carrier slot zero is
not a working original execution path. Video is assigned from original C_Video.

SetSTATUS follows the finite setter sequence in original host/src/nt_cpu.c's
A3CPU implementation. The selected CCPU uses individual original setters.
Original c_bsic.c::setFLAGS filters IF by CPL<=IOPL and IOPL by CPL0; c_setEFLAGS
also alters high flags. Neither is an equivalent host-supplied low-FLAGS restore.
Importing the unselected A3CPU translation unit is not a smaller selected-backend
solution. The existing fixture checks both all-set and cleared finite flags.

Selected c_main.c provides heartbeat set/get and instruction-time conversion,
not a jump-calibration counter. Original qevnt.c explicitly treats zero returned
calibration as no recalibration. Keep that no-counter result and access the one
qevJumpRestart owner for initial-value get/set; do not invent a constant restart,
duplicate counter or alternate timer. The fixture verifies that restart73
survives rebinding and does not become a nonzero calibration sample.

These are explicit selected-backend integration limitations, not claims that
all original algorithms are defective. Four residual points remain pending;
their necessity does not imply owner approval. No extra layer, queue, callback
or state machine is introduced. All selected executable expressions are
unchanged; comments and redundant declarations are removed, with remaining
original conditions/error directives retained. No guest change or rebuild.

## Validation and limits

Cached complete build, dual publication and26 hash checks, the existing real
CCPU CVIDC vector/SAS fixture and final-package Win31 enhanced desktop/fullscreen
roundtrip/normal exit. Source/hash receipts distinguish current positive tests
from historical negative controls. Physical devices and exhaustive VGA modes
are outside the test scope. P34 Full28/28 remains prior evidence; no new Full
claim. Exact raw/nonerror point and line deltas are in the final receipt.
