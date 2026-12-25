#pragma once
#include <windows.h>
#define SmbGetUshort(p) (*(UNALIGNED WORD *)(p))
#define SmbPutUshort(p,v) (*(UNALIGNED WORD *)(p)=(WORD)(v))
#define SmbPutUlong(p,v) (*(UNALIGNED DWORD *)(p)=(DWORD)(v))
#define SmbMoveUshort(dst,src) memcpy((dst),(src),sizeof(WORD))
#define SmbMoveUlong(dst,src) memcpy((dst),(src),sizeof(DWORD))
#define SmbGetUlong(p) (*(UNALIGNED DWORD *)(p))
