#include "wow_task_entry.h"

BOOL WINAPI wow_user_native_call_begin(wow_user_native_call *call,HWND owner)
{
    wow_user_runtime_thread *t=wow_user_runtime_current();
    if(!t || t->terminal_exit){SetLastError(ERROR_INVALID_STATE);return FALSE;}
    *call=(wow_user_native_call){owner,NULL,t,t->exclusive_held,t->call};
    if(call->held&&!wow_user_runtime_leave_for_callout(t))return FALSE;
    t->call=call;
    return TRUE;
}

BOOL WINAPI restore_task_version(void);
/* One guest TEB is shared. Restore the selected task before guest execution. */
BOOL WINAPI wow_user_enter_task(wow_user_runtime_thread *t)
{
    if(!wow_user_runtime_enter(t))return FALSE;
    if(restore_task_version())return TRUE;
    DWORD error=GetLastError();
    if(!wow_user_runtime_leave(t))wow_user_native_call_failed("rollback",GetLastError());
    SetLastError(error);
    return FALSE;
}
BOOL WINAPI wow_user_native_call_end_no_publication(wow_user_native_call *call)
{
    wow_user_runtime_thread *t=call->thread;
    if(!t || t!=wow_user_runtime_current() || t->call!=call || t->exclusive_held){SetLastError(ERROR_INVALID_STATE);return FALSE;}
    t->call=call->previous;
    return !call->held || wow_user_enter_task(t);
}

/* No desktop projection is maintained. Window words are obtained at each dispatch. */
BOOL WINAPI wow_user_native_call_end(wow_user_native_call *call)
{return wow_user_native_call_end_no_publication(call);}
