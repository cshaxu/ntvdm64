#include <base_reservation.h>
#include <stdio.h>
#include <string.h>
#define CHECK(value) do { if (!(value)) { fprintf(stderr,"FAIL %d\\n",__LINE__);return 1; } } while (0)
int main(int argc,char **argv)
{
    OPENNT_BASE_RESERVATIONS *state=NULL;
    HANDLE self=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,GetCurrentProcessId());
    uint64_t first=0,second=0,third=0,claimed=0;ULONG task=0;HANDLE console=NULL,worker=NULL;
    OPENNT_BASE_WORKER_KIND vdm_kind;DWORD vdm_type;
    const BOOL abandon_child=argc==2 && !strcmp(argv[1],"--abandon-child");
    if(argc!=1 && !abandon_child)return 2;
    CHECK(self && OpenNtBaseReservationsInitialize(&state));
    CHECK(OpenNtBaseReservationCreate(state,101,7,41,(HANDLE)0x1234,FALSE,&first)==ERROR_SUCCESS);
    CHECK(OpenNtBaseReservationCreate(state,102,8,42,(HANDLE)0x1235,FALSE,&second)==ERROR_SUCCESS && second>first);
    CHECK(OpenNtBaseReservationCreate(state,103,9,43,NULL,FALSE,&third)==ERROR_INVALID_PARAMETER);
    CHECK(OpenNtBaseReservationCreate(state,103,9,43,NULL,TRUE,&third)==ERROR_SUCCESS && third>second);
    CHECK(OpenNtBaseReservationPrepareWorker(state,first,102,7,self)==ERROR_ACCESS_DENIED);
    CHECK(OpenNtBaseReservationPrepareWorker(state,first,101,7,self)==ERROR_SUCCESS);
    CHECK(OpenNtBaseReservationPrepareWorker(state,first,101,7,self)==ERROR_ALREADY_EXISTS);
    /* Exercise the current one-way typed-resource delivery, not the removed
     * worker-local numeric handle marking API. Broker copies must disappear
     * after transfer so a receiver can observe EOF. */
    {
        HANDLE input=NULL,output=NULL,delivered=NULL;
        uint32_t receipt=0;
        DWORD bytes=0;
        char byte=0;
        CHECK(CreatePipe(&input,&output,NULL,0));
        compat_server_base_receipt_route route=OpenNtBaseReservationBorrowStreams(state,first);
        CHECK(route.table && route.lock);
        EnterCriticalSection(route.lock);
        DWORD error=compat_base_broker_vdm_receipt_accept(route.table,COMPAT_BASE_BROKER_VDM_STDIN,output,&receipt);
        LeaveCriticalSection(route.lock);
        CHECK(error==ERROR_SUCCESS);
        CHECK(receipt!=0);CloseHandle(output);output=NULL;
        CHECK(OpenNtBaseReservationResolveStream(state,first,receipt,&delivered)==ERROR_SUCCESS);
        CHECK(delivered!=NULL && WriteFile(delivered,"F",1,&bytes,NULL) && bytes==1);
        CHECK(ReadFile(input,&byte,1,&bytes,NULL) && bytes==1 && byte=='F');
        CloseHandle(delivered);delivered=NULL;
        CHECK(OpenNtBaseReservationResolveStream(state,first,receipt,&delivered)!=ERROR_SUCCESS);
        CHECK(!ReadFile(input,&byte,1,&bytes,NULL) && GetLastError()==ERROR_BROKEN_PIPE);
        CloseHandle(input);
    }
    CHECK(OpenNtBaseReservationClaimWorkerKind(state,GetCurrentProcessId(),9,&claimed,&task,&console,&vdm_kind,&vdm_type,&worker)==ERROR_SUCCESS);
    CHECK(claimed==first && task==41 && console==(HANDLE)0x1234 && vdm_kind==OPENNT_BASE_WORKER_DOS && !vdm_type);
    CHECK(worker!=NULL); CloseHandle(worker); worker=NULL;
    CHECK(OpenNtBaseReservationAbandon(state,first)); /* Claimed self must survive. */
    CHECK(OpenNtBaseReservationClaimWorkerKind(state,GetCurrentProcessId(),10,&claimed,&task,&console,&vdm_kind,&vdm_type,&worker)==ERROR_ALREADY_EXISTS);
    CHECK(OpenNtBaseReservationReleaseWorker(state,first,101,7)==ERROR_ACCESS_DENIED);
    CHECK(OpenNtBaseReservationRelease(state,first,GetCurrentProcessId(),9)==ERROR_ACCESS_DENIED);
    CHECK(OpenNtBaseReservationRetainWorker(state,first,101,8,&worker)==ERROR_ACCESS_DENIED && !worker);
    CHECK(OpenNtBaseReservationRelease(state,first,102,7)==ERROR_ACCESS_DENIED);
    CHECK(OpenNtBaseReservationRelease(state,first,101,7)==ERROR_SUCCESS);
    CHECK(OpenNtBaseReservationPrepareWorker(state,third,103,9,self)==ERROR_SUCCESS);
    CHECK(OpenNtBaseReservationClaimWorkerKind(state,GetCurrentProcessId(),11,&claimed,&task,&console,&vdm_kind,&vdm_type,&worker)==ERROR_SUCCESS);
    CHECK(claimed==third && task==43 && console==NULL && vdm_kind==OPENNT_BASE_WORKER_WOW && !vdm_type);
    CHECK(worker!=NULL); CloseHandle(worker); worker=NULL;
    if(abandon_child) {
        WCHAR image[MAX_PATH];
        STARTUPINFOW startup={sizeof(startup)};
        PROCESS_INFORMATION child={0};
        CHECK(GetSystemDirectoryW(image,MAX_PATH));
        CHECK(lstrlenW(image)+9<MAX_PATH);lstrcatW(image,L"\\cmd.exe");
        CHECK(CreateProcessW(image,NULL,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
            NULL,NULL,&startup,&child));
        CHECK(OpenNtBaseReservationPrepareWorker(state,second,102,8,child.hProcess)==ERROR_SUCCESS);
        CHECK(!OpenNtBaseReservationAbandon(state,second));
        CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
        CloseHandle(child.hThread);CloseHandle(child.hProcess);
        puts("PASS abandoned child process exited before reservation release");
    }
    CHECK(OpenNtBaseReservationRelease(state,second,102,8)==ERROR_SUCCESS);
    CHECK(OpenNtBaseReservationRelease(state,third,103,9)==ERROR_SUCCESS);
    {
        OPENNT_BASE_WORKER_KIND kind=OPENNT_BASE_WORKER_DOS;
        uint64_t native=0,other=0; DWORD claimed_native_type=0;
        CHECK(OpenNtBaseReservationsIsEmpty(state));
        CHECK(OpenNtBaseReservationCreateKind(state,104,12,0,(HANDLE)0x4567,
            (OPENNT_BASE_WORKER_KIND)4,0,&native)==ERROR_INVALID_PARAMETER);
        CHECK(OpenNtBaseReservationCreateKind(state,104,12,0,NULL,
            OPENNT_BASE_WORKER_NATIVE,COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_CUI,&native)==ERROR_INVALID_PARAMETER);
        CHECK(OpenNtBaseReservationCreateKind(state,104,12,0,(HANDLE)0x4567,
            OPENNT_BASE_WORKER_NATIVE,COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_CUI,&native)==ERROR_SUCCESS);
        CHECK(OpenNtBaseReservationCreateKind(state,105,16,0,(HANDLE)0x4567,
            OPENNT_BASE_WORKER_NATIVE,COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_CUI,&other)==ERROR_ALREADY_EXISTS && !other);
        CHECK(OpenNtBaseReservationCreateKind(state,105,16,0,(HANDLE)0x4568,
            OPENNT_BASE_WORKER_NATIVE,COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_CUI,&other)==ERROR_SUCCESS && other);
        CHECK(OpenNtBaseReservationRelease(state,other,105,16)==ERROR_SUCCESS);
        CHECK(OpenNtBaseReservationPrepareWorker(state,native,104,13,self)==ERROR_ACCESS_DENIED);
        CHECK(OpenNtBaseReservationPrepareWorker(state,native,104,12,self)==ERROR_SUCCESS);
        claimed=UINT64_MAX;
        /* A caller without a native type result must fail before claim. */
        CHECK(OpenNtBaseReservationClaimWorkerKind(state,GetCurrentProcessId(),13,&claimed,
            &task,&console,&vdm_kind,NULL,&worker)==ERROR_INVALID_PARAMETER);
        CHECK(!worker && claimed==UINT64_MAX);
        CHECK(OpenNtBaseReservationClaimWorkerKind(state,GetCurrentProcessId(),14,&claimed,
            &task,&console,&kind,&claimed_native_type,&worker)==ERROR_SUCCESS);
        CHECK(claimed==native && task==0 && console==(HANDLE)0x4567 && kind==OPENNT_BASE_WORKER_NATIVE);
        CHECK(claimed_native_type==COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_CUI);
        CHECK(worker!=NULL && WaitForSingleObject(worker,0)==WAIT_TIMEOUT);
        CHECK(OpenNtBaseReservationCreateKind(state,105,16,0,(HANDLE)0x4567,
            OPENNT_BASE_WORKER_NATIVE,COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_CUI,&other)==ERROR_ALREADY_EXISTS && !other);
        CloseHandle(worker);worker=NULL;
        CHECK(OpenNtBaseReservationAbandon(state,native));
        CHECK(OpenNtBaseReservationRetainWorker(state,native,104,12,&worker)==ERROR_SUCCESS);
        CHECK(WaitForSingleObject(worker,0)==WAIT_TIMEOUT);CloseHandle(worker);worker=NULL;
        CHECK(OpenNtBaseReservationRetainNativeWorker(state,native,104,13,&kind,
            &claimed_native_type,&worker)==ERROR_ACCESS_DENIED && !worker);
        CHECK(OpenNtBaseReservationRetainNativeWorker(state,native,104,12,&kind,
            &claimed_native_type,&worker)==ERROR_SUCCESS);
        CHECK(kind==OPENNT_BASE_WORKER_NATIVE &&
            claimed_native_type==COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_CUI && worker);
        CloseHandle(worker);worker=NULL;
        CHECK(OpenNtBaseReservationClaimWorkerKind(state,GetCurrentProcessId(),15,&claimed,
            &task,&console,&kind,&claimed_native_type,&worker)==ERROR_ALREADY_EXISTS);
        CHECK(OpenNtBaseReservationReleaseWorker(state,native,GetCurrentProcessId(),15)==ERROR_ACCESS_DENIED);
        CHECK(OpenNtBaseReservationReleaseWorker(state,native,GetCurrentProcessId(),14)==ERROR_SUCCESS);
        CHECK(OpenNtBaseReservationsIsEmpty(state));
        CHECK(OpenNtBaseReservationCreateKind(state,105,16,0,(HANDLE)0x4567,
            OPENNT_BASE_WORKER_NATIVE,COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_CUI,&other)==ERROR_SUCCESS);
        CHECK(OpenNtBaseReservationRelease(state,other,105,16)==ERROR_SUCCESS);
        CHECK(OpenNtBaseReservationCreateKind(state,106,17,0,NULL,
            OPENNT_BASE_WORKER_NATIVE_GUI_LAUNCHER,COMMON_PROTOCOL_NATIVE_LAUNCH_WIN64_GUI,&native)==ERROR_SUCCESS);
        CHECK(OpenNtBaseReservationPrepareWorker(state,native,106,17,self)==ERROR_SUCCESS);
        CHECK(OpenNtBaseReservationRetainNativeWorker(state,native,106,17,&kind,
            &claimed_native_type,&worker)==ERROR_SUCCESS);
        CHECK(kind==OPENNT_BASE_WORKER_NATIVE_GUI_LAUNCHER &&
            claimed_native_type==COMMON_PROTOCOL_NATIVE_LAUNCH_WIN64_GUI && worker);
        CloseHandle(worker);worker=NULL;
        CHECK(OpenNtBaseReservationClaimWorkerKind(state,GetCurrentProcessId(),18,&claimed,
            &task,&console,&kind,&claimed_native_type,&worker)==ERROR_SUCCESS);
        CHECK(claimed==native && console==NULL && kind==OPENNT_BASE_WORKER_NATIVE_GUI_LAUNCHER &&
            claimed_native_type==COMMON_PROTOCOL_NATIVE_LAUNCH_WIN64_GUI && worker);
        CloseHandle(worker);worker=NULL;
        CHECK(OpenNtBaseReservationReleaseWorker(state,native,GetCurrentProcessId(),18)==ERROR_SUCCESS);
    }
    CHECK(OpenNtBaseReservationsDestroy(state));CloseHandle(self);
    puts("PASS: DOS/WOW/native worker reservation, authenticated claim, generation, native/VDM isolation, abandonment and release");
    return 0;
}
