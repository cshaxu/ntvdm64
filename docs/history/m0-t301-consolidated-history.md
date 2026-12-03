# m0-t301 historical record

Consolidated task record. Raw contemporaneous records are retained in the external documentation archive.

## m0-t301-closure-20260828.md

# M0 T301 closure — MVDM physical first-degree source audit

## Result

`M0 T301 S1` is closed as a bounded static source audit. It did not select a
runtime provider, inspect a candidate callee body, enable a BOP, alter Bochs
or add a host build dependency.

- `zero-ledger1.tsv` retains the selected 3,720-definition host-plus-provider
  source closure after the historical SoftPC second-executor cut.
- `one-ledger1` records 7,367 true external direct calls as 11,134 physical
  source-candidate rows without collapsing same-spelling callers.
- P19 gives every P18 candidate a declaration/linkage result: 310 unique and
  declaration-reachable, 3,942 multiple-source, 6,639 declaration-absent and
  243 cross-translation-unit static candidates.
- P20 was rerun with Git Bash Node 22.22.1: 251 of the 310 bounded candidates
  pass physical call/declaration/definition arity; 59 remain explicit
  one-degree signature or condition-form failures.

## Evidence and verification

- [P18 definition resolution](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/evidence/m0-t301-s1-p18-one-ledger1-definition-resolution-001.md.txt)
- [P19 declaration binding](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/evidence/m0-t301-s1-p19-one-ledger1-declaration-binding-001.md.txt)
- [P20 signature gate](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/evidence/m0-t301-s1-p20-one-ledger1-signature-gate-001.md.txt)
- `node tools/governance/export-t301-s1-one-ledger1-signature-gate.mjs`
  produced `physical-call-declaration-definition-arity-confirmed=251` and
  `signature-or-condition-form-unresolved=59`, with the output ledger hash
  `224dd075d6f3610807b34762c2d38e362a585133e0bf8b3edc62f8b5a461c4d7`.

## Deferred disposition

The 251 passing rows are seeds, not authorization for generic degree-two BFS.
Their bodies may be read only by the S1 admission of the first original owner
package that needs them. The 59 failed forms, multi-source candidates,
declaration-absent candidates, static candidates and source-absent calls
remain explicit ledger evidence; none is silently replaced with a modern
provider.

## Next admission

`M0 T302 S1` audits the finite BaseClient/BaseSrv VDM command-protocol
boundary. It consumes T301 evidence only as source identity input and cannot
turn the surviving global ledger into a serial recovery blocker.

