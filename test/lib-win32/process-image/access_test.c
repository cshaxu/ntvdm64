#include "lib-win32/process-image/native_image_interface.h"
#include <stdio.h>
#include <wchar.h>
#include <string.h>
#define LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(x) do { if (!(x)) { fprintf(stderr,"IMAGE_ACCESS_FAIL line=%d error=%lu\n",__LINE__,GetLastError()); return 1; } } while (0)
static int lib_win32_process_image_test_identity(void);
int main(void)
{
    WCHAR path[MAX_PATH+32];
    DWORD machine, subsystem;
    HANDLE self=GetCurrentProcess();
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_native_process_path(NULL,path,ARRAYSIZE(path))==ERROR_INVALID_HANDLE && !*path);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_native_process_path(self,path,2)==ERROR_INSUFFICIENT_BUFFER && !*path);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_native_process_image(NULL,&machine,&subsystem)==ERROR_INVALID_HANDLE);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(!machine && !subsystem);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(!lib_win32_process_image_native_process_image(self,&machine,&subsystem));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(machine==(sizeof(void *)==8 ? IMAGE_FILE_MACHINE_AMD64 : IMAGE_FILE_MACHINE_I386));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(subsystem==IMAGE_SUBSYSTEM_WINDOWS_CUI);
    DWORD count=GetModuleFileNameW(GetModuleHandleW(L"kernel32.dll"),path,ARRAYSIZE(path));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(count && count<ARRAYSIZE(path));
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_native_image(path,&machine,&subsystem)==ERROR_BAD_EXE_FORMAT);
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(!machine && !subsystem);
    if(lib_win32_process_image_test_identity())return 1;
    puts("IMAGE_ACCESS_PASS");
    return 0;
}

/* No loader or target process needed for unsupported pairs and mismatched resources. */
static WORD lib_win32_process_image_test_host,lib_win32_process_image_test_guest;
static BOOL lib_win32_process_image_test_query(HANDLE process,PUSHORT guest,PUSHORT host)
{
    (void)process;
    *host=lib_win32_process_image_test_host;*guest=lib_win32_process_image_test_guest;
    if(*host)return TRUE;
    SetLastError(ERROR_ACCESS_DENIED);
    return FALSE;
}
#define IsWow64Process2 lib_win32_process_image_test_query
#include "lib-win32/process-image/image.c"

static const char *lib_win32_process_image_test_peer;
static unsigned lib_win32_process_image_test_released;
static BOOL lib_win32_process_image_test_self(DWORD flags,PCWSTR name,HMODULE *out_module)
{
    if(flags!=(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT) ||
       wcscmp(name,L"NTVDM_VERSION"))return FALSE;
    *out_module=(HMODULE)1;
    return TRUE;
}
static HMODULE lib_win32_process_image_test_load(PCWSTR path,HANDLE file,DWORD flags)
{
    if(!file && path && flags==(LOAD_LIBRARY_AS_IMAGE_RESOURCE|LOAD_LIBRARY_AS_DATAFILE))return (HMODULE)2;
    SetLastError(ERROR_FILE_NOT_FOUND);
    return NULL;
}
static HRSRC lib_win32_process_image_test_find(HMODULE m,PCWSTR name,PCWSTR type)
{
    if(type!=MAKEINTRESOURCEW(10) || wcscmp(name,L"NTVDM_VERSION"))return NULL;
    return (HRSRC)(m==(HMODULE)1 ? "519" : lib_win32_process_image_test_peer);
}
static DWORD lib_win32_process_image_test_size(HMODULE m,HRSRC r) { (void)m;return (DWORD)strlen((PCSTR)r); }
static HGLOBAL lib_win32_process_image_test_data(HMODULE m,HRSRC r) { (void)m;return (HGLOBAL)r; }
static LPVOID lib_win32_process_image_test_lock(HGLOBAL h) { return h; }
static void lib_win32_process_image_test_release(HMODULE m) { if(m==(HMODULE)2)++lib_win32_process_image_test_released; }
#define GetModuleHandleExW lib_win32_process_image_test_self
#define LoadLibraryExW lib_win32_process_image_test_load
#define FindResourceW lib_win32_process_image_test_find
#define SizeofResource lib_win32_process_image_test_size
#define LoadResource lib_win32_process_image_test_data
#define LockResource lib_win32_process_image_test_lock
#define FreeLibrary lib_win32_process_image_test_release
#include "lib-win32/process-image/resource_id_interface.h"

static int lib_win32_process_image_test_identity(void)
{
    static const char *const versions[]={NULL,"","51","518","519"};
    WORD machine=42;
    lib_win32_process_image_test_host=0;
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_machine((HANDLE)1,&machine)==ERROR_ACCESS_DENIED && machine==42);
    lib_win32_process_image_test_host=IMAGE_FILE_MACHINE_ARM64;
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_machine((HANDLE)1,&machine)==ERROR_NOT_SUPPORTED && machine==42);
    lib_win32_process_image_test_host=IMAGE_FILE_MACHINE_AMD64;
    lib_win32_process_image_test_guest=IMAGE_FILE_MACHINE_ARM;
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_machine((HANDLE)1,&machine)==ERROR_NOT_SUPPORTED && machine==42);
    lib_win32_process_image_test_released=0;
    LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_match_version(NULL)==ERROR_FILE_NOT_FOUND);
    for(unsigned i=0;i<ARRAYSIZE(versions);i++){
        lib_win32_process_image_test_peer=versions[i];
        DWORD expected=i==ARRAYSIZE(versions)-1 ? ERROR_SUCCESS : ERROR_REVISION_MISMATCH;
        LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_match_version(L"peer")==expected);
        LIB_WIN32_PROCESS_IMAGE_TEST_CHECK(lib_win32_process_image_test_released==i+1);
    }
    return 0;
}
