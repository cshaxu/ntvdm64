# T488 S1 corrected admission — preserved guest I/O candidate

Owner correction2026-12-03 supersedes the erroneous WOW performance admission
in008140227. WOW is accepted under T487. That admission changed no production
code. Keep its Git history; do not undo delivered performance work.

## Brief and scope

Reconcile the ten-file frozen T479 S6 candidate against current main and the
subsequent T481 delivery. In DIR path order, classify every changed unit as
integrated, superseded, rejected with evidence, or demonstrated outstanding
work. Existing tests are not proof by name alone: compare their assertions and
actual production providers. Only current confirmed gaps justify source edits.

The candidate concerns keyboard/modifier conversion, unread-input return to
BIOS/INT16, ordered input and per-VM generation/lifetime, notification and
wake/teardown. It is not a new frontend or a reopening of all multitask work.

## Initial findings

The fixed base commit exists. candidate.patch matches its manifest SHA256.
All20 preserved evidence files match after resolving four archival .ps1 names
to their inert .ps1.txt files; no historical script was executed.
Current compat/mvdm_vm_guest_io.c contains returned_bios_word and
mvdm_vm_executor_return_key_bop; the notification fixture still contains
returned_input_tests. Wake/notification implementations moved to compat, and
the independent unread-input child now lives under test/integration/observation.
These are location findings only, not final semantic dispositions.
See inventory.json:10 files inventoried,0 final dispositions completed.

## Work and delivery

1. Compare old change units, current implementations and intervening delivery.
2. Recover missing useful tests/contracts or reproduce a current defect.
3. Implement only the minimal justified repair in the current owner.
4. Validate applicable return/order, repeats/function keys, VM isolation/reuse,
   nested chains, cancellation and teardown; record each file's disposition.

No old patch replay, new provider, polling, duplicate state owner, guest edit or
historical binary/PID reuse. Product changes use cached build, dual publication,
related tests, commit and push; apply production-file and S-closure Full rules.
If all changes are already superseded/integrated, close by reconciliation rather
than manufacture a repair. Test/doc-only edits run only affected checks.

Final closure must state whether the frozen candidate is retained as historical
evidence or retired from pending work. No unverified historic case becomes a
pass simply because later multitask work closed.
