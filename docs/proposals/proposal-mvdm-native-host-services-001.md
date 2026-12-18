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
3. **Urgent, admitted.** Reduce non-MVDM to the connected XP subset.
   Remove dead units and inactive branches with their obsolete guards,
   placeholders and line compensation. Restore displaced implementations
   to original C1 owners and remove layering-only bindings. See the
   [scope and baseline](../etc/evidence/t501-s3.md). Keep the MVDM-host
   accounting, source and conditional rules unchanged.
4. Compare whole RTL environment lifetimes and error conversion including
   per-thread status. Test explicit and inherited blocks, drive entries,
   ordering, resizing, deletion, Unicode and rollback. Never mix allocators
   or mutate the host process environment as a guest substitute.
5. Separate host drawing and conversion primitives from WOW controls,
   task scheduling, OLE 16/32 translation, RAP layouts and DOS classification.
   Check native NetAPI calls already in use before proposing replacements.
   Preserve broker and guest state where a host API lacks that contract.
6. For each approved change, prove equivalent results, side effects,
   lifetime and failure behavior, then remove superseded implementation,
   bindings and build inputs together. Record retained exceptions, runtime
   coverage, XP mirror counts, footprint and performance against the same
   inputs. Apply normal build, delivery and regression rules.

Do not infer removability from a matching export or from absence in one
map. No guest binary change, cross-repository build dependency or blanket
authorization to replace private historical semantics.
