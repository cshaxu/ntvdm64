# S23 P80 VCDEX loader entry

Ordered file323: vdd/mscdex/vdd/vcdex.c. X06186 is its only difference,
1point/2lines, unchanged. [Identity and compilation proof](s23-vcdex-points.json).

The original entry is BOOL VDDInitialize(HANDLE,DWORD,LPVOID). The actual
profile18 command uses the x86 compiler's cdecl default. Compiling the pinned
original and current bytes with identical product parameters both returns0.
The original object exposes _VDDInitialize and both return paths emit ret;
current WINAPI exposes _VDDInitialize@12 and both paths emit ret 0Ch. This is
the Windows DLL loader's three-argument stdcall ABI, not a requirement invented
by the local /entry spelling. Removing WINAPI therefore changes stack cleanup
at the external loader boundary. No failing live-process run is claimed.

An explicit convention on this one entry is narrower than changing default
calling conventions for every function/callback in the translation unit.
Moving it into a forced macro, wrapper or shim conceals or enlarges the same
adaptation. Original initialization body remains intact. No #error or #line
differences exist in this file. Keep this minimal residual pending owner decision.

Source unchanged. Actual compile command, objects, symbols and disassembly are
recorded in build/t485-s23/p80/vcdex-*; no product publication is claimed here.
Local audit complete3 files, delivery remains320/429. Pending888. Batch reduction
remains4points/4lines; global1340/797byte-identical/1009nonerror-identical/
331different,2910points/40063lines. Cumulative including local5385/7016.

## Final P80 delivery

Cached build0, dual26 hashes and Full32/32 passed on the final package.
[Receipt](s23-p80-result.json) supersedes local pending-delivery status above.
330/429 delivered; global2891points/40044lines; batch-23points/-23lines.
