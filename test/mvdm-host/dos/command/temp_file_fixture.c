/* Compile the exact original helper body selected by the fixture generator. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* Inject the directory-selection dependency; this fixture verifies the creator
 * and handle contract, not cmdenv's production TEMP/system-root policy. */
static DWORD cmdGetTempPathConfig(DWORD capacity, LPSTR output)
{
    return GetTempPathA(capacity, output);
}
#include "cmd-temp-body.inc"
#define MVDM_HOST_COMMAND_TEST_CHECK(x) do{if(!(x)){printf("CMD_TEMP_FAIL line=%d error=%lu\n",__LINE__,GetLastError());return 1;}}while(0)
int main(void)
{
 char temp[MAX_PATH],directory[MAX_PATH],*path=NULL,buffer[4]={0};
 HANDLE file=INVALID_HANDLE_VALUE,second;DWORD flags,bytes;
 MVDM_HOST_COMMAND_TEST_CHECK(GetTempPathA(MAX_PATH,temp)&&GetTempFileNameA(temp,"ctf",0,directory));
 MVDM_HOST_COMMAND_TEST_CHECK(DeleteFileA(directory)&&CreateDirectoryA(directory,NULL));
 MVDM_HOST_COMMAND_TEST_CHECK(SetEnvironmentVariableA("TMP",directory)&&SetEnvironmentVariableA("TEMP",directory));
 MVDM_HOST_COMMAND_TEST_CHECK(cmdCreateTempFile(&file,&path)&&file!=INVALID_HANDLE_VALUE&&path);
 MVDM_HOST_COMMAND_TEST_CHECK(!_strnicmp(path,directory,strlen(directory))&&path[strlen(directory)]=='\\');
 MVDM_HOST_COMMAND_TEST_CHECK(GetHandleInformation(file,&flags)&&(flags&HANDLE_FLAG_INHERIT));
 MVDM_HOST_COMMAND_TEST_CHECK(WriteFile(file,"abc",3,&bytes,NULL)&&bytes==3);
 second=CreateFileA(path,GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
 MVDM_HOST_COMMAND_TEST_CHECK(second!=INVALID_HANDLE_VALUE);
 MVDM_HOST_COMMAND_TEST_CHECK(ReadFile(second,buffer,3,&bytes,NULL)&&bytes==3&&!memcmp(buffer,"abc",3));
 MVDM_HOST_COMMAND_TEST_CHECK(CloseHandle(second)&&CloseHandle(file));MVDM_HOST_COMMAND_TEST_CHECK(DeleteFileA(path));free(path);
 MVDM_HOST_COMMAND_TEST_CHECK(RemoveDirectoryA(directory));puts("CMD_ORIGINAL_TEMP_CREATOR_INJECTED_DIRECTORY_INHERIT_SHARED_RW_CLEANUP_OK");return 0;
}
