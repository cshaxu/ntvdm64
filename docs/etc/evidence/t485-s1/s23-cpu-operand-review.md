# S23 P26: CPU operand and paging files85-90

Reference is the fixed XP SP1 raw Git object set
`a2f6d7c93aa4f11efc51147566d5961c59a8ef89`. This complete six-file batch
reaches the90-file Full checkpoint. Guest sources and binaries are unchanged.

| File | Stable points | Before points/lines | Work |
| --- | --- | --- | --- |
| c_main.h | X00969-X00971 | 3/3 | Restore original nonexcluded layout |
| c_mem.h | X00972-X00976 | 5/5 | Restore original nonexcluded layout |
| c_oprnd.h | X00977-X00992 | 16/34 | Restore three exclusion-boundary mappings; merge four mapping blocks into adjacent functional changes |
| c_page.c | X00993-X00994 | 2/2 | Restore original nonexcluded layout |
| c_page.h | X00995 | 1/1 | Restore original nonexcluded layout |
| c_reg.c | X00996-X00999 | 4/4 | Restore original nonexcluded layout |

No function or declaration is deleted. Meaningful content is unchanged in all
six files. Original excluded bodies remain excluded with identical error
markers; blank padding preserves original positions and removes independent
line fragments. Raw counts include that padding and are recorded separately
from the main census excluding original error branches. Original LF outside
those bodies is retained. No token-count metric substitutes for raw differences.

## Operand residual evidence

The complete decode/fetch/store chain was rechecked against the fixed XP file,
not inferred from the existence of the adaptation. Earlier complete-chain
[evidence](../../../../docs/etc/evidence/historical-audits/mvdm-audit/t483-remaining-reaudit/r0399-r0408-operand-review.json)
remains applicable: the same faulty original expressions exist in XP.
Older inconclusive standalone guest experiments are not runtime proof.

- X00977 defines D_NPX_PAGES; X00978, X00980, X00982 and X00986 call it
  for8,10,14/28 and94/108-byte operands. Actual zfrsrvd decode macros validate
  user access before F_/P_ calls. Original usr_chk_word checks only the first
  two bytes. At page offsetFFC that word fits, but the full operand crosses.
  Original c_page vir_read_bytes/vir_write_bytes use contiguous physical
  access when a physical mapping is supplied. Noncontiguous second pages
  would therefore access the wrong physical bytes. Missing/read-only pages
  would not be validated. The helper checks the final byte with the original
  access rights, then selects the original virtual transfer with
  NO_PHYSICAL_MAPPING. Merely forcing the fallback is insufficient because
  its supervisor accessors do not independently enforce these user rights.
  Maximum108 bytes spans at most two pages; no second memory implementation.
- X00984-X00985 are the paired representation of one segment-span correction.
  Original D_E5e checks94 for32-bit and106 for16-bit while F_E5e/P_E5e actually
  transfer108/94. Correct the two constants to the actual original transfers.
  Existing selected-CPU span tests cover exact/short limits for both widths,
  including failure before an operand side effect. This is a concrete original
  decode/transfer contradiction, not speculative hardening.
- X00991-X00992: OPERAND.sng is unsigned IU32. The original shifts turn word
  FFFF into8190 instead of-2, and dword FFFFFFFF into536870908 instead of-4.
  The existing one-expression signed displacement uses original address_add
  for the selected address-size wrap. Native x86 BT/BTS/BTR/BTC oracle and
  selected-CCPU matrix cover signed boundaries and16/32-bit addressing.
  No new address decoder, state or program-name special case is justified.

The four line directives after changed decode macros move before the original
blank lines, merging into their corresponding functional blocks. They cannot
appear inside continued macros. X00979/X00981/X00983/X00987 no longer exist as
separate points; their mapping bytes remain counted in the surviving blocks.
X00988-X00990 are fully restored. This is fragmentation reduction, not a claim
that all seven old blocks' contents vanished. Nine residual points remain
pending owner disposition, with current sizes and evidence in the main ledger.

The generic page transfer is not changed to hide these decode obligations:
that would change other scalar/supervisor callers and still not supply the
required user-right preflight. Current helper and two address expressions are
the smallest already-verified correction at the original responsible boundary.
No runtime behavior changed in this batch; no adapter or callback added.

## Verification and progress

The final [P26 receipt](s23-p26-result.json) records each original object,
source hash, raw and nonerror delta, publication identity, selected x87/bit
cases and mandatory final-package Full. The helpers and exact-limit cases
execute selected CPU objects, not only replacement arithmetic. Passing those
cases is not claimed as complete x87 conformance or all possible interleavings.
Audit completion does not imply owner approval of residuals.

Final mapping check matches887 original nonempty lines:886 retain their exact
logical line; the94-byte statement is intentionally in the corrected16-bit
branch at267 rather than the former incorrect32-bit branch at265. No unchanged
original statement has a mapping deviation.
