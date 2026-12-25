#include "ntvwm-exe/next_command.h"
#include <stdio.h>
#include <wchar.h>

static HANDLE ntvwm_exe_test_source[3];
static DWORD ntvwm_exe_test_source_error,ntvwm_exe_test_completed,ntvwm_exe_test_resume;

DWORD common_base_srv_client_get_next_native_command(VDM_NATIVE *start,HANDLE *sender,HANDLE *execution,
    HANDLE *frontend,DWORD *request,DWORD *caller_generation)
{
    if(!ntvwm_exe_test_resume) {
        start->fields[1].data=_wcsdup(L"RPC!");
        if(!start->fields[1].data)return ERROR_NOT_ENOUGH_MEMORY;
        start->fields[1].size=5;
    }
    *sender=ntvwm_exe_test_source[0];*execution=ntvwm_exe_test_source[1];*frontend=ntvwm_exe_test_source[2];
    *request=ntvwm_exe_test_resume ? 0 : 77;
    *caller_generation=88;
    return ntvwm_exe_test_source_error;
}

DWORD common_base_srv_client_complete_native_request(DWORD request,DWORD exit_code,DWORD io_error,DWORD io_flags)
{ (void)exit_code;(void)io_error;(void)io_flags;ntvwm_exe_test_completed=request;return ERROR_SUCCESS; }

#define NTVWM_EXE_TEST_CHECK(value) do { if(!(value)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#value); return 1; } } while(0)

static void ntvwm_exe_test_close_sources(void)
{
    unsigned index;
    for(index=0;index<ARRAYSIZE(ntvwm_exe_test_source);++index) {
        if(ntvwm_exe_test_source[index])CloseHandle(ntvwm_exe_test_source[index]);
        ntvwm_exe_test_source[index]=NULL;
    }
}

static int ntvwm_exe_test_open_sources(void)
{
    unsigned index;
    for(index=0;index<ARRAYSIZE(ntvwm_exe_test_source);++index) {
        ntvwm_exe_test_source[index]=CreateEventW(NULL,TRUE,FALSE,NULL);
        if(!ntvwm_exe_test_source[index]) { ntvwm_exe_test_close_sources();return 0; }
    }
    return 1;
}

int main(void)
{
    ntvwm_exe_next_command command={0};
    unsigned index;

    NTVWM_EXE_TEST_CHECK(ntvwm_exe_test_open_sources());ntvwm_exe_test_source_error=ERROR_SUCCESS;
    NTVWM_EXE_TEST_CHECK(ntvwm_exe_get_next_command(&command)==ERROR_SUCCESS);
    NTVWM_EXE_TEST_CHECK(command.start.fields[1].data && command.start.fields[1].size==5 && !wcscmp(command.start.fields[1].data,L"RPC!"));
    NTVWM_EXE_TEST_CHECK(command.sender==ntvwm_exe_test_source[0] &&
        command.execution==ntvwm_exe_test_source[1] && command.frontend==ntvwm_exe_test_source[2] && command.request==77 && command.caller_generation==88);
    ntvwm_exe_dispose_next_command(&command);
    NTVWM_EXE_TEST_CHECK(!command.start.fields[1].data && !command.start.fields[1].size && !command.sender && !command.execution && !command.frontend && !command.request && !command.caller_generation);
    ZeroMemory(ntvwm_exe_test_source,sizeof(ntvwm_exe_test_source));

    NTVWM_EXE_TEST_CHECK(ntvwm_exe_test_open_sources());ntvwm_exe_test_source_error=ERROR_ACCESS_DENIED;
    NTVWM_EXE_TEST_CHECK(ntvwm_exe_get_next_command(&command)==ERROR_ACCESS_DENIED);
    NTVWM_EXE_TEST_CHECK(!command.start.fields[1].data && !command.start.fields[1].size && !command.sender && !command.execution && !command.frontend && !command.request && !command.caller_generation);
    for(index=0;index<ARRAYSIZE(ntvwm_exe_test_source);++index) {
        NTVWM_EXE_TEST_CHECK(WaitForSingleObject(ntvwm_exe_test_source[index],0)==WAIT_FAILED);
        ntvwm_exe_test_source[index]=NULL;
    }

    NTVWM_EXE_TEST_CHECK(ntvwm_exe_test_open_sources());ntvwm_exe_test_source_error=ERROR_SUCCESS;ntvwm_exe_test_resume=1;
    NTVWM_EXE_TEST_CHECK(ntvwm_exe_get_next_command(&command)==ERROR_SUCCESS);
    NTVWM_EXE_TEST_CHECK(!command.start.fields[1].data && !command.start.fields[1].size && command.sender && !command.request);
    ntvwm_exe_dispose_next_command(&command);ZeroMemory(ntvwm_exe_test_source,sizeof(ntvwm_exe_test_source));

    ntvwm_exe_test_completed=91;
    NTVWM_EXE_TEST_CHECK(ntvwm_exe_complete_next_command(0,0)==ERROR_SUCCESS && ntvwm_exe_test_completed==0);
    NTVWM_EXE_TEST_CHECK(ntvwm_exe_complete_next_command(91,37)==ERROR_SUCCESS && ntvwm_exe_test_completed==91);
    puts("PASS ntvwm get-next command ownership, failure disposal and completion");
    return 0;
}
