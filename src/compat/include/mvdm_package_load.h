#pragma once
#include "lib-win32/process-image/resource_id.h"
#include <wchar.h>

/* Only the shipped VDM modules are relative to the worker image.
 * Preserve native LoadLibrary semantics for other installable VDDs. */
static __inline HMODULE WINAPI mvdm_package_load(PCSTR name)
{
    static const char *const modules[]={"NTVDMD","WOW32","VDMREDIR","VCDEX","VJOY"};
    PCSTR base=name;
    for (PCSTR p=name;*p;++p)
        if (*p=='\\' || *p=='/' || *p==':') base=p+1;
    for (unsigned i=0;i<ARRAYSIZE(modules);++i) {
        size_t n=strlen(modules[i]);
        if (_strnicmp(base,modules[i],n) || (base[n] && _stricmp(base+n,".dll"))) continue;
        WCHAR path[MAX_PATH],*file;
        DWORD length=GetModuleFileNameW(NULL,path,ARRAYSIZE(path));
        if (!length) return NULL;
        if (length>=ARRAYSIZE(path) || !(file=wcsrchr(path,L'\\')) ||
            (size_t)(file-path)+1+n+5>ARRAYSIZE(path)) {
            SetLastError(ERROR_BAD_PATHNAME);
            return NULL;
        }
        ++file;
        for (size_t j=0;j<n;++j) file[j]=(WCHAR)modules[i][j];
        memcpy(file+n,L".DLL",sizeof(L".DLL"));
        DWORD error=win32_match_resource_id(L"NTVDM_PACKAGE_ID",path);
        if (error) { SetLastError(error); return NULL; }
        return LoadLibraryW(path);
    }
    return LoadLibraryA(name);
}

#undef LoadLibrary
#define LoadLibrary mvdm_package_load
