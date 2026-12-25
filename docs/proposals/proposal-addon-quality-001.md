# Add-on driver quality and architecture review

First candidate in the [queue](../states/QUEUE.md) at transfer. Only
[Current](../states/CURRENT.md) admits work. Keep one review per image
in this order. Positions below are local planning ordinals.

| Order | Component | Production contract |
| --- | --- | --- |
| 1 | KRNLEXEC.SYS | Kernel launch contract and restoration |
| 2 | W9XCORE.SYS | Real-mode services and resident state |
| 3 | W9XCORE.386 | Protected-mode services and SYS handoff |
| 4 | W9XFAT.SYS | Guest disk requests and error handling |
| 5 | W9XFAT.DLL | Host disk mapping and SYS contract |
| 6 | W9XLFN.386 | Guest long names, code pages and DOS callbacks |
| 7 | W9XLFN.DLL | Unicode paths, mapped roots and guest contract |
| 8 | W9XTIMER.386 | Guest timer delivery and VM lifetime |
| 9 | W9XTIMER.DLL | Host timing, cancellation and guest contract |

## Handoff

At admission reconcile this historical inventory with the [directory boot plan](../etc/operations/t518-directory-boot.md).
Verify retirement evidence for removed rows. Review surviving components
and remaining consumers without reviving deleted drivers.

This package covers KRNLEXEC and the eight W9X images above.
The two shared enhanced-mode drivers remain with T513.
Reuse the [kernel EXEC audit](../etc/evidence/t513-s38.md)
at 0dd5dae469. Recheck changed inputs at admission. The design is pending
approval. No replacement, runtime validation or publication was delivered.
Verify the CONFIG-time DOSWOWDATA locator before relying on it. Preserve
the original EXEC frame, single-use classification, cancellation and PSP
restoration. Close the absent-driver, unmodified kernel and staged image
coverage gaps. Report source size, resident paragraphs, I/O and timings.
Keep completed MOUSE, PEHOOK16 and SFTCON work in T513.

## Review and acceptance

Use the [add-on inventory](../../src/addon/README.md), release manifest,
[dependency audit](../etc/evidence/t513-s1.md) and latest accepted tree.
Trace callers, providers, production build and link inputs, state ownership,
repeated work, teardown and installed consumers. Review shared includes
with consumers. Reconcile each SYS/386 or guest/host pair on its second
review and consolidate outstanding interfaces at the end. Installation
utilities, guest source, templates and build tools have no separate slots.

Apply all seven quality rules, the guest 386 ceiling and add-on boundary.
Record keep, remove or repair decisions, uncertainties and scoped tests.
For approved changes report component and whole-project costs, C1/C2
deltas, measured performance and scoped verification and publication.
Review alone does not authorize protected changes.
