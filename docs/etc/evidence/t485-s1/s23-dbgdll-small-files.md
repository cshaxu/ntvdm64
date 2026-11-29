# S23 module, resource and segment reviews

Fixed XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89; original identities
are in s22-files.csv. Review follows DIR order after excptn.c.

| File / point | Before | After | Conclusion |
| --- | --- | --- | --- |
| dbgdll/module.c X00024, XP147 |1point/2lines|1point/2lines|Pending explicit WINAPI retention.|
| dbgdll/ntvdmd.rc X00025 |1point/20lines|0points/0lines|Restore raw XP LF bytes.|
| dbgdll/segment.c X00026, XP180 |1point/2lines|1point/2lines|Pending explicit WINAPI retention.|

module.c changes only xxxDbgNotifyNewTask's declaration. dbg/dbg.c's actual
consumer uses VOID (WINAPI *)(LPVOID,UINT), and the built DLL map binds
_xxxDbgNotifyNewTask@8. segment.c changes only xxxDbgSegmentNotice's
declaration; its actual consumer uses WINAPI for seven parameters, and the
DLL binds _xxxDbgSegmentNotice@28. Removing annotations under /Gd changes
callee stack cleanup; the rejected global /Gz import-ABI experiment is
documented in [the first review](s23-dbgdll-abi.md). Keep the existing two
annotations as the minimum proposed residuals, pending owner disposition.
Neither file gains a shim or source change. No new runtime verification is
claimed, and neither file is counted as restored.

The resource file differs only in ten CRLF endings. Normalize both inputs
for comparison, assert equality, then write the raw Git object unchanged.
Before SHA2565ee96364af75313e9839ce694a4b52d5e3b86a6dea0ac7dc3dbfb19301f5ea64;
after SHA2569c9b6ca8e4fb4bc8403e2b8178a5cc7554e5e544deede30c9370a449a3aaf297.
The resulting file is byte-identical, including the original control-Z EOF.
No includes, resource definitions, conditionals or logical lines change.
This is the permitted format-only accumulation; it does not require a new
product build/publication or runtime test. The P1 package remains installed.

Completed5/429 initial host differing files,26/7321 initial points. Necessary
pending25; one format point locally restored; no approved retains. Remaining
initial unaudited7295. Cumulative reduction1point/20lines. The delivered IRQ
fix stays separate. Current non-guest totals1340files,802byte-identical,
813nonerror-identical,527different,8202points/45649lines. This batch delta
0/+1/+1/-1/-1/-20; no guest change. No #error or #line change in these files.
