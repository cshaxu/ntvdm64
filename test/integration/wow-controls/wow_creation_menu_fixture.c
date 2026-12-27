#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"failed %d\n",__LINE__);exit(1);}}while(0)
static int mode,unlocks,frees;
static HANDLE find(HANDLE h,LPCSTR type,LPCSTR name,WORD language)
{
    CHECK(h==(HANDLE)1&&type==RT_MENU&&!language);
    CHECK(IS_INTRESOURCE(name)?LOWORD(name)==101:!strcmp(name,"Name"));
    return mode==1?NULL:(HANDLE)2;
}
static HANDLE load(HANDLE h,HANDLE r){CHECK(h==(HANDLE)1&&r==(HANDLE)2);return mode==2?NULL:(HANDLE)3;}
static LPSTR lock(HANDLE r,HANDLE h){CHECK(r==(HANDLE)3&&h==(HANDLE)1);return mode==3?NULL:"data";}
static BOOL unlock(HANDLE r,HANDLE h){CHECK(r==(HANDLE)3&&h==(HANDLE)1);++unlocks;return TRUE;}
static BOOL release(HANDLE r,HANDLE h){CHECK(r==(HANDLE)3&&h==(HANDLE)1);++frees;return TRUE;}
typedef struct {
    HANDLE (*pfnFindResourceEx)(HANDLE,LPCSTR,LPCSTR,WORD);
    HANDLE (*pfnLoadResource)(HANDLE,HANDLE);
    LPSTR (*pfnLockResource)(HANDLE,HANDLE);
    BOOL (*pfnUnlockResource)(HANDLE,HANDLE);
    BOOL (*pfnFreeResource)(HANDLE,HANDLE);
} PFNWOWHANDLERSIN;
typedef struct {PFNWOWHANDLERSIN callbacks;} compat_wow_state;
static compat_wow_state *compat_wow_active(void){
    static compat_wow_state state={{find,load,lock,unlock,release}};
    return mode?&state:NULL;
}
static HMENU wow_user_load_menu_indirect(const MENUTEMPLATE *bytes)
{
    CHECK(!strcmp((LPCSTR)bytes,"data"));return mode==4?NULL:CreateMenu();
}
#include "creation-menu.inc"
int __cdecl main(void)
{
    for(mode=0;mode<7;++mode){
        HMENU menu=compat_wow_class_menu((HINSTANCE)1,mode==6?"Name":MAKEINTRESOURCEA(101));
        CHECK(!!menu==(mode>4));
        if(menu)CHECK(DestroyMenu(menu));
    }
    CHECK(unlocks==3&&frees==4);
    puts("WOW_CREATION_MENU errors=0 loads=5 unlocks=3 frees=4");
    return 0;
}
