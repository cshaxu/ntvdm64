# TMRCMP98.DLL

Independently authored MSVC x86 /MT VDD, loaded in the worker by TMRCMP98.386.
It uses existing setEAX/setEDX stdcall and setCF cdecl exports; no new host API,
BOP number, guest memory mapping, background thread or callback is introduced.

TmrInit (stdcall) initializes a worker-local QueryPerformanceCounter epoch once.
TmrRead (stdcall) returns elapsed 1193180-Hz ticks in EDX:EAX with carry clear.
Invalid frequency/origin, query failure, backward samples and arithmetic
overflow return the last accepted value with carry set. A failed initialization
may be retried; a successful initialization never resets an active epoch.

Conversion splits seconds and remainder and checks both multiplication ranges.
No floating point or millisecond rounding is involved. Suspend/resume follows
the host QPC elapsed-time contract; this provider is not a virtual CPU-time clock.
Calls are synchronous on the emulation thread, serialized by the VxD; the DLL
is not a general multi-threaded timing library. Its state ends when unloaded.

Tests cover failed initialization/retry, invalid clocks, repeated init, fractional
conversion, 64-bit results, backward samples, overflow and real DLL loading with
the exported worker setter ABI. Run test/addon/verify-units.mjs or the component
CMake/CTest target via tools/build/addon/tmrcmp98/build.cmd tmrcmp98-contract.
