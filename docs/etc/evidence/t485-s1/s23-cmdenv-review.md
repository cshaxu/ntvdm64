# S23 cmdenv.c modern USERENV boundary

Point X00042, original589,1point/2lines. Fixed XP SP1
a2f6d7c93aa4f11efc51147566d5961c59a8ef89. The original definition uses
ordinal125 to resolve GetSystemTempDirectoryA; current source uses the
already-existing szGetSystemTempDirectory string instead. No new fallback
or temporary-directory algorithm is introduced.

Rechecked the actual x86 host provider rather than relying on the earlier
H002 conclusion: dumpbin /exports C:/Windows/SysWOW64/userenv.dll reports
ordinal125 ForceSyncFgPolicy, ordinal126 FreeGPOListA, and no named
GetSystemTempDirectoryA. Provider SHA256:
23F8E1856359177A27C25DBD89461CD9F7603CBFDF39ED356D367BBCDD51623D.
The consuming function pointer is BOOL (WINAPI *)(LPSTR,LPDWORD). Restoring
the raw ordinal would resolve the unrelated policy function and invoke it
as that directory API. Do not execute a deliberately mismatched provider
merely to demonstrate a failure already established by its export identity.

By-name lookup fails normally on this provider and continues through the
existing original cmdGetSystemrootTemp _SYSTEMROOT fallback. The earlier
_ROOTDRIVE check, buffer ownership and FreeLibrary remain original. Keeping
the exact name also allows a provider exporting the expected function to be
used without assuming XP ordinal stability on newer systems. No equivalent
smaller raw-original implementation avoids the wrong ordinal lookup.

Conclusion: retain the single minimal call-argument adaptation pending owner
decision, supported by a real modern-system DLL boundary. Source, #error,
logical lines and package unchanged. Before/after1point/2lines, delta0/0.
This is static export/ABI evidence, not a new runtime test or a claim that
every system temporary-directory branch was exercised.

Progress9/429 initial host differing files,42/7321 initial points;
restored14, approved retains0, pending28, initial unaudited7279.
Cumulative audit reduction14points/33lines. Product remains P1 runtime1.
The side session owns the concurrent nt_sbdsp.c repair and its delivery;
no build/publication is launched by this documentation-only audit step.
