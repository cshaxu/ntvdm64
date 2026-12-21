/* Win32 GDI owns the per-task list. Exercise its direct imports in this process. */
#include <windows.h>
#include <stdio.h>
int WINAPI AddFontResourceTracking(LPCSTR,UINT);
int WINAPI RemoveFontResourceTracking(LPCSTR,UINT);
void WINAPI UnloadNetworkFonts(UINT);
#pragma comment(linker,"/alternatename:_AddFontResourceTracking@8=_AddFontResourceTracking")
#pragma comment(linker,"/alternatename:_RemoveFontResourceTracking@8=_RemoveFontResourceTracking")
#pragma comment(linker,"/alternatename:_UnloadNetworkFonts@4=_UnloadNetworkFonts")
int __cdecl main(void)
{
    UINT task = GetCurrentThreadId();
    const char missing[] = "T510-not-a-font.fon";
    if(AddFontResourceTracking(missing,task) || RemoveFontResourceTracking(missing,task))return 1;
#ifdef WOW_FONT_NATIVE_SEARCH
    char path[MAX_PATH];
    if(!GetWindowsDirectoryA(path,MAX_PATH) || strcat_s(path,MAX_PATH,"\\Fonts\\arial.ttf"))return 2;
    if(AddFontResourceTracking(path,task)<=0)return 3;
    if(!RemoveFontResourceTracking(path,task))return 4;
    puts("WOW_FONT_NATIVE_SEARCH_OK");
#else
    UnloadNetworkFonts(task);
    UnloadNetworkFonts(task);
    puts("WOW_FONT_NATIVE_MISSING_AND_UNLOAD_OK");
#endif
    return 0;
}
