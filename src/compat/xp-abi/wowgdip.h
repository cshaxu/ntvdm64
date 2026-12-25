#pragma once
#include <wingdi.h>
DWORD WINAPI GetGlyphOutlineWow(HDC,UINT,UINT,LPGLYPHMETRICS,DWORD,LPVOID,const MAT2 *);
#pragma comment(linker,"/alternatename:_GetGlyphOutlineWow@28=_GetGlyphOutlineWow")
