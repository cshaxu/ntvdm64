# Sound Blaster DSP and MPU reset isolation

## Scope

Establish which reset owns each input stream, queued records and
submitted output. Preserve PCM, MPU UART and DSP 38h consumers.
Compare the XP reset body, isolated parsing and narrower DSP support
in disposable copies using both CPU fixtures and real guest I/O.
Keep other repositories read-only and independent.

## Acceptance

Record history, isolation failures, candidate costs and limitations in
the [audit](../etc/evidence/t517-s1.md). Clean the experiments. Await
owner approval before changing production, permanent tests or releases.
