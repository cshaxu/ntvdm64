# S27 P2 current necessity review

Files3-6 in frozen DIR order; no product changes. Each raw original comparison
was inspected. No #error or #line changes. Original diagnostic mapping is not
used to justify any retained difference. Existing approvals remain scoped to
the unchanged code, not a permission to grow it.

| File | IDs | Before / after points/lines | Current necessity |
| --- | --- | --- | --- |
| dbgdll/module.c | X00024 | 1/2 -> 1/2 | Caller uses WINAPI; actual DLL map _xxxDbgNotifyNewTask@8. |
| dbgdll/segment.c | X00026 | 1/2 -> 1/2 | Seven-argument WINAPI caller; map _xxxDbgSegmentNotice@28. |
| dos/command/cmdconf.c | X00035,X00037 | 2/4 -> 2/4 | Loaded package root is consumed to form guest SHELL/COUNTRY/COMMAND paths; host Windows root is a different installation. |
| dos/command/cmdenv.c | X00042,X08217,X08218 | 3/16 -> 3/16 | Modern USERENV ordinal is unrelated; original guest loader reads initial SYSTEMROOT; package-root projection occurs once before original size negotiation. |

The two DLL annotations preserve actual stack cleanup. Restoring all DLL
sources to /Gz previously fails real cdecl CCPU imports; current consumer and
provider bindings remain the same. Adding ABI wrappers would move/increase
complexity rather than remove the boundary.

cmdconf's typed B header is needed for the directory provider; its adjacent
#line maintains mapping for that necessary insertion, not an independent
reason to retain code. Both excluded DBG bodies retain original conditions.

For cmdenv the host USERENV SHA remains
23f8e1856359177a27c25dbd89461cd9f7603cbfdf39ed356d367bbcdd51623d.
The previous export report therefore still proves ordinal125 is
ForceSyncFgPolicy, not GetSystemTempDirectoryA. By-name lookup retains the
original fallback when the expected function is absent. The original WOW
ldboot reads SYSTEMROOT before the first submitted Win16 task; the existing
projection only replaces the finished initial guest buffer. Allocation kind,
failure cleanup,32KiB limit and original query/copy flow are unchanged.

Evidence: [original ABI review](../t485-s1/s23-dbgdll-abi.md),
[small DLL units](../t485-s1/s23-dbgdll-small-files.md),
[USERENV](../t485-s1/s23-cmdenv-review.md),
[environment simplification and guest acceptance](../t485-s1/s23-command-lines-review.md).
[Receipt](p2-result.json) records current hashes and finite validation scope.
No new exception-runtime or environment-runtime coverage is claimed.

Progress6/237files,30/1809points;231files remain. Current and cumulative
delta0points/0lines; total1809points/33096lines. Next cmdexec.c.

## Separate publication consistency observation

Comparing all75 archive entries to their O:/WINNT paths gives66 exact and9
different/missing: autoexec.nt,config.nt,MOUSE.DRV,CTL3DV2.DLL,LANMAN.DRV,
NETAPI.DLL,VDMEXTS.DLL,VCDEX.DLL,SETVER.EXE. This is an initial observation,
not nine confirmed defects. Trace configuration/product/addon overlays and
publication selection before changing anything. Preserve the owner's install.
