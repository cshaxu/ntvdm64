# T497 S4 withdrawal before admission

During S1 the owner removed the shared NXVM component from the audit
and retained S5 for the shared Win32 primitives. This disposition preserves
the existing numbers. S4 has no implementation, tests or delivery claim.

The former NXVM import was shared with SoftPC until [T514](t514-s1.md).
Keep its imported sources and upstream tests outside all three review groups.
The [Win32 library](../../../src/lib-win32/README.md) remains in S5 and
the layer A review. Local consumer code and its tests stay in scope.
