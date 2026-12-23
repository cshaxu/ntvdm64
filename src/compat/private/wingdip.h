#pragma once
#include <wingdi.h>
#include <winddi.h>
#include <prntfont.h>
BOOL WINAPI GetETM(HDC,EXTTEXTMETRIC *);
#pragma comment(linker,"/alternatename:_GetETM@8=_GetETM")
static inline BOOL IS_ANY_DBCS_CHARSET(BYTE charset) {
    switch(charset){
    case SHIFTJIS_CHARSET:case HANGEUL_CHARSET:case JOHAB_CHARSET:
    case GB2312_CHARSET:case CHINESEBIG5_CHARSET:return TRUE;
    default:return FALSE;
    }
}
