#include <windows.h>
#include "guest_fs_instances.h"
#include "mvdm_vm_executor.h"
#include "mvdm_dpmi_binding.h"
#include "ntvdm_dos_observer.h"
#include "ntvdm-exe/package_layout.h"
#include "ntvdm-exe/command/include/command_launch.h"
#include "ntvdm-exe/win32/worker_lifecycle.h"
#include "ntvdm-exe/win32/console_client.h"
#include "ntvdm-exe/win32/wow_hard_error_dialog.h"
#include "common/base_srv/scope.h"
#include "common/base_srv/base_rpc_client.h"
#include "compat/include/guest_location.h"
#include "compat/include/guest_fs.h"
#include "compat/include/console_io.h"
#include "compat/include/thread_lifecycle.h"
#include "compat/include/monitor_context.h"
#include "compat/include/mvdm_softpc_ccpu_wait.h"
#include "compat/include/mvdm_softpc_worker_exit.h"
#include "compat/include/mvdm_softpc_text_video.h"
#include "compat/include/mvdm_softpc_termination.h"
#include "compat/include/mvdm_vm_command_entry.h"
#include "compat/include/mvdm_vm_bridge.h"
#include "compat/include/mvdm_vm_ingress.h"
#include "compat/include/mvdm_shadow_registry.h"
#include "compat/include/wow_user_session_binding.h"
#include "compat/include/system_root.h"
#include <stdlib.h>
#include <string.h>

extern BOOL StreamIoSwitchOn;
extern struct _Vdm_Tib VdmTib;
extern void (*apfnSVCCmd[])(void), (*BIOS[])(void);
extern void cmdExec(void),cmdExecComspec32(void),host_applClose(void),mvdm_softpc_v7_pointer_attach(void);
int __cdecl mvdm_softpc_prepare(int,char **);
int softpc_run_initialized(void);
LONG VdmUnhandledExceptionFilter(PEXCEPTION_POINTERS);

static session worker_session;
static ntvdm_dos_observer worker_observer;
static compat_guest_drives *worker_guest_drives;
static mvdm_vm_executor *worker_vm_executor;
static wow_user_runtime user=WOW_USER_RUNTIME_INITIALIZER;
static wow_user_session_binding worker_wow_binding;
static BOOL worker_thread,worker_ccpu_wait,worker_wow_attached,worker_shadow_registry;
static void execute(void){if(!mvdm_vm_command_enter(TRUE))cmdExec();}
static void shell(void){if(!mvdm_vm_command_enter(FALSE))cmdExecComspec32();}

static DWORD begin_character_io(session *owner)
{
    DWORD rc=ntvdm_console_client_begin(owner);
    if(rc)return rc;
    LONG mode[4]={0};
    int ok=ntvdm_console_window_query(CONSOLE_WINDOW_PRESENTATION_ONLY,mode);
    if(!ok)return GetLastError();
    if(ok<0)return ERROR_INVALID_STATE;
    if(*mode)StreamIoSwitchOn=FALSE;
    return 0;
}

static DWORD connect_drives(void)
{
    DWORD rc=NtvdmBaseConnectExecution(INFINITE);
    if(rc)return rc;
    WCHAR *ini=malloc(32768*sizeof *ini);
    if(!ini)return ERROR_NOT_ENOUGH_MEMORY;
    rc=compat_product_path_w(L"ntvdm64.ini",ini,32768);
    if(!rc)rc=compat_guest_drives_open(ini,&worker_guest_drives);
    free(ini);
    if(rc)return rc;
    compat_guest_fs_bind(worker_guest_drives);
    compat_guest_fs_open_provider(MvdmCreateFileW);
    return ntvdm_guest_fs_instances_begin(worker_guest_drives);
}
static int mvdm_standalone_worker_cleanup(int result)
{
    session *s=&worker_session;
    ntvdm_dos_observer_stop(&worker_observer);
    ntvdm_worker_lifecycle_end();
    mvdm_vm_command_bind(NULL,NULL);
    mvdm_vm_executor_destroy(worker_vm_executor);
    worker_vm_executor=NULL;
    if(worker_ccpu_wait)mvdm_softpc_ccpu_wait_end();
    worker_ccpu_wait=FALSE;
    if(s->host_context.escape_stack)session_disarm_termination_escape(s);
    if(worker_wow_attached && !wow_user_session_detach(&worker_wow_binding))return ERROR_BUSY;
    worker_wow_attached=FALSE;
    DWORD rc=ntvdm_guest_fs_instances_end(NTVDM_FS_WORKER_FINAL);
    if(rc)return (int)rc;
    if(s->identity)session_guest_memory_end(s);
    if(worker_shadow_registry)ntvdm_shadow_registry_shutdown();
    worker_shadow_registry=FALSE;
    if(worker_thread && !session_thread_unbind(s))return ERROR_BUSY;
    worker_thread=FALSE;
    OpenNtBaseClientDisconnectCurrent();
    if(s->identity && !session_dispose_with_reason(s,NULL,ntvdm_console_client_end))return ERROR_BUSY;
    compat_guest_fs_bind(NULL);
    compat_guest_fs_open_provider(NULL);
    compat_guest_drives_close(worker_guest_drives);
    worker_guest_drives=NULL;
    return result;
}
static DWORD mvdm_standalone_worker_begin(BOOL text)
{
    session *s=&worker_session;
    session_initialize(s,1);
    mvdm_softpc_v7_pointer_attach();
    worker_ccpu_wait=mvdm_softpc_ccpu_wait_begin();
    if(!worker_ccpu_wait)return GetLastError();
    if(!app_package_layout_set_process_media_roots(s) ||
       !app_package_layout_validate_command_configuration_root(s))return ERROR_BAD_PATHNAME;
    worker_shadow_registry=ntvdm_shadow_registry_initialize();
    if(!worker_shadow_registry)return GetLastError();
    DWORD rc=connect_drives();
    if(!rc)rc=ntvdm_worker_lifecycle_begin(s,text);
    if(!rc && text)rc=mvdm_vm_executor_create(&worker_vm_executor);
    if(rc)return rc;
    if(text)mvdm_softpc_exit_rundown=mvdm_vm_executor_rundown(worker_vm_executor);
    if(!session_select_machine_backend(s,SESSION_MACHINE_BACKEND_SOFTPC) || !session_activate(s))return ERROR_INVALID_STATE;
    worker_thread=session_thread_bind_owned(s,SESSION_THREAD_BINDING_SOFTPC_ENTRY);
    if(!worker_thread)return ERROR_INVALID_STATE;
    if(text && (rc=begin_character_io(s)))return rc;
    worker_wow_attached=wow_user_session_attach(&worker_wow_binding,&s->host_context,&user);
    if(!worker_wow_attached || !mvdm_monitor_bind_current_thread())return ERROR_INVALID_STATE;
    if(!session_guest_memory_begin(s))return ERROR_NOT_ENOUGH_MEMORY;
    if(text)ntvdm_dos_observer_start(&worker_observer,s);
    if(!session_arm_termination_escape(s))return ERROR_INVALID_STATE;
    if(text)mvdm_vm_command_bind(mvdm_vm_executor_submit,worker_vm_executor);
    return 0;
}
static int enter(int argc,char **argv)
{
    if(setjmp(worker_session.termination_escape))return (int)worker_session.completion_code;
    int status=mvdm_softpc_prepare(argc,argv);
    if(status)return status;
    __try {
        NtvdmActivateLifecycle();
        return softpc_run_initialized();
    } __except(VdmUnhandledExceptionFilter(GetExceptionInformation())){return -1;}
}
int main(int argc,char **argv)
{
    if(argc>1 && !strncmp("--id=",argv[1],5)){
        if(!broker_parse_startup_id(argv[1]))return ERROR_INVALID_PARAMETER;
        __argc=--argc;
        memmove(argv+1,argv+2,argc*sizeof *argv);
    }
    BOOL text=TRUE;
    for(int i=1;i<argc;i++)
        if(strchr("-/",argv[i][0]) && *argv[i] && (argv[i][1]=='w'||argv[i][1]=='W'))text=FALSE;
    if(!mvdm_monitor_bind_tib(&VdmTib) || !mvdm_softpc_text_video_bind(&mvdm_original_text_video_provider) ||
        !wow_hard_error_bind(ntvdm_present_hard_error) || !mvdm_softpc_termination_bind(host_applClose) ||
        !opennt_thread_initialize() || !ntvdm_command_initialize() || !ntvdm_dpmi_initialize() ||
        !ntvdm_vm_services_initialize(&BIOS[MVDM_VM_DEVICE_BOP]))return GetLastError();
    apfnSVCCmd[8]=execute;
    apfnSVCCmd[10]=shell;
    DWORD error=mvdm_standalone_worker_begin(text);
    DWORD result=ntvdm_worker_lifecycle_exit_result(error ? error : (DWORD)enter(argc,argv));
    int cleanup=mvdm_standalone_worker_cleanup((int)result);
    return error ? (int)result : cleanup;
}
