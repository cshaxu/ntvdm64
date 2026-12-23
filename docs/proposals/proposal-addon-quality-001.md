# Add-on driver quality and architecture review

First candidate in the [queue](../states/QUEUE.md) at transfer. Only
[Current](../states/CURRENT.md) admits work. Keep one review per image
in this order. Positions below are local planning ordinals.

| Order | Component | Production contract |
| --- | --- | --- |
| 1 | KRNLEXEC.SYS | Kernel launch contract and restoration |
| 2 | INSIGNIA.386 | Guest services and host boundary |
| 3 | MLTITASK.386 | VM creation, switching and destruction |
| 4 | W9XCORE.SYS | Real-mode services and resident state |
| 5 | W9XCORE.386 | Protected-mode services and SYS handoff |
| 6 | W9XFAT.SYS | Guest disk requests and error handling |
| 7 | W9XFAT.DLL | Host disk mapping and SYS contract |
| 8 | W9XLFN.386 | Guest long names, code pages and DOS callbacks |
| 9 | W9XLFN.DLL | Unicode paths, mapped roots and guest contract |
| 10 | W9XTIMER.386 | Guest timer delivery and VM lifetime |
| 11 | W9XTIMER.DLL | Host timing, cancellation and guest contract |

## Handoff

The owner moved the unfinished KRNLEXEC review and the ten subsequent
driver reviews out of T513. Reuse the [kernel EXEC audit](../etc/evidence/t513-s38.md)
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
