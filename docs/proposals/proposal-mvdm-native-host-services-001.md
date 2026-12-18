# Restore MVDM behavior through modern Windows services

Queued first by owner direction. Admission belongs to [Current](../states/CURRENT.md).
The [audio investigation](../history/m0-t500-s18-closure.md) supplies
initial controls. Recheck the actual product graph at admission.

## Decision rule

Preserve original MVDM ownership of guest behavior. Prefer calling the
host OS directly through the original ABI. Where a demonstrated ABI gap
remains, try a minimal Compat binding. Retain or propose original
non-MVDM code only for necessary historical behavior the OS cannot supply.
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
3. Compare whole RTL environment lifetimes and error conversion including
   per-thread status. Test explicit and inherited blocks, drive entries,
   ordering, resizing, deletion, Unicode and rollback. Never mix allocators
   or mutate the host process environment as a guest substitute.
4. Separate host drawing and conversion primitives from WOW controls,
   task scheduling, OLE 16/32 translation, RAP layouts and DOS classification.
   Check native NetAPI calls already in use before proposing replacements.
   Preserve broker and guest state where a host API lacks that contract.
5. For each approved change, prove equivalent results, side effects,
   lifetime and failure behavior, then remove superseded implementation,
   bindings and build inputs together. Record retained exceptions, runtime
   coverage, XP mirror counts, footprint and performance against the same
   inputs. Apply normal build, delivery and regression rules.

Do not infer removability from a matching export or from absence in one
map. No guest binary change, cross-repository build dependency or blanket
authorization to replace private historical semantics.
