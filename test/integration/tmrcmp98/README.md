# TMRCMP98 guest witness

probe.c is an authored Win32 guest witness: opens the actual static VxD, records
its six-DWORD diagnostic report, QPF and forty QPC intervals around a fixed BSF
workload. Output is C:\WINDOWS\PATCH\TMRTEST.BIN in the isolated mapped test root.
The output layout is 40 header bytes, an 8-byte frequency and forty pairs of
8-byte signed samples. Opening the device and phase4 are mandatory; reaching
the desktop alone is not driver-load evidence. A zero interval is legal in the
API and is not intrinsically a failed API call.

Compile with MSVC x86 /O1 /Oi /GS- /Zl; link /NODEFAULTLIB /ENTRY:entry@0
/SUBSYSTEM:WINDOWS,5.01 /OSVERSION:4.0 /MACHINE:X86 /DYNAMICBASE:NO /SAFESEH:NO
against kernel32.lib and user32.lib. For this independently authored test image,
set the PE optional-header SubsystemVersion words (offsets 48 and 50) to 4 and 0
after linking; the current linker cannot emit that older subsystem declaration.
Do not alter any original guest image. Run only in an isolated installation.

See docs/etc/evidence/t495-s5-tmrcmp98.md for final package and native desktop
observations. This probe does not test IRQ0 delivery, suspend or long-term drift.
