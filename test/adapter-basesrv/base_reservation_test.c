#include <base_reservation.h>
#include <base_console_handle.h>
#include <stdio.h>
#define CHECK(value) do { if (!(value)) { fprintf(stderr,"FAIL %d\\n",__LINE__);return 1; } } while (0)
static int console_handle_contract(void)
{
    HANDLE input=NULL,output=NULL,file,screen;
    WCHAR path[MAX_PATH];
    DWORD mode;
    BOOL owned_console=FALSE;
    SetLastError(0x1234);
    CHECK(OpenNtBaseIsConsoleHandle((HANDLE)(ULONG_PTR)7));
    CHECK(GetLastError()==0x1234);
    CHECK(!OpenNtBaseIsConsoleHandle((HANDLE)(ULONG_PTR)0x10000007));
    CHECK(GetLastError()==0x1234);
    CHECK(!OpenNtBaseIsConsoleHandle(NULL) && GetLastError()==0x1234);
    CHECK(!OpenNtBaseIsConsoleHandle(INVALID_HANDLE_VALUE) && GetLastError()==0x1234);
    CHECK(CreatePipe(&input,&output,NULL,0));
    CHECK(GetModuleFileNameW(NULL,path,MAX_PATH));
    file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    CHECK(file!=INVALID_HANDLE_VALUE);
    SetLastError(0x1234);
    CHECK(!OpenNtBaseIsConsoleHandle(input) && GetLastError()==0x1234);
    CHECK(!OpenNtBaseIsConsoleHandle(output) && GetLastError()==0x1234);
    CHECK(!OpenNtBaseIsConsoleHandle(file) && GetLastError()==0x1234);
    CloseHandle(file);CloseHandle(input);CloseHandle(output);
    screen=CreateFileW(L"CONOUT$",GENERIC_READ|GENERIC_WRITE,
        FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
    if(screen==INVALID_HANDLE_VALUE) {
        CHECK(AllocConsole());owned_console=TRUE;
        ShowWindow(GetConsoleWindow(),SW_HIDE);
        screen=CreateFileW(L"CONOUT$",GENERIC_READ|GENERIC_WRITE,
            FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
    }
    CHECK(screen!=INVALID_HANDLE_VALUE && GetConsoleMode(screen,&mode));
    SetLastError(0x1234);
    CHECK(OpenNtBaseIsConsoleHandle(screen) && GetLastError()==0x1234);
    CloseHandle(screen);
    if(owned_console)CHECK(FreeConsole());
    puts("PASS: XP console mask, native console, pipe/file and LastError");
    return 0;
}
int main(void)
{
    OPENNT_BASE_RESERVATIONS *state=NULL;
    HANDLE self=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,GetCurrentProcessId());
    uint64_t first=0,second=0,third=0,claimed=0;ULONG task=0;HANDLE console=NULL,worker=NULL;BOOL shared_wow=FALSE;
    CHECK(!console_handle_contract());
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
        CHECK(OpenNtBaseReservationAcceptStream(state,first,output,&receipt)==ERROR_SUCCESS);
        CHECK(receipt!=0);CloseHandle(output);output=NULL;
        CHECK(OpenNtBaseReservationResolveStream(state,first,receipt,&delivered)==ERROR_SUCCESS);
        CHECK(delivered!=NULL && WriteFile(delivered,"F",1,&bytes,NULL) && bytes==1);
        CHECK(ReadFile(input,&byte,1,&bytes,NULL) && bytes==1 && byte=='F');
        CloseHandle(delivered);delivered=NULL;
        CHECK(OpenNtBaseReservationResolveStream(state,first,receipt,&delivered)!=ERROR_SUCCESS);
        CHECK(!ReadFile(input,&byte,1,&bytes,NULL) && GetLastError()==ERROR_BROKEN_PIPE);
        CloseHandle(input);
    }
    CHECK(OpenNtBaseReservationClaimWorker(state,GetCurrentProcessId(),9,&claimed,&task,&console,&shared_wow,&worker)==ERROR_SUCCESS);
    CHECK(claimed==first && task==41 && console==(HANDLE)0x1234 && !shared_wow);
    CHECK(worker!=NULL); CloseHandle(worker); worker=NULL;
    CHECK(OpenNtBaseReservationAbandon(state,first)); /* Claimed self must survive. */
    CHECK(OpenNtBaseReservationClaimWorker(state,GetCurrentProcessId(),10,&claimed,&task,&console,&shared_wow,&worker)==ERROR_ALREADY_EXISTS);
    CHECK(OpenNtBaseReservationRelease(state,first,102,7)==ERROR_ACCESS_DENIED);
    CHECK(OpenNtBaseReservationRelease(state,first,101,7)==ERROR_SUCCESS);
    CHECK(OpenNtBaseReservationPrepareWorker(state,third,103,9,self)==ERROR_SUCCESS);
    CHECK(OpenNtBaseReservationClaimWorker(state,GetCurrentProcessId(),11,&claimed,&task,&console,&shared_wow,&worker)==ERROR_SUCCESS);
    CHECK(claimed==third && task==43 && console==NULL && shared_wow);
    CHECK(worker!=NULL); CloseHandle(worker); worker=NULL;
    {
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
            OPENNT_BASE_WORKER_NATIVE,OPENNT_BASE_NATIVE_LAUNCH_WIN32_CUI,&native)==ERROR_INVALID_PARAMETER);
        CHECK(OpenNtBaseReservationCreateKind(state,104,12,0,(HANDLE)0x4567,
            OPENNT_BASE_WORKER_NATIVE,OPENNT_BASE_NATIVE_LAUNCH_WIN32_CUI,&native)==ERROR_SUCCESS);
        CHECK(OpenNtBaseReservationCreateKind(state,105,16,0,(HANDLE)0x4567,
            OPENNT_BASE_WORKER_NATIVE,OPENNT_BASE_NATIVE_LAUNCH_WIN32_CUI,&other)==ERROR_ALREADY_EXISTS && !other);
        CHECK(OpenNtBaseReservationCreateKind(state,105,16,0,(HANDLE)0x4568,
            OPENNT_BASE_WORKER_NATIVE,OPENNT_BASE_NATIVE_LAUNCH_WIN32_CUI,&other)==ERROR_SUCCESS && other);
        CHECK(OpenNtBaseReservationRelease(state,other,105,16)==ERROR_SUCCESS);
        CHECK(OpenNtBaseReservationPrepareWorker(state,native,104,13,self)==ERROR_ACCESS_DENIED);
        CHECK(OpenNtBaseReservationPrepareWorker(state,native,104,12,self)==ERROR_SUCCESS);
        /* A VDM-only caller must fail before claim; no fake DOS/WOW record. */
        CHECK(OpenNtBaseReservationClaimWorker(state,GetCurrentProcessId(),13,&claimed,
            &task,&console,&shared_wow,&worker)==ERROR_NOT_SUPPORTED);
        CHECK(!worker && !claimed);
        CHECK(OpenNtBaseReservationClaimWorkerKind(state,GetCurrentProcessId(),14,&claimed,
            &task,&console,&kind,&claimed_native_type,&worker)==ERROR_SUCCESS);
        CHECK(claimed==native && task==0 && console==(HANDLE)0x4567 && kind==OPENNT_BASE_WORKER_NATIVE);
        CHECK(claimed_native_type==OPENNT_BASE_NATIVE_LAUNCH_WIN32_CUI);
        CHECK(worker!=NULL && WaitForSingleObject(worker,0)==WAIT_TIMEOUT);
        CHECK(OpenNtBaseReservationCreateKind(state,105,16,0,(HANDLE)0x4567,
            OPENNT_BASE_WORKER_NATIVE,OPENNT_BASE_NATIVE_LAUNCH_WIN32_CUI,&other)==ERROR_ALREADY_EXISTS && !other);
        CloseHandle(worker);worker=NULL;
        CHECK(OpenNtBaseReservationAbandon(state,native));
        CHECK(OpenNtBaseReservationRetainWorker(state,native,104,12,&worker)==ERROR_SUCCESS);
        CHECK(WaitForSingleObject(worker,0)==WAIT_TIMEOUT);CloseHandle(worker);worker=NULL;
        CHECK(OpenNtBaseReservationRetainNativeWorker(state,native,104,13,&kind,
            &claimed_native_type,&worker)==ERROR_ACCESS_DENIED && !worker);
        CHECK(OpenNtBaseReservationRetainNativeWorker(state,native,104,12,&kind,
            &claimed_native_type,&worker)==ERROR_SUCCESS);
        CHECK(kind==OPENNT_BASE_WORKER_NATIVE &&
            claimed_native_type==OPENNT_BASE_NATIVE_LAUNCH_WIN32_CUI && worker);
        CloseHandle(worker);worker=NULL;
        CHECK(OpenNtBaseReservationClaimWorkerKind(state,GetCurrentProcessId(),15,&claimed,
            &task,&console,&kind,&claimed_native_type,&worker)==ERROR_ALREADY_EXISTS);
        CHECK(OpenNtBaseReservationReleaseWorker(state,native,GetCurrentProcessId(),15)==ERROR_ACCESS_DENIED);
        CHECK(OpenNtBaseReservationReleaseWorker(state,native,GetCurrentProcessId(),14)==ERROR_SUCCESS);
        CHECK(OpenNtBaseReservationsIsEmpty(state));
        CHECK(OpenNtBaseReservationCreateKind(state,105,16,0,(HANDLE)0x4567,
            OPENNT_BASE_WORKER_NATIVE,OPENNT_BASE_NATIVE_LAUNCH_WIN32_CUI,&other)==ERROR_SUCCESS);
        CHECK(OpenNtBaseReservationRelease(state,other,105,16)==ERROR_SUCCESS);
        CHECK(OpenNtBaseReservationCreateKind(state,106,17,0,NULL,
            OPENNT_BASE_WORKER_NATIVE_GUI_LAUNCHER,OPENNT_BASE_NATIVE_LAUNCH_WIN64_GUI,&native)==ERROR_SUCCESS);
        CHECK(OpenNtBaseReservationPrepareWorker(state,native,106,17,self)==ERROR_SUCCESS);
        CHECK(OpenNtBaseReservationRetainNativeWorker(state,native,106,17,&kind,
            &claimed_native_type,&worker)==ERROR_SUCCESS);
        CHECK(kind==OPENNT_BASE_WORKER_NATIVE_GUI_LAUNCHER &&
            claimed_native_type==OPENNT_BASE_NATIVE_LAUNCH_WIN64_GUI && worker);
        CloseHandle(worker);worker=NULL;
        CHECK(OpenNtBaseReservationClaimWorkerKind(state,GetCurrentProcessId(),18,&claimed,
            &task,&console,&kind,&claimed_native_type,&worker)==ERROR_SUCCESS);
        CHECK(claimed==native && console==NULL && kind==OPENNT_BASE_WORKER_NATIVE_GUI_LAUNCHER &&
            claimed_native_type==OPENNT_BASE_NATIVE_LAUNCH_WIN64_GUI && worker);
        CloseHandle(worker);worker=NULL;
        CHECK(OpenNtBaseReservationReleaseWorker(state,native,GetCurrentProcessId(),18)==ERROR_SUCCESS);
    }
    CHECK(OpenNtBaseReservationsDestroy(state));CloseHandle(self);
    puts("PASS: DOS/WOW/native worker reservation, authenticated claim, generation, native/VDM isolation, abandonment and release");
    return 0;
}
