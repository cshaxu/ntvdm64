#include <windows.h>
#include <stdio.h>
#include "lib-win32/thread/thread_interface.h"
#define LIB_WIN32_THREAD_TEST_CHECK(x) do { if (!(x)) { fputs("thread test failed\n",stderr); return 1; } ++checks; } while (0)
static LONG lib_win32_thread_test_entered,lib_win32_thread_test_finished,lib_win32_thread_test_ran;
static int lib_win32_thread_test_enter(void *owner,const char *name) { (void)name; InterlockedIncrement(&lib_win32_thread_test_entered); return owner==(void *)1; }
static void lib_win32_thread_test_finish(void) { InterlockedIncrement(&lib_win32_thread_test_finished); }
static DWORD __cdecl lib_win32_thread_test_entry(void *value) { InterlockedIncrement(&lib_win32_thread_test_ran); return (DWORD)(ULONG_PTR)value; }
int main(void)
{
    int checks=0; DWORD code=0; HANDLE thread; lib_win32_thread_start start={0};
    LIB_WIN32_THREAD_TEST_CHECK(!lib_win32_thread_create(NULL,0,&start,0,NULL) && GetLastError()==ERROR_INVALID_PARAMETER);
    start.entry.cdecl_entry=lib_win32_thread_test_entry;
    LIB_WIN32_THREAD_TEST_CHECK(!lib_win32_thread_create(NULL,0,NULL,0,NULL) && GetLastError()==ERROR_INVALID_PARAMETER);
    start.owner=(void *)1;
    LIB_WIN32_THREAD_TEST_CHECK(!lib_win32_thread_create(NULL,0,&start,0,NULL) && GetLastError()==ERROR_INVALID_PARAMETER);
    static const struct {
        void *owner;
        DWORD result;
        LONG enters,finishes,runs;
    } cases[]={
        {NULL,37,0,0,1},
        {(void *)1,37,1,1,1},
        {(void *)2,ERROR_INVALID_STATE,1,0,0}
    };
    start.enter=lib_win32_thread_test_enter;start.finish=lib_win32_thread_test_finish;start.argument=(void *)37;
    for(size_t i=0;i<ARRAYSIZE(cases);++i){
        start.owner=cases[i].owner;lib_win32_thread_test_entered=lib_win32_thread_test_finished=lib_win32_thread_test_ran=0;
        thread=lib_win32_thread_create(NULL,0,&start,0,NULL);LIB_WIN32_THREAD_TEST_CHECK(thread!=NULL);
        LIB_WIN32_THREAD_TEST_CHECK(WaitForSingleObject(thread,INFINITE)==WAIT_OBJECT_0);
        LIB_WIN32_THREAD_TEST_CHECK(GetExitCodeThread(thread,&code) && code==cases[i].result);
        CloseHandle(thread);
        LIB_WIN32_THREAD_TEST_CHECK(lib_win32_thread_test_entered==cases[i].enters && lib_win32_thread_test_finished==cases[i].finishes && lib_win32_thread_test_ran==cases[i].runs);
    }
    puts("PASS thread unit");return 0;
}
