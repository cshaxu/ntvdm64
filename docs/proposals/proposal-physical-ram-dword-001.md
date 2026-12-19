# Physical RAM DWORD access

Adopt the approved SoftPC 5fd3cba7 change at the physical CPU boundary.
Qualify contiguous ordinary RAM after address masking. Keep the word
dispatch for non-RAM and boundary cases. Do not change x87 or providers.
Verify all three hunks, the registered CPU regressions and the full
layered delivery. Record the XP census and separate microbenchmark cost
from application performance. [Evidence](../etc/evidence/t508-dword.md).
