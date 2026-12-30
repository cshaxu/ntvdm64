/* Compile the exact original helper body selected by the fixture generator. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* Validate the original helper's path, creation, access and inheritance
 * choices with an anonymous memory section and two independent handles. */
static const char mvdm_host_command_test_directory[]="X:\\COMMAND\\";
static const char mvdm_host_command_test_filename[]="X:\\COMMAND\\scs.tmp";
static DWORD cmdGetTempPathConfig(DWORD capacity, LPSTR output)
{
    return strcpy_s(output,capacity,mvdm_host_command_test_directory) ? 0 : sizeof(mvdm_host_command_test_directory)-1;
}
static UINT mvdm_host_command_test_name(PCSTR dir,PCSTR prefix,UINT id,PSTR result)
{
    if (strcmp(dir,mvdm_host_command_test_directory) || strcmp(prefix,"scs") || id) return 0;
    return !strcpy_s(result,MAX_PATH,mvdm_host_command_test_filename);
}
static HANDLE mvdm_host_command_test_create(PCSTR name,DWORD access,DWORD share,LPSECURITY_ATTRIBUTES sa,
    DWORD mode,DWORD flags,HANDLE source)
{
    if(strcmp(name,mvdm_host_command_test_filename) || access!=(GENERIC_READ|GENERIC_WRITE) ||
        share!=(FILE_SHARE_READ|FILE_SHARE_WRITE) || !sa || sa->nLength!=sizeof(*sa) ||
        sa->lpSecurityDescriptor || mode!=OPEN_ALWAYS || flags!=FILE_ATTRIBUTE_TEMPORARY || source)
        return INVALID_HANDLE_VALUE;
    HANDLE h=CreateFileMappingA(INVALID_HANDLE_VALUE,sa,PAGE_READWRITE,0,4,NULL);
    return h ? h : INVALID_HANDLE_VALUE;
}
#undef GetTempFileName
#undef CreateFile
#define GetTempFileName mvdm_host_command_test_name
#define CreateFile mvdm_host_command_test_create
#include "cmd-temp-body.inc"
#define MVDM_HOST_COMMAND_TEST_CHECK(x) do{if(!(x)){printf("CMD_TEMP_FAIL line=%d error=%lu\n",__LINE__,GetLastError());return 1;}}while(0)
int main(void)
{
    char *path=NULL,*output,*input;
    HANDLE file=INVALID_HANDLE_VALUE,second;DWORD flags;
    MVDM_HOST_COMMAND_TEST_CHECK(cmdCreateTempFile(&file,&path)&&file!=INVALID_HANDLE_VALUE&&path);
    MVDM_HOST_COMMAND_TEST_CHECK(!strcmp(path,mvdm_host_command_test_filename));
    MVDM_HOST_COMMAND_TEST_CHECK(GetHandleInformation(file,&flags)&&(flags&HANDLE_FLAG_INHERIT));
    MVDM_HOST_COMMAND_TEST_CHECK(DuplicateHandle(GetCurrentProcess(),file,GetCurrentProcess(),&second,
        0,FALSE,DUPLICATE_SAME_ACCESS));
    output=MapViewOfFile(file,FILE_MAP_WRITE,0,0,4);
    input=MapViewOfFile(second,FILE_MAP_READ,0,0,4);
    MVDM_HOST_COMMAND_TEST_CHECK(output&&input);
    memcpy(output,"abc",4);
    MVDM_HOST_COMMAND_TEST_CHECK(!memcmp(input,"abc",4));
    MVDM_HOST_COMMAND_TEST_CHECK(UnmapViewOfFile(input)&&UnmapViewOfFile(output));
    MVDM_HOST_COMMAND_TEST_CHECK(CloseHandle(second)&&CloseHandle(file));free(path);
    puts("CMD_ORIGINAL_TEMP_CREATOR_INJECTED_DIRECTORY_INHERIT_SHARED_RW_CLEANUP_OK");return 0;
}
