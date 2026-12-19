# T510 Simplify Compat and non-MVDM, second attempt

## Baseline and target

[T501](../history/m0-t501-closure.md) reduced the physical total from
107332 to 94309. Its [ledger](../etc/evidence/t501-s15-prestudy.md)
records rejected alternatives and behavior that a replacement must preserve.
Reopen those decisions when the proposed boundary or evidence differs.

At b48455a66 the same census on the Git archive and worktree agrees on
files and lines. Exclude README names, count physical text lines with
splitlines and count binary files as zero lines. Report bytes separately.

| Layer | Files | Lines | Git bytes | Working bytes |
| --- | ---: | ---: | ---: | ---: |
| B, src/compat | 411 | 39575 | 1722144 | 1722172 |
| C1, src/non-mvdm | 196 | 54224 | 1765132 | 1765132 |
| Combined | 607 | 93799 | 3487276 | 3487304 |

The second attempt targets at least 46900 net lines removed and at most
46899 remaining across both layers. Keep the denominator fixed. Charge
all new replacement code once, including adapters, out-of-layer additions
and generated equivalents. Give no credit for moves, reformatting, comment
removal, hidden build variants or deleting tests. Reconcile measured
physical change and credited savings separately. Track the C1 mirror
baseline of 201 points / 980 lines and C2 2709 / 7142 from
[T508](../etc/evidence/t508-dword.md). Preserve MVDM closure with zero
additional C2 differences and unchanged guest inputs.

## S1 architecture audit

Start with one end-to-end responsibility per entry. Record its production
callers, owner, data lifetime, mandatory XP result, equivalent modern API,
remaining translation, duplicate state and tests. Include dynamically
resolved exports, assembly and generated consumers. Identify which entire
interfaces can disappear when an intermediate owner is removed.

1. Trace the retained USER, Edit, dialog, WOW object and callback paths.
   Verify guest-writable storage, handle identity, undo, nested callbacks,
   focus and mnemonic behavior before crediting a native replacement.
2. Reconcile SDK and public declarations with actual x86 and x64 layouts.
   Review NT, network, VM and console services for repeated translation or
   redundant ownership. Keep VDM contracts without a system equivalent.
3. Rank direct Windows calls first, then minimal XP conversion in Compat.
   Apply existing owner decision thresholds per service. Account for
   tests and production symbols separately and avoid double counting.
4. Report the measured baseline, feasible range, rejected candidates
   with counterexamples, and an ordered plan for later S packets. Each
   proposed slice must name affected layers, CPU profiles, positive and
   negative tests and applicable delivery gates. No production slice is
   admitted by this plan.

The reduction is a stretch goal. Preserve working behavior, support
boundaries and regression coverage. Explain any shortfall with evidence.
