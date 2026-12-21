# Non-MVDM source subset

The production tree retains the resource definitions common.ver and
ntverp.h under public/sdk/inc and the PIF layout under
public/internal/shell/inc. Resource compilation and installation tools
consume these definitions. They do not supply a second USER or GDI runtime.

The two base/win32/inc headers forward existing include spellings to the
private declarations selected by the compiler. Count them as project glue
when comparing with the original source subset.

See the [compatibility bindings](../compat/README.md) for runtime ownership.
The previous source archive under build is temporary and must never be
used to satisfy a missing declaration, object or test dependency.
