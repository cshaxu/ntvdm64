/* Link the actual OEM translation units. No API-renaming macros in this test.
 * Writes use a drive absent from the host, so a missed binding cannot create
 * test files on an existing host drive. C is additionally checked read-only. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <oemuni.h>
#include "compat/include/guest_fs.h"

#define CHECK(x) do { if(!(x)) { printf("OEM_BOUNDARY_FAIL line=%u error=%lu\n",__LINE__,GetLastError()); goto done; } } while(0)
static DWORD failed_context(void *argument,compat_guest_fs_drives **output)
{
    (void)argument;*output=NULL;return ERROR_INVALID_STATE;
}
int main(void)
{
    WCHAR cwd[MAX_PATH],after[MAX_PATH],backing[MAX_PATH],ini[MAX_PATH],text[1024],witness[MAX_PATH];
    CHAR directory[32],name[MAX_PATH],short_name[MAX_PATH],temp[MAX_PATH],*part;
    compat_guest_fs_drives *context=NULL;
    HANDLE file=INVALID_HANDLE_VALUE,find=INVALID_HANDLE_VALUE;
    WIN32_FIND_DATAA data;
    BY_HANDLE_FILE_INFORMATION expected_id,actual_id;
    DWORD mask=GetLogicalDrives(),count,serial;int drive,result=1,length;
    char bytes[4];
    for(drive=25;drive>=3 && (mask&(1u<<drive));--drive){}
    CHECK(drive>=3);
    CHECK(GetCurrentDirectoryW(MAX_PATH,cwd));
    CHECK(swprintf_s(backing,MAX_PATH,L"%ls\\backing",cwd)>0);
    CHECK(CreateDirectoryW(backing,NULL));
    CHECK(swprintf_s(ini,MAX_PATH,L"%ls\\ntvdm64.ini",cwd)>0);
    length=swprintf_s(text,1024,L"\xfeff[Drives]\r\nC=%ls\r\n%lc=%ls\r\n",backing,L'A'+drive,backing);
    CHECK(length>0);
    file=CreateFileW(ini,GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE);
    CHECK(WriteFile(file,text,(DWORD)length*sizeof(WCHAR),&count,NULL) && count==(DWORD)length*sizeof(WCHAR));
    CloseHandle(file);file=INVALID_HANDLE_VALUE;
    CHECK(swprintf_s(witness,MAX_PATH,L"%ls\\sentinel.dat",backing)>0);
    file=CreateFileW(witness,GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE && WriteFile(file,"MAP!",4,&count,NULL) && count==4);
    CHECK(GetFileInformationByHandle(file,&expected_id));
    CloseHandle(file);file=INVALID_HANDLE_VALUE;
    CHECK(compat_guest_fs_drives_open(ini,&context)==0);
    compat_guest_fs_bind(context);
    file=CreateFileOem("C:\\sentinel.dat",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE);
    CHECK(GetFileInformationByHandle(file,&actual_id));
    CHECK(actual_id.dwVolumeSerialNumber==expected_id.dwVolumeSerialNumber &&
        actual_id.nFileIndexHigh==expected_id.nFileIndexHigh && actual_id.nFileIndexLow==expected_id.nFileIndexLow);
    CHECK(ReadFile(file,bytes,4,&count,NULL) && count==4 && !memcmp(bytes,"MAP!",4));
    CloseHandle(file);file=INVALID_HANDLE_VALUE;
    sprintf_s(directory,sizeof(directory),"%c:\\OEMCASE",'A'+drive);
    CHECK(CreateDirectoryOem(directory,NULL));
    CHECK(SetCurrentDirectoryOem(directory));
    CHECK(GetCurrentDirectoryW(MAX_PATH,after) && !wcscmp(cwd,after));
    CHECK(GetCurrentDirectoryOem(MAX_PATH,name)==strlen(directory) && !strcmp(name,directory));
    CHECK(GetFullPathNameOem("first.dat",MAX_PATH,name,&part) && part && !strcmp(part,"first.dat"));
    CHECK(name[0]=='A'+drive);
    file=CreateFileOem("first.dat",GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_NEW,0,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE && WriteFile(file,"OEM!",4,&count,NULL) && count==4);
    CHECK(GetFileInformationByHandle(file,&expected_id));
    CloseHandle(file);file=INVALID_HANDLE_VALUE;
    count=SearchPathOem(".","first.dat",NULL,0,NULL,NULL);
    CHECK(count==strlen(directory)+strlen("\\first.dat")+1);
    memset(short_name,0x5a,sizeof(short_name));
    CHECK(SearchPathOem(".","first.dat",NULL,count-1,short_name,NULL)==count);
    CHECK(short_name[0]==0x5a);
    CHECK(SearchPathOem(NULL,"first.dat",NULL,MAX_PATH,short_name,&part)==count-1);
    CHECK(part && !strcmp(part,"first.dat") && short_name[0]=='A'+drive);
    CHECK(!SearchPathOem("C:\\Windows","win.ini",NULL,MAX_PATH,short_name,NULL));
    file=CreateFileOem("a\x82.dat",GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE);CloseHandle(file);file=INVALID_HANDLE_VALUE;
    CHECK(SearchPathOem(".","a\x82.dat",NULL,MAX_PATH,short_name,&part));
    CHECK(part && !strcmp(part,"a\x82.dat") && short_name[0]=='A'+drive);
    CHECK(DeleteFileOem("a\x82.dat"));
    compat_guest_fs_select_provider(failed_context,NULL);
    CHECK(!SearchPathOem("C:\\Windows","win.ini",NULL,MAX_PATH,short_name,NULL));
    CHECK(GetLastError()==ERROR_INVALID_STATE);
    compat_guest_fs_select_provider(NULL,NULL);
    CHECK(swprintf_s(witness,MAX_PATH,L"%ls\\OEMCASE\\first.dat",backing)>0);
    file=CreateFileW(witness,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE && ReadFile(file,bytes,4,&count,NULL) && count==4 && !memcmp(bytes,"OEM!",4));
    CHECK(GetFileInformationByHandle(file,&actual_id));
    CHECK(actual_id.dwVolumeSerialNumber==expected_id.dwVolumeSerialNumber &&
        actual_id.nFileIndexHigh==expected_id.nFileIndexHigh && actual_id.nFileIndexLow==expected_id.nFileIndexLow);
    CloseHandle(file);file=INVALID_HANDLE_VALUE;
    CHECK(GetShortPathNameOem(name,short_name,MAX_PATH));
    CHECK(short_name[0]=='A'+drive && GetFileAttributesOem(short_name)!=INVALID_FILE_ATTRIBUTES);
    CHECK(MoveFileOem("first.dat","second.dat"));
    CHECK(SetFileAttributesOem("second.dat",FILE_ATTRIBUTE_READONLY));
    CHECK(!DeleteFileOem("second.dat") && GetLastError()==ERROR_ACCESS_DENIED);
    CHECK(SetFileAttributesOem("second.dat",FILE_ATTRIBUTE_NORMAL));
    find=FindFirstFileOem("*.dat",&data);
    CHECK(find!=INVALID_HANDLE_VALUE && !_stricmp(data.cFileName,"second.dat"));
    CHECK(!FindNextFileOem(find,&data) && GetLastError()==ERROR_NO_MORE_FILES);
    FindClose(find);find=INVALID_HANDLE_VALUE;
    CHECK(DeleteFileOem("second.dat"));
    CHECK(GetTempFileNameOem(".","scs",0,temp) && temp[0]=='A'+drive);
    CHECK(GetFileAttributesOem(temp)!=INVALID_FILE_ATTRIBUTES && DeleteFileOem(temp));
    CHECK(GetVolumeInformationOem("C:\\",NULL,0,&serial,NULL,NULL,NULL,0));
    CHECK(!SetCurrentDirectoryOem("C:\\absent-dir"));
    CHECK(GetCurrentDirectoryOem(MAX_PATH,name)==strlen(directory) && !strcmp(name,directory));
    name[0]=(CHAR)('A'+drive);name[1]=':';name[2]='\\';name[3]=0;
    CHECK(SetCurrentDirectoryOem(name) && RemoveDirectoryOem(directory));
    CHECK(GetCurrentDirectoryW(MAX_PATH,after) && !wcscmp(cwd,after));
    printf("ORIGINAL_OEM_MAPPED_OPEN_CWD_PATH_ATTRS_FIND_MOVE_TEMP_VOLUME_HOST_IDENTITY_SEARCH_PASS OEMCP=%u\n",GetOEMCP());
    result=0;
done:
    compat_guest_fs_select_provider(NULL,NULL);
    if(find!=INVALID_HANDLE_VALUE)FindClose(find);
    if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);
    compat_guest_fs_bind(NULL);compat_guest_fs_drives_close(context);
    return result;
}
