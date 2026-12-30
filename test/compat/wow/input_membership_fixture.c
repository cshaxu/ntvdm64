#include <windows.h>
#include <stdio.h>
static int compat_wow_test_links[5][5],compat_wow_test_calls,compat_wow_test_fail;
static BOOL WINAPI compat_wow_test_attach(DWORD first,DWORD second,BOOL add)
{
    if(++compat_wow_test_calls==compat_wow_test_fail){SetLastError(ERROR_ACCESS_DENIED);return FALSE;}
    /* During a middle removal the bypass must exist before either detach. */
    if(!add && (first==3 && second==2 || first==2 && second==1) && !compat_wow_test_links[3][1]){
        SetLastError(ERROR_INVALID_STATE);
        return FALSE;
    }
    compat_wow_test_links[first][second]+=add?1:-1;
    return TRUE;
}
#define AttachThreadInput compat_wow_test_attach
#include "../../../src/compat/wow/task_input_interface.h"
__declspec(noreturn) void WINAPI compat_wow_user_native_call_failed(const char *why,DWORD e)
{ (void)why;ExitProcess(e); }
#define COMPAT_WOW_TEST_CHECK(x) do{if(!(x)){printf("failed line=%d\n",__LINE__);return 1;}}while(0)
int __cdecl main(void)
{
    Task a={1},b={2},c={3},other={4},*head=NULL,*foreign=NULL;
    COMPAT_WOW_TEST_CHECK(compat_wow_join_input(&head,&a)&&compat_wow_join_input(&foreign,&other)&&!compat_wow_test_calls);
    compat_wow_test_fail=1;
    COMPAT_WOW_TEST_CHECK(!compat_wow_join_input(&head,&b)&&head==&a&&!b.next&&!compat_wow_test_links[2][1]);
    COMPAT_WOW_TEST_CHECK(compat_wow_join_input(&head,&b)&&compat_wow_join_input(&head,&c)&&compat_wow_test_links[2][1]&&compat_wow_test_links[3][2]);
    COMPAT_WOW_TEST_CHECK(compat_wow_join_input(&head,&b)&&compat_wow_test_calls==3);
    compat_wow_test_fail=4;
    COMPAT_WOW_TEST_CHECK(!compat_wow_leave_input(&head,&b)&&c.next==&b&&b.next==&a&&compat_wow_test_links[2][1]&&compat_wow_test_links[3][2]);
    COMPAT_WOW_TEST_CHECK(compat_wow_leave_input(&head,&b)&&c.next==&a&&compat_wow_test_links[3][1]&&!compat_wow_test_links[2][1]&&!compat_wow_test_links[3][2]);
    COMPAT_WOW_TEST_CHECK(compat_wow_join_input(&head,&b)&&compat_wow_test_links[2][3]);
    COMPAT_WOW_TEST_CHECK(compat_wow_leave_input(&head,&a)&&compat_wow_leave_input(&head,&b)&&compat_wow_leave_input(&head,&c));
    COMPAT_WOW_TEST_CHECK(!head&&!compat_wow_test_links[2][3]&&!compat_wow_test_links[3][1]&&foreign==&other);
    puts("WOW_INPUT_MEMBERSHIP errors=0 idempotent=1 rollback=1 rejoin=1");
    return 0;
}
