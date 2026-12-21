#pragma once
#include <wingdi.h>
#include <winddi.h>
#include <prntfont.h>
BOOL WINAPI GetETM(HDC,EXTTEXTMETRIC *);
#pragma comment(linker,"/alternatename:_GetETM@8=_GetETM")
static inline BOOL IS_ANY_DBCS_CHARSET(BYTE c)
{
    return c==SHIFTJIS_CHARSET || c==HANGEUL_CHARSET || c==JOHAB_CHARSET ||
           c==GB2312_CHARSET || c==CHINESEBIG5_CHARSET;
}
