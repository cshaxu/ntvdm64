#include "lib-win32/thread/thread_interface.h"
#include <stdio.h>
#include <string.h>

#define LIB_WIN32_THREAD_TEST_CHECK(x) do { if (!(x)) { fprintf(stderr,"thread failure line %d\n",__LINE__); return 1; } } while(0)

static LONG lib_win32_thread_test_allocations;
static BOOL lib_win32_thread_test_no_heap, lib_win32_thread_test_no_thread;
static LONG lib_win32_thread_test_entered, lib_win32_thread_test_finished, lib_win32_thread_test_ran;

static void *lib_win32_thread_test_alloc(HANDLE heap, DWORD flags, SIZE_T size)
{
    if (lib_win32_thread_test_no_heap) return NULL;
    void *block = HeapAlloc(heap, flags, size);
    if (block) ++lib_win32_thread_test_allocations;
    return block;
}

static BOOL lib_win32_thread_test_free(HANDLE heap, DWORD flags, void *block)
{
    if (!HeapFree(heap, flags, block)) return FALSE;
    --lib_win32_thread_test_allocations;
    SetLastError(ERROR_SUCCESS); /* Cleanup must not replace the creation error. */
    return TRUE;
}

static HANDLE lib_win32_thread_test_create(LPSECURITY_ATTRIBUTES sa, SIZE_T stack,
    LPTHREAD_START_ROUTINE entry, void *argument, DWORD flags, DWORD *id)
{
    if (!lib_win32_thread_test_no_thread) return CreateThread(sa, stack, entry, argument, flags, id);
    SetLastError(ERROR_ACCESS_DENIED);
    return NULL;
}

#define HeapAlloc lib_win32_thread_test_alloc
#define HeapFree lib_win32_thread_test_free
#define CreateThread lib_win32_thread_test_create
#include "lib-win32/thread/thread.c"

static int lib_win32_thread_test_enter(void *owner, const char *name)
{
    ++lib_win32_thread_test_entered;
    return owner == (void *)1 && name && !strcmp(name,"probe");
}
static void lib_win32_thread_test_finish(void) { ++lib_win32_thread_test_finished; }
static DWORD __cdecl lib_win32_thread_test_entry(void *value)
{
    ++lib_win32_thread_test_ran;
    return (DWORD)(ULONG_PTR)value;
}
static DWORD WINAPI lib_win32_thread_test_winapi(void *value) { return lib_win32_thread_test_entry(value); }
static void __cdecl lib_win32_thread_test_void(void *value) { lib_win32_thread_test_ran += value == (void *)37; }

static int lib_win32_thread_test_rejections(lib_win32_thread_start start)
{
    LIB_WIN32_THREAD_TEST_CHECK(!lib_win32_thread_create(NULL,0,NULL,0,NULL) && GetLastError()==ERROR_INVALID_PARAMETER);
    const lib_win32_thread_entry invalid[] = {{0}, {lib_win32_thread_test_entry,lib_win32_thread_test_winapi}};
    for (size_t i=0; i<ARRAYSIZE(invalid); ++i) {
        start.entry=invalid[i];
        LIB_WIN32_THREAD_TEST_CHECK(!lib_win32_thread_create(NULL,0,&start,0,NULL) && GetLastError()==ERROR_INVALID_PARAMETER);
    }
    start.entry=(lib_win32_thread_entry){lib_win32_thread_test_entry};
    start.finish = NULL;
    LIB_WIN32_THREAD_TEST_CHECK(!lib_win32_thread_create(NULL,0,&start,0,NULL) && GetLastError()==ERROR_INVALID_PARAMETER);
    start.finish = lib_win32_thread_test_finish;
    start.enter = NULL;
    LIB_WIN32_THREAD_TEST_CHECK(!lib_win32_thread_create(NULL,0,&start,0,NULL) && GetLastError()==ERROR_INVALID_PARAMETER);
    return 0;
}

int main(void)
{
    lib_win32_thread_start start = {{lib_win32_thread_test_entry}, (void *)37, (void *)1,
        "probe", lib_win32_thread_test_enter, lib_win32_thread_test_finish};
    LIB_WIN32_THREAD_TEST_CHECK(!lib_win32_thread_test_rejections(start));
    lib_win32_thread_test_no_heap = TRUE;
    LIB_WIN32_THREAD_TEST_CHECK(!lib_win32_thread_create(NULL,0,&start,0,NULL) && GetLastError()==ERROR_NOT_ENOUGH_MEMORY);
    lib_win32_thread_test_no_heap = FALSE;
    lib_win32_thread_test_no_thread = TRUE;
    LIB_WIN32_THREAD_TEST_CHECK(!lib_win32_thread_create(NULL,0,&start,0,NULL) && GetLastError()==ERROR_ACCESS_DENIED);
    lib_win32_thread_test_no_thread = FALSE;
    LIB_WIN32_THREAD_TEST_CHECK(!lib_win32_thread_test_allocations);

    const struct {
        lib_win32_thread_entry entry;
        void *owner;
        DWORD result;
        LONG enters, finishes, runs;
    } cases[] = {
        {{lib_win32_thread_test_entry},NULL,37,0,0,1},
        {{lib_win32_thread_test_entry},(void *)1,37,1,1,1},
        {{lib_win32_thread_test_entry},(void *)2,ERROR_INVALID_STATE,1,0,0},
        {{NULL,lib_win32_thread_test_winapi},(void *)1,37,1,1,1},
        {{NULL,NULL,lib_win32_thread_test_void},(void *)1,0,1,1,1}
    };
    for (size_t i=0; i<ARRAYSIZE(cases); ++i) {
        DWORD id=0, code;
        start.entry=cases[i].entry;
        start.owner=cases[i].owner;
        start.argument=(void *)37;
        lib_win32_thread_test_entered=lib_win32_thread_test_finished=lib_win32_thread_test_ran=0;
        DWORD flags=start.entry.cdecl_entry ? 0 : CREATE_SUSPENDED;
        HANDLE thread=lib_win32_thread_create(NULL,0,&start,flags,&id);
        LIB_WIN32_THREAD_TEST_CHECK(thread && id && GetThreadId(thread)==id);
        if (flags) {
            start.argument=NULL; /* The suspended thread owns its own copy. */
            LIB_WIN32_THREAD_TEST_CHECK(ResumeThread(thread)==1);
        }
        DWORD wait=WaitForSingleObject(thread,5000);
        BOOL exited=GetExitCodeThread(thread,&code);
        CloseHandle(thread);
        LIB_WIN32_THREAD_TEST_CHECK(wait==WAIT_OBJECT_0 && exited && code==cases[i].result);
        LIB_WIN32_THREAD_TEST_CHECK(!lib_win32_thread_test_allocations && lib_win32_thread_test_entered==cases[i].enters &&
            lib_win32_thread_test_finished==cases[i].finishes && lib_win32_thread_test_ran==cases[i].runs);
    }
    puts("PASS thread unit");
    return 0;
}
