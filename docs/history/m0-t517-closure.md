# M0 T517 closure

Owner closed S2 and T517 after delivery 0de6c44952. [S1 investigation](../etc/evidence/t517-s1.md)
at c87a5fd6d8 led to separate inputs on the original shared WinMM sink.
[S2 evidence](../etc/evidence/t517-s2.md) records the red and green fixtures,
explicit MPU stop and long SysEx. The selected parser change costs 91
additional C2 lines under the 100-line cap. No independent per-port
all-notes-off capability on the shared sink.

Unchanged production, release, build and test inputs since that delivery.
Reused from-C2 t517s2b Large, 51/51 after one scoped retry, 551 unit runs.
Both published destinations matched 13 entries. Host package SHA256
6acf359e9675d6747c7f76a8a5530f50a30ac00ad2c66ec0eaeb6760b53ab809.
Receipt 6a7c513653ba631857d2866a8e18eb378450763bd381fa5281dbbe07b64e996f.

The pre-reset Win95 timeout did not recur in five unchanged and two
marker-only observations. See the [debt ledger](../states/TODO.md).
No root cause or repair claimed for that separate issue.

## Original proposal

### Scope

Establish which reset owns each input stream, queued records and
submitted output. Preserve PCM, MPU UART and DSP 38h consumers.
Compare the XP reset body, isolated parsing and narrower DSP support
in disposable copies using both CPU fixtures and real guest I/O.
Keep other repositories read-only and independent.

### Acceptance

Record history, isolation failures, candidate costs and limitations in
the [audit](../etc/evidence/t517-s1.md). Clean the experiments. The owner approved B
following the audit. Require red and green regressions for stream isolation,
long SysEx and explicit MPU stop before layered Large delivery.
Reject fixes exceeding 100 additional charged C2 mirror lines.
