# m0-t350 historical record

Consolidated task record. Raw contemporaneous records are retained in the external documentation archive.

## m0-t350-cpu40-ntdos-guest-bootstrap-continuity-closure-20260901.md

# M0 T350 — CPU40/NTDOS guest-bootstrap continuity closure

## Delivered boundary

T350 re-admitted the first complete original owner cohort after the observed
COMMAND `SVC_CMDSETINFO` ingress.  It established that the original
COMMAND-return, CPU40/SAS execution and guest BIOS-exchange/stack transition
form one coherent source boundary—not a new BOP provider or a second machine
implementation.

The packet retained the original source path:

```text
MS_bop_4 -> CmdDispatch(0x05) -> cmdSetInfo
  -> original CPU40/SAS continuation
  -> NTDOS msinit SCSINFO/BIOS exchange and dskstack transition
```

The selected source already had one same-shaped route.  T350 therefore added
no new production behavior, BOP result, guest loader, mapper, CPU profile or
machine executor.

## Evidence and verification

- S1: [current source/state re-admission](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/evidence/m0-t350-s1-post-cmdsetinfo-current-source-state-readmission-001.md.txt)
  and its cohort ledger set the bounded original owner surface.
- S2: [CPU40/SAS/BIOS bootstrap recovery](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/evidence/m0-t350-s2-cpu40-sas-bios-bootstrap-recovery-001.md.txt)
  proves the original ownership and rejects duplicate mechanics.
- S3: [formal closure](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/evidence/m0-t350-s3-cpu40-sas-bootstrap-formal-closure-001.md.txt)
  records the passed focused CPU40/SAS lifecycle fixture and fresh 425-action
  CPU40/x86 product link.
- S4: [fixed observation](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/evidence/m0-t350-s4-fixed-bootstrap-observation-001.md.txt)
  records the sole unchanged console-owning launch.  It reaches original
  `54:05` ingress and ends only in the approved eight-second timeout.

## Deliberate limitation

The fixed observation does not prove `cmdSetInfo` return, the guest's
`msinit.asm` stack transition, COMMAND.COM, DOS EXEC or parent return.  It
also does not attribute the timeout to any individual service.  No leaf repair
is accepted from this result.

## Successor

Queue candidate 4, **SoftPC graphics-workload integration continuation**, is
the next ordered product criterion.  Any more specific post-`54:05`
guest-continuity recovery requires a separately admitted source-owner package.


