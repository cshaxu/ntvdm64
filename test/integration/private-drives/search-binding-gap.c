/* Current audited binding header: regress the recorded search bypass, no host writes. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <wchar.h>
#include "compat/include/guest_fs.h"
static DWORD native_attributes(PCWSTR path){return GetFileAttributesW(path);}
static BOOL native_mkdir(PCWSTR path){return CreateDirectoryW(path,NULL);}
#include "compat/include/guest_file_bindings_w.h"
int wmain(int argc,wchar_t **argv)
{
    WCHAR root[2048],ini[2048],found[2048];
    compat_guest_drives *context=NULL;
    DWORD attributes,length,error,mapped_attributes,mapped_search;int result=1;
    WCHAR name[64],guest[80];HANDLE file;
    if(argc!=2)return 64;
    if(native_attributes(L"C:\\Windows\\win.ini")==INVALID_FILE_ATTRIBUTES)return 65;
    swprintf_s(root,2048,L"%ls\\root",argv[1]);
    swprintf_s(ini,2048,L"%ls\\ntvdm64.ini",argv[1]);
    if(!native_mkdir(root) || !WritePrivateProfileStringW(L"Drives",L"C",root,ini))return 66;
    error=compat_guest_drives_open(ini,&context);
    if(error)return 67;
    compat_guest_fs_bind(context);
    attributes=GetFileAttributesW(L"C:\\Windows\\win.ini");
    error=GetLastError();
    length=SearchPathW(L"C:\\Windows",L"win.ini",NULL,2048,found,NULL);
    printf("attributes=%08lx attribute-error=%lu search-length=%lu\n",attributes,error,length);
    if(length && length<2048)wprintf(L"search-result=%ls\n",found);
    swprintf_s(name,64,L"DRVSEARCH-%lu.EXE",GetCurrentProcessId());
    swprintf_s(guest,80,L"C:\\%ls",name);
    if(native_attributes(guest)!=INVALID_FILE_ATTRIBUTES)goto done;
    file=CreateFileW(guest,GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
    if(file==INVALID_HANDLE_VALUE)goto done;
    CloseHandle(file);
    mapped_attributes=GetFileAttributesW(guest);
    mapped_search=SearchPathW(L"C:\\",name,NULL,2048,found,NULL);
    printf("mapped-attributes=%08lx mapped-search=%lu\n",mapped_attributes,mapped_search);
    if(attributes!=INVALID_FILE_ATTRIBUTES || length ||
        mapped_attributes==INVALID_FILE_ATTRIBUTES || !mapped_search || wcscmp(found,guest))goto done;
    if(compat_guest_drives_set_directory(context,L"C:\\"))goto done;
    if(!SearchPathW(NULL,name,NULL,2048,found,NULL) || wcscmp(found,guest))goto done;
    if(!SetEnvironmentVariableW(L"PATH",L"C:\\"))goto done;
    if(compat_guest_drives_set_directory(context,L"O:\\"))goto done;
    if(!SearchPathW(NULL,name,NULL,2048,found,NULL) || wcscmp(found,guest))goto done;
    compat_guest_fs_bind(NULL);
    if(!SearchPathW(L"C:\\Windows",L"win.ini",NULL,2048,found,NULL))goto done;
    puts("SEARCH_BINDING masked-host explicit mapped-cwd mapped-PATH no-map=PASS");result=0;

done:
    compat_guest_fs_bind(NULL);compat_guest_drives_close(context);
    return result;
}
