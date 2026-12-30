/* Test-only access to the actual archive's private copied queue/take seam.
 * Do not embed a second service translation. All service modules are selected
 * from the same production archive; no substitute policy or public API. */
#include <stdlib.h>
#include <service_internal.h>
#include "join_fixture.h"
#include <stdio.h>

/* Select one exported capability for existing lifecycle scenarios. All role,
 * authentication and rights decisions remain in the actual Connect provider. */
DWORD ntsrv_exe_test_connection_control(BOOL console,ntsrv_exe_base_connection *connection,
    DWORD pid,DWORD generation,HANDLE *selected)
{
    HANDLE shutdown=NULL,close=NULL,task_close=NULL;
    DWORD error=ntsrv_exe_base_service_connection_controls(connection,pid,generation,&shutdown,&close,&task_close);
    *selected=console ? close : shutdown;
    if(console ? shutdown!=NULL : close!=NULL)CloseHandle(console ? shutdown : close);
    if(task_close)CloseHandle(task_close);
    return error;
}

int ntsrv_exe_test_parent_resume_origin(void)
{
    ntsrv_exe_base_service *service=ntsrv_exe_base_service_start();
    ntsrv_exe_base_connection *root=NULL,*parent=NULL,*caller=NULL;
    HANDLE self=NULL,native=NULL,dos=NULL,again=NULL;
    HANDLE target=NULL,receipt=NULL;DWORD request=0;
    PROCESS_INFORMATION children[2]={{0}};STARTUPINFOW startup={sizeof(startup)};
    WCHAR image[MAX_PATH],command[MAX_PATH+32];DWORD i;
    DWORD rg=0,pg=0,cg=0;BOOL required=FALSE;
    ntsrv_exe_base_worker_watch parent_watch={0};
#define NTSRV_EXE_TEST_ORIGIN_CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL origin %d\n",__LINE__);return 1;}}while(0)
    self=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,GetCurrentProcessId());
    NTSRV_EXE_TEST_ORIGIN_CHECK(service && self);
    NTSRV_EXE_TEST_ORIGIN_CHECK(!ntsrv_exe_base_service_connect(service,self,&root,&rg));
    NTSRV_EXE_TEST_ORIGIN_CHECK(GetModuleFileNameW(NULL,image,ARRAYSIZE(image)));
    for(i=0;i<2;++i) {
        NTSRV_EXE_TEST_ORIGIN_CHECK(swprintf_s(command,ARRAYSIZE(command),L"\"%ls\" --reservation-child",image)>0);
        NTSRV_EXE_TEST_ORIGIN_CHECK(CreateProcessW(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
            NULL,NULL,&startup,&children[i]));
    }
    NTSRV_EXE_TEST_ORIGIN_CHECK(!ntsrv_exe_base_service_connect(service,children[0].hProcess,&parent,&pg));
    NTSRV_EXE_TEST_ORIGIN_CHECK(!ntsrv_exe_base_service_connect(service,children[1].hProcess,&caller,&cg));
    EnterCriticalSection(&service->lock);
    root->frontend.capability=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(ntsrv_exe_service_publish_frontend(&root->frontend))return 1;
    NTSRV_EXE_TEST_ORIGIN_CHECK(root->frontend.capability);
    NTSRV_EXE_TEST_ORIGIN_CHECK(ntsrv_exe_base_service_peer(root,GetCurrentProcessId(),rg));
    NTSRV_EXE_TEST_ORIGIN_CHECK(!ntsrv_exe_base_service_peer(root,children[0].dwProcessId,rg));
    NTSRV_EXE_TEST_ORIGIN_CHECK(!ntsrv_exe_base_service_peer(root,GetCurrentProcessId(),pg));
    common_frontend_key stale=root->frontend.key;
    NTSRV_EXE_TEST_ORIGIN_CHECK(ntsrv_exe_service_find_frontend(root,&stale)==&root->frontend);
    NTSRV_EXE_TEST_ORIGIN_CHECK(!ntsrv_exe_service_find_frontend(parent,&stale));
    stale.generation=pg;
    NTSRV_EXE_TEST_ORIGIN_CHECK(!ntsrv_exe_service_find_frontend(root,&stale));
    NTSRV_EXE_TEST_ORIGIN_CHECK(!ntsrv_exe_service_acquire_console_context(&root->frontend,NULL,pg,&native));
    NTSRV_EXE_TEST_ORIGIN_CHECK(!ntsrv_exe_service_acquire_console_context(&root->frontend,NULL,rg,&dos));
    NTSRV_EXE_TEST_ORIGIN_CHECK(!ntsrv_exe_service_acquire_console_context(&root->frontend,NULL,pg,&again));
    LeaveCriticalSection(&service->lock);
    NTSRV_EXE_TEST_ORIGIN_CHECK(!ntsrv_exe_test_join(caller,children[1].dwProcessId,cg,root->frontend.capability,native));
    NTSRV_EXE_TEST_ORIGIN_CHECK(caller->execution_worker_generation==pg);
    EnterCriticalSection(&service->lock);
    parent->native_worker=TRUE;parent->native_inflight=1;
    parent_watch.process=parent->process;parent_watch.service=service;
    parent_watch.kind=NTSRV_EXE_BASE_WORKER_NATIVE;
    NTSRV_EXE_TEST_ORIGIN_CHECK(!ntsrv_exe_service_bind_frontend_watch(&parent_watch,&root->frontend));
    InsertTailList(&service->worker_watches,&parent_watch.link);
    NTSRV_EXE_TEST_ORIGIN_CHECK(ntsrv_exe_service_worker_root(parent)==root->frontend.key.instance && ntsrv_exe_service_root_has_worker(root));
    NTSRV_EXE_TEST_ORIGIN_CHECK(ntsrv_exe_service_prepare_parent_resume(caller,root->frontend.key.instance,&required)==ERROR_INVALID_STATE);
    caller->dos_completion_read=TRUE;
    caller->wow=TRUE;
    NTSRV_EXE_TEST_ORIGIN_CHECK(!ntsrv_exe_base_service_wait_frontend_console_restored(caller,children[1].dwProcessId,cg));
    NTSRV_EXE_TEST_ORIGIN_CHECK(!caller->selected_native_generation && caller->dos_completion_read);
    caller->wow=FALSE;
    NTSRV_EXE_TEST_ORIGIN_CHECK(ntsrv_exe_service_prepare_parent_resume(caller,root->frontend.key.instance+1,&required)==ERROR_INVALID_STATE);
    NTSRV_EXE_TEST_ORIGIN_CHECK(!ntsrv_exe_service_prepare_parent_resume(caller,root->frontend.key.instance,&required) && required);
    NTSRV_EXE_TEST_ORIGIN_CHECK(caller->selected_native_generation==pg);
    /* A completed PIF leaves the launcher on the child's Console. Resume
     * restores only that launcher's association to its authenticated parent. */
    caller->retained_frontend_root=root->frontend.key.instance;
    caller->console=(HANDLE)(ULONG_PTR)0x712;
    NTSRV_EXE_TEST_ORIGIN_CHECK(!ntsrv_exe_service_prepare_parent_resume(caller,root->frontend.key.instance,&required) && required);
    NTSRV_EXE_TEST_ORIGIN_CHECK(caller->console==parent->console);
    NTSRV_EXE_TEST_ORIGIN_CHECK(!ntsrv_exe_base_service_retain_command_worker(caller,children[1].dwProcessId,cg,&target));
    NTSRV_EXE_TEST_ORIGIN_CHECK(GetProcessId(target)==children[0].dwProcessId);
    CloseHandle(target);target=NULL;
    caller->console=(HANDLE)(ULONG_PTR)0x712;
    caller->dos_completion_read=FALSE;
    NTSRV_EXE_TEST_ORIGIN_CHECK(ntsrv_exe_service_prepare_parent_resume(caller,root->frontend.key.instance,&required)==ERROR_INVALID_STATE);
    NTSRV_EXE_TEST_ORIGIN_CHECK(caller->console==(HANDLE)(ULONG_PTR)0x712);
    NTSRV_EXE_TEST_ORIGIN_CHECK(ntsrv_exe_base_service_retain_command_worker(caller,children[1].dwProcessId,cg,&target)==ERROR_PROCESS_ABORTED && !target);
    caller->dos_completion_read=TRUE;
    caller->execution_worker_generation=rg;
    NTSRV_EXE_TEST_ORIGIN_CHECK(ntsrv_exe_base_service_retain_command_worker(caller,children[1].dwProcessId,cg,&target)==ERROR_PROCESS_ABORTED && !target);
    caller->execution_worker_generation=pg;
    caller->retained_frontend_root=root->frontend.key.instance+1;
    NTSRV_EXE_TEST_ORIGIN_CHECK(ntsrv_exe_service_prepare_parent_resume(caller,root->frontend.key.instance+1,&required)==ERROR_INVALID_STATE);
    NTSRV_EXE_TEST_ORIGIN_CHECK(caller->console==(HANDLE)(ULONG_PTR)0x712);
    NTSRV_EXE_TEST_ORIGIN_CHECK(ntsrv_exe_base_service_retain_command_worker(caller,children[1].dwProcessId,cg,&target)!=ERROR_SUCCESS && !target);
    caller->retained_frontend_root=root->frontend.key.instance;
    caller->console=NULL;
    parent->worker_failed=TRUE;
    NTSRV_EXE_TEST_ORIGIN_CHECK(ntsrv_exe_service_prepare_parent_resume(caller,root->frontend.key.instance,&required)==ERROR_PROCESS_ABORTED);
    parent->worker_failed=FALSE;parent->native_worker=FALSE;
    caller->retained_frontend_root=0;
    caller->selected_native_generation=0;
    LeaveCriticalSection(&service->lock);
    /* Same root/Console but another origin must not reuse the native locator. */
    NTSRV_EXE_TEST_ORIGIN_CHECK(!ntsrv_exe_test_join(caller,children[1].dwProcessId,cg,root->frontend.capability,dos));
    NTSRV_EXE_TEST_ORIGIN_CHECK(caller->execution_worker_generation==rg);
    EnterCriticalSection(&service->lock);
    root->process.fVDM=TRUE;
    NTSRV_EXE_TEST_ORIGIN_CHECK(!ntsrv_exe_service_prepare_parent_resume(caller,root->frontend.key.instance,&required) && !required);
    NTSRV_EXE_TEST_ORIGIN_CHECK(!ntsrv_exe_base_service_submit_native_request(caller,children[1].dwProcessId,cg,
        COMMON_CODEC_NATIVE_REQUEST_PARENT_RESUME,root->frontend.capability,NULL,&target,&receipt,&request));
    NTSRV_EXE_TEST_ORIGIN_CHECK(!target && !receipt && !request && !caller->dos_completion_read);
    NTSRV_EXE_TEST_ORIGIN_CHECK(ntsrv_exe_base_service_submit_native_request(caller,children[1].dwProcessId,cg,
        COMMON_CODEC_NATIVE_REQUEST_PARENT_RESUME,root->frontend.capability,NULL,&target,&receipt,&request)==ERROR_INVALID_STATE);
    caller->dos_completion_read=TRUE;
    root->process.fVDM=FALSE;
    caller->execution_worker_generation=MAXDWORD;
    NTSRV_EXE_TEST_ORIGIN_CHECK(ntsrv_exe_service_prepare_parent_resume(caller,root->frontend.key.instance,&required)==ERROR_PROCESS_ABORTED);
    RemoveEntryList(&parent_watch.link);
    ntsrv_exe_service_release_frontend_association(parent_watch.frontend_association);parent_watch.frontend_association=NULL;
    NTSRV_EXE_TEST_ORIGIN_CHECK(!ntsrv_exe_service_worker_root(parent) && !ntsrv_exe_service_root_has_worker(root));
    LeaveCriticalSection(&service->lock);
    NTSRV_EXE_TEST_ORIGIN_CHECK(ntsrv_exe_test_join(caller,children[1].dwProcessId,cg+1,root->frontend.capability,again)==ERROR_ACCESS_DENIED);
    CloseHandle(native);CloseHandle(dos);CloseHandle(again);
    NTSRV_EXE_TEST_ORIGIN_CHECK(!ntsrv_exe_base_service_disconnect(caller));
    NTSRV_EXE_TEST_ORIGIN_CHECK(!ntsrv_exe_base_service_disconnect(parent));
    NTSRV_EXE_TEST_ORIGIN_CHECK(!ntsrv_exe_base_service_disconnect(root));
    NTSRV_EXE_TEST_ORIGIN_CHECK(ntsrv_exe_base_service_is_empty(service) && ntsrv_exe_base_service_stop(service));
    CloseHandle(self);
    for(i=0;i<2;++i){NTSRV_EXE_TEST_ORIGIN_CHECK(TerminateProcess(children[i].hProcess,0));CloseHandle(children[i].hProcess);CloseHandle(children[i].hThread);}
    puts("PASS parent origin: authenticated bind, no premature/foreign resume, native grant, DOS no-op, failed/stale origin");
    return 0;
#undef NTSRV_EXE_TEST_ORIGIN_CHECK
}

/* Projection/observation fixture: seed the existing admitted GUI record boundary,
 * bind a real suspended target through the production provider, then model
 * its already-tested startup transfer. No substitute close implementation. */
int ntsrv_exe_test_management_gui(void)
{
    ntsrv_exe_base_service *service=ntsrv_exe_base_service_start();
    ntsrv_exe_base_connection *worker=NULL;
    ntsrv_exe_base_win32_record *record=NULL;
    ntsrv_exe_base_worker_info *tree=NULL;
    PROCESS_INFORMATION carrier={0},target={0};STARTUPINFOW startup={sizeof(startup)};
    WCHAR image[MAX_PATH],command[MAX_PATH+32],gui_image[MAX_PATH];
    HANDLE receipt=NULL;
    DWORD generation=0,result=1;uint32_t count=0;uint64_t epoch=0;
    ntsrv_exe_base_management_key key={0};
#define NTSRV_EXE_TEST_GUI_CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL management-gui line %d\n",__LINE__);goto cleanup;}}while(0)
    NTSRV_EXE_TEST_GUI_CHECK(service && GetModuleFileNameW(NULL,image,ARRAYSIZE(image)));
    swprintf_s(command,ARRAYSIZE(command),L"\"%ls\" --reservation-child",image);
    NTSRV_EXE_TEST_GUI_CHECK(CreateProcessW(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
        NULL,NULL,&startup,&carrier));
    lstrcpynW(gui_image,image,ARRAYSIZE(gui_image));
    {WCHAR *leaf=wcsrchr(gui_image,L'\\');NTSRV_EXE_TEST_GUI_CHECK(leaf);*leaf=0;
#ifdef _WIN64
        leaf=wcsrchr(gui_image,L'\\');NTSRV_EXE_TEST_GUI_CHECK(leaf);*leaf=0;
        /* The fixture runs from the service Ninja subtree.  Use the sibling
         * GUI product itself as a suspended target: ntmon is CUI and must be
         * rejected by BindNativeTarget's independent PE-subsystem check. */
        NTSRV_EXE_TEST_GUI_CHECK(!wcscat_s(gui_image,ARRAYSIZE(gui_image),L"\\service\\ntsrv.exe") &&
            GetFileAttributesW(gui_image)!=INVALID_FILE_ATTRIBUTES);
#else
        /* The x86 service fixture lives in the worker tree. Its sibling GUI
         * probe has the same width; BindNativeTarget still validates its real
         * PE subsystem/machine rather than trusting fixture metadata. */
        NTSRV_EXE_TEST_GUI_CHECK(!wcscat_s(gui_image,ARRAYSIZE(gui_image),L"\\native-gui-startup-probe.exe") &&
            GetFileAttributesW(gui_image)!=INVALID_FILE_ATTRIBUTES);
#endif
    }
    swprintf_s(command,ARRAYSIZE(command),L"\"%ls\"",gui_image);
    NTSRV_EXE_TEST_GUI_CHECK(CreateProcessW(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED,
        NULL,NULL,&startup,&target));
    NTSRV_EXE_TEST_GUI_CHECK(!ntsrv_exe_base_service_connect(service,carrier.hProcess,&worker,&generation));
    receipt=CreateEventW(NULL,TRUE,FALSE,NULL);NTSRV_EXE_TEST_GUI_CHECK(receipt);
    record=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*record));NTSRV_EXE_TEST_GUI_CHECK(record);
    record->request=17;record->gui=TRUE;lstrcpyW(record->image,L"fixture-gui.exe");
    EnterCriticalSection(&service->lock);
    worker->native_worker=TRUE;
    worker->native_gui_launcher=TRUE;
    record->native_type=sizeof(void *)==8 ? COMMON_PROTOCOL_NATIVE_LAUNCH_WIN64_GUI :
        COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_GUI;
    InsertTailList(&worker->win32records,&record->link);
    LeaveCriticalSection(&service->lock);
    {DWORD bind=ntsrv_exe_base_service_bind_native_target(worker,carrier.dwProcessId,generation,17,target.hProcess,receipt);
        if(bind)fprintf(stderr,"management-gui bind=%lu\n",(unsigned long)bind);
        NTSRV_EXE_TEST_GUI_CHECK(!bind);}
    EnterCriticalSection(&service->lock);
    RemoveEntryList(&record->link);InsertTailList(&service->gui_records,&record->link);
    LeaveCriticalSection(&service->lock);
    NTSRV_EXE_TEST_GUI_CHECK(!ntsrv_exe_base_service_snapshot_copy(service,&epoch,&tree,&count) && count==1);
    NTSRV_EXE_TEST_GUI_CHECK(tree[0].key.category==COMMON_PROTOCOL_MANAGEMENT_GUI_TARGET && tree[0].key.generation==generation &&
        tree[0].key.object==17 && !tree[0].parent.category && !tree[0].depth &&
        tree[0].process_id==target.dwProcessId && tree[0].kind==
        (sizeof(void *)==8 ? COMMON_PROTOCOL_MANAGEMENT_KIND_WIN64 : COMMON_PROTOCOL_MANAGEMENT_KIND_WIN32) &&
        !tree[0].actions && tree[0].started_filetime && tree[0].image[0]);
    key=tree[0].key;++key.object;
    NTSRV_EXE_TEST_GUI_CHECK(ntsrv_exe_base_service_close_management_node(service,&key)==ERROR_NOT_FOUND);
    NTSRV_EXE_TEST_GUI_CHECK(WaitForSingleObject(target.hProcess,0)==WAIT_TIMEOUT);
    key=tree[0].key;
    NTSRV_EXE_TEST_GUI_CHECK(ntsrv_exe_base_service_close_management_node(service,&key)==ERROR_NOT_SUPPORTED);
    NTSRV_EXE_TEST_GUI_CHECK(WaitForSingleObject(target.hProcess,0)==WAIT_TIMEOUT);
    NTSRV_EXE_TEST_GUI_CHECK(WaitForSingleObject(carrier.hProcess,0)==WAIT_TIMEOUT);
    NTSRV_EXE_TEST_GUI_CHECK(WaitForSingleObject(receipt,0)==WAIT_TIMEOUT);
    /* The target is ended by its actual owner; the service merely observes
     * that exit and retires the Direct observation record. */
    NTSRV_EXE_TEST_GUI_CHECK(TerminateProcess(target.hProcess,ERROR_CANCELLED));
    NTSRV_EXE_TEST_GUI_CHECK(WaitForSingleObject(target.hProcess,5000)==WAIT_OBJECT_0);
    EnterCriticalSection(&service->lock);ntsrv_exe_service_prune_gui_records(service);LeaveCriticalSection(&service->lock);
    record=NULL;
    NTSRV_EXE_TEST_GUI_CHECK(WaitForSingleObject(receipt,0)==WAIT_OBJECT_0);
    NTSRV_EXE_TEST_GUI_CHECK(ntsrv_exe_base_service_close_management_node(service,&key)==ERROR_NOT_FOUND);
    free(tree);tree=NULL;
    NTSRV_EXE_TEST_GUI_CHECK(!ntsrv_exe_base_service_snapshot_copy(service,&epoch,&tree,&count) && !count && !tree);
    result=0;
cleanup:
    if(tree)free(tree);
    if(target.hProcess){TerminateProcess(target.hProcess,ERROR_CANCELLED);WaitForSingleObject(target.hProcess,5000);}
    if(service){EnterCriticalSection(&service->lock);ntsrv_exe_service_prune_gui_records(service);LeaveCriticalSection(&service->lock);}
    if(worker)ntsrv_exe_base_service_disconnect(worker);
    if(service && !ntsrv_exe_base_service_stop(service))result=1;
    if(receipt)CloseHandle(receipt);
    if(target.hThread)CloseHandle(target.hThread);if(target.hProcess)CloseHandle(target.hProcess);
    if(carrier.hProcess){TerminateProcess(carrier.hProcess,ERROR_CANCELLED);WaitForSingleObject(carrier.hProcess,5000);}
    if(carrier.hThread)CloseHandle(carrier.hThread);if(carrier.hProcess)CloseHandle(carrier.hProcess);
    if(!result)puts("PASS management GUI: observed target has no close action; actual exit owns completion");
    return result;
#undef NTSRV_EXE_TEST_GUI_CHECK
}

/* Trusted fixture inserts only the existing watch record; all residency,
 * cancellation and shutdown decisions execute the production archive. */
int ntsrv_exe_test_shared_worker_residency(void)
{
    ntsrv_exe_base_service *service=ntsrv_exe_base_service_start();
    ntsrv_exe_base_connection *worker=NULL,*root=NULL;
    ntsrv_exe_base_worker_watch watch={0};
    PROCESS_INFORMATION child={0};STARTUPINFOW startup={sizeof(startup)};
    WCHAR image[MAX_PATH],command[MAX_PATH+32];
    DWORD generation=0,root_generation=0,index;
#define NTSRV_EXE_TEST_RETIRE_CHECK(value) do {if(!(value)){fprintf(stderr,"FAIL unbound line %d\n",__LINE__);return 1;}}while(0)
    NTSRV_EXE_TEST_RETIRE_CHECK(service && GetModuleFileNameW(NULL,image,ARRAYSIZE(image)));
    swprintf_s(command,ARRAYSIZE(command),L"\"%ls\" --reservation-child",image);
    NTSRV_EXE_TEST_RETIRE_CHECK(CreateProcessW(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
        NULL,NULL,&startup,&child));
    NTSRV_EXE_TEST_RETIRE_CHECK(!ntsrv_exe_base_service_connect(service,child.hProcess,&worker,&generation));
    watch.service=service;watch.kind=NTSRV_EXE_BASE_WORKER_NATIVE;
    watch.process.ProcessHandle=child.hProcess;watch.process.SequenceNumber=generation;
    watch.shutdown=CreateEventW(NULL,TRUE,FALSE,NULL);NTSRV_EXE_TEST_RETIRE_CHECK(watch.shutdown);
    watch.console_close=CreateEventW(NULL,TRUE,FALSE,NULL);NTSRV_EXE_TEST_RETIRE_CHECK(watch.console_close);
    EnterCriticalSection(&service->lock);
    worker->native_worker=TRUE;
    InsertTailList(&service->worker_watches,&watch.link);
    LeaveCriticalSection(&service->lock);
    NTSRV_EXE_TEST_RETIRE_CHECK(!ntsrv_exe_base_service_reconcile_frontends(service));
    NTSRV_EXE_TEST_RETIRE_CHECK(WaitForSingleObject(watch.shutdown,0)==WAIT_TIMEOUT);
    EnterCriticalSection(&service->lock);
    worker->native_inflight=1;
    LeaveCriticalSection(&service->lock);
    NTSRV_EXE_TEST_RETIRE_CHECK(!ntsrv_exe_base_service_reconcile_frontends(service));
    NTSRV_EXE_TEST_RETIRE_CHECK(WaitForSingleObject(watch.shutdown,0)==WAIT_TIMEOUT);
    EnterCriticalSection(&service->lock);worker->native_inflight=0;LeaveCriticalSection(&service->lock);
    NTSRV_EXE_TEST_RETIRE_CHECK(!ntsrv_exe_base_service_reconcile_frontends(service));
    NTSRV_EXE_TEST_RETIRE_CHECK(WaitForSingleObject(watch.shutdown,0)==WAIT_TIMEOUT);
    /* Shared WOW also has no app-idle retirement. Its original task/kernel
     * exit still owns a separate WOW lifetime, not this service timer. */
    EnterCriticalSection(&service->lock);
    watch.kind=NTSRV_EXE_BASE_WORKER_WOW;watch.wow=TRUE;worker->native_worker=FALSE;
    LeaveCriticalSection(&service->lock);
    NTSRV_EXE_TEST_RETIRE_CHECK(!ntsrv_exe_base_service_reconcile_frontends(service));
    NTSRV_EXE_TEST_RETIRE_CHECK(WaitForSingleObject(watch.shutdown,0)==WAIT_TIMEOUT);
    NTSRV_EXE_TEST_RETIRE_CHECK(WaitForSingleObject(child.hProcess,0)==WAIT_TIMEOUT);
    /* Paired DOS/native relationship decisions read this same watch, even
     * when its Console identity does not match the root's Console. */
    NTSRV_EXE_TEST_RETIRE_CHECK(!ntsrv_exe_base_service_connect(service,GetCurrentProcess(),&root,&root_generation));
    root->frontend.capability=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(ntsrv_exe_service_publish_frontend(&root->frontend))return 1;
    NTSRV_EXE_TEST_RETIRE_CHECK(root->frontend.capability);
    for(index=0;index<2;++index) {
        EnterCriticalSection(&service->lock);
        watch.wow=FALSE;watch.kind=index ? NTSRV_EXE_BASE_WORKER_NATIVE : NTSRV_EXE_BASE_WORKER_DOS;
        watch.console=(HANDLE)123;root->console=(HANDLE)456;
        root->frontend.closing=FALSE;
        NTSRV_EXE_TEST_RETIRE_CHECK(!ntsrv_exe_service_bind_worker_root(service,child.hProcess,&root->frontend));
        NTSRV_EXE_TEST_RETIRE_CHECK(watch.frontend_root_generation==root_generation && ntsrv_exe_service_root_has_worker(root));
        LeaveCriticalSection(&service->lock);
        NTSRV_EXE_TEST_RETIRE_CHECK(!ntsrv_exe_base_service_reconcile_frontends(service));
        NTSRV_EXE_TEST_RETIRE_CHECK(WaitForSingleObject(watch.shutdown,0)==WAIT_TIMEOUT);
        EnterCriticalSection(&service->lock);root->frontend.closing=TRUE;LeaveCriticalSection(&service->lock);
        NTSRV_EXE_TEST_RETIRE_CHECK(!ntsrv_exe_base_service_reconcile_frontends(service));
        NTSRV_EXE_TEST_RETIRE_CHECK(WaitForSingleObject(watch.console_close,0)==WAIT_OBJECT_0);
        NTSRV_EXE_TEST_RETIRE_CHECK(WaitForSingleObject(watch.shutdown,0)==WAIT_TIMEOUT);
        NTSRV_EXE_TEST_RETIRE_CHECK(ResetEvent(watch.console_close));
    }
    /* Native final-empty completion uses the same root authority, but only
     * its creating launcher may retire a self-created Console. Borrowed and
     * nested Console sessions remain resident. No original PIF is replaced. */
    EnterCriticalSection(&service->lock);
    worker->native_worker=TRUE;worker->console=root->console;
    worker->retained_frontend_root=root->frontend.key.instance;root->frontend.closing=FALSE;
    root->frontend.terminal_retire=TRUE;watch.close_kind=NTSRV_EXE_WORKER_CLOSE_NONE;
    NTSRV_EXE_TEST_RETIRE_CHECK(ResetEvent(watch.console_close));
    NTSRV_EXE_TEST_RETIRE_CHECK(!ntsrv_exe_base_service_reconcile_frontends(service));
    NTSRV_EXE_TEST_RETIRE_CHECK(WaitForSingleObject(watch.console_close,0)==WAIT_TIMEOUT);
    root->frontend.terminal_retire=FALSE;
    watch.close_kind=NTSRV_EXE_WORKER_CLOSE_NONE;
    NTSRV_EXE_TEST_RETIRE_CHECK(ResetEvent(watch.shutdown));
    /* An inner DOS/native Run16 shares the root but is never its creator.
     * Its completion must not admit a terminal-retire barrier that blocks
     * the live parent carrier's later command/exit completion. */
    root->frontend.native.creator_generation=generation+1;
    root->frontend.terminal_retire=FALSE;
    ntsrv_exe_service_retire_completed_root(worker);
    NTSRV_EXE_TEST_RETIRE_CHECK(!root->frontend.terminal_retire && !root->frontend.closing &&
        watch.close_kind==NTSRV_EXE_WORKER_CLOSE_NONE &&
        WaitForSingleObject(watch.shutdown,0)==WAIT_TIMEOUT);
    root->frontend.native.creator_generation=generation;root->frontend.native.borrowed=TRUE;
    ntsrv_exe_service_retire_completed_root(worker);
    NTSRV_EXE_TEST_RETIRE_CHECK(!root->frontend.closing);
    root->frontend.native.borrowed=FALSE;
    ntsrv_exe_service_retire_completed_root(worker);
    NTSRV_EXE_TEST_RETIRE_CHECK(root->frontend.terminal_retire && !root->frontend.closing);
    NTSRV_EXE_TEST_RETIRE_CHECK(watch.close_kind==NTSRV_EXE_WORKER_CLOSE_WORKER &&
        WaitForSingleObject(watch.shutdown,0)==WAIT_OBJECT_0);
    RemoveEntryList(&watch.link);
    ntsrv_exe_service_advance_terminal_root_retire(service,root->frontend.key.instance);
    NTSRV_EXE_TEST_RETIRE_CHECK(!root->frontend.closing && !root->frontend.terminal_retire);
    /* Probe the inverse COMMAND exit shape: a DOS root is complete while a
     * nested NTVWM-CUI carrier is idle.  NTSRV must issue the same close,
     * keep the frontend lease until actual carrier rundown, then arm the
     * existing launcher return path.  No shell name or timing participates. */
    root->frontend.closing=FALSE;root->frontend.terminal_retire=FALSE;
    root->frontend_return_pending=FALSE;root->frontend.native.creator_generation=root_generation;
    root->retained_frontend_root=root->frontend.key.instance;root->console=(HANDLE)456;
    worker->console=root->console;worker->native_worker=TRUE;worker->native_inflight=1;
    NTSRV_EXE_TEST_RETIRE_CHECK(IsListEmpty(&worker->win32records));
    watch.close_kind=NTSRV_EXE_WORKER_CLOSE_NONE;
    InsertTailList(&service->worker_watches,&watch.link);
    NTSRV_EXE_TEST_RETIRE_CHECK(ResetEvent(watch.shutdown));
    ntsrv_exe_service_retire_completed_root(root);
    NTSRV_EXE_TEST_RETIRE_CHECK(root->frontend.terminal_retire && !root->frontend.closing);
    NTSRV_EXE_TEST_RETIRE_CHECK(watch.close_kind==NTSRV_EXE_WORKER_CLOSE_NONE &&
        WaitForSingleObject(watch.shutdown,0)==WAIT_TIMEOUT);
    worker->native_inflight=0;
    ntsrv_exe_service_advance_terminal_root_retire(service,root->frontend.key.instance);
    NTSRV_EXE_TEST_RETIRE_CHECK(watch.close_kind==NTSRV_EXE_WORKER_CLOSE_WORKER &&
        WaitForSingleObject(watch.shutdown,0)==WAIT_OBJECT_0);
    RemoveEntryList(&watch.link);
    ntsrv_exe_service_advance_terminal_root_retire(service,root->frontend.key.instance);
    NTSRV_EXE_TEST_RETIRE_CHECK(!root->frontend.closing && !root->frontend.terminal_retire &&
        !root->frontend_return_pending);
    NTSRV_EXE_TEST_RETIRE_CHECK(root->frontend.native.restored=CreateEventW(NULL,TRUE,FALSE,NULL));
    root->frontend.native.borrowed=TRUE;
    NTSRV_EXE_TEST_RETIRE_CHECK(!ntsrv_exe_base_service_frontend_lease_ready(root,GetCurrentProcessId(),root_generation));
    NTSRV_EXE_TEST_RETIRE_CHECK(root->frontend.native.idle && !root->frontend.closing);
    root->frontend.native.borrowed=FALSE;
    NTSRV_EXE_TEST_RETIRE_CHECK(ResetEvent(root->frontend.native.restored));
    NTSRV_EXE_TEST_RETIRE_CHECK(!ntsrv_exe_base_service_frontend_lease_ready(root,GetCurrentProcessId(),root_generation));
    NTSRV_EXE_TEST_RETIRE_CHECK(!root->frontend.native.idle && root->frontend.closing &&
        WaitForSingleObject(root->frontend.native.restored,0)==WAIT_OBJECT_0);
    /* The direct root has one more real shape: COMMAND's DOS carrier and an
     * idle NTVWM-CUI carrier can overlap while the root is retiring.  They
     * are different worker implementations, not different ownership.  The
     * service must dispatch worker-close to either text kind instead of
     * waiting forever for a live DOS watch that it never instructed. */
    root->frontend.closing=FALSE;root->frontend.terminal_retire=FALSE;
    root->frontend_return_pending=FALSE;root->frontend.native.creator_generation=generation;
    root->retained_frontend_root=root->frontend.key.instance;worker->native_worker=FALSE;
    watch.kind=NTSRV_EXE_BASE_WORKER_DOS;watch.close_kind=NTSRV_EXE_WORKER_CLOSE_NONE;
    InsertTailList(&service->worker_watches,&watch.link);
    NTSRV_EXE_TEST_RETIRE_CHECK(ResetEvent(watch.shutdown));
    ntsrv_exe_service_retire_completed_root(worker);
    NTSRV_EXE_TEST_RETIRE_CHECK(root->frontend.terminal_retire && !root->frontend.closing &&
        watch.close_kind==NTSRV_EXE_WORKER_CLOSE_WORKER &&
        WaitForSingleObject(watch.shutdown,0)==WAIT_OBJECT_0);
    RemoveEntryList(&watch.link);
    ntsrv_exe_service_advance_terminal_root_retire(service,root->frontend.key.instance);
    NTSRV_EXE_TEST_RETIRE_CHECK(!root->frontend.closing && !root->frontend.terminal_retire &&
        !root->frontend_return_pending);
    LeaveCriticalSection(&service->lock);
    ntsrv_exe_service_release_frontend_association(watch.frontend_association);watch.frontend_association=NULL;
    NTSRV_EXE_TEST_RETIRE_CHECK(!ntsrv_exe_base_service_disconnect(root));
    NTSRV_EXE_TEST_RETIRE_CHECK(!ntsrv_exe_base_service_disconnect(worker));
    NTSRV_EXE_TEST_RETIRE_CHECK(ntsrv_exe_base_service_is_empty(service) && ntsrv_exe_base_service_stop(service));
    NTSRV_EXE_TEST_RETIRE_CHECK(TerminateProcess(child.hProcess,0));
    CloseHandle(child.hThread);CloseHandle(child.hProcess);CloseHandle(watch.shutdown);
    CloseHandle(watch.console_close);
    puts("PASS shared GUI carrier: native/WOW residency, root authority, Console-close, and terminal idle-CUI carrier retirement");
    return 0;
#undef NTSRV_EXE_TEST_RETIRE_CHECK
}

/* Trust only the fixture's prepared process identities. The production
 * rundown must preserve cancellation before delivery for either worker kind,
 * and release an already closed physical route rather than retaining it. */
int ntsrv_exe_test_route_cancellation(void)
{
    DWORD kind,phase;
    for(kind=0;kind<2;++kind)for(phase=0;phase<3;++phase) {
        ntsrv_exe_base_service *service=ntsrv_exe_base_service_start();
        ntsrv_exe_base_connection *root=NULL;
        ntsrv_exe_frontend_route *route;
        DWORD generation;
#define NTSRV_EXE_TEST_CANCEL_CHECK(value) do {if(!(value)){fprintf(stderr,"FAIL cancellation kind=%lu phase=%lu line=%d\n",kind,phase,__LINE__);return 1;}}while(0)
        NTSRV_EXE_TEST_CANCEL_CHECK(service && !ntsrv_exe_base_service_connect(service,GetCurrentProcess(),&root,&generation));
        root->frontend.capability=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(ntsrv_exe_service_publish_frontend(&root->frontend))return 1;
        NTSRV_EXE_TEST_CANCEL_CHECK(root->frontend.capability);
        route=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*route));
        NTSRV_EXE_TEST_CANCEL_CHECK(route);
        route->root=&root->frontend;route->native_worker=kind!=0;
        route->io_worker_closed=route->io_frontend_closed=phase==1;
        NTSRV_EXE_TEST_CANCEL_CHECK(DuplicateHandle(GetCurrentProcess(),GetCurrentProcess(),GetCurrentProcess(),
            &route->worker,SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,0));
        route->ready=CreateEventW(NULL,TRUE,FALSE,NULL);NTSRV_EXE_TEST_CANCEL_CHECK(route->ready);
        InsertTailList(&service->frontend_routes,&route->link);
        EnterCriticalSection(&service->lock);
        if(phase==2){
            /* The frontend also vanishes before it can acknowledge detach. */
            root->frontend.io_route=route;
            route->io_releasing=TRUE;
            ntsrv_exe_service_depart_worker(route);
            NTSRV_EXE_TEST_CANCEL_CHECK(root->frontend.io_route==route);
        }
        ntsrv_exe_service_clear_frontend(root);
        NTSRV_EXE_TEST_CANCEL_CHECK(!root->frontend.io_route);
        if(phase)NTSRV_EXE_TEST_CANCEL_CHECK(IsListEmpty(&service->frontend_routes));
        else {
            NTSRV_EXE_TEST_CANCEL_CHECK(!IsListEmpty(&service->frontend_routes));
            NTSRV_EXE_TEST_CANCEL_CHECK(!route->root && !route->pipe && !route->ready);
            NTSRV_EXE_TEST_CANCEL_CHECK(ntsrv_exe_service_authorize_worker_io(root,GetCurrentProcessId())==ERROR_PIPE_NOT_CONNECTED);
            /* The cancellation tombstone holds the same live process until
             * its owning rundown; an idle prune must not discard the proof. */
            ntsrv_exe_service_prune_cancelled_frontends(service);
            NTSRV_EXE_TEST_CANCEL_CHECK(!IsListEmpty(&service->frontend_routes));
            ntsrv_exe_service_delete_frontend(route);
        }
        LeaveCriticalSection(&service->lock);
        NTSRV_EXE_TEST_CANCEL_CHECK(!ntsrv_exe_base_service_disconnect(root));
        NTSRV_EXE_TEST_CANCEL_CHECK(ntsrv_exe_base_service_is_empty(service) && ntsrv_exe_base_service_stop(service));
#undef NTSRV_EXE_TEST_CANCEL_CHECK
    }
    puts("PASS paired route cancellation: pending identity retained, closed lease removed, no cross-root acquisition");
    return 0;
}

static void WINAPI ntsrv_exe_test_worker_cleanup_seen(void *context)
{
    (void)SetEvent((HANDLE)context);
}

int ntsrv_exe_test_prepared_native_root_loss(void)
{
    ntsrv_exe_base_service *service=ntsrv_exe_base_service_start();
    ntsrv_exe_base_connection *root=NULL,*worker=NULL;
    PROCESS_INFORMATION child={0};STARTUPINFOW startup={sizeof(startup)};
    WCHAR image[MAX_PATH],command[MAX_PATH+32];
    DWORD root_generation=0,worker_generation=0,member=GetCurrentProcessId();
    uint64_t reservation=0;HANDLE shutdown=NULL,cleanup_seen=NULL;
#define NTSRV_EXE_TEST_PREPARED_CHECK(value) do {if(!(value)){fprintf(stderr,"FAIL prepared root loss line=%d\n",__LINE__);return 1;}}while(0)
    NTSRV_EXE_TEST_PREPARED_CHECK(service);
    cleanup_seen=CreateEventW(NULL,TRUE,FALSE,NULL);NTSRV_EXE_TEST_PREPARED_CHECK(cleanup_seen);
    NTSRV_EXE_TEST_PREPARED_CHECK(ntsrv_exe_base_service_configure_empty_notify(service,ntsrv_exe_test_worker_cleanup_seen,cleanup_seen));
    NTSRV_EXE_TEST_PREPARED_CHECK(!ntsrv_exe_base_service_connect(service,GetCurrentProcess(),&root,&root_generation));
    root->frontend.capability=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(ntsrv_exe_service_publish_frontend(&root->frontend))return 1;
    NTSRV_EXE_TEST_PREPARED_CHECK(root->frontend.capability);
    NTSRV_EXE_TEST_PREPARED_CHECK(!ntsrv_exe_base_service_report_console_members(root,member,root_generation,1,&member));
    NTSRV_EXE_TEST_PREPARED_CHECK(!ntsrv_exe_base_service_create_native_reservation(root,member,root_generation,
        COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_CUI,&reservation));
    NTSRV_EXE_TEST_PREPARED_CHECK(GetModuleFileNameW(NULL,image,ARRAYSIZE(image)));
    swprintf_s(command,ARRAYSIZE(command),L"\"%ls\" --reservation-child",image);
    NTSRV_EXE_TEST_PREPARED_CHECK(CreateProcessW(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
        NULL,NULL,&startup,&child));
    NTSRV_EXE_TEST_PREPARED_CHECK(!ntsrv_exe_base_service_prepare_worker(root,member,root_generation,reservation,child.hProcess));
    NTSRV_EXE_TEST_PREPARED_CHECK(!ntsrv_exe_base_service_request_frontend(root,member,root_generation,root->frontend.capability));
    EnterCriticalSection(&service->lock);
    ntsrv_exe_service_clear_frontend(root);
    LeaveCriticalSection(&service->lock);
    /* Connect must consume the canceled exact-process grant, not the still
     * valid Console membership fallback. No substitute worker is selected. */
    NTSRV_EXE_TEST_PREPARED_CHECK(!ntsrv_exe_base_service_connect(service,child.hProcess,&worker,&worker_generation));
    NTSRV_EXE_TEST_PREPARED_CHECK(!ntsrv_exe_test_connection_control(FALSE,worker,child.dwProcessId,worker_generation,&shutdown));
    NTSRV_EXE_TEST_PREPARED_CHECK(WaitForSingleObject(shutdown,0)==WAIT_TIMEOUT);
    CloseHandle(shutdown);shutdown=NULL;
    NTSRV_EXE_TEST_PREPARED_CHECK(!ntsrv_exe_test_connection_control(TRUE,worker,child.dwProcessId,worker_generation,&shutdown));
    NTSRV_EXE_TEST_PREPARED_CHECK(WaitForSingleObject(shutdown,0)==WAIT_OBJECT_0);
    NTSRV_EXE_TEST_PREPARED_CHECK(!ntsrv_exe_service_worker_root(worker));
    CloseHandle(shutdown);
    NTSRV_EXE_TEST_PREPARED_CHECK(TerminateProcess(child.hProcess,ERROR_CANCELLED));
    NTSRV_EXE_TEST_PREPARED_CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
    NTSRV_EXE_TEST_PREPARED_CHECK(WaitForSingleObject(cleanup_seen,5000)==WAIT_OBJECT_0);
    NTSRV_EXE_TEST_PREPARED_CHECK(!ntsrv_exe_base_service_disconnect(worker));
    NTSRV_EXE_TEST_PREPARED_CHECK(!ntsrv_exe_base_service_disconnect(root));
    CloseHandle(child.hThread);CloseHandle(child.hProcess);
    NTSRV_EXE_TEST_PREPARED_CHECK(ntsrv_exe_base_service_is_empty(service) && ntsrv_exe_base_service_stop(service));
    CloseHandle(cleanup_seen);
    puts("PASS prepared native root loss: claim consumes cancellation, Console-close signaled without worker-close, no adoption");
    return 0;
#undef NTSRV_EXE_TEST_PREPARED_CHECK
}

typedef struct ntsrv_exe_test_io_transition {
    ntsrv_exe_base_connection *worker;
    DWORD pid,generation,action,error;
    HANDLE entered;
} ntsrv_exe_test_io_transition;
static DWORD WINAPI ntsrv_exe_test_run_io_transition(void *context)
{
    ntsrv_exe_test_io_transition *test=context;
    SetEvent(test->entered);
    test->error=ntsrv_exe_base_service_worker_io_transition(test->worker,test->pid,
        test->generation,test->action);
    return test->error;
}

/* Trusted fixture seeds two admitted associations, not a replacement broker.
 * Production registration/selection authentication is tested separately. All
 * grants, waits and disconnect acknowledgements below run the actual archive. */
int ntsrv_exe_test_io_authority(void)
{
    ntsrv_exe_base_service *service=ntsrv_exe_base_service_start();
    ntsrv_exe_base_connection *root=NULL,*workers[2]={NULL,NULL};
    ntsrv_exe_frontend_route *routes[2]={NULL,NULL};
    ntsrv_exe_base_worker_watch watches[2]={{0},{0}};
    BOOL watched[2]={FALSE,FALSE};
    PROCESS_INFORMATION children[2]={{0},{0}};
    STARTUPINFOW startup={sizeof(startup)};
    DWORD root_generation=0,generations[2]={0,0},index,request;
    HANDLE endpoint=NULL,release_capability=NULL;
    WCHAR image[MAX_PATH],command[MAX_PATH+8];
    HANDLE release_thread=NULL,acquire_thread=NULL;
    ntsrv_exe_test_io_transition release={0},acquire={0};
    int result=1;
#define NTSRV_EXE_TEST_IO_CHECK(value) do { if(!(value)) { fprintf(stderr,"FAIL I/O authority line %d\n",__LINE__);goto cleanup; } } while(0)
    NTSRV_EXE_TEST_IO_CHECK(service && GetModuleFileNameW(NULL,image,MAX_PATH));
    NTSRV_EXE_TEST_IO_CHECK(!ntsrv_exe_base_service_connect(service,GetCurrentProcess(),&root,&root_generation));
    root->frontend.capability=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(ntsrv_exe_service_publish_frontend(&root->frontend))return 1;
    NTSRV_EXE_TEST_IO_CHECK(root->frontend.capability);
    for(index=0;index<2;++index) {
        swprintf_s(command,ARRAYSIZE(command),L"\"%s\"",image);
        NTSRV_EXE_TEST_IO_CHECK(CreateProcessW(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
            NULL,NULL,&startup,&children[index]));
        NTSRV_EXE_TEST_IO_CHECK(!ntsrv_exe_base_service_connect(service,children[index].hProcess,&workers[index],&generations[index]));
        workers[index]->native_worker=TRUE;
        NTSRV_EXE_TEST_IO_CHECK(ntsrv_exe_base_service_worker_io_release_event(workers[index],children[index].dwProcessId,
            generations[index],&release_capability)==ERROR_ACCESS_DENIED && !release_capability);
        watches[index].process=workers[index]->process;watches[index].service=service;
        watches[index].kind=NTSRV_EXE_BASE_WORKER_NATIVE;
        NTSRV_EXE_TEST_IO_CHECK(!ntsrv_exe_service_bind_frontend_watch(&watches[index],&root->frontend));
        InsertTailList(&service->worker_watches,&watches[index].link);watched[index]=TRUE;
        NTSRV_EXE_TEST_IO_CHECK(ntsrv_exe_service_worker_root(workers[index])==root->frontend.key.instance && ntsrv_exe_service_root_has_worker(root));
        /* An association alone is not frontend admission. Keep that negative
         * before seeding the authenticated registration this fixture models. */
        NTSRV_EXE_TEST_IO_CHECK(ntsrv_exe_base_service_worker_io_release_event(workers[index],children[index].dwProcessId,
            generations[index],&release_capability)==ERROR_ACCESS_DENIED && !release_capability);
        workers[index]->native_frontend_registered=TRUE;
        NTSRV_EXE_TEST_IO_CHECK(ntsrv_exe_base_service_worker_io_release_event(workers[index],children[index].dwProcessId,
            generations[index]+1,&release_capability)==ERROR_ACCESS_DENIED && !release_capability);
        NTSRV_EXE_TEST_IO_CHECK(!ntsrv_exe_base_service_worker_io_release_event(workers[index],children[index].dwProcessId,
            generations[index],&release_capability));
        NTSRV_EXE_TEST_IO_CHECK(release_capability && !SetEvent(release_capability) && GetLastError()==ERROR_ACCESS_DENIED);
        CloseHandle(release_capability);release_capability=NULL;
        NTSRV_EXE_TEST_IO_CHECK(workers[index]->worker_io_release);
        routes[index]=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*routes[index]));
        NTSRV_EXE_TEST_IO_CHECK(routes[index]);
        routes[index]->root=&root->frontend;routes[index]->native_worker=TRUE;
        NTSRV_EXE_TEST_IO_CHECK(DuplicateHandle(GetCurrentProcess(),children[index].hProcess,GetCurrentProcess(),
            &routes[index]->worker,SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,0));
        InsertTailList(&service->frontend_routes,&routes[index]->link);
    }
    NTSRV_EXE_TEST_IO_CHECK(ntsrv_exe_base_service_worker_io_transition(workers[0],children[0].dwProcessId,generations[0],
        COMMON_PROTOCOL_WORKER_IO_ACQUIRE)==ERROR_ACCESS_DENIED);
    NTSRV_EXE_TEST_IO_CHECK(!root->frontend.io_route);
    EnterCriticalSection(&service->lock);
    index=ntsrv_exe_service_authorize_worker_io(workers[0],children[0].dwProcessId);
    LeaveCriticalSection(&service->lock);
    NTSRV_EXE_TEST_IO_CHECK(!index);
    NTSRV_EXE_TEST_IO_CHECK(!ntsrv_exe_base_service_worker_io_transition(workers[0],children[0].dwProcessId,generations[0],COMMON_PROTOCOL_WORKER_IO_ACQUIRE));
    NTSRV_EXE_TEST_IO_CHECK(root->frontend.io_route==routes[0]);
    NTSRV_EXE_TEST_IO_CHECK(ntsrv_exe_base_service_worker_io_transition(workers[0],children[0].dwProcessId,
        generations[0],COMMON_PROTOCOL_WORKER_IO_RELEASE_BEGIN)==ERROR_ACCESS_DENIED);
    {
        ntsrv_exe_base_win32_record *parent,*child;
        DWORD decision=99;
        parent=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*parent));
        NTSRV_EXE_TEST_IO_CHECK(parent);parent->request=11;
        InsertTailList(&workers[0]->win32records,&parent->link);
        child=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*child));
        NTSRV_EXE_TEST_IO_CHECK(child);child->request=12;
        InsertTailList(&workers[0]->win32records,&child->link);
        NTSRV_EXE_TEST_IO_CHECK(ntsrv_exe_base_service_worker_io_checkpoint(workers[0],children[0].dwProcessId,
            generations[0]+1,COMMON_PROTOCOL_WORKER_IO_CHECKPOINT_COMPLETE,12,&decision)==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_IO_CHECK(decision==COMMON_PROTOCOL_WORKER_IO_KEEP);
        NTSRV_EXE_TEST_IO_CHECK(ntsrv_exe_base_service_worker_io_checkpoint(workers[0],children[0].dwProcessId,
            generations[0],COMMON_PROTOCOL_WORKER_IO_CHECKPOINT_COMPLETE,99,&decision)==ERROR_INVALID_STATE);
        NTSRV_EXE_TEST_IO_CHECK(!ntsrv_exe_base_service_worker_io_checkpoint(workers[0],children[0].dwProcessId,
            generations[0],COMMON_PROTOCOL_WORKER_IO_CHECKPOINT_COMPLETE,12,&decision));
        NTSRV_EXE_TEST_IO_CHECK(decision==COMMON_PROTOCOL_WORKER_IO_KEEP && !routes[0]->io_release_ordered);
        NTSRV_EXE_TEST_IO_CHECK(ntsrv_exe_base_service_worker_io_checkpoint(workers[0],children[0].dwProcessId,
            generations[0],COMMON_PROTOCOL_WORKER_IO_CHECKPOINT_PAUSE,0,&decision)==ERROR_ACCESS_DENIED);
        /* Only the last direct completion can receive the service release
         * instruction. It does not yet notify the frontend to close. */
        child->completed=TRUE;
        NTSRV_EXE_TEST_IO_CHECK(!ntsrv_exe_base_service_worker_io_checkpoint(workers[0],children[0].dwProcessId,
            generations[0],COMMON_PROTOCOL_WORKER_IO_CHECKPOINT_COMPLETE,11,&decision));
        NTSRV_EXE_TEST_IO_CHECK(decision==COMMON_PROTOCOL_WORKER_IO_RELEASE && routes[0]->io_release_ordered &&
            !routes[0]->io_releasing && !routes[0]->io_frontend_closed);
        EnterCriticalSection(&service->lock);
        index=ntsrv_exe_service_authorize_worker_io(workers[0],children[0].dwProcessId);
        LeaveCriticalSection(&service->lock);
        NTSRV_EXE_TEST_IO_CHECK(index==ERROR_BUSY);
        NTSRV_EXE_TEST_IO_CHECK(ntsrv_exe_base_service_worker_io_transition(workers[0],children[0].dwProcessId,
            generations[0],COMMON_PROTOCOL_WORKER_IO_ACQUIRE)==ERROR_BUSY);
        NTSRV_EXE_TEST_IO_CHECK(root->frontend.io_route==routes[0] && !routes[0]->io_releasing);
    }
    NTSRV_EXE_TEST_IO_CHECK(ntsrv_exe_base_service_worker_io_transition(workers[1],children[1].dwProcessId,generations[1],
        COMMON_PROTOCOL_WORKER_IO_ACQUIRE)==ERROR_ACCESS_DENIED);
    NTSRV_EXE_TEST_IO_CHECK(WaitForSingleObject(workers[0]->worker_io_release,0)==WAIT_TIMEOUT);
    EnterCriticalSection(&service->lock);
    index=ntsrv_exe_service_authorize_worker_io(workers[1],children[1].dwProcessId);
    LeaveCriticalSection(&service->lock);
    NTSRV_EXE_TEST_IO_CHECK(!index && WaitForSingleObject(workers[0]->worker_io_release,0)==WAIT_OBJECT_0);
    acquire.worker=workers[1];acquire.pid=children[1].dwProcessId;
    acquire.generation=generations[1];acquire.action=COMMON_PROTOCOL_WORKER_IO_ACQUIRE;
    acquire.entered=CreateEventW(NULL,TRUE,FALSE,NULL);NTSRV_EXE_TEST_IO_CHECK(acquire.entered);
    acquire_thread=CreateThread(NULL,0,ntsrv_exe_test_run_io_transition,&acquire,0,NULL);NTSRV_EXE_TEST_IO_CHECK(acquire_thread);
    NTSRV_EXE_TEST_IO_CHECK(WaitForSingleObject(acquire.entered,5000)==WAIT_OBJECT_0);
    NTSRV_EXE_TEST_IO_CHECK(WaitForSingleObject(acquire_thread,25)==WAIT_TIMEOUT);
    NTSRV_EXE_TEST_IO_CHECK(WaitForSingleObject(workers[0]->worker_io_release,0)==WAIT_TIMEOUT);
    NTSRV_EXE_TEST_IO_CHECK(root->frontend.io_route==routes[0]);
    NTSRV_EXE_TEST_IO_CHECK(!ntsrv_exe_base_service_worker_io_transition(workers[0],children[0].dwProcessId,generations[0],COMMON_PROTOCOL_WORKER_IO_RELEASE_BEGIN));
    NTSRV_EXE_TEST_IO_CHECK(WaitForSingleObject(root->frontend.capability,0)==WAIT_OBJECT_0);
    request=MAXDWORD;
    NTSRV_EXE_TEST_IO_CHECK(!ntsrv_exe_base_service_frontend_request_instance(root,GetCurrentProcessId(),root_generation,&root->frontend.key,&request,&endpoint));
    NTSRV_EXE_TEST_IO_CHECK(!request && !endpoint && root->frontend.io_route==routes[0]);
    release.worker=workers[0];release.pid=children[0].dwProcessId;
    release.generation=generations[0];release.action=COMMON_PROTOCOL_WORKER_IO_RELEASED;
    release.entered=CreateEventW(NULL,TRUE,FALSE,NULL);NTSRV_EXE_TEST_IO_CHECK(release.entered);
    release_thread=CreateThread(NULL,0,ntsrv_exe_test_run_io_transition,&release,0,NULL);NTSRV_EXE_TEST_IO_CHECK(release_thread);
    NTSRV_EXE_TEST_IO_CHECK(WaitForSingleObject(release.entered,5000)==WAIT_OBJECT_0);
    NTSRV_EXE_TEST_IO_CHECK(WaitForSingleObject(release_thread,25)==WAIT_TIMEOUT);
    NTSRV_EXE_TEST_IO_CHECK(WaitForSingleObject(acquire_thread,0)==WAIT_TIMEOUT);
    NTSRV_EXE_TEST_IO_CHECK(root->frontend.io_route==routes[0]);
    NTSRV_EXE_TEST_IO_CHECK(ntsrv_exe_base_service_frontend_io_disconnected_instance(root,GetCurrentProcessId(),root_generation+1,&root->frontend.key)==ERROR_ACCESS_DENIED);
    NTSRV_EXE_TEST_IO_CHECK(!ntsrv_exe_base_service_frontend_io_disconnected_instance(root,GetCurrentProcessId(),root_generation,&root->frontend.key));
    NTSRV_EXE_TEST_IO_CHECK(WaitForSingleObject(release_thread,5000)==WAIT_OBJECT_0 && !release.error);
    NTSRV_EXE_TEST_IO_CHECK(WaitForSingleObject(acquire_thread,5000)==WAIT_OBJECT_0 && !acquire.error);
    NTSRV_EXE_TEST_IO_CHECK(root->frontend.io_route==routes[1] && !routes[0]->io_requested);
    NTSRV_EXE_TEST_IO_CHECK(ntsrv_exe_base_service_worker_io_transition(workers[0],children[0].dwProcessId,generations[0],
        COMMON_PROTOCOL_WORKER_IO_ACQUIRE)==ERROR_ACCESS_DENIED);
    /* A finished physical connection is not an unaccepted DOS startup.
     * Launcher rundown must retain the resident worker/root association. */
    routes[0]->native_worker=FALSE;routes[0]->request=generations[0];
    ntsrv_exe_service_clear_frontend(workers[0]);
    NTSRV_EXE_TEST_IO_CHECK(routes[0]->root==&root->frontend);
    {
        DWORD pending=MAXDWORD,tasks=MAXDWORD;
        /* The second grant has been delivered. Worker death during the
         * ordered release cannot acknowledge the still-open frontend reader. */
        routes[1]->delivered=TRUE;
        EnterCriticalSection(&service->lock);
        index=ntsrv_exe_service_authorize_worker_io(workers[0],children[0].dwProcessId);
        LeaveCriticalSection(&service->lock);
        NTSRV_EXE_TEST_IO_CHECK(!index && routes[1]->io_release_ordered);
        NTSRV_EXE_TEST_IO_CHECK(!ntsrv_exe_base_service_worker_io_transition(workers[1],children[1].dwProcessId,
            generations[1],COMMON_PROTOCOL_WORKER_IO_RELEASE_BEGIN));
        NTSRV_EXE_TEST_IO_CHECK(TerminateProcess(children[1].hProcess,ERROR_PROCESS_ABORTED));
        NTSRV_EXE_TEST_IO_CHECK(WaitForSingleObject(children[1].hProcess,5000)==WAIT_OBJECT_0);
        NTSRV_EXE_TEST_IO_CHECK(!ntsrv_exe_base_service_reconcile_frontends(service));
        NTSRV_EXE_TEST_IO_CHECK(root->frontend.io_route==routes[1]);
        NTSRV_EXE_TEST_IO_CHECK(!ntsrv_exe_base_service_disconnect(workers[1]));
        workers[1]=NULL;
        NTSRV_EXE_TEST_IO_CHECK(!ntsrv_exe_base_service_frontend_request_instance(root,GetCurrentProcessId(),
            root_generation,&root->frontend.key,&request,&endpoint));
        NTSRV_EXE_TEST_IO_CHECK(!request && !endpoint && root->frontend.io_route==routes[1]);
        NTSRV_EXE_TEST_IO_CHECK(!ntsrv_exe_base_service_frontend_io_disconnected_instance(root,GetCurrentProcessId(),
            root_generation,&root->frontend.key));
        NTSRV_EXE_TEST_IO_CHECK(!root->frontend.io_route);
        NTSRV_EXE_TEST_IO_CHECK(!ntsrv_exe_base_service_worker_io_transition(workers[0],children[0].dwProcessId,
            generations[0],COMMON_PROTOCOL_WORKER_IO_ACQUIRE));
        NTSRV_EXE_TEST_IO_CHECK(root->frontend.io_route==routes[0]);
        routes[0]->delivered=TRUE;
        NTSRV_EXE_TEST_IO_CHECK(!ntsrv_exe_base_service_frontend_usage(root,GetCurrentProcessId(),root_generation,&pending,&tasks));
        NTSRV_EXE_TEST_IO_CHECK(!pending && !tasks);
    }
    result=0;
cleanup:
    if(release_capability)CloseHandle(release_capability);
    /* No client/guest or production shutdown policy is replaced. The only
     * terminated processes are this fixture's never-resumed child images. */
    if(release_thread){WaitForSingleObject(release_thread,12000);CloseHandle(release_thread);}
    if(acquire_thread){WaitForSingleObject(acquire_thread,12000);CloseHandle(acquire_thread);}
    if(release.entered)CloseHandle(release.entered);
    if(acquire.entered)CloseHandle(acquire.entered);
    for(index=0;index<2;++index) {
        if(watched[index]){RemoveEntryList(&watches[index].link);ntsrv_exe_service_release_frontend_association(watches[index].frontend_association);watches[index].frontend_association=NULL;}
        if(workers[index])ntsrv_exe_base_service_disconnect(workers[index]);
        if(children[index].hProcess) {
            TerminateProcess(children[index].hProcess,0);WaitForSingleObject(children[index].hProcess,5000);
            CloseHandle(children[index].hThread);CloseHandle(children[index].hProcess);
        }
    }
    if(root)ntsrv_exe_base_service_disconnect(root);
    if(service && !ntsrv_exe_base_service_stop(service))result=1;
    if(!result)puts("PASS broker I/O authority: acquisition cannot evict; admitted handoff waits for both close acknowledgements; parent cannot reacquire without resume grant");
    return result;
#undef NTSRV_EXE_TEST_IO_CHECK
}

/* Exercise the exact delivery boundary used by a direct DOS CheckVDM launch:
 * the visible root and the nested native launcher have different Console
 * locators, but the service issued the latter capability for that root.
 * Keep this here because the production take routine is intentionally private;
 * the fixture links the real service archive rather than copying its policy. */
int ntsrv_exe_test_native_command_distinct_context(void)
{
    ntsrv_exe_base_service *service=NULL;
    ntsrv_exe_base_connection *root=NULL,*launcher=NULL,*worker=NULL;
    PROCESS_INFORMATION children[2]={{0}};
    STARTUPINFOW startup={sizeof(startup)};
    ntsrv_exe_frontend_route route={0};
    HANDLE self=NULL,execution=NULL,sender=NULL,delivered_execution=NULL,frontend=NULL;
    WCHAR image[MAX_PATH],command[MAX_PATH+32];
    common_codec_run16_native_start payload={L"fixture.exe",L"OK",L".",L""};
    VDM_NATIVE view={0},actual={0};
    DWORD root_generation=0,launcher_generation=0,worker_generation=0,request=0,index;
    BOOL route_linked=FALSE,result=FALSE,locked=FALSE;
    BOOL (WINAPI *compare)(HANDLE,HANDLE)=(BOOL (WINAPI *)(HANDLE,HANDLE))
        GetProcAddress(GetModuleHandleW(L"kernelbase.dll"),"CompareObjectHandles");
#define NTSRV_EXE_TEST_CONTEXT_CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL distinct-context %d\\n",__LINE__);goto done;}}while(0)
    service=ntsrv_exe_base_service_start();
    self=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_DUP_HANDLE|SYNCHRONIZE,
        FALSE,GetCurrentProcessId());
    NTSRV_EXE_TEST_CONTEXT_CHECK(service && self && compare && GetModuleFileNameW(NULL,image,ARRAYSIZE(image)));
    for(index=0;index<2;++index) {
        NTSRV_EXE_TEST_CONTEXT_CHECK(swprintf_s(command,ARRAYSIZE(command),L"\"%ls\" --reservation-child",image)>0);
        NTSRV_EXE_TEST_CONTEXT_CHECK(CreateProcessW(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
            NULL,NULL,&startup,&children[index]));
    }
    NTSRV_EXE_TEST_CONTEXT_CHECK(!ntsrv_exe_base_service_connect(service,self,&root,&root_generation));
    NTSRV_EXE_TEST_CONTEXT_CHECK(!ntsrv_exe_base_service_connect(service,children[0].hProcess,&launcher,&launcher_generation));
    NTSRV_EXE_TEST_CONTEXT_CHECK(!ntsrv_exe_base_service_connect(service,children[1].hProcess,&worker,&worker_generation));
    EnterCriticalSection(&service->lock);locked=TRUE;
    root->frontend.capability=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(ntsrv_exe_service_publish_frontend(&root->frontend))return 1;
    root->console=(HANDLE)(ULONG_PTR)0x4514;
    root->console_member_processes=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,
        sizeof(*root->console_member_processes));
    NTSRV_EXE_TEST_CONTEXT_CHECK(root->frontend.capability && root->console_member_processes);
    root->console_member_count=1;
    NTSRV_EXE_TEST_CONTEXT_CHECK(DuplicateHandle(GetCurrentProcess(),self,GetCurrentProcess(),
        &root->console_member_processes[0],0,FALSE,DUPLICATE_SAME_ACCESS));
    worker->native_worker=TRUE;
    NTSRV_EXE_TEST_CONTEXT_CHECK(!ntsrv_exe_service_acquire_console_context(&root->frontend,(HANDLE)(ULONG_PTR)0x4515,
        worker_generation,&execution));
    LeaveCriticalSection(&service->lock);locked=FALSE;
    /* The public bind accepts only the server-issued capability above. */
    NTSRV_EXE_TEST_CONTEXT_CHECK(!ntsrv_exe_test_join(launcher,children[0].dwProcessId,
        launcher_generation,root->frontend.capability,execution));
    NTSRV_EXE_TEST_CONTEXT_CHECK(launcher->console==(HANDLE)(ULONG_PTR)0x4515 &&
        launcher->execution_worker_generation==worker_generation);
    EnterCriticalSection(&service->lock);locked=TRUE;
    route.root=&root->frontend;route.worker=worker->process.ProcessHandle;route.native_worker=TRUE;
    InsertTailList(&service->frontend_routes,&route.link);route_linked=TRUE;
    NTSRV_EXE_TEST_CONTEXT_CHECK(DuplicateHandle(GetCurrentProcess(),root->frontend.capability,GetCurrentProcess(),
        &launcher->channel_frontend,SYNCHRONIZE,FALSE,0));
    NTSRV_EXE_TEST_CONTEXT_CHECK(DuplicateHandle(GetCurrentProcess(),execution,GetCurrentProcess(),
        &launcher->frontend_execution,SYNCHRONIZE,FALSE,0));
    NTSRV_EXE_TEST_CONTEXT_CHECK(!common_codec_native_launch_view(&view,&payload));
    NTSRV_EXE_TEST_CONTEXT_CHECK(!common_codec_native_launch_copy(&launcher->native_command,&view));
    launcher->native_command_pending=TRUE;
    launcher->channel_worker_generation=worker_generation;
    launcher->frontend_channel_root=root->frontend.key.instance;
    LeaveCriticalSection(&service->lock);locked=FALSE;
    NTSRV_EXE_TEST_CONTEXT_CHECK(!ntsrv_exe_service_take_native_command(worker,children[1].dwProcessId,worker_generation,
        &actual,&sender,&delivered_execution,&frontend,&request,&index));
    NTSRV_EXE_TEST_CONTEXT_CHECK(!common_codec_native_launch_validate(&actual) && !wcscmp(actual.fields[1].data,payload.command) &&
        compare(delivered_execution,execution) && compare(frontend,root->frontend.capability));
    CloseHandle(sender);sender=NULL;CloseHandle(delivered_execution);delivered_execution=NULL;
    CloseHandle(frontend);frontend=NULL;
    common_codec_native_launch_free(&actual);
    /* An unissued locator cannot masquerade as the root's distinct context. */
    EnterCriticalSection(&service->lock);locked=TRUE;
    launcher->console=(HANDLE)(ULONG_PTR)0x4516;
    NTSRV_EXE_TEST_CONTEXT_CHECK(!common_codec_native_launch_copy(&launcher->native_command,&view));
    launcher->native_command_pending=TRUE;launcher->channel_worker_generation=worker_generation;
    launcher->frontend_channel_root=root->frontend.key.instance;
    NTSRV_EXE_TEST_CONTEXT_CHECK(DuplicateHandle(GetCurrentProcess(),root->frontend.capability,GetCurrentProcess(),
        &launcher->channel_frontend,SYNCHRONIZE,FALSE,0));
    LeaveCriticalSection(&service->lock);locked=FALSE;
    NTSRV_EXE_TEST_CONTEXT_CHECK(ntsrv_exe_service_take_native_command(worker,children[1].dwProcessId,worker_generation,
        &actual,&sender,&delivered_execution,&frontend,&request,&index)==ERROR_PIPE_NOT_CONNECTED);
    NTSRV_EXE_TEST_CONTEXT_CHECK(!sender && !delivered_execution && !frontend && !actual.fields[1].data);
    result=TRUE;
done:
    common_codec_native_launch_free(&actual);
    if(locked)LeaveCriticalSection(&service->lock);
    if(sender)CloseHandle(sender);if(delivered_execution)CloseHandle(delivered_execution);if(frontend)CloseHandle(frontend);
    if(route_linked) {EnterCriticalSection(&service->lock);RemoveEntryList(&route.link);LeaveCriticalSection(&service->lock);}
    if(launcher)ntsrv_exe_base_service_disconnect(launcher);
    if(worker)ntsrv_exe_base_service_disconnect(worker);
    if(root)ntsrv_exe_base_service_disconnect(root);
    if(service)ntsrv_exe_base_service_stop(service);
    if(execution)CloseHandle(execution);if(self)CloseHandle(self);
    for(index=0;index<2;++index)if(children[index].hProcess) {
        TerminateProcess(children[index].hProcess,0);WaitForSingleObject(children[index].hProcess,5000);
        CloseHandle(children[index].hThread);CloseHandle(children[index].hProcess);
    }
    if(result)puts("PASS native command distinct context: broker-issued root context delivers; foreign locator is rejected");
    return result ? 0 : 1;
#undef NTSRV_EXE_TEST_CONTEXT_CHECK
}

/* Fault injection changes only the local reference rights of the actual
 * notification object. The real production publisher/decision runs under
 * its existing lock; the owned handle is restored before leaving the seam. */
DWORD ntsrv_exe_test_frontend_notification_denied(ntsrv_exe_base_connection *root,
    DWORD pid,DWORD generation,DWORD nonce,BOOL decision,BOOL *closing)
{
    HANDLE original,readonly=NULL;
    DWORD error;
    if(!root || !closing)return ERROR_INVALID_PARAMETER;
    *closing=FALSE;
    EnterCriticalSection(&root->service->lock);
    original=root->frontend.capability;
    if(!DuplicateHandle(GetCurrentProcess(),original,GetCurrentProcess(),
        &readonly,SYNCHRONIZE,FALSE,0))error=GetLastError();
    else {
        root->frontend.capability=readonly;
        error=decision ? ntsrv_exe_base_service_frontend_join_decision(root,pid,generation,nonce,FALSE) :
            ntsrv_exe_service_refresh_frontend_work(root);
        *closing=root->frontend.closing;
        root->frontend.capability=original;
        CloseHandle(readonly);
    }
    LeaveCriticalSection(&root->service->lock);
    return error;
}

/* The initial member set is an ownership identity, not a periodically
 * refreshed process census.  When its final external process exits, only a
 * borrowed root is closed and the same NTSRV decision orders its worker out.
 * A launcher-owned Console must ignore that external-member predicate. */
int ntsrv_exe_test_borrowed_console_identity_loss(void)
{
    DWORD borrowed;
    for(borrowed=0;borrowed<=1;++borrowed) {
        ntsrv_exe_base_service *service=ntsrv_exe_base_service_start();
        ntsrv_exe_base_connection *root=NULL;
        ntsrv_exe_base_worker_watch watch={0};
        PROCESS_INFORMATION external={0};
        STARTUPINFOA startup={sizeof(startup)};
        HANDLE shutdown=NULL,worker_shutdown=NULL;
        DWORD generation=0;
        char image[MAX_PATH],command[MAX_PATH+32];
#define NTSRV_EXE_TEST_IDENTITY_CHECK(value) do {if(!(value)){fprintf(stderr,"FAIL borrowed Console identity loss borrowed=%lu line=%d\n",borrowed,__LINE__);return 1;}}while(0)
        NTSRV_EXE_TEST_IDENTITY_CHECK(service);
        NTSRV_EXE_TEST_IDENTITY_CHECK(GetModuleFileNameA(NULL,image,MAX_PATH));
        sprintf_s(command,sizeof(command),"\"%s\" --reservation-child",image);
        NTSRV_EXE_TEST_IDENTITY_CHECK(CreateProcessA(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
            NULL,NULL,&startup,&external));
        NTSRV_EXE_TEST_IDENTITY_CHECK(!ntsrv_exe_base_service_connect(service,GetCurrentProcess(),&root,&generation));
        root->frontend.capability=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(ntsrv_exe_service_publish_frontend(&root->frontend))return 1;
        root->frontend.native.console_window=1234;
        root->frontend.native.lease_registered=TRUE;
        root->frontend.native.borrowed=borrowed;
        root->console_member_count=2;
        root->console_member_processes=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,
            2*sizeof(*root->console_member_processes));
        NTSRV_EXE_TEST_IDENTITY_CHECK(root->frontend.capability &&
            root->console_member_processes);
        NTSRV_EXE_TEST_IDENTITY_CHECK(DuplicateHandle(GetCurrentProcess(),root->process.ProcessHandle,
            GetCurrentProcess(),&root->console_member_processes[0],SYNCHRONIZE|
            PROCESS_QUERY_LIMITED_INFORMATION,FALSE,0));
        NTSRV_EXE_TEST_IDENTITY_CHECK(DuplicateHandle(GetCurrentProcess(),external.hProcess,
            GetCurrentProcess(),&root->console_member_processes[1],SYNCHRONIZE|
            PROCESS_QUERY_LIMITED_INFORMATION,FALSE,0));
        shutdown=CreateEventW(NULL,TRUE,FALSE,NULL);NTSRV_EXE_TEST_IDENTITY_CHECK(shutdown);
        worker_shutdown=CreateEventW(NULL,TRUE,FALSE,NULL);NTSRV_EXE_TEST_IDENTITY_CHECK(worker_shutdown);
        NTSRV_EXE_TEST_IDENTITY_CHECK(!ntsrv_exe_service_bind_frontend_watch(&watch,&root->frontend));
        /* A real watch carries a live process and distinct control events.
         * Lost Console ownership must issue Console-close, not worker-close. */
        watch.process.ProcessHandle=GetCurrentProcess();
        watch.console_close=shutdown;
        watch.shutdown=worker_shutdown;
        EnterCriticalSection(&service->lock);
        InsertTailList(&service->worker_watches,&watch.link);
        LeaveCriticalSection(&service->lock);
        NTSRV_EXE_TEST_IDENTITY_CHECK(TerminateProcess(external.hProcess,0));
        NTSRV_EXE_TEST_IDENTITY_CHECK(WaitForSingleObject(external.hProcess,5000)==WAIT_OBJECT_0);
        NTSRV_EXE_TEST_IDENTITY_CHECK(!ntsrv_exe_base_service_reconcile_frontends(service));
        NTSRV_EXE_TEST_IDENTITY_CHECK((root->frontend.closing ? 1u : 0u)==borrowed);
        const DWORD expected = borrowed ? WAIT_OBJECT_0 : WAIT_TIMEOUT;
        NTSRV_EXE_TEST_IDENTITY_CHECK(WaitForSingleObject(shutdown,0)==expected);
        NTSRV_EXE_TEST_IDENTITY_CHECK(WaitForSingleObject(worker_shutdown,0)==WAIT_TIMEOUT);
        NTSRV_EXE_TEST_IDENTITY_CHECK(watch.close_kind==(borrowed ? NTSRV_EXE_WORKER_CLOSE_CONSOLE : NTSRV_EXE_WORKER_CLOSE_NONE));
        EnterCriticalSection(&service->lock);
        RemoveEntryList(&watch.link);ntsrv_exe_service_release_frontend_association(watch.frontend_association);watch.frontend_association=NULL;
        LeaveCriticalSection(&service->lock);
        NTSRV_EXE_TEST_IDENTITY_CHECK(!ntsrv_exe_base_service_disconnect(root));root=NULL;
        NTSRV_EXE_TEST_IDENTITY_CHECK(ntsrv_exe_base_service_stop(service));
        CloseHandle(shutdown);
        CloseHandle(worker_shutdown);
        CloseHandle(external.hThread);CloseHandle(external.hProcess);
#undef NTSRV_EXE_TEST_IDENTITY_CHECK
    }
    puts("PASS borrowed Console identity loss: NTSRV closes only borrowed roots and orders worker shutdown");
    return 0;
}

static DWORD ntsrv_exe_test_register_embedded(ntsrv_exe_base_connection *connection,DWORD pid,DWORD generation,
    const common_protocol_frontend_location *location,common_frontend_key *key,HANDLE *notification,HANDLE *changed)
{
    DWORD error=ntsrv_exe_base_service_register_embedded_frontend(connection,pid,generation,location,
        key,notification,changed);
    if(!error && (!*changed || WaitForSingleObject(*changed,0)!=WAIT_TIMEOUT))error=ERROR_INVALID_DATA;
    return error;
}

/* In-process production-service ownership fixture. Only worker admission and
 * already-selected route boundaries are seeded; registry/control/release/close
 * operations below execute the actual service. This is not RPC peer proof. */
int ntsrv_exe_test_frontend_instances(void)
{
    ntsrv_exe_base_service *service=ntsrv_exe_base_service_start();
    ntsrv_exe_base_connection *connections[4]={0};
    ntsrv_exe_base_worker_watch watches[3]={0};
    PROCESS_INFORMATION children[3]={0};
    BOOL inserted[3]={0};
    DWORD generations[4]={0},i,j,result=1,request=0,action=0,before=0,after=0;
    common_frontend_key keys[2]={{0}},invalid={0},extra={0};
    common_protocol_frontend_location location={10,1};
    HANDLE notifications[2]={0},changes[2]={0},temp=NULL,other=NULL,worker=NULL;
    HANDLE read=NULL,write=NULL,ready=NULL,pipe=NULL,frontend=NULL,received_ready=NULL;
    ntsrv_exe_frontend_route *routes[2]={0};
    ntsrv_exe_frontend_instance *roots[2]={0};
    STARTUPINFOW startup={sizeof(startup)};
    WCHAR image[MAX_PATH],command[MAX_PATH+40];
#define NTSRV_EXE_TEST_INSTANCE_CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL frontend-instances line %d error %lu\n",__LINE__,GetLastError());goto cleanup;}}while(0)
    NTSRV_EXE_TEST_INSTANCE_CHECK(service && GetModuleFileNameW(NULL,image,ARRAYSIZE(image)));
    for(i=0;i<3;++i) {
        swprintf_s(command,ARRAYSIZE(command),L"\"%ls\" --reservation-child",image);
        NTSRV_EXE_TEST_INSTANCE_CHECK(CreateProcessW(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
            NULL,NULL,&startup,&children[i]));
        NTSRV_EXE_TEST_INSTANCE_CHECK(!ntsrv_exe_base_service_connect(service,children[i].hProcess,&connections[i],&generations[i]));
    }
    NTSRV_EXE_TEST_INSTANCE_CHECK(!ntsrv_exe_base_service_connect(service,GetCurrentProcess(),&connections[3],&generations[3]));
    connections[0]->process.fVDM=TRUE;
    NTSRV_EXE_TEST_INSTANCE_CHECK(ntsrv_exe_test_register_embedded(connections[0],children[0].dwProcessId,
        generations[0],&location,&extra,&temp,&other)==ERROR_ACCESS_DENIED && !temp && !other);
    connections[0]->process.fVDM=FALSE;
    for(i=0;i<3;++i) {
        watches[i].service=service;watches[i].kind=NTSRV_EXE_BASE_WORKER_NATIVE;
        watches[i].process.ProcessHandle=children[i].hProcess;
        watches[i].process.SequenceNumber=generations[i];
        watches[i].shutdown=CreateEventW(NULL,TRUE,FALSE,NULL);
        watches[i].console_close=CreateEventW(NULL,TRUE,FALSE,NULL);
        NTSRV_EXE_TEST_INSTANCE_CHECK(watches[i].shutdown && watches[i].console_close);
        EnterCriticalSection(&service->lock);
        connections[i]->native_worker=TRUE;
        InsertTailList(&service->worker_watches,&watches[i].link);inserted[i]=TRUE;
        LeaveCriticalSection(&service->lock);
    }
    for(i=0;i<2;++i) {
        location.vm=10+i;
        NTSRV_EXE_TEST_INSTANCE_CHECK(!ntsrv_exe_test_register_embedded(connections[0],children[0].dwProcessId,
            generations[0],&location,&keys[i],&notifications[i],&changes[i]));
        EnterCriticalSection(&service->lock);
        roots[i]=ntsrv_exe_service_find_frontend(connections[0],&keys[i]);
        LeaveCriticalSection(&service->lock);
        NTSRV_EXE_TEST_INSTANCE_CHECK(roots[i] && notifications[i] && changes[i]);
    }
    NTSRV_EXE_TEST_INSTANCE_CHECK(keys[0].instance!=keys[1].instance);
    NTSRV_EXE_TEST_INSTANCE_CHECK(ntsrv_exe_test_register_embedded(connections[0],children[0].dwProcessId,
        generations[0],&location,&extra,&temp,&other)==ERROR_ALREADY_EXISTS && !temp && !other);
    NTSRV_EXE_TEST_INSTANCE_CHECK(ntsrv_exe_base_service_frontend_request_instance(connections[3],GetCurrentProcessId(),
        generations[3],&keys[0],&request,&temp)==ERROR_ACCESS_DENIED && !temp);
    invalid=keys[0];++invalid.generation;
    NTSRV_EXE_TEST_INSTANCE_CHECK(ntsrv_exe_base_service_frontend_request_instance(connections[0],children[0].dwProcessId,
        generations[0],&invalid,&request,&temp)==ERROR_ACCESS_DENIED && !temp);
    for(i=0;i<2;++i) {
        routes[i]=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*routes[i]));NTSRV_EXE_TEST_INSTANCE_CHECK(routes[i]);
        routes[i]->root=roots[i];routes[i]->request=generations[i+1];routes[i]->native_worker=TRUE;
        NTSRV_EXE_TEST_INSTANCE_CHECK(DuplicateHandle(GetCurrentProcess(),children[i+1].hProcess,GetCurrentProcess(),
            &routes[i]->worker,PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,0));
        EnterCriticalSection(&service->lock);
        InsertTailList(&service->frontend_routes,&routes[i]->link);
        NTSRV_EXE_TEST_INSTANCE_CHECK(!ntsrv_exe_service_bind_frontend_watch(&watches[i+1],roots[i]));
        j=ntsrv_exe_service_authorize_worker_io(connections[i+1],children[i+1].dwProcessId);
        LeaveCriticalSection(&service->lock);NTSRV_EXE_TEST_INSTANCE_CHECK(!j);
        NTSRV_EXE_TEST_INSTANCE_CHECK(!ntsrv_exe_base_service_worker_io_transition(connections[i+1],children[i+1].dwProcessId,
            generations[i+1],COMMON_PROTOCOL_WORKER_IO_ACQUIRE));
    }
    /* First route represents a nested DOS launch from connections[3]. */
    routes[0]->native_worker=connections[1]->native_worker=FALSE;
    connections[1]->process.fVDM=TRUE;
    routes[0]->request=generations[3];
    NTSRV_EXE_TEST_INSTANCE_CHECK(!ntsrv_exe_base_service_frontend_request_instance(connections[0],children[0].dwProcessId,
        generations[0],&keys[0],&request,&worker) && request==generations[3] && GetProcessId(worker)==children[1].dwProcessId);
    CloseHandle(worker);worker=NULL;
    NTSRV_EXE_TEST_INSTANCE_CHECK(CreatePipe(&read,&write,NULL,0));ready=CreateEventW(NULL,TRUE,FALSE,NULL);NTSRV_EXE_TEST_INSTANCE_CHECK(ready);
    NTSRV_EXE_TEST_INSTANCE_CHECK(ntsrv_exe_base_service_attach_frontend_request_instance(connections[0],children[0].dwProcessId,
        generations[0],&keys[1],request,read,ready)==ERROR_ACCESS_DENIED);
    NTSRV_EXE_TEST_INSTANCE_CHECK(!ntsrv_exe_base_service_attach_frontend_request_instance(connections[0],children[0].dwProcessId,
        generations[0],&keys[0],request,read,ready));
    NTSRV_EXE_TEST_INSTANCE_CHECK(!ntsrv_exe_base_service_take_frontend(connections[1],children[1].dwProcessId,generations[1],
        &pipe,&frontend,&action,&received_ready) && action==keys[0].generation);
    CloseHandle(pipe);pipe=NULL;CloseHandle(frontend);frontend=NULL;CloseHandle(received_ready);received_ready=NULL;
    EnterCriticalSection(&service->lock);routes[0]->io_release_ordered=TRUE;LeaveCriticalSection(&service->lock);
    NTSRV_EXE_TEST_INSTANCE_CHECK(!ntsrv_exe_base_service_worker_io_transition(connections[1],children[1].dwProcessId,generations[1],COMMON_PROTOCOL_WORKER_IO_RELEASE_BEGIN));
    NTSRV_EXE_TEST_INSTANCE_CHECK(!ntsrv_exe_base_service_frontend_io_disconnected_instance(connections[0],children[0].dwProcessId,generations[0],&keys[0]));
    NTSRV_EXE_TEST_INSTANCE_CHECK(roots[0]->io_route==routes[0] && roots[1]->io_route==routes[1]);
    NTSRV_EXE_TEST_INSTANCE_CHECK(!ntsrv_exe_base_service_worker_io_transition(connections[1],children[1].dwProcessId,generations[1],COMMON_PROTOCOL_WORKER_IO_RELEASED));
    NTSRV_EXE_TEST_INSTANCE_CHECK(!roots[0]->io_route && roots[1]->io_route==routes[1]);
    /* Restore the outer DOS shell. The completed launcher disconnects
     * between reacquisition and delivery of the new pipe. */
    NTSRV_EXE_TEST_INSTANCE_CHECK(!ntsrv_exe_base_service_worker_io_transition(connections[1],children[1].dwProcessId,generations[1],COMMON_PROTOCOL_WORKER_IO_ACQUIRE));
    NTSRV_EXE_TEST_INSTANCE_CHECK(!ntsrv_exe_base_service_disconnect(connections[3]));connections[3]=NULL;
    NTSRV_EXE_TEST_INSTANCE_CHECK(ntsrv_exe_base_service_take_frontend(connections[1],children[1].dwProcessId,generations[1],
        &pipe,&frontend,&action,&received_ready)==ERROR_NOT_READY);
    NTSRV_EXE_TEST_INSTANCE_CHECK(!ntsrv_exe_base_service_frontend_request_instance(connections[0],children[0].dwProcessId,
        generations[0],&keys[0],&request,&worker) && request && GetProcessId(worker)==children[1].dwProcessId);
    CloseHandle(worker);worker=NULL;
    NTSRV_EXE_TEST_INSTANCE_CHECK(!ntsrv_exe_base_service_attach_frontend_request_instance(connections[0],children[0].dwProcessId,
        generations[0],&keys[0],request,read,ready));
    NTSRV_EXE_TEST_INSTANCE_CHECK(!ntsrv_exe_base_service_take_frontend(connections[1],children[1].dwProcessId,generations[1],
        &pipe,&frontend,&action,&received_ready) && action==keys[0].generation);
    connections[1]->process.fVDM=FALSE;
    connections[1]->native_worker=TRUE;
    NTSRV_EXE_TEST_INSTANCE_CHECK(!ntsrv_exe_base_service_close_frontend_instance(connections[0],children[0].dwProcessId,generations[0],&keys[0]));
    NTSRV_EXE_TEST_INSTANCE_CHECK(WaitForSingleObject(watches[1].console_close,0)==WAIT_OBJECT_0 &&
        WaitForSingleObject(watches[0].console_close,0)==WAIT_TIMEOUT && WaitForSingleObject(watches[2].console_close,0)==WAIT_TIMEOUT);
    NTSRV_EXE_TEST_INSTANCE_CHECK(ntsrv_exe_base_service_unregister_frontend_instance(connections[0],children[0].dwProcessId,generations[0],&keys[0])==ERROR_BUSY);
    NTSRV_EXE_TEST_INSTANCE_CHECK(TerminateProcess(children[1].hProcess,0) && WaitForSingleObject(children[1].hProcess,5000)==WAIT_OBJECT_0);
    NTSRV_EXE_TEST_INSTANCE_CHECK(!ntsrv_exe_base_service_reconcile_frontends(service));
    NTSRV_EXE_TEST_INSTANCE_CHECK(!ntsrv_exe_base_service_retire_frontend_instance(connections[0],children[0].dwProcessId,generations[0],&keys[0],&action) && action==COMMON_PROTOCOL_FRONTEND_RETIRE_FINAL_CLOSE);
    NTSRV_EXE_TEST_INSTANCE_CHECK(!ntsrv_exe_base_service_unregister_frontend_instance(connections[0],children[0].dwProcessId,generations[0],&keys[0]));routes[0]=NULL;roots[0]=NULL;
    NTSRV_EXE_TEST_INSTANCE_CHECK(ntsrv_exe_base_service_frontend_request_instance(connections[0],children[0].dwProcessId,generations[0],&keys[0],&request,&worker)==ERROR_ACCESS_DENIED);
    NTSRV_EXE_TEST_INSTANCE_CHECK(!ntsrv_exe_base_service_frontend_request_instance(connections[0],children[0].dwProcessId,generations[0],&keys[1],&request,&worker) && GetProcessId(worker)==children[2].dwProcessId);
    CloseHandle(worker);worker=NULL;
    NTSRV_EXE_TEST_INSTANCE_CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
    for(i=0;i<128;++i) {
        location.vm=100;location.incarnation=2+i;
        NTSRV_EXE_TEST_INSTANCE_CHECK(!ntsrv_exe_test_register_embedded(connections[0],children[0].dwProcessId,generations[0],&location,&extra,&temp,&other));
        NTSRV_EXE_TEST_INSTANCE_CHECK(!ntsrv_exe_base_service_close_frontend_instance(connections[0],children[0].dwProcessId,generations[0],&extra));
        NTSRV_EXE_TEST_INSTANCE_CHECK(!ntsrv_exe_base_service_unregister_frontend_instance(connections[0],children[0].dwProcessId,generations[0],&extra));
        CloseHandle(temp);temp=NULL;CloseHandle(other);other=NULL;
    }
    NTSRV_EXE_TEST_INSTANCE_CHECK(GetProcessHandleCount(GetCurrentProcess(),&after) && after==before);
    NTSRV_EXE_TEST_INSTANCE_CHECK(!ntsrv_exe_base_service_disconnect(connections[0]));connections[0]=NULL;roots[1]=NULL;routes[1]=NULL;
    NTSRV_EXE_TEST_INSTANCE_CHECK(WaitForSingleObject(watches[2].console_close,0)==WAIT_OBJECT_0 &&
        WaitForSingleObject(watches[0].shutdown,0)==WAIT_TIMEOUT && WaitForSingleObject(children[0].hProcess,0)==WAIT_TIMEOUT);
    result=0;
cleanup:
    if(worker)CloseHandle(worker);if(temp)CloseHandle(temp);if(other)CloseHandle(other);
    if(read)CloseHandle(read);if(write)CloseHandle(write);if(ready)CloseHandle(ready);
    if(pipe)CloseHandle(pipe);if(frontend)CloseHandle(frontend);if(received_ready)CloseHandle(received_ready);
    for(i=0;i<2;++i){if(notifications[i])CloseHandle(notifications[i]);if(changes[i])CloseHandle(changes[i]);}
    if(service) {
        EnterCriticalSection(&service->lock);
        for(i=0;i<3;++i)if(inserted[i]){RemoveEntryList(&watches[i].link);ntsrv_exe_service_release_frontend_association(watches[i].frontend_association);watches[i].frontend_association=NULL;}
        LeaveCriticalSection(&service->lock);
        for(i=0;i<4;++i)if(connections[i])ntsrv_exe_base_service_disconnect(connections[i]);
    }
    for(i=0;i<3;++i) {
        if(watches[i].shutdown)CloseHandle(watches[i].shutdown);if(watches[i].console_close)CloseHandle(watches[i].console_close);
        if(children[i].hProcess){TerminateProcess(children[i].hProcess,0);WaitForSingleObject(children[i].hProcess,5000);CloseHandle(children[i].hProcess);}
        if(children[i].hThread)CloseHandle(children[i].hThread);
    }
    if(service && !ntsrv_exe_base_service_stop(service))result=1;
    if(!result)puts("PASS frontend instances: two roots, identity rejection, route/release isolation, scoped close, host rundown and 128 retirements without handle growth");
    return result;
#undef NTSRV_EXE_TEST_INSTANCE_CHECK
}

/* Read the actual service projection, including retained endpoint tombstones. */
static BOOL ntsrv_exe_test_vm_groups(ntsrv_exe_base_service *service,ntsrv_exe_base_worker_watch watches[4])
{
    ntsrv_exe_base_worker_info *rows=NULL;uint64_t epoch;uint32_t count=0,i,j,groups=0,workers=0;
    BOOL ok=FALSE,seen_vm=FALSE;
    if(ntsrv_exe_base_service_snapshot_copy(service,&epoch,&rows,&count))return FALSE;
    for(i=0;i<count;++i) {
        ntsrv_exe_base_worker_info *row=&rows[i];
        if(row->key.category==COMMON_PROTOCOL_MANAGEMENT_FRONTEND && seen_vm)goto done;
        if(row->key.category==COMMON_PROTOCOL_MANAGEMENT_WORKER)++workers;
        if(row->key.category!=COMMON_PROTOCOL_MANAGEMENT_VM_FRONTEND)continue;
        seen_vm=TRUE;++groups;
        if(row->depth || row->parent.category || row->actions || row->image[0])goto done;
        for(j=1;j<4;++j)if(watches[j].frontend_association->identity==row->key.object)break;
        if(j==4)goto done;
        ntsrv_exe_frontend_association *association=watches[j].frontend_association;
        if(row->key.generation!=association->owner_generation || row->process_id!=association->owner_pid ||
            row->frontend_vm!=association->vm || i+1>=count)goto done;
        ntsrv_exe_base_worker_info *child=&rows[i+1];
        if(child->key.category!=COMMON_PROTOCOL_MANAGEMENT_WORKER || child->key.generation!=watches[j].process.SequenceNumber ||
            child->depth!=1 || child->parent.category!=COMMON_PROTOCOL_MANAGEMENT_VM_FRONTEND || child->parent.object!=row->key.object)goto done;
        if(!ntsrv_exe_service_frontend_by_identity(service,association->identity) && row->display_state!=COMMON_PROTOCOL_MANAGEMENT_MISSING)goto done;
        if(ntsrv_exe_base_service_close_management_node(service,&row->key)!=ERROR_NOT_SUPPORTED)goto done;
    }
    ok=groups==3 && workers==4;
done:
    if(rows)free(rows);return ok;
}

/* Exact production registry/context/selector/close functions. Worker admission
 * is seeded here; the separate RPC carrier fixture proves real peer admission. */
int ntsrv_exe_test_frontend_chains(void)
{
    /* Children provide distinct process identities and never run guest code.
     * Reconnect survivors to a fresh service. A terminated worker always
     * receives a new identity before another scenario can observe it. */
    PROCESS_INFORMATION children[6]={0};
    unsigned scenario;
    for(scenario=0;scenario<4;++scenario) {
        ntsrv_exe_base_service *service=ntsrv_exe_base_service_start();
        ntsrv_exe_base_connection *connections[7]={0};
        ntsrv_exe_base_worker_watch watches[4]={0};
        DWORD generations[7]={0};BOOL inserted[4]={0};
        common_frontend_key keys[3]={{0}};
        common_protocol_frontend_location location={0,1};
        ntsrv_exe_frontend_instance *roots[3]={0};
        HANDLE events[6]={0},contexts[2]={0},selected=NULL;
        STARTUPINFOW startup={sizeof(startup)};WCHAR image[MAX_PATH],command[MAX_PATH+40];
        unsigned i,first=scenario==1 ? 1 : 0,second=1-first;
        uint64_t upstream;HANDLE host_console=(HANDLE)(ULONG_PTR)0x7fff;
        int result=1;
#define NTSRV_EXE_TEST_CHAIN_CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL frontend-chains scenario %u line %d error %lu\n",scenario,__LINE__,GetLastError());goto cleanup_chain;}}while(0)
        NTSRV_EXE_TEST_CHAIN_CHECK(service && GetModuleFileNameW(NULL,image,ARRAYSIZE(image)));
        for(i=0;i<6;++i) {
            if(!children[i].hProcess) {
                swprintf_s(command,ARRAYSIZE(command),L"\"%ls\" --reservation-child",image);
                NTSRV_EXE_TEST_CHAIN_CHECK(CreateProcessW(NULL,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,NULL,NULL,&startup,&children[i]));
            }
            NTSRV_EXE_TEST_CHAIN_CHECK(WaitForSingleObject(children[i].hProcess,0)==WAIT_TIMEOUT);
            NTSRV_EXE_TEST_CHAIN_CHECK(!ntsrv_exe_base_service_connect(service,children[i].hProcess,&connections[i],&generations[i]));
        }
        NTSRV_EXE_TEST_CHAIN_CHECK(!ntsrv_exe_base_service_connect(service,GetCurrentProcess(),&connections[6],&generations[6]));
        EnterCriticalSection(&service->lock);
        service->next_frontend_instance=(uint64_t)MAXDWORD+1; /* Detect narrowing to process-generation width. */
        connections[6]->frontend.capability=CreateEventW(NULL,TRUE,FALSE,NULL);
        NTSRV_EXE_TEST_CHAIN_CHECK(connections[6]->frontend.capability && !ntsrv_exe_service_publish_frontend(&connections[6]->frontend));
        for(i=0;i<4;++i) {
            watches[i].service=service;watches[i].process=connections[i]->process;
            watches[i].process.ProcessHandle=NULL;
            NTSRV_EXE_TEST_CHAIN_CHECK(DuplicateHandle(GetCurrentProcess(),children[i].hProcess,GetCurrentProcess(),
                &watches[i].process.ProcessHandle,PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,0));
            watches[i].kind=NTSRV_EXE_BASE_WORKER_NATIVE;
            watches[i].shutdown=CreateEventW(NULL,TRUE,FALSE,NULL);
            watches[i].console_close=CreateEventW(NULL,TRUE,FALSE,NULL);
            NTSRV_EXE_TEST_CHAIN_CHECK(watches[i].shutdown && watches[i].console_close);
            connections[i]->native_worker=TRUE;connections[i]->registered_worker=TRUE;
            connections[i]->native_frontend_registered=TRUE;
            InsertTailList(&service->worker_watches,&watches[i].link);inserted[i]=TRUE;
        }
        if(scenario!=3)NTSRV_EXE_TEST_CHAIN_CHECK(!ntsrv_exe_service_bind_frontend_watch(&watches[0],&connections[6]->frontend));
        upstream=connections[6]->frontend.key.instance;connections[0]->console=host_console;
        LeaveCriticalSection(&service->lock);
        for(i=0;i<2;++i) {
            location.vm=i;
            NTSRV_EXE_TEST_CHAIN_CHECK(!ntsrv_exe_test_register_embedded(connections[0],children[0].dwProcessId,generations[0],&location,&keys[i],&events[2*i],&events[2*i+1]));
            NTSRV_EXE_TEST_CHAIN_CHECK(!ntsrv_exe_base_service_acquire_console_context(connections[0],children[0].dwProcessId,generations[0],events[2*i],&contexts[i]));
            NTSRV_EXE_TEST_CHAIN_CHECK(!ntsrv_exe_test_join(connections[4+i],children[4+i].dwProcessId,generations[4+i],events[2*i],contexts[i]));
            NTSRV_EXE_TEST_CHAIN_CHECK(!connections[4+i]->execution_worker_generation);
            NTSRV_EXE_TEST_CHAIN_CHECK(connections[4+i]->retained_frontend_root==keys[i].instance);
            EnterCriticalSection(&service->lock);
            roots[i]=ntsrv_exe_service_find_frontend(connections[0],&keys[i]);
            watches[i+1].console=connections[i+1]->console=connections[4+i]->console;
            LeaveCriticalSection(&service->lock);
            NTSRV_EXE_TEST_CHAIN_CHECK(!ntsrv_exe_base_service_select_native_worker(connections[4+i],children[4+i].dwProcessId,generations[4+i],&selected));
            NTSRV_EXE_TEST_CHAIN_CHECK(GetProcessId(selected)==children[i+1].dwProcessId);CloseHandle(selected);selected=NULL;
            NTSRV_EXE_TEST_CHAIN_CHECK(!ntsrv_exe_base_service_request_frontend(connections[4+i],children[4+i].dwProcessId,generations[4+i],events[2*i]));
            NTSRV_EXE_TEST_CHAIN_CHECK(ntsrv_exe_service_worker_root(connections[i+1])==keys[i].instance);
            NTSRV_EXE_TEST_CHAIN_CHECK(!ntsrv_exe_base_service_wait_frontend_console_restored(connections[4+i],children[4+i].dwProcessId,generations[4+i]));
        }
        NTSRV_EXE_TEST_CHAIN_CHECK(connections[4]->console!=connections[5]->console);
        NTSRV_EXE_TEST_CHAIN_CHECK(connections[0]->console==host_console && ntsrv_exe_service_worker_root(connections[0])==(scenario==3 ? 0 : upstream));
        NTSRV_EXE_TEST_CHAIN_CHECK(ntsrv_exe_test_join(connections[4],children[4].dwProcessId,generations[4],events[0],contexts[1])==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHAIN_CHECK(ntsrv_exe_base_service_request_frontend(connections[4],children[4].dwProcessId,generations[4],events[2])==ERROR_ACCESS_DENIED);
        location.vm=12;
        NTSRV_EXE_TEST_CHAIN_CHECK(!ntsrv_exe_test_register_embedded(connections[1],children[1].dwProcessId,generations[1],&location,&keys[2],&events[4],&events[5]));
        EnterCriticalSection(&service->lock);
        roots[2]=ntsrv_exe_service_find_frontend(connections[1],&keys[2]);
        NTSRV_EXE_TEST_CHAIN_CHECK(!ntsrv_exe_service_bind_frontend_watch(&watches[3],roots[2]));
        NTSRV_EXE_TEST_CHAIN_CHECK(ntsrv_exe_service_frontend_contains(roots[0]->association,watches[3].frontend_association));
        if(scenario==3) {
            NTSRV_EXE_TEST_CHAIN_CHECK(ntsrv_exe_service_bind_frontend_watch(&watches[0],roots[2])==ERROR_ACCESS_DENIED);
            NTSRV_EXE_TEST_CHAIN_CHECK(!watches[0].frontend_association && !roots[0]->association->parent && !roots[1]->association->parent);
            NTSRV_EXE_TEST_CHAIN_CHECK(!ntsrv_exe_service_bind_frontend_watch(&watches[0],&connections[6]->frontend));
            NTSRV_EXE_TEST_CHAIN_CHECK(ntsrv_exe_service_worker_root(connections[0])==upstream);
        }
        {
            uint64_t saved=service->next_frontend_instance;
            common_frontend_key failed={0};common_protocol_frontend_location exhausted={999,1};
            HANDLE notify=NULL,changed=NULL;DWORD before=0,after=0;
            NTSRV_EXE_TEST_CHAIN_CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
            service->next_frontend_instance=UINT64_MAX;
            DWORD error=ntsrv_exe_test_register_embedded(connections[0],children[0].dwProcessId,generations[0],&exhausted,&failed,&notify,&changed);
            service->next_frontend_instance=saved;
            NTSRV_EXE_TEST_CHAIN_CHECK(error==ERROR_ARITHMETIC_OVERFLOW && !failed.instance && !notify && !changed);
            NTSRV_EXE_TEST_CHAIN_CHECK(GetProcessHandleCount(GetCurrentProcess(),&after) && before==after);
        }
        NTSRV_EXE_TEST_CHAIN_CHECK(ntsrv_exe_test_vm_groups(service,watches));
        NTSRV_EXE_TEST_CHAIN_CHECK(ntsrv_exe_service_bind_worker_root(service,children[0].hProcess,roots[0])==ERROR_ACCESS_DENIED);
        NTSRV_EXE_TEST_CHAIN_CHECK(ntsrv_exe_service_bind_worker_root(service,children[1].hProcess,roots[2])==ERROR_ACCESS_DENIED);
        LeaveCriticalSection(&service->lock);
        if(scenario==2) {
            NTSRV_EXE_TEST_CHAIN_CHECK(!ntsrv_exe_base_service_disconnect(connections[0]));connections[0]=NULL;roots[0]=roots[1]=NULL;
            for(i=1;i<4;++i)NTSRV_EXE_TEST_CHAIN_CHECK(WaitForSingleObject(watches[i].console_close,0)==WAIT_OBJECT_0);
            NTSRV_EXE_TEST_CHAIN_CHECK(ntsrv_exe_test_vm_groups(service,watches));
        } else {
            if(scenario==3) {
                /* A's child host disappears first. Its grandchild still retains
                 * the A ancestry edge after the intermediate record is freed. */
                NTSRV_EXE_TEST_CHAIN_CHECK(!ntsrv_exe_base_service_disconnect(connections[1]));connections[1]=NULL;roots[2]=NULL;
                NTSRV_EXE_TEST_CHAIN_CHECK(WaitForSingleObject(watches[3].console_close,0)==WAIT_OBJECT_0);
                NTSRV_EXE_TEST_CHAIN_CHECK(ntsrv_exe_test_vm_groups(service,watches));
            }
            NTSRV_EXE_TEST_CHAIN_CHECK(!ntsrv_exe_base_service_close_frontend_instance(connections[0],children[0].dwProcessId,generations[0],&keys[first]));
            NTSRV_EXE_TEST_CHAIN_CHECK(WaitForSingleObject(watches[first+1].console_close,0)==WAIT_OBJECT_0);
            NTSRV_EXE_TEST_CHAIN_CHECK(WaitForSingleObject(watches[second+1].console_close,0)==WAIT_TIMEOUT);
            NTSRV_EXE_TEST_CHAIN_CHECK(!ntsrv_exe_service_frontend_open(roots[first]) && ntsrv_exe_service_frontend_open(roots[second]));
            NTSRV_EXE_TEST_CHAIN_CHECK(ntsrv_exe_base_service_unregister_frontend_instance(connections[0],children[0].dwProcessId,generations[0],&keys[first])==ERROR_BUSY);
            NTSRV_EXE_TEST_CHAIN_CHECK(TerminateProcess(children[first+1].hProcess,0) && WaitForSingleObject(children[first+1].hProcess,5000)==WAIT_OBJECT_0);
            if(first==0) {
                NTSRV_EXE_TEST_CHAIN_CHECK(WaitForSingleObject(watches[3].console_close,0)==WAIT_OBJECT_0);
                NTSRV_EXE_TEST_CHAIN_CHECK(TerminateProcess(children[3].hProcess,0) && WaitForSingleObject(children[3].hProcess,5000)==WAIT_OBJECT_0);
            }
            NTSRV_EXE_TEST_CHAIN_CHECK(!ntsrv_exe_base_service_reconcile_frontends(service));
            NTSRV_EXE_TEST_CHAIN_CHECK(!ntsrv_exe_base_service_unregister_frontend_instance(connections[0],children[0].dwProcessId,generations[0],&keys[first]));roots[first]=NULL;
            NTSRV_EXE_TEST_CHAIN_CHECK(ntsrv_exe_service_frontend_open(roots[second]));
            NTSRV_EXE_TEST_CHAIN_CHECK(!ntsrv_exe_base_service_close_frontend_instance(connections[0],children[0].dwProcessId,generations[0],&keys[second]));
            NTSRV_EXE_TEST_CHAIN_CHECK(WaitForSingleObject(watches[second+1].console_close,0)==WAIT_OBJECT_0);
            NTSRV_EXE_TEST_CHAIN_CHECK(TerminateProcess(children[second+1].hProcess,0) && WaitForSingleObject(children[second+1].hProcess,5000)==WAIT_OBJECT_0);
            if(second==0)NTSRV_EXE_TEST_CHAIN_CHECK(TerminateProcess(children[3].hProcess,0) && WaitForSingleObject(children[3].hProcess,5000)==WAIT_OBJECT_0);
            NTSRV_EXE_TEST_CHAIN_CHECK(!ntsrv_exe_base_service_reconcile_frontends(service));
            NTSRV_EXE_TEST_CHAIN_CHECK(!ntsrv_exe_base_service_unregister_frontend_instance(connections[0],children[0].dwProcessId,generations[0],&keys[second]));roots[second]=NULL;
        }
        NTSRV_EXE_TEST_CHAIN_CHECK(WaitForSingleObject(watches[0].shutdown,0)==WAIT_TIMEOUT && WaitForSingleObject(watches[0].console_close,0)==WAIT_TIMEOUT);
        NTSRV_EXE_TEST_CHAIN_CHECK(WaitForSingleObject(children[0].hProcess,0)==WAIT_TIMEOUT);
        result=0;
cleanup_chain:
        /* Checks can fail with the recursive service lock held; the fixture
         * process terminates after reporting failure rather than forge success. */
        if(selected)CloseHandle(selected);
        for(i=0;i<6;++i)if(events[i])CloseHandle(events[i]);
        for(i=0;i<2;++i)if(contexts[i])CloseHandle(contexts[i]);
        if(service) {
            EnterCriticalSection(&service->lock);
            for(i=0;i<4;++i)if(inserted[i]) {
                RemoveEntryList(&watches[i].link);ntsrv_exe_service_release_frontend_association(watches[i].frontend_association);
                watches[i].frontend_association=NULL;
            }
            LeaveCriticalSection(&service->lock);
            for(i=0;i<7;++i)if(connections[i])ntsrv_exe_base_service_disconnect(connections[i]);
        }
        for(i=0;i<4;++i){if(watches[i].process.ProcessHandle)CloseHandle(watches[i].process.ProcessHandle);if(watches[i].shutdown)CloseHandle(watches[i].shutdown);if(watches[i].console_close)CloseHandle(watches[i].console_close);}
        if(service && !ntsrv_exe_base_service_stop(service))result=1;
        for(i=0;i<ARRAYSIZE(children);++i) {
            PROCESS_INFORMATION *child=&children[i];
            if(!child->hProcess)continue;
            if(WaitForSingleObject(child->hProcess,0)!=WAIT_OBJECT_0) {
                if(!result && scenario<3)continue;
                TerminateProcess(child->hProcess,0);
                if(WaitForSingleObject(child->hProcess,5000)!=WAIT_OBJECT_0)result=1;
            }
            CloseHandle(child->hProcess);CloseHandle(child->hThread);
            child->hProcess=NULL;
        }
        if(result)return result;
#undef NTSRV_EXE_TEST_CHAIN_CHECK
    }
    puts("PASS frontend chains: explicit contexts, independent selection, both close orders, nested host loss, upstream isolation, cross-root and cycle rejection");
    return 0;
}
