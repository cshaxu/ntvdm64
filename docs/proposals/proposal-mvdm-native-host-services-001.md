# Restore MVDM behavior through modern Windows services

Admitted as M0 T501 for audit and design. See [Current](../states/CURRENT.md).
The [audio investigation](../history/m0-t500-s18-closure.md) supplies
initial controls. Recheck the actual product graph at admission.

## Decision rule

Preserve original MVDM ownership of guest behavior. Prefer calling the
host OS directly through the original ABI. If direct use fails, evaluate
the smallest Compat adapter that preserves the required behavior.
Compare its production source lines per service with the corresponding
locally compiled non-MVDM implementation. For adapters of up to 500 lines,
the limit is 100% of that implementation. For larger adapters it is 50%.
At or below the applicable limit, switch once equivalence is proven.
Above the limit, report both options and await the owner's decision.
Document any unresolved equivalence or size question for review before
retaining a local implementation.
Require separate source-policy review before any import. Justify each
remaining custom service by a concrete consumer and failed alternative.
Avoid duplicate backends, shadow state and generic forwarding layers.

## Proposed sequence

1. Audit all non-MVDM packages against source, actual release commands,
   objects, maps, exports, indirect dispatch and consumers. Resolve
   duplicate basenames, renamed objects, generated inputs, tools, resources
   and optional configurations. Include dependent Compat code and tests.
2. Use Sound Blaster as the first end-to-end experiment. Try the MVDM
   WaveOut chain with the installed WinMM and real headers. Preserve
   dynamic load order, guest physical DMA, decrement and wrap, CCPU
   ownership, P5 polling cost, mixer, reset, IRQ and EOI semantics.
   Compare DOS and Win95 MCI, audible tail, continuous auto-init playback,
   repeated device teardown and failure on both CPU profiles. Decide the
   single playback path only after comparing to the working package.
3. Reduce non-MVDM to the connected XP subset.
   Remove dead units and inactive branches with their obsolete guards,
   placeholders and line compensation. Restore displaced implementations
   to original C1 owners and remove layering-only bindings. See the
   [scope and baseline](../etc/evidence/t501-s3.md). Keep the MVDM-host
   accounting, source and conditional rules unchanged.
4. Compare whole RTL environment lifetimes and error conversion including
   per-thread status. Test explicit and inherited blocks, drive entries,
   ordering, resizing, deletion, Unicode and rollback. Never mix allocators
   or mutate the host process environment as a guest substitute.
5. [Remaining service audit](../etc/evidence/t501-s5.md). First qualify
   direct NTDLL scalar, heap and string calls and remove test-only XP
   dependencies where their contracts survive. P1 is design only.

### Candidate sequence after S5

These are review boundaries, not admissions. Apply the decision rule per
service. Skip a change where a required historical owner has no equivalent.

| S | Boundary | Evidence required before removal |
| --- | --- | --- |
| S6 | Unused source, headers, publishing templates and font inputs | Consumers including tests, generators, packaging and alternate CPU profiles |
| S7 | Layer-aware build and test governance | Reuse unchanged inner build inputs and exclude their own tests before building fixtures |
| S8 | Base client classifier and capture helpers | Matched launcher outcomes and private RPC payload ownership |
| S9 | Redirector, NetAPI and RAP | Packed DOS offsets, sizes, translation and error results |
| S10 | WOW bitmap and drawing primitives | DIB formats, pixels, palette, resources and DC lifetime |
| S11 | WOW text and controls | DBCS, geometry, redraw, message order, guest state and a decision for each control below |
| S12 | P2 headers, Windows SDK substitution, generators and retained core. P3 WOW clipboard OLE descriptors | Separate unused and SDK savings, ABI, consumers, guest round trip and failure ownership. One combined Large. |

Prune newly orphaned declarations with each producer. Do not
move code solely to empty a directory. For each product
change, verify results, side effects, lifetime and failure behavior and
record both mirror and physical costs. Use normal delivery gates.

Do not infer removability from a matching export or from absence in one
map. No guest binary change, cross-repository build dependency or blanket
authorization to replace private historical semantics.

### S11 exit criteria for WOW controls

Audit Button, Edit, ListBox and ComboBox separately, including their
window procedures. For each family, identify the actual WOW callers and
test direct USER32 reuse first. If it fails, evaluate the smallest Compat
adapter under the decision rule above. Record the chosen path, the
observed incompatibility for each rejected alternative and the specific
Win16 behavior requiring any retained XP code. A DrawTextEx replacement
alone does not complete this review.

Verify representative Win16 interactions for each family. Check message
and callback order, focus, destruction and guest state, plus selection,
owner-draw, DBCS, layout and repaint where applicable. Remove superseded
implementations and their unused declarations together.

### S12 P2 exit criteria for headers and generators

Review every remaining C1 header down to individual declarations. Use
Windows SDK declarations wherever the required ABI and semantics match.
Check widths, packing, offsets and calling conventions. Keep only the
ordered XP subset needed by verified consumers. Remove unused types,
structures, macros, prototypes and inactive branches even in headers
that remain included. Preserve required guards and configuration choices.

Complete two disjoint passes against the accepted S11 tree. First
remove unused definitions and their orphaned dependencies. Then replace
every remaining compatible declaration with its Windows SDK provider.
Delete fully replaced headers and trim partially replaced headers to the
required private subset. Check SDK declarations under different header
names too. Repeat the dependency sweep after substitutions. A same-name
match, a successful include or a syntax check alone cannot qualify a cut.

For each group record the XP ranges, SDK version and provider, actual
include resolution, affected profiles and consumers, and the reason for
any retained declarations. Check macro values and side effects, version
guards, type layout and calling convention, resource and assembler inputs,
and the behavior of generated outputs. Use the decision rule above for
any necessary Compat code. Do not duplicate SDK declarations in Compat.

Report the baseline, post-pruning and post-SDK file, line and byte counts
for C1 headers and all C1 sources. Account for new adapter costs and
mirror changes separately. Count each source range once. Separate verified
removals from conditional estimates and unresolved candidates. Recheck
both CPU profiles and all affected x86 and x64 consumers before closure.

Trace direct and indirect uses across supported profiles, tests, tools,
resources and generated inputs. Remove obsolete generators, inputs and
build rules. For each retained private declaration group or generator,
name its consumer and explain why the SDK cannot supply its contract.
Verify the dependency graph and release maps in Large. Report C1 header
file and line counts before and after separately from mirror differences.
