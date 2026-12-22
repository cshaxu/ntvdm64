/* Immutable SOL Options boundary probe.  The command ID is discovered from
 * SOL's own menu; the test does not encode guest resources or synthesize a
 * replacement dialog. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <psapi.h>
#include <dbghelp.h>
#include <tlhelp32.h>

#include "profile/research-profile.h"
static const WCHAR *research_needle=L"Options";
static const char *research_guest="\\SOL.EXE";
static unsigned research_rounds=3;
static UINT options_command(HWND);
static DWORD owner_pid;
static HWND game_window;
static HWND option_dialog;

static void *wow32_base(DWORD pid)
{
    HANDLE process = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ,
                                 FALSE, pid);
    HMODULE modules[256];HMODULE worker_module=NULL;DWORD worker_rva=0;
    DWORD bytes = 0, index;
    if (!process || !EnumProcessModules(process, modules, sizeof(modules), &bytes)) {
        if (process) CloseHandle(process);
        return NULL;
    }
    for (index = 0; index < bytes / sizeof(modules[0]); ++index) {
        WCHAR name[MAX_PATH];
        if (GetModuleBaseNameW(process, modules[index], name, ARRAYSIZE(name)) &&
            !_wcsicmp(name, L"WOW32.DLL")) {
            CloseHandle(process);
            return modules[index];
        }
    }
    CloseHandle(process);
    return NULL;
}

static void report_wow32_module(DWORD pid)
{
    HANDLE process = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ,
                                 FALSE, pid);
    HMODULE modules[256];HMODULE worker_module=NULL;DWORD worker_rva=0;
    DWORD bytes = 0, index;
    if (!process || !EnumProcessModules(process, modules, sizeof(modules), &bytes)) {
        if (process) CloseHandle(process);
        return;
    }
    for (index = 0; index < bytes / sizeof(modules[0]); ++index) {
        WCHAR name[MAX_PATH], path[MAX_PATH];
        if (GetModuleBaseNameW(process, modules[index], name, ARRAYSIZE(name)) &&
                !_wcsicmp(name, L"WOW32.DLL")) {
            if (GetModuleFileNameExW(process, modules[index], path, ARRAYSIZE(path)))
                printf("SOL options: wow32-module=%ls\n", path);
            break;
        }
    }
    CloseHandle(process);
}

#define WOW_PROBE_PREFIX "SOL options: "
#include "wow_probe_thread_snapshot.h"

static void report_data_region(DWORD pid, const char *label, const void *address)
{
    HANDLE process = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ,
                                 FALSE, pid);
    MEMORY_BASIC_INFORMATION memory;
    if (!process || !VirtualQueryEx(process, address, &memory, sizeof(memory))) {
        printf("SOL options: %s-region=unmapped address=%p\n", label, address);
        if (process) CloseHandle(process);
        return;
    }
    printf("SOL options: %s-region base=%p size=%llu state=%lx protect=%lx type=%lx address=%p\n",
        label, memory.BaseAddress, (unsigned long long)memory.RegionSize,
        memory.State, memory.Protect, memory.Type, address);
    CloseHandle(process);
}

static void report_stack_words(DWORD pid, DWORD stack)
{
    HANDLE process = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ,
                                 FALSE, pid);
    DWORD words[16] = {0};
    SIZE_T read = 0;
    unsigned index;
    if (!process || !ReadProcessMemory(process, (const void *)(ULONG_PTR)stack,
            words, sizeof(words), &read)) {
        printf("SOL options: stack-words unavailable esp=%08lx\n", stack);
        if (process) CloseHandle(process);
        return;
    }
    printf("SOL options: stack-words esp=%08lx", stack);
    for (index = 0; index < read / sizeof(words[0]); ++index)
        printf(" %08lx", words[index]);
    puts("");
    for (index = 0; index < read / sizeof(words[0]); ++index)
        if (words[index] >= 0x10000)
            report_fault_module(pid, (const void *)(ULONG_PTR)words[index]);
    CloseHandle(process);
}

/* One diagnostic snapshot after a failed assertion, never part of successful
 * interaction timing. Only this probe's selected worker is sampled. */


/* Capture access violations and ownership assertions before worker termination.
 * This is diagnostic-only and leaves all application input on its normal menu
 * route. */
static BOOL capture_fault(HWND window, UINT command, DWORD pid)
{
    DEBUG_EVENT event;
    ULONGLONG deadline = GetTickCount64() + 10000;
    BOOL attached = FALSE;
    unsigned char *base = wow32_base(pid);
    report_wow32_module(pid);
    DebugSetProcessKillOnExit(FALSE);
    if (!DebugActiveProcess(pid)) {
        printf("SOL options: debug attach failed error=%lu\n", GetLastError());
        return FALSE;
    }
    attached = TRUE;
    if (!PostMessageW(window, WM_COMMAND, command, 0)) {
        printf("SOL options: command post failed error=%lu\n", GetLastError());
        DebugActiveProcessStop(pid);
        return FALSE;
    }
    while (GetTickCount64() < deadline) {
        DWORD remaining = (DWORD)(deadline - GetTickCount64());
        DWORD disposition = DBG_CONTINUE;
        if (!WaitForDebugEvent(&event, remaining)) break;
        if (event.dwDebugEventCode == EXCEPTION_DEBUG_EVENT) {
            DWORD code = event.u.Exception.ExceptionRecord.ExceptionCode;
            if (code == EXCEPTION_ACCESS_VIOLATION || code == 0xc0000420u) {
                CONTEXT context = { .ContextFlags = CONTEXT_INTEGER | CONTEXT_CONTROL };
                HANDLE fault_thread = OpenThread(THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION,
                    FALSE, event.dwThreadId);
                BOOL have_context = FALSE;
                printf("SOL options: exception-code=%08lx first-chance=%lu\n",
                    code, event.u.Exception.dwFirstChance);
                printf("SOL options: exception-address=%p wow32-base=%p rva=%08lx\n",
                    event.u.Exception.ExceptionRecord.ExceptionAddress, base,
                    base ? (DWORD)((unsigned char *)event.u.Exception.ExceptionRecord.ExceptionAddress - base) : 0);
                if (code == EXCEPTION_ACCESS_VIOLATION)
                    printf("SOL options: access-kind=%llu address=%p parameters=%lu\n",
                    (unsigned long long)event.u.Exception.ExceptionRecord.ExceptionInformation[0],
                    (void *)(ULONG_PTR)event.u.Exception.ExceptionRecord.ExceptionInformation[1],
                        event.u.Exception.ExceptionRecord.NumberParameters);
                else if (event.u.Exception.ExceptionRecord.NumberParameters)
                    printf("SOL options: assertion-error=%llu\n",
                        (unsigned long long)event.u.Exception.ExceptionRecord.ExceptionInformation[0]);
                if (fault_thread && GetThreadContext(fault_thread, &context)) {
                    have_context = TRUE;
                    printf("SOL options: regs eax=%08lx ebx=%08lx ecx=%08lx edx=%08lx esi=%08lx edi=%08lx ebp=%08lx esp=%08lx\n",
                        context.Eax, context.Ebx, context.Ecx, context.Edx,
                        context.Esi, context.Edi, context.Ebp, context.Esp);
                }
                if (have_context)
                    report_data_region(pid, "esi", (const void *)(ULONG_PTR)context.Esi);
                if (code == EXCEPTION_ACCESS_VIOLATION)
                    report_data_region(pid, "access", (const void *)(ULONG_PTR)
                        event.u.Exception.ExceptionRecord.ExceptionInformation[1]);
                if (have_context) report_stack_words(pid, context.Esp);
                if (fault_thread) CloseHandle(fault_thread);
                report_fault_module(pid, event.u.Exception.ExceptionRecord.ExceptionAddress);
                report_fault_stack(pid, event.dwThreadId);
                ContinueDebugEvent(event.dwProcessId, event.dwThreadId,
                    DBG_EXCEPTION_NOT_HANDLED);
                DebugActiveProcessStop(pid);
                return TRUE;
            }
            if (code != EXCEPTION_BREAKPOINT || !event.u.Exception.dwFirstChance)
                disposition = DBG_EXCEPTION_NOT_HANDLED;
        }
        ContinueDebugEvent(event.dwProcessId, event.dwThreadId, disposition);
    }
    if (attached) DebugActiveProcessStop(pid);
    return FALSE;
}

static BOOL CALLBACK find_game(HWND window, LPARAM unused)
{
    WCHAR name[64];
    DWORD pid = 0;
    (void)unused;
    GetWindowThreadProcessId(window, &pid);
    if ((!owner_pid || pid == owner_pid) && IsWindowVisible(window) &&
        GetClassNameW(window, name, ARRAYSIZE(name)) &&
        GetMenu(window) && options_command(window)) {
        owner_pid = pid;
        game_window = window;
    }
    return TRUE;
}

static BOOL CALLBACK research_windows(HWND window,LPARAM unused) {
    DWORD pid=0; WCHAR cls[128]=L"",title[256]=L"";
    DWORD tid=GetWindowThreadProcessId(window,&pid);(void)unused;
    if(pid==owner_pid){GetClassNameW(window,cls,128);GetWindowTextW(window,title,256);
        printf("RESEARCH_WINDOW hwnd=%p owner=%p tid=%lu visible=%u class=%ls title=%ls style=%08lx\n",window,GetWindow(window,GW_OWNER),tid,IsWindowVisible(window),cls,title,GetWindowLongW(window,GWL_STYLE));}
    return TRUE;
}
static BOOL CALLBACK find_options(HWND window, LPARAM unused)
{
    WCHAR name[64], title[128];
    DWORD pid = 0;
    (void)unused;
    GetWindowThreadProcessId(window, &pid);
    if (pid != owner_pid || !IsWindowVisible(window) ||
        !GetClassNameW(window, name, ARRAYSIZE(name)) ||
        wcscmp(name, L"#32770")) {
        return TRUE;
    }
    if (GetWindowThreadProcessId(window,NULL)==GetWindowThreadProcessId(game_window,NULL)) option_dialog = window;
    return TRUE;
}

static UINT options_command(HWND window)
{
    HMENU top = GetMenu(window);
    int outer;
    if (!top) return 0;
    for (outer = 0; outer < GetMenuItemCount(top); ++outer) {
        WCHAR caption[128] = L"", plain[128] = L"";
        unsigned source, target = 0;
        HMENU popup = GetSubMenu(top, (int)outer);
        GetMenuStringW(top, outer, caption, ARRAYSIZE(caption), MF_BYPOSITION);
        for (source = 0; caption[source] && target + 1 < ARRAYSIZE(plain); ++source)
            if (caption[source] != L'&') plain[target++] = caption[source];
        if (_wcsicmp(plain, L"Game")) continue;
        int item;
        if (!popup) continue;
        for (item = 0; item < GetMenuItemCount(popup); ++item) {
            WCHAR text[128] = L"";
            MENUITEMINFOW info = { sizeof(info), MIIM_STRING | MIIM_ID };
            info.dwTypeData = text;
            info.cch = ARRAYSIZE(text) - 1;
            if (!GetMenuItemInfoW(popup, item, TRUE, &info)) continue;
            if (wcsstr(text, research_needle) != NULL) return info.wID;
        }
    }
    return 0;
}

static BOOL worker_cpu_time(HANDLE process, ULONGLONG *milliseconds)
{
    FILETIME created, exited, kernel, user;
    ULARGE_INTEGER k, u;
    if (!GetProcessTimes(process, &created, &exited, &kernel, &user)) return FALSE;
    k.LowPart = kernel.dwLowDateTime; k.HighPart = kernel.dwHighDateTime;
    u.LowPart = user.dwLowDateTime; u.HighPart = user.dwHighDateTime;
    *milliseconds = (k.QuadPart + u.QuadPart) / 10000u;
    return TRUE;
}

static BOOL game_thread_cpu_time(DWORD thread_id, ULONGLONG *milliseconds)
{
    HANDLE thread = OpenThread(THREAD_QUERY_LIMITED_INFORMATION, FALSE, thread_id);
    FILETIME created, exited, kernel, user;
    ULARGE_INTEGER k, u;
    BOOL ok;
    if (!thread) return FALSE;
    ok = GetThreadTimes(thread, &created, &exited, &kernel, &user);
    CloseHandle(thread);
    if (!ok) return FALSE;
    k.LowPart = kernel.dwLowDateTime; k.HighPart = kernel.dwHighDateTime;
    u.LowPart = user.dwLowDateTime; u.HighPart = user.dwHighDateTime;
    *milliseconds = (k.QuadPart + u.QuadPart) / 10000;
    return TRUE;
}

/* Diagnostic only: sample the owned game thread, then immediately resume it.
 * Module identities are emitted once so addresses can be resolved offline. */
static void sample_worker_modules(DWORD pid)
{
    HANDLE process = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid);
    HMODULE modules[256];HMODULE worker_module=NULL;DWORD worker_rva=0; DWORD bytes = 0, i;
    if (!process) return;
    if (EnumProcessModules(process, modules, sizeof(modules), &bytes)) {
        for (i = 0; i < bytes / sizeof(modules[0]) && i < ARRAYSIZE(modules); ++i) {
            MODULEINFO info; WCHAR name[MAX_PATH] = L"", path[MAX_PATH] = L"";
            if (GetModuleInformation(process, modules[i], &info, sizeof(info)) &&
                    GetModuleBaseNameW(process, modules[i], name, ARRAYSIZE(name))) {
                printf("SOL sample: module=%ls base=%p size=%lu\n", name,
                    info.lpBaseOfDll, info.SizeOfImage);
                if (GetModuleFileNameExW(process, modules[i], path, ARRAYSIZE(path)))
                    printf("SOL module-path: module=%ls path=%ls\n", name, path);
            }
        }
    }
    CloseHandle(process);
}

static void sample_worker_pc(DWORD thread_id, DWORD pid, const char *phase)
{
    HANDLE thread = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT, FALSE, thread_id);
    HANDLE process;
    CONTEXT context = { .ContextFlags = CONTEXT_CONTROL };
    DWORD stack[32];
    SIZE_T stack_bytes = 0;
    unsigned i;
    BOOL captured = FALSE;
    DWORD resumed = 0;
    if (!thread) return;
    process = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid);
    if (SuspendThread(thread) != (DWORD)-1) {
        __try {
            captured = GetThreadContext(thread, &context);
            if (captured && process)
                (void)ReadProcessMemory(process, (const void *)(ULONG_PTR)context.Esp,
                    stack, sizeof(stack), &stack_bytes);
        }
        __finally { resumed = ResumeThread(thread); }
    }
    CloseHandle(thread);
    if (process) CloseHandle(process);
    if (resumed == (DWORD)-1) {
        puts("SOL sample: failed to resume owned game thread");
        ExitProcess(14);
    }
    if (captured) {
        printf("SOL sample: phase=%s pc=%08lx esp=%08lx ebp=%08lx stack=",
            phase, context.Eip, context.Esp, context.Ebp);
        for (i = 0; i < stack_bytes / sizeof(stack[0]); ++i)
            printf("%s%08lx", i ? "," : "", stack[i]);
        puts("");
    }
}


static void research_reuse(DWORD pid,DWORD tid,const char *phase) {
 char text[32];DWORD rva,bytes,i;HANDLE process,thread;HMODULE modules[256];HMODULE worker_module=NULL;DWORD worker_rva=0;
 if(!GetEnvironmentVariableA("RESEARCH_REUSE_RVA",text,sizeof(text)))return;
 rva=strtoul(text,NULL,16);process=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ,FALSE,pid);
 if(!process)return;
 if(GetEnvironmentVariableA("RESEARCH_WORKER_LOCAL_RVA",text,sizeof(text)))worker_rva=strtoul(text,NULL,16);
 if(worker_rva && EnumProcessModules(process,modules,sizeof(modules),&bytes))for(i=0;i<bytes/sizeof(modules[0]);i++) {
  char worker_name[64];
  if(GetModuleBaseNameA(process,modules[i],worker_name,sizeof(worker_name))&&!_stricmp(worker_name,"ntvdm.exe")){worker_module=modules[i];break;}
 }
 if(EnumProcessModules(process,modules,sizeof(modules),&bytes))for(i=0;i<bytes/sizeof(modules[0]);i++) {
  char name[64];
  if(GetModuleBaseNameA(process,modules[i],name,sizeof(name))&&!_stricmp(name,"WOW32.DLL")) {
   ULONGLONG values[7]={0},checked[4]={0},menus[3]={0},locals[5]={0},partial[8]={0},relations[4]={0},edges[8]={0},metadata_visits=0,dc_queries[4]={0},quiet[5]={0},store_counts[2]={0},source_counts[2]={0},watch_counts[8]={0},page_counts[8]={0},pcheck_count=0,publication_counts[12]={0},scope_counts[3]={0},key_counts[3]={0},all_counts[3]={0},keyview_counts[4]={0};BOOL ok=FALSE,checked_ok=FALSE,menu_ok=FALSE,local_ok=FALSE,partial_ok=FALSE,relations_ok=FALSE,edge_ok=FALSE,worker_ok=FALSE,dc_ok=FALSE,quiet_ok=FALSE,store_ok=FALSE,source_ok=FALSE,watch_ok=FALSE,page_ok=FALSE,pcheck_ok=FALSE,publication_ok=FALSE,scope_ok=FALSE,key_ok=FALSE,all_ok=FALSE,keyview_ok=FALSE;DWORD resume=0,checked_rva=0,menu_rva=0,local_rva=0,partial_rva=0,relations_rva=0,edge_rva=0,dc_rva=0,quiet_rva=0,store_rva=0,source_rva=0,watch_rva=0,page_rva=0,pcheck_rva=0,publication_rva=0,scope_rva=0,key_rva=0,all_rva=0,keyview_rva=0;
   if(GetEnvironmentVariableA("RESEARCH_KEYVIEW_RVA",text,sizeof(text)))keyview_rva=strtoul(text,NULL,16);
   if(GetEnvironmentVariableA("RESEARCH_SCOPEALL_RVA",text,sizeof(text)))all_rva=strtoul(text,NULL,16);
   if(GetEnvironmentVariableA("RESEARCH_EDGEKEYS_RVA",text,sizeof(text)))key_rva=strtoul(text,NULL,16);
   if(GetEnvironmentVariableA("RESEARCH_SCOPEGRAPH_RVA",text,sizeof(text)))scope_rva=strtoul(text,NULL,16);
   if(GetEnvironmentVariableA("RESEARCH_PUBLICATION_RVA",text,sizeof(text)))publication_rva=strtoul(text,NULL,16);
   if(GetEnvironmentVariableA("RESEARCH_PCHECK_RVA",text,sizeof(text)))pcheck_rva=strtoul(text,NULL,16);
   if(GetEnvironmentVariableA("RESEARCH_PAGE_RVA",text,sizeof(text)))page_rva=strtoul(text,NULL,16);
   if(GetEnvironmentVariableA("RESEARCH_WATCH_RVA",text,sizeof(text)))watch_rva=strtoul(text,NULL,16);
   if(GetEnvironmentVariableA("RESEARCH_SOURCE_RVA",text,sizeof(text)))source_rva=strtoul(text,NULL,16);
   if(GetEnvironmentVariableA("RESEARCH_STORE_RVA",text,sizeof(text)))store_rva=strtoul(text,NULL,16);
   if(GetEnvironmentVariableA("RESEARCH_QUIET_RVA",text,sizeof(text)))quiet_rva=strtoul(text,NULL,16);
   if(GetEnvironmentVariableA("RESEARCH_DC_RVA",text,sizeof(text)))dc_rva=strtoul(text,NULL,16);
   if(GetEnvironmentVariableA("RESEARCH_EDGE_RVA",text,sizeof(text)))edge_rva=strtoul(text,NULL,16);
   if(GetEnvironmentVariableA("RESEARCH_PARTIAL_RVA",text,sizeof(text)))partial_rva=strtoul(text,NULL,16);
   if(GetEnvironmentVariableA("RESEARCH_RELATIONS_RVA",text,sizeof(text)))relations_rva=strtoul(text,NULL,16);
   if(GetEnvironmentVariableA("RESEARCH_LOCAL_RVA",text,sizeof(text)))local_rva=strtoul(text,NULL,16);
   if(GetEnvironmentVariableA("RESEARCH_VALIDATED_RVA",text,sizeof(text)))checked_rva=strtoul(text,NULL,16);
   if(GetEnvironmentVariableA("RESEARCH_MENU_RVA",text,sizeof(text)))menu_rva=strtoul(text,NULL,16);
   thread=OpenThread(THREAD_SUSPEND_RESUME,FALSE,tid);
   if(thread&&SuspendThread(thread)!=(DWORD)-1) {
    __try {
     ok=ReadProcessMemory(process,(BYTE*)modules[i]+rva,values,sizeof(values),NULL);
     if(checked_rva)checked_ok=ReadProcessMemory(process,(BYTE*)modules[i]+checked_rva,checked,sizeof(checked),NULL);
     if(menu_rva)menu_ok=ReadProcessMemory(process,(BYTE*)modules[i]+menu_rva,menus,sizeof(menus),NULL);
     if(keyview_rva)keyview_ok=ReadProcessMemory(process,(BYTE*)modules[i]+keyview_rva,keyview_counts,sizeof(keyview_counts),NULL);
     if(all_rva)all_ok=ReadProcessMemory(process,(BYTE*)modules[i]+all_rva,all_counts,sizeof(all_counts),NULL);
     if(key_rva)key_ok=ReadProcessMemory(process,(BYTE*)modules[i]+key_rva,key_counts,sizeof(key_counts),NULL);
     if(scope_rva)scope_ok=ReadProcessMemory(process,(BYTE*)modules[i]+scope_rva,scope_counts,sizeof(scope_counts),NULL);
     if(publication_rva)publication_ok=ReadProcessMemory(process,(BYTE*)modules[i]+publication_rva,publication_counts,sizeof(publication_counts),NULL);
     if(pcheck_rva)pcheck_ok=ReadProcessMemory(process,(BYTE*)modules[i]+pcheck_rva,&pcheck_count,sizeof(pcheck_count),NULL);
     if(page_rva)page_ok=ReadProcessMemory(process,(BYTE*)modules[i]+page_rva,page_counts,sizeof(page_counts),NULL);
     if(watch_rva)watch_ok=ReadProcessMemory(process,(BYTE*)modules[i]+watch_rva,watch_counts,sizeof(watch_counts),NULL);
     if(source_rva)source_ok=ReadProcessMemory(process,(BYTE*)modules[i]+source_rva,source_counts,sizeof(source_counts),NULL);
     if(store_rva)store_ok=ReadProcessMemory(process,(BYTE*)modules[i]+store_rva,store_counts,sizeof(store_counts),NULL);
     if(quiet_rva)quiet_ok=ReadProcessMemory(process,(BYTE*)modules[i]+quiet_rva,quiet,sizeof(quiet),NULL);
     if(dc_rva)dc_ok=ReadProcessMemory(process,(BYTE*)modules[i]+dc_rva,dc_queries,sizeof(dc_queries),NULL);
     if(worker_module)worker_ok=ReadProcessMemory(process,(BYTE*)worker_module+worker_rva,&metadata_visits,sizeof(metadata_visits),NULL);
     if(edge_rva)edge_ok=ReadProcessMemory(process,(BYTE*)modules[i]+edge_rva,edges,sizeof(edges),NULL);
     if(partial_rva)partial_ok=ReadProcessMemory(process,(BYTE*)modules[i]+partial_rva,partial,sizeof(partial),NULL);
     if(relations_rva)relations_ok=ReadProcessMemory(process,(BYTE*)modules[i]+relations_rva,relations,sizeof(relations),NULL);
     if(local_rva)local_ok=ReadProcessMemory(process,(BYTE*)modules[i]+local_rva,locals,sizeof(locals),NULL);
    }
    __finally {resume=ResumeThread(thread);}
   }
   if(thread)CloseHandle(thread);if(resume==(DWORD)-1)ExitProcess(93);
   if(ok)printf("REUSE phase=%s acquisitions=%llu identical=%llu rows=%llu reused_rows=%llu lookups=%llu hits=%llu graph_walks=%llu\n",phase,values[0],values[1],values[2],values[3],values[4],values[5],values[6]);
   if(checked_ok)printf("VALIDATED phase=%s attempts=%llu reused=%llu rows_checked=%llu stored=%llu\n",phase,checked[0],checked[1],checked[2],checked[3]);
   if(menu_ok)printf("MENU_REUSE phase=%s requests=%llu skipped=%llu captured=%llu\n",phase,menus[0],menus[1],menus[2]);
   if(keyview_ok)printf("KEYED_VIEW phase=%s fresh_tries=%llu store_copies=%llu fresh_stores=%llu key_mismatches=%llu\n",phase,keyview_counts[0],keyview_counts[1],keyview_counts[2],keyview_counts[3]);
   if(all_ok)printf("SCOPE_ALL phase=%s attempts=%llu missing_roots=%llu reused=%llu\n",phase,all_counts[0],all_counts[1],all_counts[2]);
   if(key_ok)printf("EDGE_KEYS phase=%s try_queries=%llu stored_queries=%llu mismatches=%llu\n",phase,key_counts[0],key_counts[1],key_counts[2]);
   if(scope_ok)printf("SCOPE_GRAPH phase=%s preserved_enter=%llu preserved_leave=%llu nested_reuse=%llu\n",phase,scope_counts[0],scope_counts[1],scope_counts[2]);
   if(publication_ok)printf("PUBLICATION phase=%s calls=%llu rows=%llu unchanged=%llu wnd_changed=%llu words_changed=%llu class_changed=%llu projected=%llu projected_changed=%llu owned=%llu owned_changed=%llu bytes=%llu scratch=%llu\n",phase,publication_counts[0],publication_counts[1],publication_counts[2],publication_counts[3],publication_counts[4],publication_counts[5],publication_counts[6],publication_counts[7],publication_counts[8],publication_counts[9],publication_counts[10],publication_counts[11]);
   if(pcheck_ok)printf("PUBLISH_CHECK phase=%s removed_lock_checks=%llu\n",phase,pcheck_count);
   if(page_ok)printf("PAGE_PROBE phase=%s clean_rows=%llu dirty_rows=%llu unknown_rows=%llu spans=%llu dirty_spans=%llu unknown_spans=%llu dirty_pages=%llu scratch_bytes=%llu\n",phase,page_counts[0],page_counts[1],page_counts[2],page_counts[3],page_counts[4],page_counts[5],page_counts[6],page_counts[7]);
   if(watch_ok)printf("WATCH_PROBE phase=%s attempts=%llu clean=%llu dirty=%llu errors=%llu resets=%llu ticks=%llu clean_rows=%llu frequency=%llu\n",phase,watch_counts[0],watch_counts[1],watch_counts[2],watch_counts[3],watch_counts[4],watch_counts[5],watch_counts[6],watch_counts[7]);
   if(source_ok)printf("SOURCE_PIN phase=%s reused=%llu ordinary=%llu\n",phase,source_counts[0],source_counts[1]);
   if(store_ok)printf("STORE_WALK phase=%s copied=%llu reread=%llu\n",phase,store_counts[0],store_counts[1]);
   if(quiet_ok)printf("QUIET_PEEK phase=%s attempts=%llu skipped=%llu callbacks=%llu other=%llu completions=%llu\n",phase,quiet[0],quiet[1],quiet[2],quiet[3],quiet[4]);
   if(dc_ok)printf("DC_QUERY phase=%s considered=%llu skipped=%llu callbacks=%llu other=%llu\n",phase,dc_queries[0],dc_queries[1],dc_queries[2],dc_queries[3]);
   if(worker_ok)printf("LOCAL_METADATA phase=%s visits=%llu\n",phase,metadata_visits);
   if(edge_ok)printf("READ_EDGES phase=%s next=%llu parent=%llu child=%llu owner=%llu desktop_next=%llu desktop_parent=%llu desktop_child=%llu desktop_owner=%llu\n",phase,edges[0],edges[1],edges[2],edges[3],edges[4],edges[5],edges[6],edges[7]);
   if(relations_ok)printf("RELATIONS phase=%s attempts=%llu commits=%llu rows=%llu failures=%llu\n",phase,relations[0],relations[1],relations[2],relations[3]);
   if(partial_ok)printf("PARTIAL phase=%s commits=%llu written=%llu link_rejects=%llu class_rejects=%llu identity_rejects=%llu differences=%llu attempts=%llu failures=%llu\n",phase,partial[0],partial[1],partial[2],partial[3],partial[4],partial[5],partial[6],partial[7]);
   if(local_ok)printf("LOCAL_CHECK phase=%s attempts=%llu accepted=%llu rows=%llu captures=%llu fallbacks=%llu\n",phase,locals[0],locals[1],locals[2],locals[3],locals[4]);
   break;
  }
 }
 CloseHandle(process);
}
static void research_snapshot(DWORD pid,DWORD tid,const char *phase) {
 research_reuse(pid,tid,phase);
 char text[32];DWORD rva=0;HANDLE process,thread;HMODULE modules[256];HMODULE worker_module=NULL;DWORD worker_rva=0;DWORD bytes,i;
 if(!GetEnvironmentVariableA("RESEARCH_PROFILE_RVA",text,sizeof(text)))return;
 rva=strtoul(text,NULL,16);
 process=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ,FALSE,pid);
 if(!process) {puts("PROFILE_ERROR process");return;}
 if(EnumProcessModules(process,modules,sizeof(modules),&bytes))for(i=0;i<bytes/sizeof(modules[0]);i++) {
  char name[64];
  if(GetModuleBaseNameA(process,modules[i],name,sizeof(name)) && !_stricmp(name,"WOW32.DLL")) {
   typedef struct rc {DWORD address,pad;ULONGLONG calls,ticks;} rc;
   rc callers[RP_THREADS][128];BOOL have_callers=FALSE;DWORD callers_rva=0;
   rp_data data;SIZE_T got=0;BOOL ok=FALSE;DWORD resume=(DWORD)-1;
   if(strcmp(phase,"visual") && GetEnvironmentVariableA("RESEARCH_CALLERS_RVA",text,sizeof(text)))callers_rva=strtoul(text,NULL,16);
   thread=OpenThread(THREAD_SUSPEND_RESUME,FALSE,tid);
   if(thread && SuspendThread(thread)!=(DWORD)-1) {
    __try {ok=ReadProcessMemory(process,(BYTE*)modules[i]+rva,&data,sizeof(data),&got);
      if(callers_rva)have_callers=ReadProcessMemory(process,(BYTE*)modules[i]+callers_rva,callers,sizeof(callers),NULL);}
    __finally {resume=ResumeThread(thread);}
   }
   if(thread)CloseHandle(thread);
   if(resume==(DWORD)-1){puts("PROFILE_ERROR resume");ExitProcess(91);}
   if(!ok || got!=sizeof(data) || data.magic!=0x52503132){puts("PROFILE_ERROR read");break;}
   for(unsigned t=0;t<RP_THREADS;t++)if(data.threads[t].tid==tid) {
    if(have_callers)for(unsigned c=0;c<128;c++)if(callers[t][c].address){
     if((callers[t][c].address&0xf0000000u)==0xf0000000u)printf("MESSAGE phase=%s msg=%04lx param=%03lx count=%llu\n",phase,(callers[t][c].address>>12)&0xfffu,callers[t][c].address&0xfffu,callers[t][c].calls);
     else printf("CALLER phase=%s rva=%08lx calls=%llu ticks=%llu hz=%llu\n",phase,callers[t][c].address-(DWORD)(ULONG_PTR)modules[i],callers[t][c].calls,callers[t][c].ticks,data.frequency);
    }
    for(unsigned k=0;k<RP_KINDS;k++) {
     rp_row *r=&data.threads[t].rows[k];
     printf("PROFILE phase=%s tid=%lu kind=%u calls=%llu ticks=%llu exclusive=%llu items=%llu hz=%llu\n",phase,tid,k,r->calls,r->ticks,r->exclusive,r->items,data.frequency);
    }
   }
   break;
  }
 }
 CloseHandle(process);
}

#include "visual-observer.h"

/* Measurement only. Visibility/responsiveness are not full-paint completion. */
static ULONGLONG timeline_overhead_ticks;
static unsigned timeline_events;
static void timeline_event(const char *phase,HWND window,DWORD pid)
{
    DWORD saved=GetLastError(),tid=window?GetWindowThreadProcessId(window,NULL):0;
    LARGE_INTEGER begin,end,hz;ULONGLONG cpu=0,thread_cpu=0;
    HANDLE process=NULL;BOOL cpu_ok=FALSE,thread_ok=FALSE;
    QueryPerformanceCounter(&begin);QueryPerformanceFrequency(&hz);
    if(pid)process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    if(process){cpu_ok=worker_cpu_time(process,&cpu);CloseHandle(process);}
    if(tid)thread_ok=game_thread_cpu_time(tid,&thread_cpu);
    printf("TIMELINE phase=%s qpc=%llu hz=%llu tick_ms=%llu pid=%lu tid=%lu hwnd=%p visible=%u cpu_valid=%u cpu_total_ms=%llu thread_valid=%u thread_total_ms=%llu\n",
        phase,(unsigned long long)begin.QuadPart,(unsigned long long)hz.QuadPart,
        (unsigned long long)GetTickCount64(),pid,tid,window,window?IsWindowVisible(window):0,
        cpu_ok,(unsigned long long)cpu,thread_ok,(unsigned long long)thread_cpu);
    QueryPerformanceCounter(&end);timeline_overhead_ticks+=end.QuadPart-begin.QuadPart;++timeline_events;
    SetLastError(saved);
}

static int probe_active_sol(DWORD pid, HDESK desktop)
{
    HANDLE process;
    DWORD_PTR reply = 0;
    UINT command;
    LARGE_INTEGER close_post_begin, close_post_end, close_loop_end;
    ULONGLONG deadline, started, shown, cpu_before = 0, cpu_shown = 0, cpu_done = 0;
    BOOL cpu_before_ok, cpu_shown_ok;
    ULONGLONG thread_before = 0, thread_shown = 0, thread_done = 0;
    BOOL thread_before_ok, thread_shown_ok;
    BOOL pc_sampling = GetEnvironmentVariableA("MVDM_SOL_SAMPLE_PC", NULL, 0) != 0;
    BOOL clock_sampling = GetEnvironmentVariableA("MVDM_SOL_PROFILE_CLOCK", NULL, 0) != 0;
    DWORD game_thread;
    DWORD wait_ms = 10000;
    char wait_text[16];
    DWORD wait_chars = GetEnvironmentVariableA("MVDM_WOW_SOL_DIALOG_WAIT_MS", wait_text, sizeof(wait_text));
    if (wait_chars && wait_chars < sizeof(wait_text)) {
        unsigned long selected = strtoul(wait_text, NULL, 10);
        if (selected >= 10000 && selected <= 120000) wait_ms = selected;
    }
    owner_pid = pid;
    process = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION,
                          FALSE, owner_pid);
    if (!process || !desktop) return 3;
    deadline = GetTickCount64() + wait_ms;
    do {
        EnumDesktopWindows(desktop, find_game, 0);
        if (game_window) break;
        Sleep(25);
    } while (GetTickCount64() < deadline &&
             WaitForSingleObject(process, 0) == WAIT_TIMEOUT);
    if (!game_window ||
        !SendMessageTimeoutW(game_window, WM_NULL, 0, 0, SMTO_ABORTIFHUNG,
                             wait_ms == 10000 ? 2000 : wait_ms, &reply)) {
        printf("SOL options: no responsive game window\n");
        return 4;
    }
    game_thread = GetWindowThreadProcessId(game_window, NULL);
    if(GetEnvironmentVariableA("RESEARCH_VISIBLE",NULL,0)) {
        SetWindowPos(game_window,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
        Sleep(300);
    }
    printf("SOL options: game-thread=%lu\n", game_thread);
    timeline_event("main_responsive",game_window,owner_pid);
    research_snapshot(owner_pid,game_thread,"main_responsive");
    if (pc_sampling) sample_worker_modules(owner_pid);
    command = options_command(game_window);
    if (!command) {
        printf("SOL options: no Options command in guest menu\n");
        return 5;
    }
    printf("SOL options: command=%u\n", command);
    research_snapshot(owner_pid,game_thread,"before");
    cpu_before_ok = worker_cpu_time(process, &cpu_before);
    thread_before_ok = game_thread_cpu_time(game_thread, &thread_before);
    started = GetTickCount64();
    timeline_event("dialog_command",game_window,owner_pid);
    if (clock_sampling) printf("SOL profile: open-start=%llu\n", (unsigned long long)started);
    /* The attribution mode must stop at the first host exception.  A repaired
     * candidate instead needs the ordinary modal completion witness; attaching
     * a debugger while the host delivers the owner-disable callback changes
     * that delivery context and is not that witness. */
    if (GetEnvironmentVariableA("MVDM_WOW_SOL_OPTIONS_NO_DEBUG", NULL, 0)) {
        if (!PostMessageW(game_window, WM_COMMAND, command, 0)) {
            printf("SOL options: command post failed error=%lu\n", GetLastError());
            return 6;
        }
    } else if (capture_fault(game_window, command, owner_pid)) return 11;
    deadline = GetTickCount64() + wait_ms;
    do {
        option_dialog = NULL;
        EnumDesktopWindows(desktop, find_options, 0);
        if (option_dialog) break;
        if (WaitForSingleObject(process, 0) != WAIT_TIMEOUT) {
            DWORD worker_exit = STILL_ACTIVE;
            BOOL known = GetExitCodeProcess(process, &worker_exit);
            printf("SOL options: worker exited before modal dialog "
                "exit_known=%u exit=%08lX elapsed_ms=%llu\n",
                known, worker_exit,
                (unsigned long long)(GetTickCount64() - started));
            return 7;
        }
        if (pc_sampling) sample_worker_pc(game_thread, owner_pid, "open");
        Sleep(25);
    } while (GetTickCount64() < deadline);
    if (!option_dialog) {
        printf("SOL options: modal dialog did not appear\n");
        EnumDesktopWindows(desktop,research_windows,0);
        report_stalled_worker(owner_pid);
        return 8;
    }
    printf("RESEARCH dialog=%p owner=%p main=%p\n",option_dialog,GetWindow(option_dialog,GW_OWNER),game_window);
    if (!_wcsicmp(research_needle,L"Options") && (GetWindow(option_dialog, GW_OWNER) != game_window ||
        !GetDlgItem(option_dialog, IDOK) ||
        IsWindowEnabled(game_window))) {
        printf("SOL options: incorrect owner, settings buttons or modal state\n");
        return 8;
    }
    printf("SOL options: Game > Options visible; owner and OK/Cancel controls verified\n");
    printf("RESEARCH visible-detection-ms=%llu\n",GetTickCount64()-started);
    timeline_event("dialog_visible",option_dialog,owner_pid);
    research_snapshot(owner_pid,game_thread,"visible");
    visual_observe(option_dialog,game_thread,started);
    if(!SendMessageTimeoutW(option_dialog,WM_NULL,0,0,SMTO_ABORTIFHUNG,wait_ms,&reply)) {puts("FAIL dialog unresponsive");return 90;}
    shown = GetTickCount64();
    if (clock_sampling) printf("SOL profile: shown=%llu\n", (unsigned long long)shown);
    cpu_shown_ok = worker_cpu_time(process, &cpu_shown);
    thread_shown_ok = game_thread_cpu_time(game_thread, &thread_shown);
    printf("SOL options: dialog-visible-ms=%llu\n", (unsigned long long)(shown - started));
    research_snapshot(owner_pid,game_thread,"shown");
    Sleep(150);
    timeline_event("observation_end",option_dialog,owner_pid);
    research_snapshot(owner_pid,game_thread,"painted");
    shown=GetTickCount64();
    worker_cpu_time(process,&cpu_shown);game_thread_cpu_time(game_thread,&thread_shown);
    timeline_event("dialog_close_command",option_dialog,owner_pid);
    QueryPerformanceCounter(&close_post_begin);
    if (!PostMessageW(option_dialog, WM_CLOSE, 0, 0)) {
        printf("SOL options: dialog close post failed error=%lu\n", GetLastError());
        return 9;
    }
    QueryPerformanceCounter(&close_post_end);
    deadline = GetTickCount64() + wait_ms;
    { unsigned close_polls=0; LARGE_INTEGER pa,pb; LONGLONG enum_ticks=0,sleep_ticks=0;
    do {
        ++close_polls;
        option_dialog = NULL;
        QueryPerformanceCounter(&pa);
        EnumDesktopWindows(desktop, find_options, 0);
        QueryPerformanceCounter(&pb); enum_ticks += pb.QuadPart-pa.QuadPart;
        if (!option_dialog) break;
        if (pc_sampling) sample_worker_pc(game_thread, owner_pid, "close");
        QueryPerformanceCounter(&pa);
        Sleep(25);
        QueryPerformanceCounter(&pb); sleep_ticks += pb.QuadPart-pa.QuadPart;
    } while (GetTickCount64() < deadline);
    QueryPerformanceCounter(&close_loop_end);
    printf("CLOSE_POST begin=%lld end=%lld loop_end=%lld\n",close_post_begin.QuadPart,close_post_end.QuadPart,close_loop_end.QuadPart);
    printf("CLOSE_POLLS count=%u enum_ticks=%lld sleep_ticks=%lld\n",close_polls,enum_ticks,sleep_ticks);
    }
    if (!option_dialog) timeline_event("dialog_disappeared",game_window,owner_pid);
    {
        DWORD worker_wait = WAIT_TIMEOUT, parent_error = 0, worker_exit = STILL_ACTIVE;
        BOOL parent_responded = FALSE;
        if (!option_dialog) {
            worker_wait = WaitForSingleObject(process, 0);
            if (worker_wait == WAIT_TIMEOUT) {
                timeline_event("parent_ping_begin",game_window,owner_pid);
                SetLastError(ERROR_SUCCESS);
                parent_responded = SendMessageTimeoutW(game_window, WM_NULL,
                    0, 0, SMTO_ABORTIFHUNG,
                    wait_ms == 10000 ? 2000 : wait_ms, &reply) != 0;
                parent_error = GetLastError();
                timeline_event("parent_ping_end",game_window,owner_pid);
            }
        }
        if (option_dialog || worker_wait != WAIT_TIMEOUT || !parent_responded) {
            (void)GetExitCodeProcess(process, &worker_exit);
            printf("SOL options: modal close or parent recovery failed "
                "dialog=%u worker_wait=%lu worker_exit=%08lX "
                "parent_responded=%u parent_error=%lu elapsed_ms=%llu\n",
                option_dialog != NULL, worker_wait, worker_exit,
                parent_responded, parent_error,
                (unsigned long long)(GetTickCount64() - shown));
            if (worker_exit == STILL_ACTIVE) report_stalled_worker(owner_pid);
            return 10;
        }
    }
    timeline_event("parent_recovered",game_window,owner_pid);
    printf("SOL options: dialog-close-recovery-ms=%llu\n", (unsigned long long)(GetTickCount64() - shown));
    if (clock_sampling) printf("SOL profile: close-done=%llu\n", (unsigned long long)GetTickCount64());
    if (cpu_before_ok && cpu_shown_ok && worker_cpu_time(process, &cpu_done))
        printf("SOL options: worker-cpu-open-ms=%llu worker-cpu-close-ms=%llu\n",
            (unsigned long long)(cpu_shown - cpu_before),
            (unsigned long long)(cpu_done - cpu_shown));
    if (thread_before_ok && thread_shown_ok && game_thread_cpu_time(game_thread, &thread_done))
        printf("SOL options: game-thread-cpu-open-ms=%llu game-thread-cpu-close-ms=%llu\n",
            (unsigned long long)(thread_shown - thread_before),
            (unsigned long long)(thread_done - thread_shown));
    research_snapshot(owner_pid,game_thread,"closed");
    puts("PASS SOL Options command, modal dialog, close and parent recovery");
    CloseHandle(process);
    return 0;
}

/* The controller owns the test desktop and starts both the product and the
 * observer child on it.  An outside process cannot reliably open a desktop
 * created in another test window station, so this deliberately avoids the
 * former cross-station attach race.  It remains an unswitched, message-only
 * probe: no foreground activation, SendInput or guest modification. */
static int run_private_probe(const char *runtime)
{
    HWND population[600]={0};unsigned population_count=0;char pop_text[16];
    if(GetEnvironmentVariableA("RESEARCH_PRIVATE_POPULATION",pop_text,sizeof(pop_text))) {
        population_count=strtoul(pop_text,NULL,10);if(population_count>600)return 93;
        for(unsigned p=0;p<population_count;p++){population[p]=CreateWindowExA(0,"STATIC","Private research population",WS_OVERLAPPED,0,0,100,100,NULL,NULL,GetModuleHandleA(NULL),NULL);if(!population[p])return 94;}
        printf("PRIVATE_POPULATION created=%u\n",population_count);
    }

    char run16[MAX_PATH], sol[MAX_PATH], command[2 * MAX_PATH + 64];
    STARTUPINFOA startup = { sizeof(startup) };
    PROCESS_INFORMATION launcher = {0};
    HDESK desktop = GetThreadDesktop(GetCurrentThreadId());
    ULONGLONG deadline;
    DWORD code = ERROR_PROCESS_ABORTED;
    int result;
    if (!desktop || !GetFullPathNameA(runtime, MAX_PATH, run16, NULL) ||
            strlen(run16) + sizeof("\\system32\\run16.exe") > sizeof(run16))
        return 21;
    strcat_s(run16, sizeof(run16), "\\system32\\run16.exe");
    if (strlen(runtime) + (strlen(research_guest)+1) > sizeof(sol)) return 21;
    strcpy_s(sol, sizeof(sol), runtime); strcat_s(sol, sizeof(sol), research_guest);
    sprintf_s(command, sizeof(command), "\"%s\" --id=%lu --wait \"%s\"", run16, GetCurrentProcessId(), sol);
    /* The child owns a private desktop, so it may create the real visible
     * application window there.  SW_HIDE is inherited by the WOW child and
     * would prevent the very Options dialog this probe is meant to witness. */
    startup.dwFlags = STARTF_USESHOWWINDOW;
    startup.wShowWindow = SW_SHOWNORMAL;
    timeline_event("launch_requested",NULL,0);
    if (!CreateProcessA(run16, command, NULL, NULL, FALSE, CREATE_NEW_CONSOLE,
            NULL, runtime, &startup, &launcher)) {
        printf("SOL options: launch failed error=%lu\n", GetLastError());
        return 21;
    }
    CloseHandle(launcher.hThread);
    deadline = GetTickCount64() + 60000;
    owner_pid = 0; game_window = NULL;
    do {
        EnumDesktopWindows(desktop, find_game, 0);
        if (game_window) break;
        if (WaitForSingleObject(launcher.hProcess, 0) != WAIT_TIMEOUT) break;
        Sleep(25);
    } while (GetTickCount64() < deadline);
    if (!game_window || !owner_pid) {
        GetExitCodeProcess(launcher.hProcess, &code);
        printf("SOL options: no owned Solitaire window launcher=%lu\n", code);
        result = 22;
    } else {
        timeline_event("main_discovered",game_window,owner_pid);
        for(unsigned round=0;round<research_rounds;round++) { printf("RESEARCH round=%u\n",round+1); result=probe_active_sol(owner_pid,desktop);if(result)break; }
        if (!result && !PostMessageW(game_window, WM_CLOSE, 0, 0)) {
            printf("SOL options: game close post failed error=%lu\n", GetLastError());
            result = 23;
        }
    }
    if (WaitForSingleObject(launcher.hProcess, 65000) != WAIT_OBJECT_0) {
        printf("SOL options: launcher did not finish after owned close\n");
        TerminateProcess(launcher.hProcess, ERROR_PROCESS_ABORTED);
        WaitForSingleObject(launcher.hProcess, 5000);
        result = result ? result : 24;
    } else if (!result && (!GetExitCodeProcess(launcher.hProcess, &code) || code)) {
        printf("SOL options: launcher exit=%lu\n", code);
        result = 24;
    }
    CloseHandle(launcher.hProcess);
    for(unsigned p=0;p<population_count;p++)DestroyWindow(population[p]);
    printf("PRIVATE_POPULATION removed=%u\n",population_count);
    printf("TIMELINE_OVERHEAD events=%u ticks=%llu\n",timeline_events,(unsigned long long)timeline_overhead_ticks);
    return result;
}

/* Invoked by the ordinary console observer after it has started SOL.  This
 * child inherits that observer's private desktop and Console ownership. */
static int attach_existing_sol(const char *report, DWORD selected_pid, unsigned rounds)
{
    HDESK desktop = GetThreadDesktop(GetCurrentThreadId());
    ULONGLONG deadline = GetTickCount64() + 60000;
    int result = 0;
    unsigned round, i, external_count = 0, created = 0;
    HWND *external = NULL;
    char count_text[16];
    DWORD count_chars = GetEnvironmentVariableA("MVDM_SOL_EXTERNAL_WINDOWS", count_text, sizeof(count_text));
    if (count_chars && count_chars < sizeof(count_text)) {
        external_count = (unsigned)strtoul(count_text, NULL, 10);
        if (external_count > 300 || (external_count && rounds < 3)) return 27;
    }
    if (!freopen(report, "w", stdout)) return 26;
    setvbuf(stdout, NULL, _IONBF, 0);
    owner_pid = selected_pid; game_window = NULL;
    do {
        EnumDesktopWindows(desktop, find_game, 0);
        if (game_window && owner_pid) break;
        Sleep(25);
    } while (GetTickCount64() < deadline);
    if (!game_window || !owner_pid) {
        puts("SOL options: no owned Solitaire window");
        return 22;
    }
    for (round = 0; round < rounds; ++round) {
        printf("SOL options: round=%u\n", round + 1);
        result = probe_active_sol(owner_pid, desktop);
        if (result) break;
        if (external_count && round == 0) {
            external = calloc(external_count, sizeof(*external));
            if (!external) { result = 28; break; }
            for (i = 0; i < external_count; ++i) {
                external[i] = CreateWindowExA(0, "STATIC", "S11 probe external",
                    WS_OVERLAPPED, 0, 0, 100, 100, NULL, NULL,
                    GetModuleHandleW(NULL), NULL);
                if (!external[i]) { result = 28; break; }
                ++created;
            }
            printf("SOL options: external-created=%u\n", created);
            if (result) break;
            {
                HWND current = GetWindow(GetDesktopWindow(), GW_CHILD);
                unsigned found = 0, traversed = 0;
                while (current && traversed++ < 65536u) {
                    for (i = 0; i < created; ++i)
                        if (external[i] == current) { ++found; break; }
                    current = GetWindow(current, GW_HWNDNEXT);
                }
                printf("SOL options: external-desktop-chain=%u traversed=%u\n", found, traversed);
                if (current || found != created) { result = 29; break; }
            }
        }
        if (external && round == 1) {
            while (created) DestroyWindow(external[--created]);
            free(external); external = NULL;
            puts("SOL options: external-removed");
        }
    }
    if (external) {
        while (created) DestroyWindow(external[--created]);
        free(external);
    }
    if (!result && !PostMessageW(game_window, WM_CLOSE, 0, 0)) {
        printf("SOL options: game close post failed error=%lu\n", GetLastError());
        result = 23;
    }
    return result;
}

static int launch_private_probe(const char *runtime, const char *report)
{
    char self[MAX_PATH], desktop_name[96], command[3 * MAX_PATH + 96];
    STARTUPINFOA startup = { sizeof(startup) };
    PROCESS_INFORMATION child = {0};
    HDESK desktop;
    DWORD code = 25;
    if (!GetModuleFileNameA(NULL, self, sizeof(self))) return 25;
    sprintf_s(desktop_name, sizeof(desktop_name), "NTVDMSolOptions-%lu",
        GetCurrentProcessId());
    desktop = CreateDesktopA(desktop_name, NULL, NULL, 0, GENERIC_ALL, NULL);
    if (!desktop) return 25;
    sprintf_s(command, sizeof(command), "\"%s\" child \"%s\" \"%s\"",
        self, runtime, report);
    startup.lpDesktop = desktop_name;
    startup.dwFlags = STARTF_USESHOWWINDOW;
    startup.wShowWindow = SW_HIDE;
    if (CreateProcessA(self, command, NULL, NULL, FALSE, CREATE_NEW_CONSOLE,
            NULL, runtime, &startup, &child)) {
        CloseHandle(child.hThread);
        if (WaitForSingleObject(child.hProcess, 140000) == WAIT_OBJECT_0)
            GetExitCodeProcess(child.hProcess, &code);
        else {
            TerminateProcess(child.hProcess, ERROR_PROCESS_ABORTED);
            WaitForSingleObject(child.hProcess, 5000);
        }
        CloseHandle(child.hProcess);
    }
    CloseDesktop(desktop);
    return (int)code;
}

int main(int argc, char **argv)
{
    char selected[32]; SetProcessDPIAware();
    if(GetEnvironmentVariableA("RESEARCH_CASE",selected,sizeof(selected))) {
        if(!strcmp(selected,"custom")){research_needle=L"Custom";research_guest="\\WINMINE.EXE";}
        else if(!strcmp(selected,"scores")){research_needle=L"Best";research_guest="\\WINMINE.EXE";}
    }
    if(GetEnvironmentVariableA("RESEARCH_ROUNDS",selected,sizeof(selected))){unsigned n=strtoul(selected,NULL,10);if(n && n<=12)research_rounds=n;}

    if (argc == 3)
        return !strcmp(argv[1], "attach") ? attach_existing_sol(argv[2], 0, 1) :
            launch_private_probe(argv[1], argv[2]);
    if (argc == 4 && !strcmp(argv[1], "attach-pid")) {
        DWORD pid = strtoul(argv[2], NULL, 10);
        return pid ? attach_existing_sol(argv[3], pid, 1) : 2;
    }
    if (argc == 5 && !strcmp(argv[1], "attach-pid")) {
        DWORD pid = strtoul(argv[2], NULL, 10);
        unsigned rounds = strtoul(argv[4], NULL, 10);
        return pid && rounds && rounds <= 32 ? attach_existing_sol(argv[3], pid, rounds) : 2;
    }
    if (argc == 4 && !strcmp(argv[1], "child")) {
        if (!freopen(argv[3], "w", stdout)) return 26;
        setvbuf(stdout, NULL, _IONBF, 0);
        return run_private_probe(argv[2]);
    }
    return 2;
}
