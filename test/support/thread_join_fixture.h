#ifndef TEST_JOIN_BOUNDARY_H
#define TEST_JOIN_BOUNDARY_H
#include <windows.h>
#include <setjmp.h>
#include <stdio.h>

static jmp_buf fatal;
static unsigned freed, closed, signals, waits;
static BOOL signal_ok;
static DWORD join_result;
static void reset_join(void)
{ freed=closed=signals=waits=0;signal_ok=TRUE;join_result=WAIT_OBJECT_0; }
static BOOL signal_event(HANDLE h){(void)h;++signals;SetLastError(ERROR_INVALID_HANDLE);return signal_ok;}
static DWORD join_thread(HANDLE h,DWORD timeout){(void)h;(void)timeout;++waits;SetLastError(ERROR_INVALID_HANDLE);return join_result;}
static BOOL close_handle(HANDLE h){(void)h;++closed;return TRUE;}
static BOOL free_owner(HANDLE h,DWORD flags,void *p){(void)h;(void)flags;(void)p;++freed;return TRUE;}
#define SetEvent signal_event
#define WaitForSingleObject join_thread
#define CloseHandle close_handle
#define HeapFree free_owner
#define RaiseFailFastException(a,b,c) longjmp(fatal,1)
#define CHECK(x) do { if (!(x)) { printf("FAIL %d: %s\n",__LINE__,#x); return 1; } } while(0)
#endif
