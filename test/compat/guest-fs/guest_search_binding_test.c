/* Current audited binding header: regress the recorded search bypass, no host writes. */
#define WIN32_LEAN_AND_MEAN
#include <nt.h>
#include <stdio.h>
#include <wchar.h>
#include "compat/include/guest_fs.h"
static DWORD compat_guest_fs_test_native_attributes(PCWSTR path){return GetFileAttributesW(path);}
static BOOL compat_guest_fs_test_native_mkdir(PCWSTR path){return CreateDirectoryW(path,NULL);}
static BOOL compat_guest_fs_test_native_touch(PCWSTR path)
{
    HANDLE file=CreateFileW(path,GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
    return file!=INVALID_HANDLE_VALUE && CloseHandle(file);
}
/* The native fixture calls above use the in-memory SDK. The calls below
 * must go through the production OEM bindings before reaching it. */
#undef CreateFileW
#undef CreateDirectoryW
#undef RemoveDirectoryW
#undef DeleteFileW
#undef SetFileAttributesW
#undef MoveFileExW
#undef GetFileAttributesW
#undef SearchPathW
#undef GetShortPathNameW
#undef GetTempFileNameW
#undef FindFirstFileW
#undef GetVolumeInformationW
#include "compat/include/guest_oem_bindings.h"
int wmain(int argc,wchar_t **argv)
{
    WCHAR root[2048],ini[2048],found[2048],physical[2048];
    compat_guest_fs_drives *context=NULL;
    DWORD attributes,length,error,mapped_attributes,mapped_search;int result=1;
    WCHAR name[64],guest[80],drive[2]={0};
    if(argc!=3 || !argv[2][0] || argv[2][1]!=L':')return 64;
    drive[0]=argv[2][0];
    unit_witness(argv[2]);
    if(compat_guest_fs_test_native_attributes(argv[2])==INVALID_FILE_ATTRIBUTES)return 65;
    swprintf_s(root,2048,L"%ls\\root",argv[1]);
    swprintf_s(ini,2048,L"%ls\\ntvdm64.ini",argv[1]);
    if(!compat_guest_fs_test_native_mkdir(root) || !WritePrivateProfileStringW(L"Drives",L"C",root,ini) ||
        !WritePrivateProfileStringW(L"Drives",drive,root,ini))return 66;
    swprintf_s(name,64,L"DRVSEARCH-%lu.EXE",GetCurrentProcessId());
    swprintf_s(guest,80,L"C:\\%ls",name);
    if(compat_guest_fs_test_native_attributes(guest)!=INVALID_FILE_ATTRIBUTES)return 66;
    swprintf_s(physical,2048,L"%ls\\%ls",root,name);
    if(!compat_guest_fs_test_native_touch(physical))return 66;
    swprintf_s(physical,2048,L"%ls\\other",root);
    if(!compat_guest_fs_test_native_mkdir(physical))return 66;
    error=compat_guest_fs_drives_open(ini,&context);
    if(error)return 67;
    compat_guest_fs_bind(context);
    attributes=GetFileAttributesW(argv[2]);
    error=GetLastError();
    length=SearchPathW(L"C:\\",argv[2],NULL,2048,found,NULL);
    printf("attributes=%08lx attribute-error=%lu search-length=%lu\n",attributes,error,length);
    if(length && length<2048)wprintf(L"search-result=%ls\n",found);
    mapped_attributes=GetFileAttributesW(guest);
    mapped_search=SearchPathW(L"C:\\",name,NULL,2048,found,NULL);
    printf("mapped-attributes=%08lx mapped-search=%lu\n",mapped_attributes,mapped_search);
    if(attributes!=INVALID_FILE_ATTRIBUTES || length ||
        mapped_attributes==INVALID_FILE_ATTRIBUTES || !mapped_search || wcscmp(found,guest))goto done;
    if(!compat_guest_fs_set_current_directory_w(L"C:\\"))goto done;
    if(!SearchPathW(NULL,name,NULL,2048,found,NULL) || wcscmp(found,guest))goto done;
    if(!compat_guest_fs_set_current_directory_w(L"C:\\other"))goto done;
    if(!SetEnvironmentVariableW(L"PATH",L""))goto done;
    if(SearchPathW(NULL,name,NULL,2048,found,NULL))goto done;
    if(!SetEnvironmentVariableW(L"PATH",NULL))goto done;
    if(SearchPathW(NULL,name,NULL,2048,found,NULL))goto done;
    if(!SetEnvironmentVariableW(L"PATH",L"C:\\"))goto done;
    if(!SearchPathW(NULL,name,NULL,2048,found,NULL) || wcscmp(found,guest))goto done;
    compat_guest_fs_bind(NULL);
    if(!SearchPathW(L"C:\\",argv[2],NULL,2048,found,NULL) || _wcsicmp(found,argv[2]))goto done;
    puts("SEARCH_BINDING masked-host explicit mapped-cwd mapped-PATH no-map=PASS");result=0;

done:
    compat_guest_fs_bind(NULL);compat_guest_fs_drives_close(context);
    return result;
}
