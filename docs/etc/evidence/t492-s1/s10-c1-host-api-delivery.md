# M0 T492 S10 closure

Production commit `996f94b7e` drops the original `largeint.obj` and
`movemem.obj` inputs from the x86 worker archive. The selected divide,
multiply and fill now bind to NTDLL. The mirrors and original guest stay
intact. The differential unit fixture still uses the original routines.
Two archive inputs totaling 4,536 bytes were removed, and the published
worker shrank by 1,536 bytes. The non-excluded XP mirror delta is zero
points and zero lines.

The [provider audit](../../operations/t492-follow-on-plan.md#initial-provider-audit)
records 33 same-name spellings and why each remaining binding stays in
place. The audit follows actual imports and source-level contracts,
including published WOW32 export ordinals and the private process,
thread and window state consumed by C1.

Cached full compilation, dual-location publication, 26 image hash
checks, the targeted unit and DOS4GW tests, and [unfiltered Full
verification](s10-full-verification.json) passed. Full passed 30 of 30
gates in 1,430.967 seconds on the released package. The 561 unit
executions are included. The deferred S8 integration performance target
remains open.
