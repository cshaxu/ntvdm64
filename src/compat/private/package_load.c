#include "compat/include/mvdm_package_load.h"
#include "lib-win32/process-image/resource_id_interface.h"
#include "compat/include/process_path.h"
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
        WCHAR path[MAX_PATH];
        DWORD rc=compat_image_path(names[i],path);
        if(!rc)rc=lib_win32_process_image_match_version(path);
        if(!rc)return LoadLibraryW(path);
        SetLastError(rc);
        return NULL;
    }
    return LoadLibraryA(image);
}
