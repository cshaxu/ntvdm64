#pragma once
#include <windows.h>
int __cdecl mvdm_softpc_protected_segment(USHORT,ULONG *,ULONG *,ULONG *);
int __cdecl mvdm_softpc_protected_address(USHORT,ULONG,ULONG *);
int __cdecl mvdm_softpc_effective_address(USHORT,ULONG,ULONG *);
ULONG c_effective_addr(USHORT,ULONG);
ULONG effective_addr(USHORT,ULONG);
