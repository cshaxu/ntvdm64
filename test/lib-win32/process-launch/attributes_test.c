#include <windows.h>
#include <stdio.h>
typedef enum {
    LIB_WIN32_PROCESS_LAUNCH_TEST_OK, LIB_WIN32_PROCESS_LAUNCH_TEST_ALLOC,
    LIB_WIN32_PROCESS_LAUNCH_TEST_INIT, LIB_WIN32_PROCESS_LAUNCH_TEST_UPDATE,
    LIB_WIN32_PROCESS_LAUNCH_TEST_SIZE
} lib_win32_process_launch_test_failure;
static lib_win32_process_launch_test_failure lib_win32_process_launch_test_mode;
static int lib_win32_process_launch_test_probe,lib_win32_process_launch_test_init,lib_win32_process_launch_test_update,lib_win32_process_launch_test_release,lib_win32_process_launch_test_freed;
static int lib_win32_process_launch_test_storage;
static DWORD lib_win32_process_launch_test_error_code=1234;
static BOOL lib_win32_process_launch_test_fake_init(LPPROC_THREAD_ATTRIBUTE_LIST list,DWORD count,DWORD flags,PSIZE_T bytes)
{
    (void)count;(void)flags;
    if(!list){++lib_win32_process_launch_test_probe;*bytes=lib_win32_process_launch_test_mode==LIB_WIN32_PROCESS_LAUNCH_TEST_SIZE?0:64;return FALSE;}
    ++lib_win32_process_launch_test_init;return lib_win32_process_launch_test_mode!=LIB_WIN32_PROCESS_LAUNCH_TEST_INIT;
}
static LPVOID lib_win32_process_launch_test_fake_alloc(HANDLE heap,DWORD flags,SIZE_T bytes)
{ (void)heap;(void)flags;(void)bytes;return lib_win32_process_launch_test_mode==LIB_WIN32_PROCESS_LAUNCH_TEST_ALLOC ? NULL : &lib_win32_process_launch_test_storage; }
static BOOL lib_win32_process_launch_test_fake_update(LPPROC_THREAD_ATTRIBUTE_LIST list,DWORD flags,DWORD_PTR attribute,
    PVOID value,SIZE_T size,PVOID previous,PSIZE_T returned)
{ (void)list;(void)flags;(void)previous;(void)returned;++lib_win32_process_launch_test_update;return lib_win32_process_launch_test_mode!=LIB_WIN32_PROCESS_LAUNCH_TEST_UPDATE && attribute==123 && value==&lib_win32_process_launch_test_storage && size==sizeof(lib_win32_process_launch_test_storage); }
static void lib_win32_process_launch_test_fake_delete(LPPROC_THREAD_ATTRIBUTE_LIST list) { (void)list;++lib_win32_process_launch_test_release; }
static BOOL lib_win32_process_launch_test_fake_free(HANDLE heap,DWORD flags,LPVOID memory)
{ (void)heap;(void)flags;(void)memory;++lib_win32_process_launch_test_freed;return TRUE; }
static DWORD lib_win32_process_launch_test_fake_error(void) { return lib_win32_process_launch_test_error_code; }
#define InitializeProcThreadAttributeList lib_win32_process_launch_test_fake_init
#define UpdateProcThreadAttribute lib_win32_process_launch_test_fake_update
#define DeleteProcThreadAttributeList lib_win32_process_launch_test_fake_delete
#define HeapAlloc lib_win32_process_launch_test_fake_alloc
#define HeapFree lib_win32_process_launch_test_fake_free
#define GetLastError lib_win32_process_launch_test_fake_error
#include "lib-win32/process-launch/attributes.c"
#define LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(x) do{if(!(x)){fprintf(stderr,"process attributes failed line %d\n",__LINE__);return 1;}++checks;}while(0)
int main(void)
{
    lib_win32_process_launch_attributes state={0};int checks=0;
    LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(lib_win32_process_launch_attributes_init(NULL,123,&lib_win32_process_launch_test_storage,sizeof(lib_win32_process_launch_test_storage))==ERROR_INVALID_PARAMETER);
    static const struct {
        lib_win32_process_launch_test_failure failure;
        DWORD error;
        int init,update,release,freed;
    } rows[]={
        {LIB_WIN32_PROCESS_LAUNCH_TEST_OK,ERROR_SUCCESS,1,1,1,1},
        {LIB_WIN32_PROCESS_LAUNCH_TEST_ALLOC,ERROR_NOT_ENOUGH_MEMORY,0,0,0,0},
        {LIB_WIN32_PROCESS_LAUNCH_TEST_INIT,1234,1,0,0,1},
        {LIB_WIN32_PROCESS_LAUNCH_TEST_UPDATE,1234,1,1,1,1},
        {LIB_WIN32_PROCESS_LAUNCH_TEST_SIZE,1234,0,0,0,0},
        {LIB_WIN32_PROCESS_LAUNCH_TEST_OK,ERROR_SUCCESS,1,0,1,1}
    };
    for(int i=0;i<(int)ARRAYSIZE(rows);++i){
        lib_win32_process_launch_test_mode=rows[i].failure;
        lib_win32_process_launch_test_probe=lib_win32_process_launch_test_init=lib_win32_process_launch_test_update=0;
        lib_win32_process_launch_test_release=lib_win32_process_launch_test_freed=0;
        BOOL empty=rows[i].error==ERROR_SUCCESS && !rows[i].update;
        DWORD result=lib_win32_process_launch_attributes_init(&state,empty?0:123,
            empty?NULL:&lib_win32_process_launch_test_storage,empty?0:sizeof(lib_win32_process_launch_test_storage));
        LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(result==rows[i].error);
        if(rows[i].freed)LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(lib_win32_process_launch_attributes_init(&state,0,NULL,0)==ERROR_INVALID_STATE);
        LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(lib_win32_process_launch_test_probe==1);
        LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(lib_win32_process_launch_test_init==rows[i].init);
        LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(lib_win32_process_launch_test_update==rows[i].update);
        for(int pass=0;pass<2;++pass){
            lib_win32_process_launch_attributes_destroy(&state);
            LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(lib_win32_process_launch_test_release==rows[i].release);
            LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(lib_win32_process_launch_test_freed==rows[i].freed);
            LIB_WIN32_PROCESS_LAUNCH_TEST_CHECK(!state.list && !state.initialized);
        }
    }
    lib_win32_process_launch_attributes_destroy(NULL);
    printf("PASS process attribute lifecycle checks=%d\n",checks);return 0;
}
