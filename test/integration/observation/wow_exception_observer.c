/* Observe only the process tree we launch. Debug exceptions retain their
 * original disposition; this is diagnosis, never a capability pass. */
#include <windows.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

static void address_owner(FILE *log, DWORD pid, DWORD address)
{
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    MODULEENTRY32 entry = {sizeof(entry)};
    if (snapshot == INVALID_HANDLE_VALUE) return;
    if (Module32First(snapshot, &entry)) do {
        DWORD base;
        if ((uintptr_t)entry.modBaseAddr > UINT32_MAX) continue;
        base = (DWORD)(uintptr_t)entry.modBaseAddr;
        if (address >= base && address - base < entry.modBaseSize) {
            fprintf(log, " address=%08lx module=%s rva=%08lx\n", address,
                entry.szModule, address - base);
            break;
        }
    } while (Module32Next(snapshot, &entry));
    CloseHandle(snapshot);
}

static void exception_context(FILE *log, DEBUG_EVENT *event)
{
    HANDLE thread = OpenThread(THREAD_GET_CONTEXT, FALSE, event->dwThreadId);
    HANDLE process = OpenProcess(PROCESS_VM_READ, FALSE, event->dwProcessId);
#ifdef _WIN64
    WOW64_CONTEXT context = {0};
#else
    CONTEXT context = {0};
#endif
    DWORD words[48], frame[2], ebp;
    unsigned index;
#ifdef _WIN64
    context.ContextFlags = WOW64_CONTEXT_FULL;
#else
    context.ContextFlags = CONTEXT_FULL;
#endif
    /* A 64-bit observer can launch the native launcher/observer and inspect
     * its 32-bit NTVDM descendants. Context below deliberately describes x86. */
#ifdef _WIN64
    if (thread && process && Wow64GetThreadContext(thread, &context)) {
#else
    if (thread && process && GetThreadContext(thread, &context)) {
#endif
        fprintf(log, " eip=%08lx esp=%08lx ebp=%08lx eax=%08lx ebx=%08lx ecx=%08lx edx=%08lx esi=%08lx edi=%08lx\n",
            context.Eip, context.Esp, context.Ebp, context.Eax, context.Ebx,
            context.Ecx, context.Edx, context.Esi, context.Edi);
        address_owner(log, event->dwProcessId, context.Eip);
        if (ReadProcessMemory(process, (void *)(uintptr_t)(context.Esp - 64u), words, sizeof(words), NULL)) {
            fprintf(log, " stack-base=%08lx (ESP-64)\n", context.Esp - 64u);
            for (index = 0; index < 48; ++index) fprintf(log, " %08lx", words[index]);
            fputc('\n', log);
            for (index = 0; index < 48; ++index)
                address_owner(log, event->dwProcessId, words[index]);
        }
        ebp = context.Ebp;
        for (index = 0; index < 12 && ebp; ++index) {
            if (!ReadProcessMemory(process, (void *)(uintptr_t)ebp, frame, sizeof(frame), NULL)) break;
            address_owner(log, event->dwProcessId, frame[1]);
            if (frame[0] <= ebp || frame[0] - ebp > 0x100000u) break;
            ebp = frame[0];
        }
    }
    if (thread) CloseHandle(thread);
    if (process) CloseHandle(process);
}

int main(int argc, char **argv)
{
    char launcher[MAX_PATH], command[MAX_PATH * 3];
    STARTUPINFOA startup = {sizeof(startup)};
    PROCESS_INFORMATION parent;
    DEBUG_EVENT event;
    ULONGLONG deadline;
    FILE *log;
    unsigned processes = 0;
    const char *directory, *log_path;
    if (argc == 5 && !strcmp(argv[1], "--exe")) {
        /* Diagnose a sealed native fixture under its real image name. Some
         * fixtures copy themselves to run16.exe for child-launch assertions. */
        if (strcpy_s(launcher, sizeof(launcher), argv[2]) ||
            sprintf_s(command, sizeof(command), "\"%s\" %s", launcher, argv[3]) < 0) return 2;
        directory = NULL; log_path = argv[4];
    } else {
        if (argc != 4) return 2; /* runtime-root, guest name, log path */
        if (sprintf_s(launcher, sizeof(launcher), "%s\\run16.exe", argv[1]) < 0 ||
            sprintf_s(command, sizeof(command), "\"%s\" --id=%lu \"%s\"", launcher, GetCurrentProcessId(), argv[2]) < 0) return 2;
        directory = argv[1]; log_path = argv[3];
    }
    if (fopen_s(&log, log_path, "w") || !log) return 3;
    startup.dwFlags = STARTF_USESHOWWINDOW;
    startup.wShowWindow = SW_HIDE;
    if (!CreateProcessA(launcher, command, NULL, NULL, FALSE, DEBUG_PROCESS,
            NULL, directory, &startup, &parent)) {
        fprintf(log, "launch failed=%lu\n", GetLastError()); fclose(log); return 4;
    }
    CloseHandle(parent.hThread); CloseHandle(parent.hProcess);
    deadline = GetTickCount64() + 120000u;
    do {
        DWORD disposition = DBG_CONTINUE;
        if (!WaitForDebugEvent(&event, 100)) continue;
        if (event.dwDebugEventCode == CREATE_PROCESS_DEBUG_EVENT) {
            char image[MAX_PATH]; DWORD length = sizeof(image);
            ++processes;
            if (QueryFullProcessImageNameA(event.u.CreateProcessInfo.hProcess, 0, image, &length))
                fprintf(log, "create pid=%lu image=%s\n", event.dwProcessId, image);
            if (event.u.CreateProcessInfo.hFile) CloseHandle(event.u.CreateProcessInfo.hFile);
            CloseHandle(event.u.CreateProcessInfo.hThread);
            CloseHandle(event.u.CreateProcessInfo.hProcess);
        } else if (event.dwDebugEventCode == CREATE_THREAD_DEBUG_EVENT) {
            fprintf(log, "thread-create pid=%lu tid=%lu start=%p\n",
                event.dwProcessId, event.dwThreadId, event.u.CreateThread.lpStartAddress);
            CloseHandle(event.u.CreateThread.hThread);
        } else if (event.dwDebugEventCode == EXIT_THREAD_DEBUG_EVENT) {
            fprintf(log, "thread-exit pid=%lu tid=%lu code=%08lx\n",
                event.dwProcessId, event.dwThreadId, event.u.ExitThread.dwExitCode);
        } else if (event.dwDebugEventCode == LOAD_DLL_DEBUG_EVENT) {
            if (event.u.LoadDll.hFile) CloseHandle(event.u.LoadDll.hFile);
        } else if (event.dwDebugEventCode == EXIT_PROCESS_DEBUG_EVENT) {
            fprintf(log, "exit pid=%lu code=%08lx\n", event.dwProcessId, event.u.ExitProcess.dwExitCode);
            --processes;
        } else if (event.dwDebugEventCode == EXCEPTION_DEBUG_EVENT) {
            EXCEPTION_RECORD *record = &event.u.Exception.ExceptionRecord;
            if (record->ExceptionCode != EXCEPTION_BREAKPOINT && record->ExceptionCode != 0x40000005u &&
                    !(record->ExceptionCode == 0x4000001fu && event.u.Exception.dwFirstChance))
                disposition = DBG_EXCEPTION_NOT_HANDLED;
            if (record->ExceptionCode == EXCEPTION_ACCESS_VIOLATION ||
                    record->ExceptionCode == 0xc0000374u || !event.u.Exception.dwFirstChance) {
                fprintf(log, "exception pid=%lu first=%lu code=%08lx operation=%lu address=%08lx\n",
                    event.dwProcessId, event.u.Exception.dwFirstChance, record->ExceptionCode,
                    (DWORD)record->ExceptionInformation[0], (DWORD)record->ExceptionInformation[1]);
                exception_context(log, &event);
            }
        }
        fflush(log);
        ContinueDebugEvent(event.dwProcessId, event.dwThreadId, disposition);
    } while (processes && GetTickCount64() < deadline);
    fprintf(log, "observer end remaining=%u (diagnostic only)\n", processes);
    fclose(log);
    /* Default debugger-exit policy terminates any remaining launched debuggees. */
    return 0;
}
