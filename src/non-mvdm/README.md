# Non-MVDM source subset

The production tree retains the XP PIF file layout and redirector DLC and RAP
declarations. Host version resources use the Windows SDK.
All files are ordered subsets. The redirector composes the XP declarations
with the private layout adapter. Base clients use the private declarations
directly.

See the [compatibility bindings](../compat/README.md) for runtime ownership.
The previous source archive under build is temporary and must never be
used to satisfy a missing declaration, object or test dependency.
