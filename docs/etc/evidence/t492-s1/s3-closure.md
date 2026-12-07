## T492 S3 closure

The remaining PowerShell diagnostic was replaced by the Node nested lifecycle
runner. Its explicit per-process exit, actual recovery output, fresh MEM,
and optional surviving worker snapshot checks remain available. See the
[coverage and final run receipt](s3-powershell-closure.json).

All 437 PowerShell entries in the S3 baseline have been handled and the
tracked tree has zero PS1 files. The caller audit found references only in
negative setup checks, which assert that generated launchers are independent
of PowerShell. The retired script had no maintained Full or CI caller.

The strict historical nested diagnostics still expose a Console-close race
and an outer-target cleanup difference. Those are recorded test outcomes.
The script conversion does not certify the product behavior of those cases.
S4 measures runtime cost against the same test inputs. Final Full remains
due after S5.
