/* Cost isolation only: native thread validity and attachment are controlled
 * here. The separate private-desktop lifetime fixture checks real USER state. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "wow_input_group_lifetime.h"
static ULONG attaches, detaches, allocations, live;
static SIZE_T bytes;
static void *WINAPI alloc(HANDLE heap, DWORD flags, SIZE_T size)
{
    void *p = HeapAlloc(heap, flags, size);
    ++allocations;
    if (p) { ++live; bytes += size; }
    return p;
}
static BOOL WINAPI release(HANDLE heap, DWORD flags, void *p)
{
    BOOL ok = HeapFree(heap, flags, p);
    if (ok) --live;
    return ok;
}
static DWORD WINAPI process_id(HANDLE h) { (void)h; return GetCurrentProcessId(); }
static DWORD WINAPI thread_id(HANDLE h) { return (DWORD)(ULONG_PTR)h; }
static DWORD WINAPI wait_thread(HANDLE h, DWORD ms) { (void)h; (void)ms; return WAIT_TIMEOUT; }
static BOOL WINAPI attach(DWORD a, DWORD b, BOOL value)
{
    if (!a || !b || a == b) ExitProcess(10);
    if (value) ++attaches; else ++detaches;
    return TRUE;
}
#define HeapAlloc alloc
#define HeapFree release
#define GetProcessIdOfThread process_id
#define GetThreadId thread_id
#define WaitForSingleObject wait_thread
#define AttachThreadInput attach
#ifndef WOW_INPUT_OWNER_SOURCE
#define WOW_INPUT_OWNER_SOURCE "compat/wow_input_group_lifetime.c"
#endif
#include WOW_INPUT_OWNER_SOURCE
#undef HeapAlloc
#undef HeapFree
#undef GetProcessIdOfThread
#undef GetThreadId
#undef WaitForSingleObject
#undef AttachThreadInput
__declspec(noreturn) void WINAPI wow_user_native_call_failed(const char *s, DWORD e)
{
    fprintf(stderr, "FAIL %s %lu\n", s, e); ExitProcess(11);
}
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL line=%d\n", __LINE__); return 1; } } while (0)
static int exercise(ULONG count)
{
    wow_input_desktop desktop = {0};
    wow_input_group_owner owner;
    wow_task_order_process process = {0};
    wow_task_order_thread *threads = calloc(count, sizeof(*threads));
    wow_input_group_plan *plan;
    LARGE_INTEGER frequency, start, end;
    ULONG i, round, expected = count * (count - 1u) / 2u;
    CHECK(threads);
    attaches = detaches = allocations = live = 0; bytes = 0;
    desktop.PtiList.Flink = desktop.PtiList.Blink = &desktop.PtiList;
    wow_input_group_initialize(&owner, &desktop);
    for (i = 0; i < count; ++i) {
        wow_task_order_thread *t = &threads[i];
        t->ppi = &process; t->rpdesk = &desktop; t->TIF_flags = TIF_16BIT;
        t->native_thread = (HANDLE)(ULONG_PTR)(i + 1u); t->native_thread_id = i + 1u;
        t->PtiLink.Flink = &desktop.PtiList;
        t->PtiLink.Blink = desktop.PtiList.Blink;
        desktop.PtiList.Blink->Flink = &t->PtiLink; desktop.PtiList.Blink = &t->PtiLink;
    }
    plan = wow_input_group_prepare(&owner); CHECK(plan);
    wow_input_group_commit(&owner, plan, threads);
    wow_input_group_release_plan(plan); CHECK(attaches == expected && live == expected);
    QueryPerformanceFrequency(&frequency);
    for (round = 0; round < 15; ++round) {
        allocations = 0; bytes = 0;
        SetLastError(0x12345678);
        QueryPerformanceCounter(&start);
        plan = wow_input_group_prepare(&owner); CHECK(plan);
        wow_input_group_commit(&owner, plan, threads);
        wow_input_group_release_plan(plan);
        QueryPerformanceCounter(&end);
        CHECK(GetLastError() == 0x12345678);
        CHECK(attaches == expected && !detaches && live == expected);
        printf("SCALE n=%lu round=%lu pairs=%lu allocations=%lu bytes=%zu us=%.3f\n",
            count, round, expected, allocations, bytes,
            1e6 * (double)(end.QuadPart - start.QuadPart) / (double)frequency.QuadPart);
    }
    /* Invalid membership must fail before mutating native state. */
    if (count > 1) {
        threads[1].native_thread_id = threads[0].native_thread_id;
        CHECK(!wow_input_group_prepare(&owner) && GetLastError() == ERROR_INVALID_STATE);
        threads[1].native_thread_id = 2;
    }
    {
        wow_input_attachment invalid = {NULL, threads, (wow_task_order_thread *)(ULONG_PTR)1};
        desktop.attachments = &invalid;
        CHECK(!wow_input_group_prepare(&owner) && GetLastError() == ERROR_INVALID_STATE);
        desktop.attachments = NULL;
    }
    for (i = 0; i < count; ++i) wow_input_group_retire(&owner, &threads[i]);
    CHECK(!owner.links && !live && detaches == expected);
    free(threads);
    return 0;
}
int __cdecl main(void)
{
    return exercise(4) || exercise(16) || exercise(64) || exercise(128);
}
