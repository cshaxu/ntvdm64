#include <windows.h>
#include <stdio.h>
#include "lib-win32/thread/thread.h"
#define CHECK(x) do { if (!(x)) { fputs("thread test failed\n",stderr); return 1; } ++checks; } while (0)
static LONG entered,finished,ran;
static int enter(void *owner,const char *name) { (void)name; InterlockedIncrement(&entered); return owner==(void *)1; }
static void finish(void) { InterlockedIncrement(&finished); }
static DWORD __cdecl entry(void *value) { InterlockedIncrement(&ran); return (DWORD)(ULONG_PTR)value; }
int main(void)
{
    int checks=0; DWORD code=0; HANDLE thread; win32_thread_start start={0};
    CHECK(!win32_thread_create(NULL,0,&start,0,NULL) && GetLastError()==ERROR_INVALID_PARAMETER);
    start.entry.cdecl_entry=entry;
    CHECK(!win32_thread_create(NULL,0,NULL,0,NULL) && GetLastError()==ERROR_INVALID_PARAMETER);
    start.owner=(void *)1;
    CHECK(!win32_thread_create(NULL,0,&start,0,NULL) && GetLastError()==ERROR_INVALID_PARAMETER);
    static const struct {
        void *owner;
        DWORD result;
        LONG enters,finishes,runs;
    } cases[]={
        {NULL,37,0,0,1},
        {(void *)1,37,1,1,1},
        {(void *)2,ERROR_INVALID_STATE,1,0,0}
    };
    start.enter=enter;start.finish=finish;start.argument=(void *)37;
    for(size_t i=0;i<ARRAYSIZE(cases);++i){
        start.owner=cases[i].owner;entered=finished=ran=0;
        thread=win32_thread_create(NULL,0,&start,0,NULL);CHECK(thread!=NULL);
        CHECK(WaitForSingleObject(thread,INFINITE)==WAIT_OBJECT_0);
        CHECK(GetExitCodeThread(thread,&code) && code==cases[i].result);
        CloseHandle(thread);
        CHECK(entered==cases[i].enters && finished==cases[i].finishes && ran==cases[i].runs);
    }
    puts("PASS thread unit");return 0;
}
