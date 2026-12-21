/* Real callout helpers. Control only the scheduling boundary. */
#include <windows.h>
#include <stdio.h>
#include "compat/include/wow_user_native_call.h"
#include "compat/include/wow_user_session_binding.h"
static wow_user_runtime_thread guest,other,*current;
static unsigned enters,leaves,releases,restores,errors;
static BOOL refuse,fail_restore;
wow_user_runtime_thread *WINAPI wow_user_runtime_current(void){return current;}
BOOL WINAPI wow_user_runtime_enter(wow_user_runtime_thread *t){
    ++enters;
    if(refuse)return FALSE;
    return t->exclusive_held=TRUE;
}
BOOL WINAPI wow_user_runtime_leave(wow_user_runtime_thread *t){
    ++leaves;t->exclusive_held=FALSE;return TRUE;
}
BOOL WINAPI wow_user_runtime_leave_for_callout(wow_user_runtime_thread *t){
    ++releases;t->exclusive_held=FALSE;return TRUE;
}
__declspec(noreturn) void WINAPI wow_user_native_call_failed(const char *where,DWORD error){
    fprintf(stderr,"%s: %lu\n",where,error);ExitProcess(2);
}
BOOL WINAPI restore_task_version(void){
    ++restores;SetLastError(ERROR_INVALID_DATA);return !fail_restore;
}
#include "native_wait_publication_body.h"
#define CHECK(x) do {if(!(x)){printf("FAILED line=%d\n",__LINE__);++errors;}}while(0)
int main(void){
    wow_user_native_call outer,inner;
    CHECK(!wow_user_native_call_begin(&outer));
    current=&guest;guest.terminal_exit=TRUE;
    CHECK(!wow_user_native_call_begin(&outer));
    guest.terminal_exit=FALSE;guest.exclusive_held=TRUE;
    CHECK(wow_user_native_call_begin(&outer));
    CHECK(!guest.exclusive_held && releases==1);
    CHECK(wow_user_native_call_begin(&inner));
    CHECK(guest.call==&inner && inner.previous==&outer);
    CHECK(!wow_user_native_call_end(&outer) && guest.call==&inner);
    CHECK(wow_user_native_call_end(&inner) && guest.call==&outer);
    CHECK(!enters&&!restores&&releases==1);
    current=&other;
    CHECK(!wow_user_native_call_end(&outer));
    current=&guest;refuse=TRUE;
    CHECK(!wow_user_native_call_end(&outer)&&!restores);
    CHECK(!guest.call && !guest.exclusive_held);
    refuse=FALSE;fail_restore=TRUE;
    CHECK(wow_user_runtime_enter(&guest) && wow_user_native_call_begin(&outer));
    CHECK(!wow_user_native_call_end(&outer)&&GetLastError()==ERROR_INVALID_DATA);
    CHECK(!guest.exclusive_held&&leaves==1&&restores==1);
    CHECK(!guest.call);
    fail_restore=FALSE;
    CHECK(wow_user_runtime_enter(&guest) && wow_user_native_call_begin(&outer));
    CHECK(wow_user_native_call_end(&outer)&&guest.exclusive_held);
    CHECK(!wow_user_native_call_end(&outer));
    printf("NATIVE_WAIT_PUBLICATION_BODY errors=%u enters=%u restores=%u releases=%u\n",errors,enters,restores,releases);
    return errors!=0;
}
