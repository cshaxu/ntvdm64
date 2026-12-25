#include <base_reservation.h>
#include <stdio.h>
#include <string.h>
#define NTSRV_EXE_TEST_CHECK(value) do { if (!(value)) { fprintf(stderr,"FAIL %d\\n",__LINE__);return 1; } } while (0)
int main(int argc,char **argv)
{
    ntsrv_exe_base_reservations *state=NULL;
    HANDLE self=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,GetCurrentProcessId());
    uint64_t first=0,second=0,third=0,claimed=0;ULONG task=0;HANDLE console=NULL,worker=NULL;
    ntsrv_exe_base_worker_kind vdm_kind;DWORD vdm_type;
    const BOOL abandon_child=argc==2 && !strcmp(argv[1],"--abandon-child");
    if(argc!=1 && !abandon_child)return 2;
    NTSRV_EXE_TEST_CHECK(self && ntsrv_exe_base_reservations_initialize(&state));
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_create(state,101,7,41,(HANDLE)0x1234,FALSE,&first)==ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_create(state,102,8,42,(HANDLE)0x1235,FALSE,&second)==ERROR_SUCCESS && second>first);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_create(state,103,9,43,NULL,FALSE,&third)==ERROR_INVALID_PARAMETER);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_create(state,103,9,43,NULL,TRUE,&third)==ERROR_SUCCESS && third>second);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_prepare_worker(state,first,102,7,self)==ERROR_ACCESS_DENIED);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_prepare_worker(state,first,101,7,self)==ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_prepare_worker(state,first,101,7,self)==ERROR_ALREADY_EXISTS);
    /* Exercise the current one-way typed-resource delivery, not the removed
     * worker-local numeric handle marking API. Broker copies must disappear
     * after transfer so a receiver can observe EOF. */
    {
        HANDLE input=NULL,output=NULL,delivered=NULL;
        uint32_t receipt=0;
        DWORD bytes=0;
        char byte=0;
        NTSRV_EXE_TEST_CHECK(CreatePipe(&input,&output,NULL,0));
        compat_server_base_receipt_route route=ntsrv_exe_base_reservation_borrow_streams(state,first);
        NTSRV_EXE_TEST_CHECK(route.table && route.lock);
        EnterCriticalSection(route.lock);
        DWORD error=compat_base_broker_vdm_receipt_accept(route.table,COMPAT_BASE_BROKER_VDM_STDIN,output,&receipt);
        LeaveCriticalSection(route.lock);
        NTSRV_EXE_TEST_CHECK(error==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(receipt!=0);CloseHandle(output);output=NULL;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_resolve_stream(state,first,receipt,&delivered)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(delivered!=NULL && WriteFile(delivered,"F",1,&bytes,NULL) && bytes==1);
        NTSRV_EXE_TEST_CHECK(ReadFile(input,&byte,1,&bytes,NULL) && bytes==1 && byte=='F');
        CloseHandle(delivered);delivered=NULL;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_resolve_stream(state,first,receipt,&delivered)!=ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(!ReadFile(input,&byte,1,&bytes,NULL) && GetLastError()==ERROR_BROKEN_PIPE);
        CloseHandle(input);
    }
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_claim_worker_kind(state,GetCurrentProcessId(),9,&claimed,&task,&console,&vdm_kind,&vdm_type,&worker)==ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(claimed==first && task==41 && console==(HANDLE)0x1234 && vdm_kind==NTSRV_EXE_BASE_WORKER_DOS && !vdm_type);
    NTSRV_EXE_TEST_CHECK(worker!=NULL); CloseHandle(worker); worker=NULL;
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_abandon(state,first)); /* Claimed self must survive. */
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_claim_worker_kind(state,GetCurrentProcessId(),10,&claimed,&task,&console,&vdm_kind,&vdm_type,&worker)==ERROR_ALREADY_EXISTS);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_release_worker(state,first,101,7)==ERROR_ACCESS_DENIED);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_release(state,first,GetCurrentProcessId(),9)==ERROR_ACCESS_DENIED);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_retain_worker(state,first,101,8,&worker)==ERROR_ACCESS_DENIED && !worker);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_release(state,first,102,7)==ERROR_ACCESS_DENIED);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_release(state,first,101,7)==ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_prepare_worker(state,third,103,9,self)==ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_claim_worker_kind(state,GetCurrentProcessId(),11,&claimed,&task,&console,&vdm_kind,&vdm_type,&worker)==ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(claimed==third && task==43 && console==NULL && vdm_kind==NTSRV_EXE_BASE_WORKER_WOW && !vdm_type);
    NTSRV_EXE_TEST_CHECK(worker!=NULL); CloseHandle(worker); worker=NULL;
    if(abandon_child) {
        WCHAR image[MAX_PATH];
        STARTUPINFOW startup={sizeof(startup)};
        PROCESS_INFORMATION child={0};
        NTSRV_EXE_TEST_CHECK(GetSystemDirectoryW(image,MAX_PATH));
        NTSRV_EXE_TEST_CHECK(lstrlenW(image)+9<MAX_PATH);lstrcatW(image,L"\\cmd.exe");
        NTSRV_EXE_TEST_CHECK(CreateProcessW(image,NULL,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
            NULL,NULL,&startup,&child));
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_prepare_worker(state,second,102,8,child.hProcess)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(!ntsrv_exe_base_reservation_abandon(state,second));
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
        CloseHandle(child.hThread);CloseHandle(child.hProcess);
        puts("PASS abandoned child process exited before reservation release");
    }
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_release(state,second,102,8)==ERROR_SUCCESS);
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_release(state,third,103,9)==ERROR_SUCCESS);
    {
        ntsrv_exe_base_worker_kind kind=NTSRV_EXE_BASE_WORKER_DOS;
        uint64_t native=0,other=0; DWORD claimed_native_type=0;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservations_is_empty(state));
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_create_kind(state,104,12,0,(HANDLE)0x4567,
            (ntsrv_exe_base_worker_kind)4,0,&native)==ERROR_INVALID_PARAMETER);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_create_kind(state,104,12,0,NULL,
            NTSRV_EXE_BASE_WORKER_NATIVE,COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_CUI,&native)==ERROR_INVALID_PARAMETER);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_create_kind(state,104,12,0,(HANDLE)0x4567,
            NTSRV_EXE_BASE_WORKER_NATIVE,COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_CUI,&native)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_create_kind(state,105,16,0,(HANDLE)0x4567,
            NTSRV_EXE_BASE_WORKER_NATIVE,COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_CUI,&other)==ERROR_ALREADY_EXISTS && !other);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_create_kind(state,105,16,0,(HANDLE)0x4568,
            NTSRV_EXE_BASE_WORKER_NATIVE,COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_CUI,&other)==ERROR_SUCCESS && other);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_release(state,other,105,16)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_prepare_worker(state,native,104,13,self)==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_prepare_worker(state,native,104,12,self)==ERROR_SUCCESS);
        claimed=UINT64_MAX;
        /* A caller without a native type result must fail before claim. */
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_claim_worker_kind(state,GetCurrentProcessId(),13,&claimed,
            &task,&console,&vdm_kind,NULL,&worker)==ERROR_INVALID_PARAMETER);
        NTSRV_EXE_TEST_CHECK(!worker && claimed==UINT64_MAX);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_claim_worker_kind(state,GetCurrentProcessId(),14,&claimed,
            &task,&console,&kind,&claimed_native_type,&worker)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(claimed==native && task==0 && console==(HANDLE)0x4567 && kind==NTSRV_EXE_BASE_WORKER_NATIVE);
        NTSRV_EXE_TEST_CHECK(claimed_native_type==COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_CUI);
        NTSRV_EXE_TEST_CHECK(worker!=NULL && WaitForSingleObject(worker,0)==WAIT_TIMEOUT);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_create_kind(state,105,16,0,(HANDLE)0x4567,
            NTSRV_EXE_BASE_WORKER_NATIVE,COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_CUI,&other)==ERROR_ALREADY_EXISTS && !other);
        CloseHandle(worker);worker=NULL;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_abandon(state,native));
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_retain_worker(state,native,104,12,&worker)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(WaitForSingleObject(worker,0)==WAIT_TIMEOUT);CloseHandle(worker);worker=NULL;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_retain_native_worker(state,native,104,13,&kind,
            &claimed_native_type,&worker)==ERROR_ACCESS_DENIED && !worker);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_retain_native_worker(state,native,104,12,&kind,
            &claimed_native_type,&worker)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(kind==NTSRV_EXE_BASE_WORKER_NATIVE &&
            claimed_native_type==COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_CUI && worker);
        CloseHandle(worker);worker=NULL;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_claim_worker_kind(state,GetCurrentProcessId(),15,&claimed,
            &task,&console,&kind,&claimed_native_type,&worker)==ERROR_ALREADY_EXISTS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_release_worker(state,native,GetCurrentProcessId(),15)==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_release_worker(state,native,GetCurrentProcessId(),14)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservations_is_empty(state));
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_create_kind(state,105,16,0,(HANDLE)0x4567,
            NTSRV_EXE_BASE_WORKER_NATIVE,COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_CUI,&other)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_release(state,other,105,16)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_create_kind(state,106,17,0,NULL,
            NTSRV_EXE_BASE_WORKER_NATIVE_GUI_LAUNCHER,COMMON_PROTOCOL_NATIVE_LAUNCH_WIN64_GUI,&native)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_prepare_worker(state,native,106,17,self)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_retain_native_worker(state,native,106,17,&kind,
            &claimed_native_type,&worker)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(kind==NTSRV_EXE_BASE_WORKER_NATIVE_GUI_LAUNCHER &&
            claimed_native_type==COMMON_PROTOCOL_NATIVE_LAUNCH_WIN64_GUI && worker);
        CloseHandle(worker);worker=NULL;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_claim_worker_kind(state,GetCurrentProcessId(),18,&claimed,
            &task,&console,&kind,&claimed_native_type,&worker)==ERROR_SUCCESS);
        NTSRV_EXE_TEST_CHECK(claimed==native && console==NULL && kind==NTSRV_EXE_BASE_WORKER_NATIVE_GUI_LAUNCHER &&
            claimed_native_type==COMMON_PROTOCOL_NATIVE_LAUNCH_WIN64_GUI && worker);
        CloseHandle(worker);worker=NULL;
        NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservation_release_worker(state,native,GetCurrentProcessId(),18)==ERROR_SUCCESS);
    }
    NTSRV_EXE_TEST_CHECK(ntsrv_exe_base_reservations_destroy(state));CloseHandle(self);
    puts("PASS: DOS/WOW/native worker reservation, authenticated claim, generation, native/VDM isolation, abandonment and release");
    return 0;
}
