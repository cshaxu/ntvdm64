# S23 support entry and layout restoration

Ordered files223-226: keymouse/ppi.c, support/get_env.c, support/ios.c and
support/main.c. Fixed XP SP1 raw Git objects remain the comparison source.
The only coupled mirror edit is obj.vdm/ntvdm.c's host_main declaration and
prepare signature. Its remaining independent points stay at their DIR cursor.

## Complete-file conclusions

ppi.c6points/6lines, get_env.c11/11 and ios.c24/24 contain only diagnostic
layout fragments around their original excluded branches. Restore all
nonexcluded original bytes and source positions; retain respectively6,11,24
original #error branch markers. Selected nonblank source stays identical.
No I/O mapping, environment lookup or hardware behavior changes.

main.c33points/43lines has five functional groups in addition to layout.
Four implement pointer-valued argc: declaration, pargc assignment and the
host_applInit/InitialiseDosEmulation arguments. The original by-value contract
is sufficient across the actual production chain. The sole F entry supplies
argc by value through run_softpc and mvdm_softpc_prepare; the C host_main
definition, its pargc assignment and both original calls are restored.
The retained original pargc global has no runtime reader in the production
source closure, and is not a published DLL export. Its old adapter signature
is not an independent ABI constraint. The earlier S7 P13 rationale that the
declaration must match the changed provider was circular; both ends can be
restored together. No actual pargc-related crash is claimed.

The remaining initialization/execution split has a concrete integration role:
after original DOS/host initialization creates the stop/input resources,
F's NtvdmActivateLifecycle registers the worker input/service watch and marks
original cleanup ready, before host_start_cpu starts guest execution. These
product lifecycle responsibilities cannot be inserted into C as a direct
outward call. Retain the existing seven-line prepare-return/run-entry boundary.
Clear the borrowed pargc before that return, ending its local-stack lifetime;
there is no replacement storage, queue, callback layer or second state machine.
The original CPU start/host_applClose tail and F's exception/termination handling
remain unchanged.

## Providers and scope

- C support/main.c: original initialization order, pargc/pargv, CPU start/tail.
- C obj.vdm/ntvdm.c: sole host_main caller, original timer/environment/NLS and
  exception boundary. Original host_main declaration restored; prepare accepts
  the original by-value count while retaining its product-specific entry name.
- F ntvdm-exe/softpc/mvdm_standalone_worker.c: main/run_softpc/prepare call chain
  now consistently by value; existing lifecycle activation between prepare/run.
- F ntvdm-exe/win32/worker_lifecycle.c: activate marks original cleanup ready,
  creates the input watch from initialized event handles, then watches service
  loss; failure enters existing TerminateVDM cleanup.

The initial four-file candidate kept a pointer-valued prepare wrapper and
converted it at host_main. Further complete-chain review removed that redundant
wrapper conversion too. Its first build/publication are preserved as intermediate
evidence only; final delivery must use build-final and runtime-final identities.

Final cached build, dual publication/hash identity and the existing Product
startup/DOS/WOW gates passed; the delivery receipt records the final inputs.
No fresh Full is claimed; next mandatory checkpoint is230 complete files.
Original guest source and binaries are unchanged.

## Measured source result

[Point IDs and original-object hashes](s23-support-entry-points.json): ppi6/6 to0/0; get_env11/11 to0/0; ios24/24 to0/0; main33/43 to1/7. Coupled ntvdm18/32 to17/30; only its two directly related points are examined, not the whole file. Batch-74points/-79lines, no mirror growth. Original exclusion identities remain; line positions restored outside the single main insertion.

Progress226/429 files,3112 ordered initial points plus seven coupled points =3119/7321;4202 initial points remain. Pending581, approved0. Global1340/797/957/383 files,5744points/43967lines (33241 removed/10726 added). Cumulative delivered reduction is2551points/3112lines, including this batch74/79.

## Final P52 delivery

[P52 receipt](s23-p52-result.json) records final cached build0, runtime-final dual26 identity, source3086/guest1746 originals, F caller hash, UUID-only test isolation and Product8/8. Initial build/runtime are intermediate only; no old candidate pass substitutes for final-source verification. Batch-74points/-79lines; cumulative delivered2551points/3112lines. S23 remains active with next Full at230 files.
