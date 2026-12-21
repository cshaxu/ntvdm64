# Non-MVDM source subset

The production tree retains XP resource definitions common.ver and ntverp.h,
the PIF layout and the DLC and RAP declarations needed by the redirector.
All files are ordered subsets. The redirector composes the XP declarations
with the private layout adapter. Base clients use the private declarations
directly.

See the [compatibility bindings](../compat/README.md) for runtime ownership.
The previous source archive under build is temporary and must never be
used to satisfy a missing declaration, object or test dependency.
