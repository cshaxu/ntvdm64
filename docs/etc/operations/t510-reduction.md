# T510 implementation order

The [S1 evidence](../evidence/t510-s1.md) records the original estimates
and later isolated native experiments. This order supersedes both earlier
priority lists. Only [Current](../../states/CURRENT.md) admits work.

| Stage | Scope | Decision and evidence |
|---|---|---|
| S1 | Architecture audit, closed | Fixed the baseline, reviewed T501 and tested native controls in isolation. |
| S2 | [x87 status reads](../../proposals/proposal-compat-non-mvdm-reduction-002.md#s2-x87-status-reads) and [physical WORD read](../evidence/t510-s2.md#approved-physical-word-read) | Limit exceptions to PostCheckOUP, CheckOUPForIntel and one phy_r16 site. Give no reduction credit. Record the actual starting tree for S3 without resetting the S1 denominator. |
| S3 | Native EDIT | Test real Win16 Local16 writes, undo, selection, notifications and reentry before replacing the seven C1 files. Keep a single editing owner. |
| S4 | Native Dialog | Reuse native controls. Verify child creation, templates with and without fonts, initial focus, guest procedure order, mnemonics and modal cleanup. |
| S5 | WOW objects, task lifetime and bindings | Recompute private readers after S3 and S4. Retire unused state and interfaces while checking handle reuse, nested callbacks and object lifetime. |
| S6 | USER declarations and SDK | Follow the surviving readers. Check packing, both host widths, assembly and generated consumers before removing private declarations. |
| S7 | RAP and network conversion | Test direct typed output for eight layouts. Retain guest offsets, encoding, partial results and errors. Remove the generic converter once no caller depends on it. |
| S8 | Remaining host services | Review BaseSrv startup, COMMAND, Console, shadow registry, guest paths and VM ownership. Preserve VDM protocol and failure semantics. |
| S9 | Final review | Reconcile the full physical census, net savings, mirror changes, closure and applicable delivery evidence. Explain remaining costs and the gap to the target. |

Remove control consumers before evaluating their private infrastructure.
RAP has no dependency on the USER chain. Keep it after that chain so
the USER observations and field audit stay together. Do not add estimates
for full replacements to the incremental alternatives they supersede.

Retain the [baseline and accounting](../../proposals/proposal-compat-non-mvdm-reduction-002.md).
Charge replacement cost across layers and apply per-service limits. Report
B and C1 physical files, lines and bytes, C1 and C2 mirror points and lines,
guest closure and actual credited savings each round. Follow the current
[layered delivery rules](../../rules/EXECUTION.md).
