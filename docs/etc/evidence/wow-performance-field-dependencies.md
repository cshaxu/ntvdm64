# Client graph field dependencies and scalar refresh experiment

## Question and evidence

Following the [invalidation audit](wow-performance-invalidation-audit.md), identify
whether field mismatches require rebuilding topology, and locate the write/read
owners needed to remove full-row freshness scans. Product baseline dcc58ca7f;
no production change. [Structured evidence](wow-performance-field-dependencies.json)
contains hashes, exact experimental patches and six completed SOL rounds.

## Source ownership findings

| Source boundary | Actual responsibility | Consequence for sparse publication |
| --- | --- | --- |
| mvdm_softpc_wow_page_domain.c:page_domain_window_fields | Writes geometry, style/exstyle and child control ID; field transaction also writes module/context help | A field transaction does not require recomputing outgoing edges. |
| page_domain_replace_window_links | Resolves exact targets before atomic relation commit; handles retirement and optional class/field updates | Record changed source generations at commit; a global dirty flag would discard this useful precision. |
| copy_client_graph_fields / read_graph_fields | Copies160 WND bytes, resolves four relation target identities, obtains class atom and module | Repeating this on every cached row remains desktop-size work even if the graph traversal is reused. |
| wow_window_words_publish_fields | Resolves exact generation host storage and refreshes existing host fields after worker commit | Already demonstrates publication from a known changed set, without enrolling an unrelated native window. |
| research_project_observed | Prepares names and updates enrolled process-local host states after worker commit; graph links are not published here | Not a complete host-copy update owner: sampled/foreign host storage and links require an explicit path. |
| wow_original_refresh_window_state in getset.c | Copies observed fields to WW/WND, but also copies private WND state/state2/fnid back to WW and hMod16 in the other direction | An unchanged native observation alone does not prove all effects of this function redundant. Split private-state synchronization from observed-field publication. |
| wow_original_publish_window_links | Writes four host pointers and optional resource class atom | Exact generation/lifetime and class ownership must remain intact; no need to rebuild geometry to install unchanged pointers. |
| research_checked_try | Reads all rows, treats any field/state mismatch as failure, then republishes all rows on success | Topology validity, scalar freshness and private-state synchronization are coupled into one whole-graph operation. |

This is a bounded source-owner inventory, not complete writer coverage. Guest
CPU writes, class mutation, direct original WND changes, promotion and retirement
must be covered before using an unchecked revision or dirty list. Original code
was inspected read-only; no source import, guest change or kernel-code copying.

## Field diagnostic

The preserve-borrow experiment was extended with eight mismatch categories.
Each counts the first failed row of a cached attempt; categories may overlap.
Rows after an earlier relation-key failure are not inspected by this branch.
Three openings on a private desktop with100 owned unrelated windows passed:

| First-failed-row category | Round1 | Round2 | Round3 |
| --- | ---: | ---: | ---: |
| Field/state mismatch attempts | 31 | 30 | 30 |
| Window rectangle | 1 | 0 | 0 |
| Client rectangle | 15 | 14 | 14 |
| Style | 16 | 16 | 16 |
| Extended style | 14 | 14 | 14 |
| Numeric links, ID/module, class atom, host state pointer | 0 | 0 | 0 |

These observed failures concern scalar fields. This does not assert all topology
was stable: separate key failures still occurred14/15/15 times.

## Scalar-only candidate

With unchanged relation keys and numeric link identities, and the same host
client-state pointer, refresh geometry/styles/ID/module/class atom in cached
row scratch and continue. Retain exact pins, all-row fresh reads, root checks,
atomic validated publication and fallback for topology/identity changes. A later
failed row discards scratch before host publication. No new permanent structure
or worker API is introduced. This experiment builds upon preserve-borrow,
which itself has not been accepted as a product fix.

Three candidate rounds passed opening, closing and parent recovery. Both runs
created and removed100 private-desktop windows. Results are diagnostic medians
from one process per variant in fixed order, not a balanced timing experiment:

| Metric | Field-reason baseline | Scalar refresh |
| --- | ---: | ---: |
| Opening graph traversals | 77 | 49 |
| Opening traversal copies | 9862 | 6313 |
| Opening fresh checks | 21999 | 26323 |
| Median per-round copies plus checks | 31994 | 32636 |
| Client graph inclusive time, ms | 44.17 | 42.12 |
| Open until visible, ms | 236.01 | 336.11 |
| Close through parent response, ms | 111.58 | 126.32 |

The sum is computed per round before taking its median, not by adding medians.
It excludes other work, including private publication and classification scans.
Calls and native-capture counts differ between runs. No complete-control frames,
Custom/Best Scores or lifecycle fixture acceptance was performed for this
candidate. The modest component-time decrease is insufficient evidence of an
end-to-end gain. Preserve the experiment without formal product integration.
Both paths retain O(C*R) row processing and O(R) scratch; R can approach desktop
population N. This experiment does not remove that asymptotic factor.

## Architecture direction and falsification

Do not keep extending cache lifetime or treating every scalar failure as a
reason for traversal. Use the existing generation-owned object records as the
owners of pending changes; avoid a second identity registry. Separate:

1. Identity/lifetime: stable backing and host storage survive under exact pins;
   membership changes cannot reuse a dead HWND generation.
2. Field publication: the producer supplies changed objects. Commit known
   scalar differences to existing host copies, including sampled copies, without
   discovering the desktop again.
3. Topology publication: process changed outgoing edges and newly required
   targets with a work queue. Removing an edge does not immediately release an
   outer scope's retained aliases. Root coverage and retained lifetime differ.
4. Private state: synchronize original control-owned WW/WND fields at their
   actual entry/exit boundaries; native observation cleanliness is not its
   substitute. Measure the number of such objects separately from desktop N.
5. Explicit enumeration: a request that actually enumerates N objects can retain
   O(N) work. Ordinary unchanged field access should not inherit that cost.

Target after initial required materialization: O(K + newly affected edges)
for K changed objects, with O(K) pending work on existing storage. Initial
closure and explicit enumeration may remain O(R); retained identity storage
remains O(R). These are design targets, not achieved complexity bounds.

Before implementing unchecked sparse reuse, classify the complete write routes
for the consumed fields, including guest execution and direct host access.
Then measure produced changes, applied changes and remaining full scans across
opening, closing and complete painting. Reject the design if an untracked writer
can change a consumed value, stale edges survive reentry, retained aliases lose
their generation, or a local operation still scans all unrelated windows.
A global epoch followed by full-row validation would not meet this target.

Accepted product repairs remain unchanged; this source audit and the experiments
narrow the next implementation boundary rather than claiming another speedup.


## Write-route follow-up at896d711cd

The [primitive-write census](wow-performance-write-routes.json) records118 lexical
sites in the page-domain source with exact source hash and context. This includes
helper declarations and non-window writes; it is a review inventory, not118
independent mutation owners or proof of complete coverage.

Three concrete counterexamples reject a changes list attached only to normal
observation and field transactions:

- `page_domain_store_window_words` writes six ULONGs starting at WND byte20.
  Exstyle at28 and style at32 overlap fields consumed by graph publication.
  Creation and observed-to-managed adoption call this helper after native field
  capture, so the creator words can be the last writer.
- `page_domain_withdraw_window` changes next/parent/child/owner on the retained
  exact backing, then removes the current handle-slot entry. A list restricted
  to current HWNDs loses changes still visible through an outer pinned alias.
- `page_domain_publish_handle` can adopt an already-observed backing in place,
  updating fields and class without changing its identity. Likewise the cold
  desktop can gain a class via `observe_window`. Stable backing alone is not
  a field/class freshness certificate.

Class atom initialization is at `publish_named_class`; field reads also depend
on the class association. A future journal must represent class association and
any admitted class mutation explicitly rather than treating class pointers as
ordinary immutable scalar data without proof.

The CPU provider's `allocate_virtual_memory` third parameter is `commit`, not a
write-protection selector. `mvdm_dpmi_binding.c` binds it to
`VdmAllocateVirtualMemory`. These callers do not establish that the projected
objects cannot be modified during guest execution. USER16's locally thunked
query list alone is not a complete proof of every reachable write path; arbitrary
memory operations and actual selected guest code remain a coverage question.
No read-only or complete-writer conclusion is claimed from this inspection.

Next diagnostic boundary: retain the current full reads as an oracle while
recording producer changes on existing exact-generation records. Compare the
oracle's consumed fields and relation keys against the predicted values at each
publication entry, including new creation, adoption, native reentry and retained
retirement. A coarse dirty bit is insufficient as a coverage proof: one known
write could hide an unrelated untracked write before the next read. Prefer
predicted per-field values or a transaction shadow that updates only fields
actually written. Report missing changes and over-reported unchanged objects
separately. This diagnostic has not yet been implemented or run; it must precede
using the journal to bypass checks. Its full-read cost is verification overhead,
not the intended production algorithm.

No additional runtime experiment or performance improvement is claimed in this
write-route follow-up. Existing accepted source remains unchanged.
