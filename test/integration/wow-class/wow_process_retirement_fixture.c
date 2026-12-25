#include <windows.h>
#include <stdio.h>
#include "wowuserp.h"
#include "compat/wow/wow_user_native_call_interface.h"
#include "compat/wow/wow_user_session_binding_interface.h"
#include "ntvdm-exe/session/session.h"
static unsigned errors;
#define CHECK(x) do { if (!(x)) { ++errors; fprintf(stderr,"FAIL line=%d error=%lu\n",__LINE__,GetLastError()); } } while (0)
static DWORD WINAPI hung(UINT reason){return reason;}
int __cdecl main(void)
{
    ntvdm_exe_session owner;
    compat_wow_user_runtime runtime={0};
    compat_wow_user_session_binding reg={0};
    DWORD flags;
    HANDLE event=CreateEventW(NULL,FALSE,FALSE,NULL);
    CHECK(event!=NULL);
    ntvdm_exe_session_initialize(&owner,44702u);
    CHECK(ntvdm_exe_session_activate(&owner));
    CHECK(ntvdm_exe_session_thread_bind_owned(&owner,NTVDM_EXE_SESSION_THREAD_BINDING_SOFTPC_ENTRY));
    for(int round=0;round<2;round++){
        CHECK(compat_wow_user_session_attach(&reg,&owner.host_context,&runtime));
        CHECK(!compat_wow_user_session_attach(&reg,&owner.host_context,&runtime));
        compat_wow_user_runtime_thread *t=wow_user_runtime_current();
        PFNWOWHANDLERSIN in={0};
        PFNWOWHANDLERSOUT out;
        UserRegisterWowHandlers(&in,&out);
        CHECK(!out.pfnRegisterUserHungAppHandlers(hung,NULL));
        CHECK(out.pfnRegisterUserHungAppHandlers(hung,event));
        CHECK(wow_user_runtime_enter(t));
        CHECK(!compat_wow_user_session_detach(&reg) && reg.registered && runtime.lifecycle);
        CHECK(t==wow_user_runtime_current() && runtime.owner_thread_id==GetCurrentThreadId());
        compat_wow_user_native_call call;
        CHECK(compat_wow_user_native_call_begin(&call));
        CHECK(!compat_wow_user_session_detach(&reg) && reg.registered && runtime.lifecycle);
        CHECK(t==wow_user_runtime_current() && t->call==&call);
        CHECK(compat_wow_user_native_call_end(&call) && t->exclusive_held);
        CHECK(wow_user_runtime_leave(t));
        CHECK(compat_wow_user_session_detach(&reg));
        CHECK(!reg.registered && !runtime.lifecycle && !runtime.lifecycle_ops && !wow_user_runtime_current());
        CHECK(!owner.host_context.threads.hook_count && !runtime.owner_thread_id);
        CHECK(GetHandleInformation(event,&flags));
        WNDCLASSEXA control={sizeof(control)};
        CHECK(GetClassInfoExA(NULL,"BUTTON",&control));
    }
    CHECK(session_thread_unbind(&owner));
    CHECK(ntvdm_exe_session_dispose_with_reason(&owner,NULL,NULL));
    CHECK(CloseHandle(event));
    fprintf(stderr,"WOW_PROCESS_RETIREMENT errors=%u rounds=2 refusal=2 callout=1\n",errors);
    return errors!=0;
}
