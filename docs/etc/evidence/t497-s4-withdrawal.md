# T497 S4 withdrawal before admission

During S1 the owner removed the shared NXVM component from the audit
and retained S5 for the shared Win32 primitives. This disposition preserves
the existing numbers. S4 has no implementation, tests or delivery claim.

The [NXVM import](../../../src/lib-nxvm/README.md) is shared with SoftPC.
Keep its imported sources and upstream tests outside all three review groups.
The [Win32 library](../../../src/lib-win32/README.md) remains in S5 and
the layer A review. Local consumer code and its tests stay in scope.
