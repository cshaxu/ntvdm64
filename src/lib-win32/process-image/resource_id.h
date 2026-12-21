#pragma once
#include <windows.h>
#include <string.h>

/* RCDATA identity of the calling image. The caller chooses the resource.
 * The borrowed bytes remain valid only while the module remains loaded. */
static __inline const BYTE *win32_resource_id(HMODULE image,PCWSTR name)
{
    HRSRC data=FindResourceW(image,name,MAKEINTRESOURCEW(10));
    if(!data || SizeofResource(image,data)!=sizeof(GUID))return NULL;
    return LockResource(LoadResource(image,data));
}

static __inline const BYTE *win32_local_resource_id(PCWSTR name)
{
    static const GUID empty={0};
    HMODULE self;
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
        GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,(PCWSTR)&empty,&self))return NULL;
    const BYTE *id=win32_resource_id(self,name);
    if(id && memcmp(id,&empty,sizeof(empty)))return id;
    SetLastError(ERROR_INVALID_DATA);
    return NULL;
}

static __inline DWORD win32_match_resource_id(PCWSTR name,PCWSTR path)
{
    const BYTE *local=win32_local_resource_id(name);
    if(!local)return GetLastError();
    HMODULE image=LoadLibraryExW(path,NULL,LOAD_LIBRARY_AS_IMAGE_RESOURCE|LOAD_LIBRARY_AS_DATAFILE);
    if(!image)return GetLastError();
    const BYTE *peer=win32_resource_id(image,name);
    BOOL match=peer && !memcmp(peer,local,sizeof(GUID));
    FreeLibrary(image);
    return match ? ERROR_SUCCESS : ERROR_REVISION_MISMATCH;
}
