#pragma once
#include "lib-win32/process-image/resource_id.h"
#include <wchar.h>
static __inline HMODULE WINAPI mvdm_package_load(PCSTR image)
{
    static const char *const names[]={"WOW32","VDMREDIR","VCDEX","VJOY","NTVDMD"};
    PCSTR leaf=image,sep;
    while((sep=strpbrk(leaf,"\\/:"))!=NULL)leaf=sep+1;
    for(unsigned i=0;i<ARRAYSIZE(names);i++){
        size_t count=strlen(names[i]);
        if(_strnicmp(names[i],leaf,count))continue;
        if(leaf[count] && _stricmp(".dll",leaf+count))continue;
        WCHAR path[MAX_PATH];
        DWORD n=GetModuleFileNameW(NULL,path,MAX_PATH);
        if(!n)return NULL;
        WCHAR *tail=n<MAX_PATH?wcsrchr(path,L'\\'):NULL;
        if(!tail || tail-path+count+6>MAX_PATH){
            SetLastError(ERROR_BAD_PATHNAME);
            return NULL;
        }
        for(size_t j=0;j<count;j++)*++tail=names[i][j];
        memcpy(tail+1,L".DLL",sizeof(L".DLL"));
        DWORD rc=win32_match_version(path);
        if(!rc)return LoadLibraryW(path);
        SetLastError(rc);
        return NULL;
    }
    return LoadLibraryA(image);
}
#undef LoadLibrary
#define LoadLibrary mvdm_package_load
