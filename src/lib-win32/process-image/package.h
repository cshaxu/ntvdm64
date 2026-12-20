#ifndef WIN32_PROCESS_IMAGE_PACKAGE_H
#define WIN32_PROCESS_IMAGE_PACKAGE_H
#include <windows.h>
#include <string.h>

#define WIN32_PACKAGE_RESOURCE L"NTVDM_PACKAGE_ID"

static __inline const BYTE *win32_package_id(HMODULE image)
{
    HRSRC item=FindResourceW(image,WIN32_PACKAGE_RESOURCE,MAKEINTRESOURCEW(10));
    HGLOBAL data=item && SizeofResource(image,item)==sizeof(GUID) ? LoadResource(image,item) : NULL;
    return data ? (const BYTE *)LockResource(data) : NULL;
}

static __inline const BYTE *win32_local_package_id(void)
{
    static const BYTE empty[sizeof(GUID)]={0};
    HMODULE module;
    const BYTE *id;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            (LPCWSTR)(ULONG_PTR)&win32_local_package_id,&module)) return NULL;
    id=win32_package_id(module);
    if (!id || !memcmp(id,empty,sizeof(empty))) {
        SetLastError(ERROR_INVALID_DATA);
        return NULL;
    }
    return id;
}

/* Inspect the peer's resource without executing its entry point. */
static __inline DWORD win32_package_check_image(PCWSTR path)
{
    const BYTE *self=win32_local_package_id(),*peer;
    HMODULE file;
    DWORD error;
    if (!self) return GetLastError();
    file=LoadLibraryExW(path,NULL,LOAD_LIBRARY_AS_DATAFILE | LOAD_LIBRARY_AS_IMAGE_RESOURCE);
    if (!file) return GetLastError();
    peer=win32_package_id(file);
    error=peer && !memcmp(peer,self,sizeof(GUID)) ? ERROR_SUCCESS : ERROR_REVISION_MISMATCH;
    FreeLibrary(file);
    return error;
}
#endif
