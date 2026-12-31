/* Real callout helpers. Control only the scheduling boundary. */
#include <windows.h>
#include <stdio.h>
#include "compat/wow/wow_user_native_call_interface.h"
#include "compat/wow/wow_user_session_binding_interface.h"
static compat_wow_user_runtime_thread compat_wow_test_guest,compat_wow_test_other,*compat_wow_test_current;
static unsigned compat_wow_test_enters,compat_wow_test_leaves,compat_wow_test_releases,compat_wow_test_restores,compat_wow_test_errors;
static BOOL compat_wow_test_refuse,compat_wow_test_fail_release,compat_wow_test_fail_restore;
compat_wow_user_runtime_thread *WINAPI wow_user_runtime_current(void){return compat_wow_test_current;}
BOOL WINAPI wow_user_runtime_enter(compat_wow_user_runtime_thread *t){
    ++compat_wow_test_enters;
    if(compat_wow_test_refuse)return FALSE;
    return t->exclusive_held=TRUE;
}
BOOL WINAPI wow_user_runtime_leave(compat_wow_user_runtime_thread *t){
    /* A successful rollback can overwrite the restore failure. */
    SetLastError(ERROR_SUCCESS);
    ++compat_wow_test_leaves;t->exclusive_held=FALSE;return TRUE;
}
BOOL WINAPI wow_user_runtime_leave_for_callout(compat_wow_user_runtime_thread *t){
    if(compat_wow_test_fail_release){SetLastError(ERROR_BUSY);return FALSE;}
    ++compat_wow_test_releases;t->exclusive_held=FALSE;return TRUE;
}
__declspec(noreturn) void WINAPI compat_wow_user_native_call_failed(const char *where,DWORD error){
    fprintf(stderr,"%s: %lu\n",where,error);ExitProcess(2);
}
BOOL WINAPI compat_wow_restore_task_version(void){
    ++compat_wow_test_restores;SetLastError(ERROR_INVALID_DATA);return !compat_wow_test_fail_restore;
}
#include "native_wait_publication_body.h"
#define COMPAT_WOW_TEST_CHECK(x) do {if(!(x)){printf("FAILED line=%d\n",__LINE__);++compat_wow_test_errors;}}while(0)
int main(void){
    compat_wow_user_native_call outer,inner;
    COMPAT_WOW_TEST_CHECK(!compat_wow_user_native_call_begin(&outer)&&GetLastError()==ERROR_INVALID_STATE);
    compat_wow_test_current=&compat_wow_test_guest;compat_wow_test_guest.terminal_exit=TRUE;
    COMPAT_WOW_TEST_CHECK(!compat_wow_user_native_call_begin(&outer)&&GetLastError()==ERROR_INVALID_STATE);
    compat_wow_test_guest.terminal_exit=FALSE;compat_wow_test_guest.exclusive_held=TRUE;
    compat_wow_test_fail_release=TRUE;
    COMPAT_WOW_TEST_CHECK(!compat_wow_user_native_call_begin(&outer)&&GetLastError()==ERROR_BUSY);
    COMPAT_WOW_TEST_CHECK(!compat_wow_test_guest.call&&compat_wow_test_guest.exclusive_held);
    compat_wow_test_fail_release=FALSE;
    COMPAT_WOW_TEST_CHECK(compat_wow_user_native_call_begin(&outer));
    COMPAT_WOW_TEST_CHECK(!compat_wow_test_guest.exclusive_held && compat_wow_test_releases==1);
    COMPAT_WOW_TEST_CHECK(compat_wow_user_native_call_begin(&inner));
    COMPAT_WOW_TEST_CHECK(compat_wow_test_guest.call==&inner && inner.previous==&outer);
    COMPAT_WOW_TEST_CHECK(!compat_wow_user_native_call_end(&outer) && compat_wow_test_guest.call==&inner);
    COMPAT_WOW_TEST_CHECK(compat_wow_user_native_call_end(&inner) && compat_wow_test_guest.call==&outer);
    COMPAT_WOW_TEST_CHECK(!compat_wow_test_enters&&!compat_wow_test_restores&&compat_wow_test_releases==1);
    compat_wow_test_current=&compat_wow_test_other;
    COMPAT_WOW_TEST_CHECK(!compat_wow_user_native_call_end(&outer)&&GetLastError()==ERROR_INVALID_STATE);
    compat_wow_test_current=&compat_wow_test_guest;compat_wow_test_refuse=TRUE;
    COMPAT_WOW_TEST_CHECK(!compat_wow_user_native_call_end(&outer)&&!compat_wow_test_restores);
    COMPAT_WOW_TEST_CHECK(!compat_wow_test_guest.call && !compat_wow_test_guest.exclusive_held);
    compat_wow_test_refuse=FALSE;compat_wow_test_fail_restore=TRUE;
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_enter(&compat_wow_test_guest) && compat_wow_user_native_call_begin(&outer));
    COMPAT_WOW_TEST_CHECK(!compat_wow_user_native_call_end(&outer)&&GetLastError()==ERROR_INVALID_DATA);
    COMPAT_WOW_TEST_CHECK(!compat_wow_test_guest.exclusive_held&&compat_wow_test_leaves==1&&compat_wow_test_restores==1);
    COMPAT_WOW_TEST_CHECK(!compat_wow_test_guest.call);
    compat_wow_test_fail_restore=FALSE;
    COMPAT_WOW_TEST_CHECK(wow_user_runtime_enter(&compat_wow_test_guest) && compat_wow_user_native_call_begin(&outer));
    COMPAT_WOW_TEST_CHECK(compat_wow_user_native_call_end(&outer)&&compat_wow_test_guest.exclusive_held);
    COMPAT_WOW_TEST_CHECK(!compat_wow_test_guest.call&&compat_wow_test_restores==2);
    printf("NATIVE_WAIT_PUBLICATION_BODY errors=%u enters=%u restores=%u releases=%u\n",compat_wow_test_errors,compat_wow_test_enters,compat_wow_test_restores,compat_wow_test_releases);
    return compat_wow_test_errors!=0;
}
