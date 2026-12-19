# M0 T508 closure

[Results and decisions](../etc/evidence/t508-dword.md), f1c1630cf, Large t508s1d.
Package 8CB26AFE-8D53-428E-B499-81FA387E1B0E.

## S1 Closure Record

Three SoftPC insertions match exactly. Both CPU profiles passed the
permanent physical DWORD checks. Large passed 1103 unit runs and 44 gates.
The shared delivery and isolated WOW controls rules are in effect.

## Historical plan

Adopt the approved SoftPC 5fd3cba7 change at the physical CPU boundary.
Qualify contiguous ordinary RAM after address masking. Keep the word
dispatch for non-RAM and boundary cases. Do not change x87 or providers.
Verify all three hunks, the registered CPU regressions and the full
layered delivery. Record the XP census and separate microbenchmark cost
from application performance. [Evidence](../etc/evidence/t508-dword.md).
