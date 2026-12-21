#include <windows.h>
#include <stdio.h>
static int links[5][5],calls,fail;
static BOOL WINAPI attach(DWORD first,DWORD second,BOOL add)
{
    if(++calls==fail){SetLastError(ERROR_ACCESS_DENIED);return FALSE;}
    links[first][second]+=add?1:-1;
    return TRUE;
}
#define AttachThreadInput attach
#include "task_input.h"
__declspec(noreturn) void WINAPI wow_user_native_call_failed(const char *why,DWORD e)
{ (void)why;ExitProcess(e); }
#define CHECK(x) do{if(!(x)){printf("failed line=%d\n",__LINE__);return 1;}}while(0)
int __cdecl main(void)
{
    Task a={1},b={2},c={3},other={4},*head=NULL,*foreign=NULL;
    CHECK(join_input(&head,&a)&&join_input(&foreign,&other)&&!calls);
    fail=1;
    CHECK(!join_input(&head,&b)&&head==&a&&!b.next&&!links[2][1]);
    CHECK(join_input(&head,&b)&&join_input(&head,&c)&&links[2][1]&&links[3][2]);
    CHECK(join_input(&head,&b)&&calls==3);
    fail=4;
    CHECK(!leave_input(&head,&b)&&c.next==&b&&b.next==&a&&links[2][1]&&links[3][2]);
    CHECK(leave_input(&head,&b)&&c.next==&a&&links[3][1]&&!links[2][1]&&!links[3][2]);
    CHECK(join_input(&head,&b)&&links[2][3]);
    CHECK(leave_input(&head,&a)&&leave_input(&head,&b)&&leave_input(&head,&c));
    CHECK(!head&&!links[2][3]&&!links[3][1]&&foreign==&other);
    puts("WOW_INPUT_MEMBERSHIP errors=0 idempotent=1 rollback=1 rejoin=1");
    return 0;
}
