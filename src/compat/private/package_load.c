#include "compat/include/mvdm_package_load.h"
#include "lib-win32/process-image/resource_id.h"
#include "lib/base/process_interface.h"
#include "lib/base/text_interface.h"

HMODULE WINAPI mvdm_package_load(PCSTR image)
{
    static const char *const names[]={"WOW32.DLL","VDMREDIR.DLL","VCDEX.DLL","VJOY.DLL","NTVDMD.DLL"};
    PCSTR leaf=image,sep;
    while((sep=strpbrk(leaf,"\\/:"))!=NULL)leaf=sep+1;
    for(unsigned i=0;i<ARRAYSIZE(names);i++){
        size_t stem=strlen(names[i])-4;
        if(_strnicmp(names[i],leaf,stem))continue;
        if(leaf[stem] && !lib_base_text_ascii_equal(".dll",leaf+stem))continue;
        char utf8[3*MAX_PATH];
        WCHAR path[MAX_PATH];
        lib_status status=lib_base_process_adjacent(utf8,sizeof utf8,names[i]);
        if(status || !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,utf8,-1,path,MAX_PATH)){
            SetLastError(status==LIB_STATUS_NO_MEMORY?ERROR_NOT_ENOUGH_MEMORY:ERROR_BAD_PATHNAME);
            return NULL;
        }
        DWORD rc=win32_match_version(path);
        if(!rc)return LoadLibraryW(path);
        SetLastError(rc);
        return NULL;
    }
    return LoadLibraryA(image);
}
