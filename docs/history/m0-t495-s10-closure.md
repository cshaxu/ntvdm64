# M0 T495 S10 closure: default CPU and dual-profile units

The owner requested default SPC486 builds and maintained SoftPC/CCPU CPU units
under both profiles for every delivery size. Ordinary build defaults select486;
explicit386 uses a separate cache. The common checkpoint requires both profiles
and validates actual original CPU compile flags, including negative controls.

[Evidence](../etc/evidence/t495-s10-default-cpu.md) records cached x86/x64 builds,
864/864 unit executions, authorized dual publication of
B19F8871-AC65-40FA-BA03-AA3F4458D875 and26 matching hashes/UUIDs. Full passes36/36
across the initial run and recorded continuations on identical host components.
Two test fixture fixes wait for a complete monitor row and compare guest roots
within the guest namespace. No test assertion was relaxed.

The final Win95 failure was resolved by the owner-authorized configuration of
the original installation's MIDI Mapper: use its existing all-channel MPU-401
scheme and disable automatic selection. Default-Mapper WAV/MIDI output,
desktop/fullscreen return, driver/LFN and natural exit1 then pass. Host-native
and explicit guest MPU controls also pass. CurrentInstrument alone had failed.
Earlier exit255 attempts remain documented without an asserted root cause;
[debt](../states/TODO.md) retains that observation and the FM capability gap.

No host/addon implementation or original guest binary changed. Non-error mirror
delta0 points/0 lines. Only the explicitly authorized original USER.DAT MIDI
settings changed; SYSTEM.DAT, file attributes and shared mapping are preserved.
All runtime/installation test copies are removed after evidence retention;
persistent caches remain. Scoped commit/push completes S10; T495 remains open.
