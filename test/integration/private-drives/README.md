# Guest drive fixtures

T520 removed host drive redirection. The old launch recipes at 5474e97953
assumed that C: and D: pointed at disposable directories. On current NTDOS
they can refer to real user files. Do not run those recipes.

Use the [registered suites](../../README.md) for NTDOS on L1, original DOS
and Windows 3.x on L4, and Windows 9x on L5. L4 and L5 use VDMBOOT and
VDMFAT. Neither depends on a host drive profile.

The guest tree copier and setup VxD helpers have separate consumers.
See the [retired driver archive](../../../docs/etc/evidence/t521-s1.md).
