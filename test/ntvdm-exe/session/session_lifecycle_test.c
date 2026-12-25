#include "ntvdm-exe/session/session.h"
#include <windows.h>
#include "compat/include/wow_worker_state.h"

static uint32_t ntvdm_exe_test_teardown_order[2];
static uint32_t ntvdm_exe_test_teardown_count;
static int ntvdm_exe_test_console_closed_in_order;
static ntvdm_exe_session ntvdm_exe_test_escape_owner;

static DWORD WINAPI ntvdm_exe_test_foreign_escape(void *context)
{
    ntvdm_exe_session *owner=context;
    if(!ntvdm_exe_session_thread_bind(owner))return 1;
    if(ntvdm_exe_session_arm_termination_escape(owner))return 2;
    ntvdm_exe_session_disarm_termination_escape(owner);
    if(!owner->host_context.escape_stack || compat_worker_host_escape_terminate_current(99u))return 3;
    if(owner->host_context.state!=NTVDM_EXE_SESSION_STATE_ACTIVE || owner->completion_code ||
        !wow_user_worker_active())return 4;
    return session_thread_unbind(owner) ? 0 : 5;
}

static int ntvdm_exe_test_check_escape_owner(void)
{
    HANDLE thread;
    DWORD result;
    ntvdm_exe_session_initialize(&ntvdm_exe_test_escape_owner,303u);
    if(!ntvdm_exe_session_activate(&ntvdm_exe_test_escape_owner) || !ntvdm_exe_session_thread_bind(&ntvdm_exe_test_escape_owner) ||
        !ntvdm_exe_session_arm_termination_escape(&ntvdm_exe_test_escape_owner))return 10;
    if(setjmp(ntvdm_exe_test_escape_owner.termination_escape)==0) {
        thread=CreateThread(NULL,0,ntvdm_exe_test_foreign_escape,&ntvdm_exe_test_escape_owner,0,NULL);
        if(!thread)return 11;
        if(WaitForSingleObject(thread,5000)!=WAIT_OBJECT_0 ||
            !GetExitCodeThread(thread,&result))return 12;
        CloseHandle(thread);
        if(result || !ntvdm_exe_test_escape_owner.host_context.escape_stack)return 13;
        (void)compat_worker_host_escape_terminate_current(37u);
        return 14;
    }
    if(ntvdm_exe_test_escape_owner.host_context.state!=NTVDM_EXE_SESSION_STATE_COMPLETED ||
        ntvdm_exe_test_escape_owner.completion_code!=37u || wow_user_worker_active())return 15;
    ntvdm_exe_session_disarm_termination_escape(&ntvdm_exe_test_escape_owner);
    if(ntvdm_exe_test_escape_owner.host_context.escape_stack || !session_thread_unbind(&ntvdm_exe_test_escape_owner) ||
        !ntvdm_exe_session_dispose_with_reason(&ntvdm_exe_test_escape_owner,NULL,NULL))return 16;
    /* Disarming must also release the thread-local ownership for reuse. */
    ntvdm_exe_session_initialize(&ntvdm_exe_test_escape_owner,404u);
    if(!ntvdm_exe_session_activate(&ntvdm_exe_test_escape_owner) || !ntvdm_exe_session_thread_bind(&ntvdm_exe_test_escape_owner) ||
        !ntvdm_exe_session_arm_termination_escape(&ntvdm_exe_test_escape_owner))return 17;
    ntvdm_exe_session_disarm_termination_escape(&ntvdm_exe_test_escape_owner);
    if(compat_worker_host_escape_terminate_current(99u) || !session_thread_unbind(&ntvdm_exe_test_escape_owner) ||
        !ntvdm_exe_session_dispose_with_reason(&ntvdm_exe_test_escape_owner,NULL,NULL))return 18;
    return 0;
}

typedef struct ntvdm_exe_test_binding_test_hook {
    int fail_bind;
    int fail_unbind;
    unsigned binds;
    unsigned unbinds;
} ntvdm_exe_test_binding_test_hook;

static int ntvdm_exe_test_bind_test_hook(void *opaque)
{
    ntvdm_exe_test_binding_test_hook *hook = opaque;
    ++hook->binds;
    return !hook->fail_bind;
}

static int ntvdm_exe_test_unbind_test_hook(void *opaque)
{
    ntvdm_exe_test_binding_test_hook *hook = opaque;
    ++hook->unbinds;
    return !hook->fail_unbind;
}

static int ntvdm_exe_test_check_binding_rollback(void)
{
    ntvdm_exe_session owner;
    ntvdm_exe_test_binding_test_hook first = {0};
    ntvdm_exe_test_binding_test_hook second = {0};
    ntvdm_exe_session_initialize(&owner, 505u);
    if (!ntvdm_exe_session_activate(&owner) ||
        !compat_worker_host_thread_register(&owner.host_context, ntvdm_exe_test_bind_test_hook, ntvdm_exe_test_unbind_test_hook, &first) ||
        !compat_worker_host_thread_register(&owner.host_context, ntvdm_exe_test_bind_test_hook, ntvdm_exe_test_unbind_test_hook, &second))
        return 20;
    second.fail_bind = 1;
    if (ntvdm_exe_session_thread_bind(&owner) || session_thread_current() ||
        compat_host_context_current() || owner.host_context.threads.count || first.unbinds != 1u)
        return 21;
    first.fail_unbind = 1;
    if (ntvdm_exe_session_thread_bind(&owner) || session_thread_current() != &owner ||
        compat_host_context_current() != &owner.host_context ||
        owner.host_context.threads.count != 1 || ntvdm_exe_session_dispose_with_reason(&owner,NULL,NULL)) return 22;
    first.fail_unbind = 0;
    if (!session_thread_unbind(&owner) || session_thread_current() ||
        compat_host_context_current() || owner.host_context.threads.count) return 23;
    second.fail_bind = 0;
    if (!ntvdm_exe_session_thread_bind(&owner)) return 24;
    second.fail_unbind = 1;
    if (session_thread_unbind(&owner) || session_thread_current() != &owner ||
        owner.host_context.threads.count != 1) return 25;
    second.fail_unbind = 0;
    if (!session_thread_unbind(&owner) || !ntvdm_exe_session_dispose_with_reason(&owner,NULL,NULL)) return 26;
    return 0;
}

static void ntvdm_exe_test_record_console_teardown(ntvdm_exe_session *owner)
{
    ntvdm_exe_test_console_closed_in_order = ntvdm_exe_test_teardown_count == 2u &&
        owner->host_context.cleanup_count == 0u &&
        owner->host_context.presentation_text_storage != NULL;
    owner->console_client = NULL;
}

static void ntvdm_exe_test_record_teardown(void *context)
{
    ntvdm_exe_test_teardown_order[ntvdm_exe_test_teardown_count++] = *(const uint32_t *)context;
}

static int ntvdm_exe_test_check_inner_liveness(void)
{
    ntvdm_exe_session owner;
    if (wow_user_worker_active()) return 30;
    ntvdm_exe_session_initialize(&owner, 606u);
    if (!ntvdm_exe_session_activate(&owner) || !ntvdm_exe_session_thread_bind(&owner) ||
            !wow_user_worker_active()) return 31;
    /* Exercise the inactive-state guard without a test-only product setter. */
    owner.host_context.state = NTVDM_EXE_SESSION_STATE_CANCELLED;
    if (wow_user_worker_active() ||
            compat_worker_host_context_register(&owner.host_context, ntvdm_exe_test_record_teardown, NULL))
        return 32;
    if (!session_thread_unbind(&owner) || wow_user_worker_active() ||
            !ntvdm_exe_session_dispose_with_reason(&owner,NULL,NULL)) return 33;
    /* check_escape_owner covers actual completion, result and liveness. */
    return 0;
}

int main(void)
{
    ntvdm_exe_session first;
    ntvdm_exe_session second;
    const uint32_t one = 1u;
    const uint32_t two = 2u;
    uint8_t *text_writer;
    uint8_t text_copy[8];
    uint32_t text_columns;
    uint32_t text_rows;
    uint32_t text_bytes;

    ntvdm_exe_session_initialize(&first, 101u);
    ntvdm_exe_session_initialize(&second, 202u);
    if (ntvdm_exe_session_set_mvdm_system_root(NULL, "X") ||
        ntvdm_exe_session_mvdm_system_root(NULL) ||
        ntvdm_exe_session_mvdm_system_root(&first) ||
        ntvdm_exe_session_set_mvdm_system_root(&first, NULL))
        return 70;
    if (first.machine_backend != NTVDM_EXE_SESSION_MACHINE_BACKEND_NONE ||
        ntvdm_exe_session_select_machine_backend(&first, UINT32_C(2)) ||
        !ntvdm_exe_session_select_machine_backend(&first, NTVDM_EXE_SESSION_MACHINE_BACKEND_SOFTPC) ||
        !ntvdm_exe_session_select_machine_backend(&second, NTVDM_EXE_SESSION_MACHINE_BACKEND_SOFTPC))
        return 34;
    if (!ntvdm_exe_session_valid(&first) || !ntvdm_exe_session_valid(&second) ||
        ntvdm_exe_session_activate(&first) == 0 || ntvdm_exe_session_activate(&second) == 0)
        return 1;
    if (first.machine_backend != NTVDM_EXE_SESSION_MACHINE_BACKEND_SOFTPC ||
        second.machine_backend != NTVDM_EXE_SESSION_MACHINE_BACKEND_SOFTPC ||
        ntvdm_exe_session_select_machine_backend(&first, NTVDM_EXE_SESSION_MACHINE_BACKEND_SOFTPC))
        return 35;
    if (ntvdm_exe_session_thread_bind(&first) == 0 || session_thread_current() != &first ||
        ntvdm_exe_session_thread_bind(&second) != 0 || session_thread_unbind(&second) != 0 ||
        ntvdm_exe_session_dispose_with_reason(&first,NULL,NULL) != 0 || session_thread_unbind(&first) == 0)
        return 2;
    if (compat_worker_host_text_acquire_writable(&first.host_context, 2u, 2u,
            2u, &text_writer) == 0 || text_writer == NULL)
        return 7;
    text_writer[0] = 'N';
    text_writer[1] = 7u;
    if (compat_worker_host_text_snapshot(&first.host_context, text_copy,
            (uint32_t)sizeof(text_copy), &text_columns, &text_rows,
            &text_bytes) == 0 || text_columns != 2u || text_rows != 2u ||
        text_bytes != sizeof(text_copy) || text_copy[0] != 'N' ||
        text_copy[1] != 7u)
        return 8;
    compat_worker_host_text_clear(&first.host_context);
    if (compat_worker_host_text_snapshot(&first.host_context, text_copy,
            (uint32_t)sizeof(text_copy), NULL, NULL, NULL) != 0)
        return 9;
    if (compat_worker_host_context_register(&first.host_context, ntvdm_exe_test_record_teardown, (void *)&one) == 0 ||
        compat_worker_host_context_register(&first.host_context, ntvdm_exe_test_record_teardown, (void *)&two) == 0 ||
        compat_worker_host_context_register(&first.host_context, ntvdm_exe_test_record_teardown, (void *)&one) == 0 ||
        first.host_context.cleanup_count != 2u)
        return 3;
    if (!compat_worker_host_text_acquire_writable(&first.host_context, 1u, 1u, 2u, &text_writer))
        return 6;
    first.host_context.state = NTVDM_EXE_SESSION_STATE_CANCELLED;
    if (compat_worker_host_context_register(&first.host_context, ntvdm_exe_test_record_teardown, (void *)&one) != 0)
        return 5;
    first.console_client = &first;
    if (ntvdm_exe_session_dispose_with_reason(&first,NULL,NULL) || ntvdm_exe_test_teardown_count != 0u ||
        !ntvdm_exe_session_dispose_with_reason(&first, NULL, ntvdm_exe_test_record_console_teardown) ||
        !ntvdm_exe_test_console_closed_in_order || ntvdm_exe_session_valid(&first) ||
        ntvdm_exe_test_teardown_count != 2u || ntvdm_exe_test_teardown_order[0] != 2u || ntvdm_exe_test_teardown_order[1] != 1u ||
        ntvdm_exe_session_dispose_with_reason(&second,NULL,NULL) == 0)
        return 6;
    {
        int result = ntvdm_exe_test_check_binding_rollback();
        if (result) return result;
        result = ntvdm_exe_test_check_escape_owner();
        return result ? result : ntvdm_exe_test_check_inner_liveness();
    }
}
