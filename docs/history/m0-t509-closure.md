# M0 T509 closure

## S1 Closure Record

[Diagnosis and tests](../etc/evidence/t509-me-cpu.md), d4dc63f23.
Owner accepted the SPC386 limitation. Exclude this combination from Me
boot tests. The T508 package remains current.

## Historical plan


Trace the exit from the paired T508 application runs on an owned copy.
Identify the guest and host boundary, check the processor contract and
repair the responsible layer. Preserve the original CPU profiles and
the complete API assertions. Do not modify the installed media.

Owner decision after diagnosis: exclude Me on SPC386 in test scheduling.
Do not repair the CPU, guest, or addons. Keep SPC486 Me coverage.
