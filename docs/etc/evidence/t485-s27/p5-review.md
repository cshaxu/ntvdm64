# S27 P5: ordered files 8-10

No product edits. All three current source hashes match the latest raw-byte
census and their pinned XP blobs were read again. No new build or runtime pass
is claimed. P4 package delivery remains valid.

## src/mvdm-host/dos/command/cmdkeyb.c

X00063: 1points/5lines unchanged; delta0/0.

Two original directory consumers locate packaged KB16.COM and fallback KEYBOARD.SYS; original registry reads must honor the existing package NTVDM.REG view, including AlternativeKDFs and keyboard mappings. Keep original selection/parsing; no global host installation mutation.

## src/mvdm-host/dos/command/cmdmisc.c

X00064, X00065, X00067, X00068, X00069, X00070: 6points/27lines unchanged; delta0/0.

GetNextVDMCommand is offered MAX_PATH+1 writable bytes, requiring matching storage. Current-directory output uses logical guest range writes; its root branch must commit before updating the environment. GetEnvironmentVariableOem returns required size only when greater than capacity; success length excludes NUL, so the original strict greater-than check is retained.

## src/mvdm-host/dos/dem/dem.c

X00072, X00074: 2points/4lines unchanged; delta0/0.

Original demLoadDos appends ntdos.sys to pszDefaultDOSDirectory and opens it; BIOS lookup also derives from that root. Loaded standalone package system32 is distinct from host Windows. Keep one typed source substitution, not a global Windows-directory override.

## First-principles checks

cmdkeyb.c's two directory calls are at the KB16 launch path and LocateKDF
fallback. The REG_STR_WOW key is SYSTEM/CurrentControlSet/Control/Wow;
the existing registry provider admits this root and the two DosKeyb roots,
and reads package system32/NTVDM.REG. Removing the binding would bypass
package configuration. One include plus the shared directory substitution
preserves the original algorithms without introducing per-call adapters.

cmdmisc.c offers VDMInfo.CurDirectoryLen=MAX_PATH+1 at the actual server-copy
boundary. Its original 68-byte array cannot fulfill that capacity contract.
Shrinking the advertised capacity would instead reject otherwise admitted
host directories. The single array extent correction avoids that change.
The guest-output changes have the same distinct-page translation requirement
established in cmdexec; native address increment is not guest linear access.
The two copy sites preserve original early-return/SetEnvironmentVariable
ordering. Combining them by moving original control flow or introducing a
second helper does not restore original code or reduce implementation work.

The apparent >= correction is specifically rejected after following the
actual GetEnvironmentVariableOem provider in oemuni/process.c: it calculates
OEM required bytes, returns them only when greater than nSize, otherwise
converts and returns OemString.Length excluding NUL. Native Win32 API shorthand
is not a substitute for this actual contract. No speculative fix was applied.

dem.c's value is consumed in demmisc.c by demLoadDos (NTDOS and BIOS paths),
not merely by a test or another arbitrary adapter. The B directory provider
derives system32 from the loaded product image and retains buffer-size return
semantics. Restoring the host OS directory would select a different package.

No #error or #line edits. Excluded DBG code remains excluded under its original
condition; diagnostic line mapping is not a reason for retaining adaptations.
Completed10/237files,54initial points examined;227files remain. Cumulative
source reduction3points/8lines. Global1806points/33088lines, unchanged this batch.
Next file: dos/dem/demgset.c. [Receipt](p5-result.json).
