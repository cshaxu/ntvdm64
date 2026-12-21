#pragma once
#define VdmMapFlat WINAPI VdmMapFlat
#include <um/nt_vdd.h>
#undef VdmMapFlat
#undef VdmUnmapFlat
#undef VdmFlushCache
BOOL VdmFlushCache(USHORT,ULONG,ULONG,VDM_MODE);
#if defined(_M_IX86) && !defined(__cplusplus)
#define try __try
#define except __except
#endif
