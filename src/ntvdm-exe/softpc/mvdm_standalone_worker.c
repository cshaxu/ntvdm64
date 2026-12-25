#include <windows.h>
#include "guest_fs_instances.h"
#include "mvdm_vm_executor.h"
#include "mvdm_dpmi_binding.h"
#include "ntvdm_dos_observer.h"
#include "ntvdm-exe/package_layout.h"
#include "ntvdm-exe/command/command_launch.h"
#include "ntvdm-exe/win32/worker_lifecycle.h"
#include "ntvdm-exe/win32/console_client.h"
#include "ntvdm-exe/win32/wow_hard_error_dialog.h"
#include "common/base-srv/scope_interface.h"
#include "common/base-srv/base_rpc_client_interface.h"
#include "compat/include/guest_location.h"
#include "compat/include/guest_fs.h"
#include "compat/runtime/thread_lifecycle_interface.h"
#include "compat/worker/monitor_context_interface.h"
#include "compat/include/mvdm_softpc_ccpu_wait.h"
#include "compat/include/mvdm_softpc_worker_exit.h"
#include "compat/include/mvdm_softpc_text_video.h"
#include "compat/include/mvdm_softpc_termination.h"
#include "compat/vm/mvdm_vm_command_entry_interface.h"
#include "compat/vm/mvdm_vm_bridge_interface.h"
#include "compat/vm/mvdm_vm_ingress_interface.h"
#include "compat/include/mvdm_shadow_registry.h"
#include "compat/wow/wow_user_session_binding_interface.h"
#include "compat/include/system_root.h"
#include <stdlib.h>
#include <string.h>

extern BOOL StreamIoSwitchOn;
extern struct _Vdm_Tib VdmTib;
extern void (*apfnSVCCmd[])(void), (*BIOS[])(void);
extern void cmdExec(void),cmdExecComspec32(void),host_applClose(void),ntvdm_exe_mvdm_softpc_v7_pointer_attach(void);
int __cdecl mvdm_softpc_prepare(int,char **);
int softpc_run_initialized(void);
LONG VdmUnhandledExceptionFilter(PEXCEPTION_POINTERS);

static ntvdm_exe_session ntvdm_exe_worker_session;
static ntvdm_exe_dos_observer ntvdm_exe_worker_observer;
static compat_guest_fs_drives *ntvdm_exe_worker_guest_drives;
static ntvdm_exe_mvdm_vm_executor *ntvdm_exe_worker_vm_executor;
static compat_wow_user_runtime ntvdm_exe_user=COMPAT_WOW_USER_RUNTIME_INITIALIZER;
static compat_wow_user_session_binding ntvdm_exe_worker_wow_binding;
static BOOL ntvdm_exe_worker_thread,ntvdm_exe_worker_ccpu_wait,ntvdm_exe_worker_wow_attached,ntvdm_exe_worker_shadow_registry;
static void ntvdm_exe_execute(void){if(!compat_vm_command_enter(TRUE))cmdExec();}
static void ntvdm_exe_shell(void){if(!compat_vm_command_enter(FALSE))cmdExecComspec32();}

static DWORD ntvdm_exe_begin_character_io(ntvdm_exe_session *owner)
{
    DWORD rc=ntvdm_exe_console_client_begin(owner);
    if(!rc)StreamIoSwitchOn=FALSE;
    return rc;
}

static DWORD ntvdm_exe_connect_drives(void)
{
    DWORD rc=common_base_srv_connect_execution(INFINITE);
    if(rc)return rc;
    WCHAR *ini=malloc(32768*sizeof *ini);
    if(!ini)return ERROR_NOT_ENOUGH_MEMORY;
    rc=compat_guest_fs_product_path_w(L"ntvdm64.ini",ini,32768);
    if(!rc)rc=compat_guest_fs_drives_open(ini,&ntvdm_exe_worker_guest_drives);
    free(ini);
    if(rc)return rc;
    compat_guest_fs_bind(ntvdm_exe_worker_guest_drives);
    compat_guest_fs_open_provider(MvdmCreateFileW);
    return ntvdm_exe_guest_fs_instances_begin(ntvdm_exe_worker_guest_drives);
}
static int ntvdm_exe_mvdm_standalone_worker_cleanup(int result)
{
    ntvdm_exe_session *s=&ntvdm_exe_worker_session;
    ntvdm_exe_dos_observer_stop(&ntvdm_exe_worker_observer);
    ntvdm_exe_worker_lifecycle_end();
    compat_vm_command_bind(NULL,NULL);
    ntvdm_exe_mvdm_vm_executor_destroy(ntvdm_exe_worker_vm_executor);
    ntvdm_exe_worker_vm_executor=NULL;
    if(ntvdm_exe_worker_ccpu_wait)compat_worker_ccpu_wait_end();
    ntvdm_exe_worker_ccpu_wait=FALSE;
    if(s->host_context.escape_stack)ntvdm_exe_session_disarm_termination_escape(s);
    if(ntvdm_exe_worker_wow_attached && !compat_wow_user_session_detach(&ntvdm_exe_worker_wow_binding))return ERROR_BUSY;
    ntvdm_exe_worker_wow_attached=FALSE;
    DWORD rc=ntvdm_exe_guest_fs_instances_end(NTVDM_EXE_FS_WORKER_FINAL);
    if(rc)return (int)rc;
    if(s->identity)ntvdm_exe_session_guest_memory_end(s);
    if(ntvdm_exe_worker_shadow_registry)compat_wow_shadow_registry_shutdown();
    ntvdm_exe_worker_shadow_registry=FALSE;
    if(ntvdm_exe_worker_thread && !session_thread_unbind(s))return ERROR_BUSY;
    ntvdm_exe_worker_thread=FALSE;
    common_base_srv_client_disconnect_current();
    if(s->identity && !ntvdm_exe_session_dispose_with_reason(s,NULL,ntvdm_exe_console_client_end))return ERROR_BUSY;
    compat_guest_fs_bind(NULL);
    compat_guest_fs_open_provider(NULL);
    compat_guest_fs_drives_close(ntvdm_exe_worker_guest_drives);
    ntvdm_exe_worker_guest_drives=NULL;
    return result;
}
static DWORD ntvdm_exe_mvdm_standalone_worker_begin(BOOL text)
{
    ntvdm_exe_session *s=&ntvdm_exe_worker_session;
    ntvdm_exe_session_initialize(s,1);
    ntvdm_exe_mvdm_softpc_v7_pointer_attach();
    ntvdm_exe_worker_ccpu_wait=compat_worker_ccpu_wait_begin();
    if(!ntvdm_exe_worker_ccpu_wait)return GetLastError();
    if(!ntvdm_exe_app_package_layout_set_process_media_roots(s) ||
       !ntvdm_exe_app_package_layout_validate_command_configuration_root(s))return ERROR_BAD_PATHNAME;
    ntvdm_exe_worker_shadow_registry=compat_wow_shadow_registry_initialize();
    if(!ntvdm_exe_worker_shadow_registry)return GetLastError();
    DWORD rc=ntvdm_exe_connect_drives();
    if(!rc)rc=ntvdm_exe_worker_lifecycle_begin(s,text);
    if(!rc && text)rc=ntvdm_exe_mvdm_vm_executor_create(&ntvdm_exe_worker_vm_executor);
    if(rc)return rc;
    if(text)compat_worker_exit_rundown=ntvdm_exe_mvdm_vm_executor_rundown(ntvdm_exe_worker_vm_executor);
    if(!ntvdm_exe_session_select_machine_backend(s,NTVDM_EXE_SESSION_MACHINE_BACKEND_SOFTPC) || !ntvdm_exe_session_activate(s))return ERROR_INVALID_STATE;
    ntvdm_exe_worker_thread=ntvdm_exe_session_thread_bind_owned(s,NTVDM_EXE_SESSION_THREAD_BINDING_SOFTPC_ENTRY);
    if(!ntvdm_exe_worker_thread)return ERROR_INVALID_STATE;
    if(text && (rc=ntvdm_exe_begin_character_io(s)))return rc;
    ntvdm_exe_worker_wow_attached=compat_wow_user_session_attach(&ntvdm_exe_worker_wow_binding,&s->host_context,&ntvdm_exe_user);
    if(!ntvdm_exe_worker_wow_attached || !compat_worker_monitor_bind_current_thread())return ERROR_INVALID_STATE;
    if(!ntvdm_exe_session_guest_memory_begin(s))return ERROR_NOT_ENOUGH_MEMORY;
    if(text)ntvdm_exe_dos_observer_start(&ntvdm_exe_worker_observer,s);
    if(!ntvdm_exe_session_arm_termination_escape(s))return ERROR_INVALID_STATE;
    if(text)compat_vm_command_bind(ntvdm_exe_mvdm_vm_executor_submit,ntvdm_exe_worker_vm_executor);
    return 0;
}
static int ntvdm_exe_enter(int argc,char **argv)
{
    if(setjmp(ntvdm_exe_worker_session.termination_escape))return (int)ntvdm_exe_worker_session.completion_code;
    int status=mvdm_softpc_prepare(argc,argv);
    if(status)return status;
    __try {
        ntvdm_exe_activate_lifecycle();
        return softpc_run_initialized();
    } __except(VdmUnhandledExceptionFilter(GetExceptionInformation())){return -1;}
}
int main(int argc,char **argv)
{
    if(argc>1 && !strncmp("--id=",argv[1],5)){
        if(!common_base_srv_broker_parse_startup_id(argv[1]))return ERROR_INVALID_PARAMETER;
        __argc=--argc;
        memmove(argv+1,argv+2,argc*sizeof *argv);
    }
    BOOL text=TRUE;
    for(int i=1;i<argc;i++)
        if(strchr("-/",argv[i][0]) && *argv[i] && (argv[i][1]=='w'||argv[i][1]=='W'))text=FALSE;
    if(!compat_worker_monitor_bind_tib(&VdmTib) || !compat_console_softpc_text_video_bind(&mvdm_original_text_video_provider) ||
        !compat_wow_hard_error_bind(ntvdm_exe_present_hard_error) || !compat_worker_termination_bind(host_applClose) ||
        !compat_runtime_thread_initialize() || !ntvdm_exe_command_initialize() || !ntvdm_exe_dpmi_initialize() ||
        !compat_vm_services_initialize(&BIOS[COMPAT_VM_DEVICE_BOP]))return GetLastError();
    apfnSVCCmd[8]=ntvdm_exe_execute;
    apfnSVCCmd[10]=ntvdm_exe_shell;
    DWORD error=ntvdm_exe_mvdm_standalone_worker_begin(text);
    DWORD result=ntvdm_exe_worker_lifecycle_exit_result(error ? error : (DWORD)ntvdm_exe_enter(argc,argv));
    int cleanup=ntvdm_exe_mvdm_standalone_worker_cleanup((int)result);
    return error ? (int)result : cleanup;
}
