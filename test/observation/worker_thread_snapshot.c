/* Collect bounded x86 stack and wait-chain observations for a test process. */
#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <tlhelp32.h>
#include <dbghelp.h>
#include <stdio.h>
#include <stdlib.h>
#include <wct.h>

static void
record_modules(FILE *log, DWORD process_id)
{
    HANDLE snapshot;
    MODULEENTRY32 entry;

    if (process_id == 0u) return;
    snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32,
                                        process_id);
    if (snapshot == INVALID_HANDLE_VALUE) return;
    entry.dwSize = sizeof(entry);
    if (Module32First(snapshot, &entry)) {
        do {
            fprintf(log, "module=%s base=%08lX size=%08lX\n", entry.szModule,
                    (unsigned long)(ULONG_PTR)entry.modBaseAddr,
                    (unsigned long)entry.modBaseSize);
        } while (Module32Next(snapshot, &entry));
    }
    CloseHandle(snapshot);
}

static void
record_thread_ips(FILE *log, DWORD process_id)
{
    HANDLE snapshot;
    HANDLE process;
    BOOL symbols;
    THREADENTRY32 entry;

    fprintf(log, "process=%lu\n", (unsigned long)process_id);
    process = process_id ? OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION,
                                       FALSE, process_id) : NULL;
    symbols = process && SymInitialize(process, NULL, TRUE);
    snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        if (symbols) SymCleanup(process);
        if (process) CloseHandle(process);
        return;
    }
    entry.dwSize = sizeof(entry);
    if (Thread32First(snapshot, &entry)) {
        do {
            HANDLE thread;
            CONTEXT context = { 0 };
            if (entry.th32OwnerProcessID != process_id) continue;
            thread = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT,
                                FALSE, entry.th32ThreadID);
            if (thread == NULL) continue;
            if (SuspendThread(thread) != (DWORD)-1) {
                context.ContextFlags = CONTEXT_CONTROL;
                if (GetThreadContext(thread, &context)) {
                    STACKFRAME64 frame = { 0 };
                    CONTEXT walk = context;
                    DWORD stack[8] = { 0 };
                    SIZE_T bytes = 0u;
                    fprintf(log, "thread=%lu eip=%08lX esp=%08lX\n",
                            (unsigned long)entry.th32ThreadID,
                            (unsigned long)context.Eip,
                            (unsigned long)context.Esp);
                    if (process && ReadProcessMemory(process,
                            (const void *)(ULONG_PTR)context.Esp, stack,
                            sizeof(stack), &bytes) && bytes == sizeof(stack)) {
                        DWORD index;
                        for (index = 0u; index < ARRAYSIZE(stack); ++index) {
                            fprintf(log, "thread=%lu stack%lu=%08lX\n",
                                    (unsigned long)entry.th32ThreadID,
                                    (unsigned long)index,
                                    (unsigned long)stack[index]);
                        }
                    }
                    if (symbols) {
                        DWORD frame_index;
                        frame.AddrPC.Offset = walk.Eip;
                        frame.AddrPC.Mode = AddrModeFlat;
                        frame.AddrStack.Offset = walk.Esp;
                        frame.AddrStack.Mode = AddrModeFlat;
                        frame.AddrFrame.Offset = walk.Ebp;
                        frame.AddrFrame.Mode = AddrModeFlat;
                        for (frame_index = 0u; frame_index < 16u && StackWalk64(
                                IMAGE_FILE_MACHINE_I386, process, thread,
                                &frame, &walk, NULL, SymFunctionTableAccess64,
                                SymGetModuleBase64, NULL); ++frame_index) {
                            fprintf(log, "thread=%lu frame%lu=%08llX\n",
                                    (unsigned long)entry.th32ThreadID,
                                    (unsigned long)frame_index,
                                    (unsigned long long)frame.AddrPC.Offset);
                            if (frame.AddrReturn.Offset == 0u) break;
                        }
                    }
                }
                (void)ResumeThread(thread);
            }
            CloseHandle(thread);
        } while (Thread32Next(snapshot, &entry));
    }
    CloseHandle(snapshot);
    if (symbols) SymCleanup(process);
    if (process) CloseHandle(process);
}

static void record_wait_chains(DWORD target)
{
    HWCT session = OpenThreadWaitChainSession(0, NULL);
    HANDLE snapshot;
    THREADENTRY32 entry = {0};
    if (!session) {
        printf("wait-chain-open-error=%lu\n", GetLastError());
        return;
    }
    snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    entry.dwSize = sizeof(entry);
    if (snapshot != INVALID_HANDLE_VALUE && Thread32First(snapshot, &entry)) {
        do {
            WAITCHAIN_NODE_INFO nodes[WCT_MAX_NODE_COUNT];
            DWORD count = WCT_MAX_NODE_COUNT, index;
            BOOL cycle = FALSE;
            if (entry.th32OwnerProcessID != target) continue;
            if (!GetThreadWaitChain(session, 0, WCT_OUT_OF_PROC_FLAG,
                    entry.th32ThreadID, &count, nodes, &cycle)) {
                printf("wait-chain thread=%lu error=%lu\n",
                    entry.th32ThreadID, GetLastError());
                continue;
            }
            printf("wait-chain thread=%lu nodes=%lu cycle=%u\n",
                entry.th32ThreadID, count, cycle);
            for (index = 0; index < count; ++index) {
                printf("wait-node index=%lu type=%u status=%u", index,
                    nodes[index].ObjectType, nodes[index].ObjectStatus);
                if (nodes[index].ObjectType == WctThreadType)
                    printf(" pid=%lu tid=%lu", nodes[index].ThreadObject.ProcessId,
                        nodes[index].ThreadObject.ThreadId);
                putchar('\n');
            }
        } while (Thread32Next(snapshot, &entry));
    }
    if (snapshot != INVALID_HANDLE_VALUE) CloseHandle(snapshot);
    CloseThreadWaitChainSession(session);
}

int main(int argc, char **argv)
{
    DWORD target;
    char *end;
    if (argc != 2) return 64;
    target = strtoul(argv[1], &end, 10);
    if (!target || *end || target == GetCurrentProcessId()) return 64;
    record_modules(stdout, target);
    record_thread_ips(stdout, target);
    record_wait_chains(target);
    return 0;
}
