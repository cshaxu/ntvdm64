/*
 * Fixed, non-debug startup observation container for the selected x86
 * SoftPC product.  It owns a real CONIN$/CONOUT$ console, launches exactly
 * one product command line, waits a bounded interval, and records only the
 * observable process result.  It never attaches a debugger, searches guest
 * memory by default, installs breakpoints, or changes product inputs. An
 * explicit diagnostic RVA can copy low guest RAM on timeout, read-only.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "observer-desktop.h"
#include "observer-temp.h"
#include <bcrypt.h>
#pragma comment(lib,"bcrypt.lib")
#include <mmsystem.h>
#include "common/base-srv/scope_interface.h"
#include <tlhelp32.h>
#include <dbghelp.h>
#include <stdio.h>
#include <io.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include "../../support/console_snapshot.h"
#include "../../support/input_milestone.h"

/* The rendered Window must be observed at the frontend's native pointer
 * width. Guest fault diagnostics still read the x86 NTVDM context. */
#ifdef _WIN64
typedef WOW64_CONTEXT observer_guest_context;
#define OBSERVER_GUEST_FLAGS (WOW64_CONTEXT_CONTROL | WOW64_CONTEXT_INTEGER)
#define observer_get_guest_context Wow64GetThreadContext
#else
typedef CONTEXT observer_guest_context;
#define OBSERVER_GUEST_FLAGS (CONTEXT_CONTROL | CONTEXT_INTEGER)
#define observer_get_guest_context GetThreadContext
#endif

static char control_event_report[MAX_PATH];
static DWORD scripted_window_frontend;
static HWND find_window_by_pid(DWORD owner_pid, BOOL visible_only);
static HWND find_scripted_window(void);
static HANDLE observer_pty_input;
static BOOL observer_pty_write(const char *text,DWORD bytes)
{
    DWORD written=0;
    if(GetEnvironmentVariableA("MVDM_OBSERVER_PTY_WIN32_KEYS",NULL,0)) {
        DWORD i;
        /* Windows Terminal's documented Win32-input-mode wire format:
         * CSI Vk;Sc;Uc;Kd;Cs;Rc _. Test data only, no terminal source import. */
        for(i=0;i<bytes;++i) {
            SHORT mapped=VkKeyScanA(text[i]);WORD vk=(WORD)(mapped&255);
            DWORD scan=MapVirtualKeyA(vk,MAPVK_VK_TO_VSC),state=NUMLOCK_ON;
            char wire[128];int n;
            if(mapped==-1)return FALSE;
            if(mapped&0x100)state|=SHIFT_PRESSED;
            n=snprintf(wire,sizeof(wire),"\x1b[%u;%lu;%u;1;%lu;1_\x1b[%u;%lu;%u;0;%lu;1_",
                vk,scan,(unsigned char)text[i],state,vk,scan,(unsigned char)text[i],state);
            if(n<=0 || n>=(int)sizeof(wire) ||
               !WriteFile(observer_pty_input,wire,(DWORD)n,&written,NULL) || written!=(DWORD)n)return FALSE;
        }
        return TRUE;
    }
    return WriteFile(observer_pty_input,text,bytes,&written,NULL) && written==bytes;
}
static ULONGLONG mouse_burst_started;
static DWORD mouse_burst_elapsed;
/* Optional test-only timeline. Buffer observations until target completion:
 * no diagnostic file I/O on the measured input/presentation path. These are
 * observer-visible milestones, not invented worker/guest acknowledgements. */
static BOOL performance_timeline;
static ULONGLONG performance_origin;
static unsigned performance_count;
static BOOL performance_overflow;
static struct {
    ULONGLONG elapsed_ms, wait_ms;
    BOOL observed;
    char phase[32], detail[81];
} performance_samples[1024];
static void record_performance(const char *phase, const char *detail,
                               ULONGLONG wait_ms, BOOL observed)
{
    unsigned index;
    if (!performance_timeline) return;
    index = performance_count;
    if (index == ARRAYSIZE(performance_samples)) {
        performance_overflow = TRUE;
        return;
    }
    ++performance_count;
    performance_samples[index].elapsed_ms = GetTickCount64() - performance_origin;
    performance_samples[index].wait_ms = wait_ms;
    performance_samples[index].observed = observed;
    snprintf(performance_samples[index].phase, sizeof(performance_samples[index].phase), "%s", phase);
    snprintf(performance_samples[index].detail, sizeof(performance_samples[index].detail), "%s", detail ? detail : "");
}
static BOOL CALLBACK report_timeout_control(HWND window, LPARAM context)
{
    FILE *report=(FILE *)context;
    WCHAR text[1024]={0};
    char kind[96]={0};
    DWORD_PTR copied=0;
    unsigned i;
    GetClassNameA(window,kind,sizeof(kind));
    /* Only read static labels on our private test desktop. Bound an
     * unresponsive dialog; never click it or alter the failure outcome. */
    if (_stricmp(kind,"Static")) return TRUE;
    if (!SendMessageTimeoutW(window,WM_GETTEXT,1024,(LPARAM)text,
            SMTO_ABORTIFHUNG|SMTO_BLOCK,100,&copied)) return TRUE;
    fputs("dialog-static-utf16=",report);
    for(i=0;text[i];++i) fprintf(report,"%04X",(unsigned)text[i]);
    fputc('\n',report);
    return TRUE;
}
static BOOL CALLBACK report_timeout_window(HWND window, LPARAM context)
{
    FILE *report = (FILE *)context;
    DWORD pid = 0;
    char title[256] = {0}, kind[96] = {0};
    size_t i;
    GetWindowThreadProcessId(window, &pid);
    GetClassNameA(window, kind, sizeof(kind));
    /* Window-manager caption only: do not send WM_GETTEXT to another
     * process's possibly hung controls while diagnosing a timeout. */
    GetWindowTextA(window, title, sizeof(title));
    for (i = 0; title[i]; ++i)
        if ((unsigned char)title[i] < 32) title[i] = ' ';
    fprintf(report, "window pid=%lu visible=%d class=%s title=%s\n",
        pid, IsWindowVisible(window), kind, title);
    if (!strcmp(kind,"#32770"))
        EnumChildWindows(window,report_timeout_control,context);
    return TRUE;
}
static void report_private_timeout_windows(FILE *report)
{
    char name[96] = {0};
    DWORD needed = 0;
    HDESK desktop = GetThreadDesktop(GetCurrentThreadId());
    if (!GetUserObjectInformationA(desktop, UOI_NAME, name, sizeof(name), &needed))
        snprintf(name, sizeof(name), "<unnamed:%lu>", GetLastError());
    /* A hidden owned Console is still a real product environment.  Timeout
     * diagnosis must report a modal NTVDM error there too; bounded caption
     * and Static-control reads never activate, dismiss, or modify a window. */
    fprintf(report, "windows-desktop=%s\n", name);
    if (!EnumDesktopWindows(desktop, report_timeout_window, (LPARAM)report))
        fprintf(report, "windows-enumeration-error=%lu\n", GetLastError());
}
static BOOL WINAPI keep_control_observer(DWORD event)
{
    return event == CTRL_C_EVENT || event == CTRL_BREAK_EVENT;
}
static BOOL WINAPI record_console_control(DWORD event)
{
    HANDLE file = CreateFileA(control_event_report, GENERIC_WRITE,
        FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    DWORD written;
    if (file != INVALID_HANDLE_VALUE) {
        WriteFile(file, &event, sizeof(event), &written, NULL);
        CloseHandle(file);
    }
    return FALSE; /* Preserve the default termination action. */
}

/* Legacy diagnostic/typeahead pacing is retained. The ordinary matrix can
 * explicitly opt into bounded input chunks acknowledged by actual echo and
 * operation milestones; neither path manufactures a product input ACK. */
#define OBSERVATION_TIMEOUT_MS 10000u
/* Some original installers spend most of their first two minutes in their
 * own hardware/configuration phase before exposing the next input milestone.
 * Keep ordinary callers free to choose their usual shorter limit, but permit
 * a bounded diagnostic run long enough to distinguish that phase from the
 * later protected-mode handoff. */
#define OBSERVATION_TIMEOUT_MAX_MS 7200000u
#define PRIVATE_DESKTOP_OBSERVER_TIMEOUT_MS (OBSERVATION_TIMEOUT_MAX_MS + 30000u)
#define OBSERVATION_INPUT_READY_TIMEOUT_MS 20000u
#define OBSERVATION_KEY_EVENT_INTERVAL_MS 100u
#define TYPEAHEAD_PAIR_INTERVAL_MS 50u
#define OBSERVATION_KEY_DRAIN_TIMEOUT_MS 1500u
#define OBSERVATION_TIMEOUT_EXIT 0x53504354u
#define OBSERVATION_STACK_WORDS 16u
#define OBSERVATION_THREAD_LIMIT 128u
#define OBSERVATION_FRAME_LIMIT 64u

typedef struct observation_thread_context {
    DWORD thread_id;
    BOOL context_available;
    observer_guest_context context;
    DWORD frame_count;
    DWORD64 frames[OBSERVATION_FRAME_LIMIT];
} observation_thread_context;

typedef struct observation_image_identity {
    BOOL available;
    DWORD base_address;
    DWORD image_size;
    char module_name[MAX_MODULE_NAME32 + 1];
    char module_path[MAX_PATH];
} observation_image_identity;

static BOOL read_process_module(DWORD pid, DWORD flags, MODULEENTRY32 *entry)
{
    HANDLE snapshot = CreateToolhelp32Snapshot(flags, pid);
    BOOL ok;

    if (snapshot == INVALID_HANDLE_VALUE) return FALSE;
    entry->dwSize = sizeof(*entry);
    ok = Module32First(snapshot, entry);
    CloseHandle(snapshot);
    return ok;
}

static void capture_process_image(DWORD process_id,
                                  observation_image_identity *identity)
{
    MODULEENTRY32 entry;

    memset(identity, 0, sizeof(*identity));
    if (!read_process_module(process_id, TH32CS_SNAPMODULE, &entry)) return;
    identity->available = TRUE;
    identity->base_address = (DWORD)(ULONG_PTR)entry.modBaseAddr;
    identity->image_size = entry.modBaseSize;
    strncpy_s(identity->module_name, sizeof(identity->module_name),
              entry.szModule, _TRUNCATE);
    strncpy_s(identity->module_path, sizeof(identity->module_path),
              entry.szExePath, _TRUNCATE);
}

static DWORD capture_process_threads(HANDLE process, DWORD process_id,
                                     observation_thread_context *records,
                                     DWORD record_capacity, BOOL resume)
{
    HANDLE snapshot;
    THREADENTRY32 entry;
    DWORD record_count = 0;

    snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return 0;
    entry.dwSize = sizeof(entry);
    if (Thread32First(snapshot, &entry)) {
        do {
            HANDLE thread;
            if (entry.th32OwnerProcessID != process_id ||
                record_count == record_capacity) continue;
            records[record_count].thread_id = entry.th32ThreadID;
            records[record_count].context_available = FALSE;
            records[record_count].frame_count = 0;
            memset(&records[record_count].context, 0,
                   sizeof(records[record_count].context));
            thread = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT,
                                FALSE, entry.th32ThreadID);
            if (thread != NULL) {
                if (SuspendThread(thread) != (DWORD)-1) {
                    records[record_count].context.ContextFlags =
                        OBSERVER_GUEST_FLAGS;
                    records[record_count].context_available =
                        observer_get_guest_context(thread, &records[record_count].context);
                    if (records[record_count].context_available) {
                        STACKFRAME64 frame = { 0 };
                        observer_guest_context walk_context = records[record_count].context;
                        frame.AddrPC.Offset = walk_context.Eip;
                        frame.AddrPC.Mode = AddrModeFlat;
                        frame.AddrStack.Offset = walk_context.Esp;
                        frame.AddrStack.Mode = AddrModeFlat;
                        frame.AddrFrame.Offset = walk_context.Ebp;
                        frame.AddrFrame.Mode = AddrModeFlat;
                        while (records[record_count].frame_count <
                               OBSERVATION_FRAME_LIMIT &&
                               StackWalk64(IMAGE_FILE_MACHINE_I386, process,
                                           thread, &frame, &walk_context, NULL,
                                           SymFunctionTableAccess64,
                                           SymGetModuleBase64, NULL)) {
                            records[record_count].frames[
                                records[record_count].frame_count++] =
                                frame.AddrPC.Offset;
                            if (frame.AddrReturn.Offset == 0) break;
                        }
                    }
                }
                /* Direct timeout children remain live for diagnosis. Restore
                 * only the suspend increment acquired by this observer. */
                if (resume && records[record_count].context.ContextFlags)
                    ResumeThread(thread);
                CloseHandle(thread);
            }
            ++record_count;
        } while (Thread32Next(snapshot, &entry));
    }
    CloseHandle(snapshot);
    return record_count;
}

/* Timeout-only identity for system frames too. The image map alone cannot
 * distinguish a Window startup wait from USER/IME or loader work. */
static void report_process_modules(FILE *report, DWORD process_id)
{
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE,process_id);
    MODULEENTRY32 entry={0};
    if(snapshot==INVALID_HANDLE_VALUE) {
        fprintf(report,"child-modules pid=%lu error=%lu\n",process_id,GetLastError());
        return;
    }
    entry.dwSize=sizeof(entry);
    if(Module32First(snapshot,&entry))do {
        fprintf(report,"child-module pid=%lu base=%08lx size=%08lx path=%s\n",
            process_id,(DWORD)(ULONG_PTR)entry.modBaseAddr,entry.modBaseSize,entry.szExePath);
    }while(Module32Next(snapshot,&entry));
    CloseHandle(snapshot);
}

#ifdef OBSERVER_COMPARE_CAPTURE
static void compare_console_capture(HANDLE output,const char *report_path)
{
    CONSOLE_SCREEN_BUFFER_INFO before,after;
    char *data=NULL,path[MAX_PATH];DWORD cells,counts[4]={0},i;
    BOOL ok=FALSE,stable=FALSE,equal=FALSE;FILE *file=NULL;
    if(!GetConsoleScreenBufferInfo(output,&before))return;
    cells=(DWORD)before.dwSize.X*before.dwSize.Y;
    if(!cells || cells>4u*1024u*1024u)return;
    data=malloc((size_t)cells*4);if(!data)return;
    ok=ReadConsoleOutputCharacterA(output,data,cells,(COORD){0,0},&counts[0]) &&
        observer_read_cells(output,data+cells,before.dwSize,&counts[1]) &&
        ReadConsoleOutputCharacterA(output,data+2*cells,cells,(COORD){0,0},&counts[2]) &&
        observer_read_cells(output,data+3*cells,before.dwSize,&counts[3]) &&
        GetConsoleScreenBufferInfo(output,&after);
    for(i=0;i<4;++i)if(counts[i]!=cells)ok=FALSE;
    if(ok)stable=before.dwSize.X==after.dwSize.X && before.dwSize.Y==after.dwSize.Y &&
        !memcmp(&before.srWindow,&after.srWindow,sizeof(before.srWindow)) &&
        !memcmp(data,data+2*cells,cells) && !memcmp(data+cells,data+3*cells,cells);
    if(stable)equal=!memcmp(data,data+cells,cells);
    snprintf(path,sizeof(path),"%s.capture-compare.txt",report_path);
    if(!fopen_s(&file,path,"wb")) {
        fprintf(file,"complete=%d stable=%d equal=%d buffer=%d,%d viewport=%d,%d,%d,%d\n",
            ok,stable,equal,before.dwSize.X,before.dwSize.Y,before.srWindow.Left,
            before.srWindow.Top,before.srWindow.Right,before.srWindow.Bottom);
        if(stable && !equal)for(i=0;i<cells;++i)if(data[i]!=data[cells+i]) {
            fprintf(file,"first-mismatch=%lu linear=%u rectangle=%u\n",i,
                (unsigned char)data[i],(unsigned char)data[cells+i]);break;
        }
        fclose(file);
    }
    free(data);
}
#endif
/* NTCON can select a new active screen buffer while this observer is waiting.
 * A CONOUT$ handle opened before that selection continues to name the old
 * buffer, even though CONIN$ remains the same shared input queue.  Read the
 * current CONOUT$ at each observation boundary so the witness sees the same
 * buffer as the actual Console user. */
static HANDLE observer_open_active_output(HANDLE fallback, BOOL *opened)
{
    HANDLE current;

    if (opened != NULL) *opened = FALSE;
    current = CreateFileA("CONOUT$", GENERIC_READ | GENERIC_WRITE,
                          FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                          OPEN_EXISTING, 0, NULL);
    if (current == INVALID_HANDLE_VALUE) return fallback;
    if (opened != NULL) *opened = TRUE;
    return current;
}
/* '-' sends observer records through the runner's stdout pipe. Keep a
 * private descriptor across AllocConsole and never pass a pipe to the guest. */
static FILE *observer_receipt_pipe;
static BOOL bind_receipt(void)
{
    HANDLE copy, output=GetStdHandle(STD_OUTPUT_HANDLE);
    const DWORD ids[]={STD_INPUT_HANDLE,STD_OUTPUT_HANDLE,STD_ERROR_HANDLE};
    for(unsigned i=0;i<ARRAYSIZE(ids);++i) {
        HANDLE h=GetStdHandle(ids[i]);
        if(GetFileType(h)==FILE_TYPE_PIPE && !SetHandleInformation(h,HANDLE_FLAG_INHERIT,0))return FALSE;
    }
    if(GetFileType(output)!=FILE_TYPE_PIPE ||
       !DuplicateHandle(GetCurrentProcess(),output,GetCurrentProcess(),&copy,0,FALSE,DUPLICATE_SAME_ACCESS))return FALSE;
    int fd=_open_osfhandle((intptr_t)copy,_O_WRONLY|_O_BINARY);
    if(fd<0){CloseHandle(copy);return FALSE;}
    observer_receipt_pipe=_fdopen(fd,"wb");
    if(!observer_receipt_pipe)_close(fd);
    return observer_receipt_pipe!=NULL;
}

static FILE *open_record(const char *path,const char *mode,const char *name)
{
    if(!observer_receipt_pipe)return fopen(path,mode);
    fprintf(observer_receipt_pipe,"\036begin %s\n",name);
    return observer_receipt_pipe;
}

static int finish_record(FILE *file)
{
    if(file!=observer_receipt_pipe)return fclose(file);
    FILETIME now;
    GetSystemTimePreciseAsFileTime(&now);
    ULONGLONG ticks=((ULONGLONG)now.dwHighDateTime<<32)|now.dwLowDateTime;
    fprintf(file,"\n\036end %llu\n",ticks-116444736000000000ULL);
    return fflush(file);
}

static void write_console_snapshot(HANDLE output, const char *report_path)
{
    char *screen = NULL;
    char path[MAX_PATH];
    DWORD count = 0, row, column, error;
    CONSOLE_SCREEN_BUFFER_INFO info = {0};
    FILE *file = NULL;
    BOOL opened = FALSE;
    HWND window = scripted_window_frontend ? find_scripted_window() : NULL;

    if (window && IsWindowVisible(window)) {
        observer_text_view view;
        /* Window input milestones observe the rendered text frame. Capture
         * that same surface for per-command assertions: its parked Console
         * can legitimately be blank and is not the user's Window output. */
        error = ERROR_RETRY;
        if (observer_text_read(output, window, scripted_window_frontend, &view)) {
            count = view.columns * view.rows;
            screen = (char *)malloc(count);
            if (screen) {
                memcpy(screen, view.cells, count);
                memset(&info, 0, sizeof(info));
                info.dwSize.X = (SHORT)view.columns;
                info.dwSize.Y = (SHORT)view.rows;
                info.srWindow.Right = (SHORT)(view.columns - 1);
                info.srWindow.Bottom = (SHORT)(view.rows - 1);
                error = ERROR_SUCCESS;
            } else error = ERROR_NOT_ENOUGH_MEMORY;
        }
    } else {
        /* Final completion can close the Window and restore Console output. */
        output = observer_open_active_output(output, &opened);

#ifdef OBSERVER_COMPARE_CAPTURE
        if(!observer_receipt_pipe)compare_console_capture(output,report_path);
#endif
        error=observer_console_snapshot(output,&info,&screen,&count);
    }
    snprintf(path, sizeof(path), "%s.console.txt", report_path);
    file=open_record(path,"wb",report_path[1]=='.' ? report_path+2 : "final");
    if (file) {
        if(error) {
            fprintf(file,"# capture-error=%lu\r\n",error);
            finish_record(file);
            if (opened) CloseHandle(output);
            return;
        }
        /* A modern Console commonly allocates thousands of scrollback rows.
         * Persisting its full character plane makes an ordinary one-line DOS
         * result into a megabyte of spaces, which obscures rather than proves
         * the guest's output.  Keep every nonblank row, tagged with its
         * original buffer position, so witnesses remain searchable and the
         * capture stays a readable evidence artifact. */
        fprintf(file, "# buffer=%d,%d viewport=%d,%d,%d,%d\r\n",
                info.dwSize.X, info.dwSize.Y, info.srWindow.Left,
                info.srWindow.Top, info.srWindow.Right, info.srWindow.Bottom);
        for (row = 0; row < (DWORD)info.dwSize.Y; ++row) {
            DWORD end = (row + 1u) * (DWORD)info.dwSize.X;
            DWORD start = row * (DWORD)info.dwSize.X;

            if (start >= count) break;
            if (end > count) end = count;
            while (end > start &&
                   (screen[end - 1u] == ' ' || screen[end - 1u] == '\0')) {
                --end;
            }
            if (end == start) continue;

            fprintf(file, "[%lu] ", (unsigned long)row);
            for (column = start; column < end; ++column) {
                fputc(screen[column] == '\0' ? ' ' : screen[column], file);
            }
            fputs("\r\n", file);
        }
        finish_record(file);
    }
    free(screen);
    if (opened) CloseHandle(output);
}

static void clear_console(HANDLE output)
{
    CONSOLE_SCREEN_BUFFER_INFO info;
    DWORD written;
    DWORD cells;

    if (!GetConsoleScreenBufferInfo(output, &info)) return;
    cells = (DWORD)info.dwSize.X * (DWORD)info.dwSize.Y;
    (void)FillConsoleOutputCharacterA(output, ' ', cells, (COORD){ 0, 0 }, &written);
    (void)FillConsoleOutputAttribute(output, info.wAttributes, cells,
                                     (COORD){ 0, 0 }, &written);
    (void)SetConsoleCursorPosition(output, (COORD){ 0, 0 });
}

/* Observe direct children before the harness closes its Console.  A launcher
 * result alone must not be mistaken for successful worker termination. */
/* Test-only opt-in: the caller supplies Start_of_M_area's RVA from the exact
 * candidate map. Copy only its first MiB, before launcher cleanup destroys
 * evidence. No guest writes, injection, or production recovery behavior. */
static void capture_timeout_guest(FILE *report,HANDLE process,DWORD pid,
    const observation_image_identity *image,const char *prefix)
{
    char value[32],path[MAX_PATH],*end;DWORD rva,base=0,offset;
    unsigned __int64 parsed;SIZE_T copied;HANDLE output;BYTE page[4096];
    DWORD written;
    char sr_text[32], ip_text[32];
    char mouse_text[32];
    char instance_text[32];
    DWORD sr_length = GetEnvironmentVariableA("MVDM_OBSERVER_CCPU_SR_RVA", sr_text, sizeof(sr_text));
    DWORD ip_length = GetEnvironmentVariableA("MVDM_OBSERVER_CCPU_IP_RVA", ip_text, sizeof(ip_text));
    DWORD mouse_length = GetEnvironmentVariableA("MVDM_OBSERVER_MOUSE_HANDLE_RVA", mouse_text, sizeof(mouse_text));
    DWORD instance_length = GetEnvironmentVariableA("MVDM_OBSERVER_LAST_VM_RVA", instance_text, sizeof(instance_text));
    if (GetEnvironmentVariableA("MVDM_OBSERVER_KEYBOARD_STATE", NULL, 0)) {
        /* RVAs must be independently checked against this exact test image. */
        static const DWORD rvas[] = {0x1c7784u,0x20ae4cu,0x20ae50u,0x42056cu,0x42057cu,0x420564u};
        DWORD state[6]; SIZE_T n; unsigned i;
        for(i=0;i<6;++i) if(image->image_size<4u || rvas[i]>image->image_size-4u ||
            !ReadProcessMemory(process,(LPCVOID)(ULONG_PTR)(image->base_address+rvas[i]),
                &state[i],sizeof(state[i]),&n) || n!=sizeof(state[i])) break;
        if(i==6)fprintf(report,"guest-keyboard pid=%lu pending=%lu read=%lu ack=%lu full=%lu free=%lu disabled=%lu\n",
            (unsigned long)pid,(unsigned long)state[0],(unsigned long)state[1],
            (unsigned long)state[2],(unsigned long)state[3],(unsigned long)state[4],(unsigned long)state[5]);
        else fputs("guest-keyboard-error=read-or-rva\n",report);
    }
    if (mouse_length && mouse_length < sizeof(mouse_text)) {
        char *mouse_end;
        unsigned __int64 mouse_rva = _strtoui64(mouse_text, &mouse_end, 16);
        DWORD handle = 0, instance = 0, disabled = 0, flag = 0;
        SIZE_T n = 0;
        if (mouse_end != mouse_text && !*mouse_end && image->image_size >= 4u &&
            mouse_rva <= image->image_size - 4u &&
            ReadProcessMemory(process, (LPCVOID)(ULONG_PTR)(image->base_address + mouse_rva),
                              &handle, 4, &n) && n == 4 && handle &&
            ReadProcessMemory(process, (LPCVOID)(ULONG_PTR)handle, &instance, 4, &n) &&
            n == 4 && instance && instance <= MAXDWORD - 0x5a4u &&
            ReadProcessMemory(process, (LPCVOID)(ULONG_PTR)(instance + 0x5a0u),
                              &disabled, 4, &n) && n == 4 &&
            ReadProcessMemory(process, (LPCVOID)(ULONG_PTR)(instance + 0x19cu),
                              &flag, 4, &n) && n == 4)
            fprintf(report, "guest-mouse pid=%lu handle=%08lx instance=%08lx disabled=%lu flag=%ld\n",
                    (unsigned long)pid, (unsigned long)handle, (unsigned long)instance,
                    (unsigned long)disabled, (long)(LONG)flag);
        else fputs("guest-mouse-error=read-or-rva\n", report);
    }
    if (instance_length && instance_length < sizeof(instance_text)) {
        char *instance_end;
        unsigned __int64 instance_rva = _strtoui64(instance_text, &instance_end, 16);
        DWORD selected = 0;
        SIZE_T n = 0;
        if (instance_end != instance_text && !*instance_end && image->image_size >= 4u &&
            instance_rva <= image->image_size - 4u &&
            ReadProcessMemory(process, (LPCVOID)(ULONG_PTR)(image->base_address + instance_rva),
                              &selected, 4, &n) && n == 4)
            fprintf(report, "guest-mouse-last-instance pid=%lu value=%lu\n",
                    (unsigned long)pid, (unsigned long)selected);
        else fputs("guest-mouse-instance-error=read-or-rva\n", report);
    }
    if (mouse_length && instance_length &&
        GetEnvironmentVariableA("MVDM_OBSERVER_NIDDB_TABLES", NULL, 0)) {
        char *mouse_end, *instance_end;
        unsigned __int64 mouse_rva = _strtoui64(mouse_text, &mouse_end, 16);
        unsigned __int64 last_rva = _strtoui64(instance_text, &instance_end, 16);
        DWORD handle = 0, records[80][2], slot, i;
        SIZE_T n = 0;
        /* Four master pointers precede four associated bookkeeping arrays;
         * 80 two-DWORD records precede the cached selected-instance DWORD. */
        if (mouse_end == mouse_text || *mouse_end || instance_end == instance_text ||
            *instance_end || last_rva < 0x2d4u || image->image_size < 4u ||
            last_rva > image->image_size - 4u || mouse_rva > image->image_size - 4u ||
            !ReadProcessMemory(process, (LPCVOID)(ULONG_PTR)(image->base_address + mouse_rva),
                               &handle, 4, &n) || n != 4 ||
            handle < image->base_address + last_rva - 0x2d4u ||
            handle >= image->base_address + last_rva - 0x2d4u + 16u ||
            ((handle - (image->base_address + last_rva - 0x2d4u)) & 3u) ||
            !ReadProcessMemory(process, (LPCVOID)(ULONG_PTR)(image->base_address + last_rva - 0x284u),
                               records, sizeof(records), &n) || n != sizeof(records)) {
            fputs("guest-mouse-tables-error=read-or-rva\n", report);
        } else {
            slot = (DWORD)((handle - (image->base_address + last_rva - 0x2d4u)) / 4u);
            for (i = 0; i < 80u; ++i) if (records[i][1]) {
                DWORD state = 0, disabled = 0, flag = 0;
                if (records[i][1] <= MAXDWORD - slot * 4u &&
                    ReadProcessMemory(process, (LPCVOID)(ULONG_PTR)(records[i][1] + slot * 4u),
                                      &state, 4, &n) && n == 4 && state && state <= MAXDWORD - 0x5a4u &&
                    ReadProcessMemory(process, (LPCVOID)(ULONG_PTR)(state + 0x5a0u),
                                      &disabled, 4, &n) && n == 4 &&
                    ReadProcessMemory(process, (LPCVOID)(ULONG_PTR)(state + 0x19cu),
                                      &flag, 4, &n) && n == 4)
                    fprintf(report, "guest-mouse-vm pid=%lu index=%lu vm=%08lx disabled=%lu flag=%ld\n",
                            (unsigned long)pid, (unsigned long)i, (unsigned long)records[i][0],
                            (unsigned long)disabled, (long)(LONG)flag);
                else fprintf(report, "guest-mouse-vm-error pid=%lu index=%lu\n",
                             (unsigned long)pid, (unsigned long)i);
            }
        }
    }
    if (sr_length && sr_length < sizeof(sr_text) && ip_length && ip_length < sizeof(ip_text)) {
        char *sr_end, *ip_end;
        unsigned __int64 sr_rva = _strtoui64(sr_text, &sr_end, 16);
        unsigned __int64 ip_rva = _strtoui64(ip_text, &ip_end, 16);
        DWORD cs[9], ip;
        SIZE_T cs_bytes = 0, ip_bytes = 0;
        if (sr_end != sr_text && !*sr_end && ip_end != ip_text && !*ip_end &&
            image->image_size >= 72u && sr_rva <= image->image_size - 72u &&
            image->image_size >= sizeof(ip) && ip_rva <= image->image_size - sizeof(ip) &&
            ReadProcessMemory(process, (LPCVOID)(ULONG_PTR)(image->base_address + sr_rva + 36u),
                              cs, sizeof(cs), &cs_bytes) && cs_bytes == sizeof(cs) &&
            ReadProcessMemory(process, (LPCVOID)(ULONG_PTR)(image->base_address + ip_rva),
                              &ip, sizeof(ip), &ip_bytes) && ip_bytes == sizeof(ip))
            fprintf(report, "guest-cpu pid=%lu cs=%04lx cs-base=%08lx cs-limit=%08lx eip=%08lx\n",
                    (unsigned long)pid, (unsigned long)(cs[0] & 0xffffu),
                    (unsigned long)cs[7], (unsigned long)cs[8], (unsigned long)ip);
        else fputs("guest-cpu-error=read-or-rva\n", report);
    }
    if(!prefix || !GetEnvironmentVariableA("MVDM_OBSERVER_GUEST_BASE_RVA",value,sizeof(value)))return;
    value[sizeof(value)-1]=0;parsed=_strtoui64(value,&end,16);
    if(end==value || *end || parsed>MAXDWORD || image->image_size<sizeof(base) ||
        parsed>image->image_size-sizeof(base)) {
        fputs("guest-dump-error=invalid-rva\n",report);return;
    }
    rva=(DWORD)parsed;
    if(!ReadProcessMemory(process,(LPCVOID)(ULONG_PTR)(image->base_address+rva),
        &base,sizeof(base),&copied) || copied!=sizeof(base) || !base || base>MAXDWORD-0x100000u) {
        fprintf(report,"guest-dump-error=base-read-%lu\n",GetLastError());return;
    }
    if(_snprintf_s(path,sizeof(path),_TRUNCATE,"%s.guest-%lu.bin",prefix,pid)<0)return;
    output=CreateFileA(path,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(output==INVALID_HANDLE_VALUE){fprintf(report,"guest-dump-error=create-%lu\n",GetLastError());return;}
    for(offset=0;offset<0x100000u;offset+=sizeof(page)) {
        if(!ReadProcessMemory(process,(LPCVOID)(ULONG_PTR)(base+offset),page,sizeof(page),&copied) ||
            copied!=sizeof(page) || !WriteFile(output,page,sizeof(page),&written,NULL) ||
            written!=sizeof(page))break;
    }
    fprintf(report,"guest-dump pid=%lu rva=%08lx base=%08lx bytes=%lu path=%s\n",
        pid,rva,base,offset,path);
    CloseHandle(output);
}
static void report_children(FILE *report, DWORD parent, BOOL contexts,const char *guest_prefix,
    unsigned depth,const FILETIME *parent_created)
{
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    PROCESSENTRY32 entry;
    if (snapshot == INVALID_HANDLE_VALUE) {
        fprintf(report, "child-snapshot-error=%lu\n", GetLastError());
        return;
    }
    entry.dwSize = sizeof(entry);
    if (Process32First(snapshot, &entry)) do {
        if (entry.th32ParentProcessID == parent && entry.th32ProcessID != GetCurrentProcessId()) {
            HANDLE process = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION |
                                         (contexts ? PROCESS_QUERY_INFORMATION | PROCESS_VM_READ : 0),
                                         FALSE, entry.th32ProcessID);
            DWORD code = 0, length = MAX_PATH;
            FILETIME created, exited, kernel, user;
            char path[MAX_PATH] = "unavailable";
            DWORD wait = process ? WaitForSingleObject(process, 0) : WAIT_FAILED;
            BOOL have_code = process && GetExitCodeProcess(process, &code);
            /* Toolhelp retains numeric parent IDs after their owners exit.
             * A reused parent PID must not turn an older, unrelated process
             * (or this observer) into a diagnostic descendant. */
            if (!process || !GetProcessTimes(process,&created,&exited,&kernel,&user) ||
                CompareFileTime(&created,parent_created)<0) {
                if(process)CloseHandle(process);
                continue;
            }
            if (process) QueryFullProcessImageNameA(process, 0, path, &length);
            fprintf(report, "%s pid=%lu name=%s wait=%lu exit-known=%u exit=%08lx path=%s\n",
                    depth ? "descendant-child" : "direct-child",entry.th32ProcessID, entry.szExeFile, wait,
                    (unsigned)have_code, code, path);
            if (process && contexts && wait==WAIT_TIMEOUT) {
                observation_thread_context *threads=calloc(OBSERVATION_THREAD_LIMIT,sizeof(*threads));
                observation_image_identity image;
                DWORD count,index,frame;
                BOOL symbols=SymInitialize(process,NULL,TRUE);
                capture_process_image(entry.th32ProcessID,&image);
                if(!_stricmp(entry.szExeFile,"ntvdm.exe"))
                    capture_timeout_guest(report,process,entry.th32ProcessID,&image,guest_prefix);
                report_process_modules(report,entry.th32ProcessID);
                fprintf(report,"child-image pid=%lu base=%08lx size=%08lx\n",
                        entry.th32ProcessID,image.base_address,image.image_size);
                /* Timeout traversal is recursive. Keep its large context buffer off the stack. */
                if(!threads) fputs("child-thread-capture=out-of-memory\n",report);
                count=threads ? capture_process_threads(process,entry.th32ProcessID,threads,
                                                        OBSERVATION_THREAD_LIMIT,TRUE) : 0;
                for(index=0;index<count;++index) {
                    fprintf(report,"child-thread pid=%lu tid=%lu available=%u eip=%08lx\n",
                            entry.th32ProcessID,threads[index].thread_id,
                            threads[index].context_available,threads[index].context.Eip);
                    for(frame=0;frame<threads[index].frame_count;++frame)
                        fprintf(report,"child-frame pid=%lu tid=%lu index=%lu pc=%08llx\n",
                                entry.th32ProcessID,threads[index].thread_id,frame,
                                threads[index].frames[frame]);
                }
                free(threads);
                if(symbols)SymCleanup(process);
            }
            /* Timeout-only diagnostics: broker-created workers are no longer
             * direct launcher children. Capture their stacks too, without
             * deriving any product task/ownership/termination policy. */
            if(contexts && wait==WAIT_TIMEOUT && depth<8)
                report_children(report,entry.th32ProcessID,TRUE,guest_prefix,depth+1,&created);
            CloseHandle(process);
        }
    } while (Process32Next(snapshot, &entry));
    CloseHandle(snapshot);
}
static void report_direct_children(FILE *report,DWORD parent,BOOL contexts,const char *guest_prefix)
{
    HANDLE process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,parent);
    FILETIME created,exited,kernel,user;
    if(process && GetProcessTimes(process,&created,&exited,&kernel,&user))
        report_children(report,parent,contexts,guest_prefix,0,&created);
    else
        fprintf(report,"parent-identity-unavailable=%lu\n",GetLastError());
    if(process)CloseHandle(process);
}

/* The product's original illegal-opcode path formats a bounded `CS:... OP:`
 * diagnostic before it enters its historical modal error dialog.  A timeout
 * can therefore leave the fixed observation container stopped inside user32.
 * This observer-only helper copies that already-formatted host-stack text; it
 * neither reads guest RAM nor changes the child process. */
static BOOL capture_fault_text(HANDLE process, DWORD stack_pointer,
                               char *text, size_t text_capacity)
{
    char stack_bytes[8192];
    SIZE_T copied = 0;
    SIZE_T index;

    if (text_capacity == 0u) return FALSE;
    text[0] = '\0';
    if (!ReadProcessMemory(process, (LPCVOID)(ULONG_PTR)stack_pointer,
                           stack_bytes, sizeof(stack_bytes), &copied) ||
        copied < 3u) return FALSE;
    for (index = 0u; index + 3u <= copied; ++index) {
        SIZE_T output = 0u;
        if (memcmp(stack_bytes + index, "CS:", 3u) != 0) continue;
        while (index + output < copied && output + 1u < text_capacity) {
            unsigned char value = (unsigned char)stack_bytes[index + output];
            if (value == '\0' || value == '\r' || value == '\n') break;
            if (value < 0x20u || value > 0x7eu) break;
            text[output++] = (char)value;
        }
        text[output] = '\0';
        if (output >= 8u && strstr(text, " OP:") != NULL) return TRUE;
        text[0] = '\0';
    }
    return FALSE;
}

/* CreateProcess receives one command-line string, whereas this observer
 * receives already-tokenized argv.  Re-quote every forwarded token using the
 * Microsoft backslash/quote rule so a product option such as
 * --command "echo marker > file" remains one option value. */
static BOOL append_command_line_argument(char *line, size_t capacity,
                                         size_t *length, const char *argument)
{
    const char *cursor;
    BOOL quote;
    size_t backslashes = 0u;

    if (line == NULL || length == NULL || argument == NULL) return FALSE;
    if (*length != 0u) {
        if (*length + 1u >= capacity) return FALSE;
        line[(*length)++] = ' ';
    }
    quote = argument[0] == '\0' || strpbrk(argument, " \t\"") != NULL;
    if (!quote) {
        size_t bytes = strlen(argument);
        if (*length + bytes >= capacity) return FALSE;
        memcpy(line + *length, argument, bytes + 1u);
        *length += bytes;
        return TRUE;
    }
    if (*length + 1u >= capacity) return FALSE;
    line[(*length)++] = '\"';
    for (cursor = argument; *cursor != '\0'; ++cursor) {
        if (*cursor == '\\') {
            ++backslashes;
            continue;
        }
        if (*cursor == '\"') {
            while (backslashes != 0u) {
                if (*length + 2u >= capacity) return FALSE;
                line[(*length)++] = '\\';
                line[(*length)++] = '\\';
                --backslashes;
            }
            if (*length + 2u >= capacity) return FALSE;
            line[(*length)++] = '\\';
            line[(*length)++] = '\"';
            backslashes = 0u;
            continue;
        }
        while (backslashes != 0u) {
            if (*length + 1u >= capacity) return FALSE;
            line[(*length)++] = '\\';
            --backslashes;
        }
        if (*length + 1u >= capacity) return FALSE;
        line[(*length)++] = *cursor;
    }
    while (backslashes != 0u) {
        if (*length + 2u >= capacity) return FALSE;
        line[(*length)++] = '\\';
        line[(*length)++] = '\\';
        --backslashes;
    }
    if (*length + 2u > capacity) return FALSE;
    line[(*length)++] = '\"';
    line[*length] = '\0';
    return TRUE;
}

/* S7 uses this only to exercise the already-owned public Console -> SoftPC
 * keyboard worker route.  These are ordinary KEY_EVENT records, equivalent to
 * a user typing at CONIN$; this helper never reaches into the product, guest
 * RAM, BOP transport, or a COMMAND buffer. */
static BOOL set1_key_for_ascii(char character, WORD *virtual_key,
                               WORD *scan_code, DWORD *control_state)
{
    static const BYTE lowercase_set1[26] = {
        0x1e, 0x30, 0x2e, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17,
        0x24, 0x25, 0x26, 0x32, 0x31, 0x18, 0x19, 0x10, 0x13,
        0x1f, 0x14, 0x16, 0x2f, 0x11, 0x2d, 0x15, 0x2c
    };

    static const struct {
        char character;
        WORD virtual_key;
        WORD scan_code;
        BOOL shifted;
    } punctuation[] = {
        {' ', VK_SPACE, 0x39, FALSE}, {'-', VK_OEM_MINUS, 0x0c, FALSE},
        {'_', VK_OEM_MINUS, 0x0c, TRUE},  {'=', VK_OEM_PLUS, 0x0d, FALSE},
        {'+', VK_OEM_PLUS, 0x0d, TRUE},   {'[', VK_OEM_4, 0x1a, FALSE},
        {'{', VK_OEM_4, 0x1a, TRUE},      {']', VK_OEM_6, 0x1b, FALSE},
        {'}', VK_OEM_6, 0x1b, TRUE},      {';', VK_OEM_1, 0x27, FALSE},
        {':', VK_OEM_1, 0x27, TRUE},      {'\'', VK_OEM_7, 0x28, FALSE},
        {'\"', VK_OEM_7, 0x28, TRUE},    {'`', VK_OEM_3, 0x29, FALSE},
        {'~', VK_OEM_3, 0x29, TRUE},      {'\\', VK_OEM_5, 0x2b, FALSE},
        {'|', VK_OEM_5, 0x2b, TRUE},      {',', VK_OEM_COMMA, 0x33, FALSE},
        {'<', VK_OEM_COMMA, 0x33, TRUE},  {'.', VK_OEM_PERIOD, 0x34, FALSE},
        {'>', VK_OEM_PERIOD, 0x34, TRUE}, {'/', VK_OEM_2, 0x35, FALSE},
        {'?', VK_OEM_2, 0x35, TRUE},      {'!', '1', 0x02, TRUE},
        {'@', '2', 0x03, TRUE},           {'#', '3', 0x04, TRUE},
        {'$', '4', 0x05, TRUE},           {'%', '5', 0x06, TRUE},
        {'^', '6', 0x07, TRUE},           {'&', '7', 0x08, TRUE},
        {'*', '8', 0x09, TRUE},           {'(', '9', 0x0a, TRUE},
        {')', '0', 0x0b, TRUE}
    };
    size_t index;

    if (virtual_key == NULL || scan_code == NULL || control_state == NULL)
        return FALSE;
    if (character >= 'A' && character <= 'Z') {
        *virtual_key = (WORD)character;
        *scan_code = lowercase_set1[character - 'A'];
        *control_state |= SHIFT_PRESSED;
        return TRUE;
    }
    if (character >= 'a' && character <= 'z') {
        *virtual_key = (WORD)(character - 'a' + 'A');
        *scan_code = lowercase_set1[character - 'a'];
        return TRUE;
    }
    if (character >= '0' && character <= '9') {
        *virtual_key = (WORD)character;
        *scan_code = character == '0' ? 0x0b : (WORD)(0x01 + character - '0');
        return TRUE;
    }
    switch (character == '\n' ? '\r' : character) {
    case '\r': *virtual_key = VK_RETURN; *scan_code = 0x1c; return TRUE;
    case '\b': *virtual_key = VK_BACK; *scan_code = 0x0e; return TRUE;
    case '\x1b': *virtual_key = VK_ESCAPE; *scan_code = 0x01; return TRUE;
    case '\x11': /* Modern EDIT's normal Ctrl+Q exit, not target termination. */
        *virtual_key = 'Q'; *scan_code = 0x10;
        *control_state |= LEFT_CTRL_PRESSED; return TRUE;
    default: break;
    }
    for (index = 0; index < ARRAYSIZE(punctuation); ++index) {
        if (punctuation[index].character == character) {
            *virtual_key = punctuation[index].virtual_key;
            *scan_code = punctuation[index].scan_code;
            if (punctuation[index].shifted) *control_state |= SHIFT_PRESSED;
            return TRUE;
        }
    }
    return FALSE;
}

/* The original `KeyMsgToKeyCode` consumes a KEY_EVENT_RECORD's Set-1 scan
 * code, not its Unicode character.  Do not derive that code through the host
 * keyboard layout: the observer's test input must carry the stable original
 * PC keyboard contract. */
static DWORD report_size_bytes(const char *path)
{
    HANDLE file;
    DWORD size;

    if (path == NULL) return 0u;
    file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                       NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return 0u;
    size = GetFileSize(file, NULL);
    CloseHandle(file);
    return size == INVALID_FILE_SIZE ? 0u : size;
}

/* Test-only command-line form for Console input that cannot safely carry a
 * literal CR through CreateProcess argument quoting.  The ordinary text option
 * stays literal; this explicit form recognizes only \r, \n, \b, \e and \\. */
static BOOL decode_console_input_escapes(const char *source, char *target,
                                         size_t capacity)
{
    size_t used = 0u;
    if (source == NULL || target == NULL || capacity == 0u) return FALSE;
    while (*source != '\0') {
        char value = *source++;
        if (value == '\\') {
            value = *source++;
            if (value == 'r') value = '\r';
            else if (value == 'n') value = '\n';
            else if (value == 'b') value = '\b';
            else if (value == 'e') value = '\x1b';
            else if (value != '\\') return FALSE;
        }
        if (value == '\0' || used + 1u >= capacity) return FALSE;
        target[used++] = value;
    }
    target[used] = '\0';
    return TRUE;
}

/* Wait for the original source-owned 8042 output corresponding to one
 * ordinary Console key before offering the next one.  This is a test pacing
 * boundary only: it prevents the harness from turning a single human command
 * into a bulk keyboard-ring stress test. */
static BOOL wait_for_report_marker_after(const char *path, const char *marker,
                                         DWORD start_offset, DWORD timeout_ms)
{
    DWORD started_at = GetTickCount();
    char buffer[65537];

    if (path == NULL || marker == NULL || *marker == '\0') return FALSE;
    for (;;) {
        HANDLE file = CreateFileA(path, GENERIC_READ,
                                  FILE_SHARE_READ | FILE_SHARE_WRITE,
                                  NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL,
                                  NULL);
        if (file != INVALID_HANDLE_VALUE) {
            DWORD size = GetFileSize(file, NULL);
            if (size != INVALID_FILE_SIZE && size > start_offset) {
                DWORD remaining = size - start_offset;
                DWORD to_read = remaining < (DWORD)(sizeof(buffer) - 1u) ?
                    remaining : (DWORD)(sizeof(buffer) - 1u);
                DWORD read = 0;
                SetFilePointer(file, (LONG)start_offset, NULL, FILE_BEGIN);
                if (ReadFile(file, buffer, to_read, &read, NULL)) {
                    buffer[read] = '\0';
                    if (strstr(buffer, marker) != NULL) {
                        CloseHandle(file);
                        return TRUE;
                    }
                }
            }
            CloseHandle(file);
        }
        if ((DWORD)(GetTickCount() - started_at) >= timeout_ms) return FALSE;
        Sleep(25u);
    }
}

/* End-to-end test only: public Console CAI, actual frontend Window, X return.
 * Refuse the user's desktop. No guest state or private product API is used. */
static HWND find_owned_kvm_window(void)
{
    WCHAR launch[4096], expected[4096], image[4096];
    WCHAR *end, *name;
    HWND window = NULL;
    DWORD pid, length;
    HANDLE process;
    if (!GetEnvironmentVariableW(L"MVDM_OBSERVER_CAF_OUTER_COMMAND", launch, 4096) || launch[0] != L'"')
        return FindWindowW(L"LibKvmWindow", NULL);
    end = wcschr(launch + 1, L'"');
    if (!end) return NULL;
    *end = L'\0';
    name = wcsrchr(launch + 1, L'\\');
    if (!name) return NULL;
    *name = L'\0';
    if (swprintf_s(expected, 4096, L"%ls\\ntcon.exe", launch + 1) < 0) return NULL;
    while ((window = FindWindowExW(NULL, window, L"LibKvmWindow", NULL)) != NULL) {
        if (!IsWindowVisible(window)) continue;
        GetWindowThreadProcessId(window, &pid);
        process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
        if (!process) continue;
        length = 4096;
        if (QueryFullProcessImageNameW(process, 0, image, &length) && !_wcsicmp(image, expected)) {
            CloseHandle(process);
            return window;
        }
        CloseHandle(process);
    }
    return NULL;
}

static BOOL console_caf_return(HANDLE input,const char *report_path,DWORD *frontend_out)
{
    char desktop[96],path[MAX_PATH];DWORD needed,written,pid=0;
    INPUT_RECORD keys[2]={0};HWND window=NULL;HANDLE process=NULL;
    WCHAR image[MAX_PATH];DWORD image_length=MAX_PATH;
    ULONGLONG deadline;FILE *report;BOOL ok=FALSE;const char *stage="desktop";
    if(!GetUserObjectInformationA(GetThreadDesktop(GetCurrentThreadId()),UOI_NAME,
        desktop,sizeof(desktop),&needed) ||
        (strncmp(desktop,"NTVDMConsoleTest-",17) &&
         !GetEnvironmentVariableA("MVDM_OBSERVER_CAF_OWNED_CONSOLE",NULL,0)))return FALSE;
    snprintf(path,sizeof(path),"%s.caf.txt",report_path);
    report=open_record(path,"w","caf");if(!report)return FALSE;
    keys[0].EventType=KEY_EVENT;keys[0].Event.KeyEvent.bKeyDown=TRUE;
    keys[0].Event.KeyEvent.wRepeatCount=1;keys[0].Event.KeyEvent.wVirtualKeyCode='I';
    keys[0].Event.KeyEvent.wVirtualScanCode=0x17;
    keys[0].Event.KeyEvent.dwControlKeyState=NUMLOCK_ON|LEFT_CTRL_PRESSED|LEFT_ALT_PRESSED;
    keys[1]=keys[0];keys[1].Event.KeyEvent.bKeyDown=FALSE;
    stage="send-caf";
    if(!WriteConsoleInputW(input,keys,2,&written) || written!=2)goto done;
    stage="find-kvm";
    deadline=GetTickCount64()+10000;
    do {
        window=find_owned_kvm_window();
        if(window && IsWindowVisible(window))break;
        Sleep(25);
    } while(GetTickCount64()<deadline);
    if(!window || !IsWindowVisible(window))goto done;
    stage="query-owner";
    GetWindowThreadProcessId(window,&pid);
    process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,pid);
    if(!process || !QueryFullProcessImageNameW(process,0,image,&image_length))goto done;
    stage="verify-owner";
    fprintf(report,"caf-window-owner-pid=%lu image=%ls\n",pid,image);
    { const WCHAR *name=wcsrchr(image,L'\\');
      if(!name || _wcsicmp(name+1,L"ntcon.exe"))goto done; }
    fprintf(report,"caf-visible-window=1 frontend=%lu\n",pid);
    if(frontend_out)*frontend_out=pid;
    if(GetEnvironmentVariableA("MVDM_OBSERVER_WINDOW_INPUT",NULL,0)) {
        scripted_window_frontend=pid;ok=TRUE;
        fprintf(report,"window-input-owner=%lu\n",pid);goto done;
    }
    if(!PostMessageW(window,WM_CLOSE,0,0))goto done;
    deadline=GetTickCount64()+5000;
    while(IsWindow(window) && GetTickCount64()<deadline)Sleep(25);
    ok=!IsWindow(window) && WaitForSingleObject(process,0)==WAIT_TIMEOUT;
    fprintf(report,"x-closed-window=%d frontend-alive=%d\n",!IsWindow(window),
        WaitForSingleObject(process,0)==WAIT_TIMEOUT);
done:
    fprintf(report,"result=%s stage=%s error=%lu\n",ok ? "pass" : "fail",stage,ok ? ERROR_SUCCESS : GetLastError());
    if(process)CloseHandle(process);finish_record(report);return ok;
}

/* Test-only counterfactual: return from CAI through the normal Window close
 * before exercising the same authenticated management close.  It separates
 * "CAI was used" from "NTCON was destroyed while its Window route was live". */
static BOOL observer_return_caf_window(DWORD frontend,const char *report_path)
{
    HWND window=NULL;ULONGLONG deadline=GetTickCount64()+5000;
    FILE *report;char path[MAX_PATH];BOOL returned=FALSE;
    do {
        window=find_window_by_pid(frontend,FALSE);
        if(!window)break;
        if(!PostMessageW(window,WM_CLOSE,0,0))break;
        Sleep(20);
    } while(GetTickCount64()<deadline);
    returned=window==NULL || !IsWindow(window);
    snprintf(path,sizeof(path),"%s.caf.txt",report_path);report=fopen(path,"a");
    if(report) { fprintf(report,"caf-return-before-management-close=%d\n",returned);fclose(report); }
    return returned;
}

/* This is deliberately an observer-only bridge to the same command-line
 * management client that NTMON uses.  Launching it as our child preserves the
 * exact logon token/LUID which owns the disposable Console and BaseSrv
 * endpoint; an external test runner can otherwise have a different ncalrpc
 * endpoint even on the same desktop. */
static BOOL observer_management_console_close(const char *report_path,DWORD frontend)
{
    char tool[MAX_PATH],command[MAX_PATH * 2],path[MAX_PATH],output_path[MAX_PATH];
    STARTUPINFOA startup={sizeof(startup)};PROCESS_INFORMATION process={0};
    SECURITY_ATTRIBUTES inherit={sizeof(inherit),NULL,TRUE};HANDLE output=NULL;
    DWORD length,exit_code=STILL_ACTIVE;FILE *report;
    length=GetEnvironmentVariableA("MVDM_OBSERVER_MANAGEMENT_CLOSE_TOOL",tool,sizeof(tool));
    if(!length || length>=sizeof(tool) || !frontend)return FALSE;
    if(snprintf(command,sizeof(command),"\"%s\" --close-node 1 %lu",tool,frontend)<0)return FALSE;
    snprintf(output_path,sizeof(output_path),"%s.caf-close.txt",report_path);
    output=CreateFileA(output_path,GENERIC_WRITE,FILE_SHARE_READ,&inherit,CREATE_ALWAYS,
                       FILE_ATTRIBUTE_NORMAL,NULL);
    if(output==INVALID_HANDLE_VALUE)return FALSE;
    startup.dwFlags=STARTF_USESTDHANDLES;startup.hStdInput=GetStdHandle(STD_INPUT_HANDLE);
    startup.hStdOutput=output;startup.hStdError=output;
    if(!CreateProcessA(NULL,command,NULL,NULL,TRUE,CREATE_NO_WINDOW,NULL,NULL,&startup,&process)) {
        CloseHandle(output);return FALSE;
    }
    if(WaitForSingleObject(process.hProcess,15000)!=WAIT_OBJECT_0) {
        TerminateProcess(process.hProcess,ERROR_TIMEOUT);
        WaitForSingleObject(process.hProcess,1000);
    }
    GetExitCodeProcess(process.hProcess,&exit_code);
    CloseHandle(process.hThread);CloseHandle(process.hProcess);CloseHandle(output);
    snprintf(path,sizeof(path),"%s.caf.txt",report_path);
    report=fopen(path,"a");if(!report)return FALSE;
    fprintf(report,"management-console-close-exit=0x%08lx\n",exit_code);
    fclose(report);return exit_code==ERROR_SUCCESS;
}

/* Require a newly written character immediately before the current cursor.
 * The parent can print its prompt after injection, moving the cursor away
 * from the pre-injection location.  Comparing with a screen snapshot prevents
 * a pre-existing character from being mistaken for echo. */
static BOOL observer_console_char_echoes(HANDLE input,HANDLE output,char value,
                                         DWORD timeout_ms,BOOL *visible_out,
                                         COORD *position_out)
{
    INPUT_RECORD records[2]={0};CONSOLE_SCREEN_BUFFER_INFO before,after;DWORD written,count,screen_size;
    CHAR cell='\0',*screen;ULONGLONG deadline; COORD origin={0,0};
    if(!visible_out || !GetConsoleScreenBufferInfo(output,&before))return FALSE;
    if(before.dwSize.X<=0 || before.dwSize.Y<=0)return FALSE;
    screen_size=(DWORD)before.dwSize.X*(DWORD)before.dwSize.Y;
    screen=(CHAR *)malloc(screen_size);
    if(!screen)return FALSE;
    if(!ReadConsoleOutputCharacterA(output,screen,screen_size,origin,&count) || count!=screen_size) {
        free(screen);return FALSE;
    }
    if(position_out)*position_out=before.dwCursorPosition;
    /* Use the same Console-record facts as the normal observer writer.
     * A lower-case ASCII value is not itself a virtual-key code, and omitting
     * NumLock makes this synthetic diagnostic a different input stream from
     * the test's normal keyboard fixture. */
    records[0].EventType=KEY_EVENT;records[0].Event.KeyEvent.bKeyDown=TRUE;
    records[0].Event.KeyEvent.wRepeatCount=1;
    records[0].Event.KeyEvent.wVirtualKeyCode=(WORD)toupper((unsigned char)value);
    records[0].Event.KeyEvent.wVirtualScanCode=(value=='q' || value=='Q') ? 0x10 : 0;
    records[0].Event.KeyEvent.uChar.AsciiChar=value;
    records[0].Event.KeyEvent.dwControlKeyState=NUMLOCK_ON;
    records[1]=records[0];records[1].Event.KeyEvent.bKeyDown=FALSE;
    if(observer_pty_input) {
        if(!observer_pty_write(&value,1)){free(screen);return FALSE;}
    } else if(!WriteConsoleInputA(input,records,2,&written) || written!=2){free(screen);return FALSE;}
    deadline=GetTickCount64()+timeout_ms;*visible_out=FALSE;
    do {
        if(GetConsoleScreenBufferInfo(output,&after) &&
           after.dwSize.X==before.dwSize.X && after.dwSize.Y==before.dwSize.Y) {
            COORD pos=after.dwCursorPosition;
            if(pos.X>0) --pos.X;
            else if(pos.Y>0) {--pos.Y;pos.X=after.dwSize.X-1;}
            else continue;
            if(screen[(DWORD)pos.Y*(DWORD)before.dwSize.X+(DWORD)pos.X]!=value &&
               ReadConsoleOutputCharacterA(output,&cell,1,pos,&count) &&
               count==1 && cell==value) {
                *visible_out=TRUE;if(position_out)*position_out=pos;free(screen);return TRUE;
            }
        }
        Sleep(20);
    } while(GetTickCount64()<deadline);
    free(screen);
    return TRUE;
}

static BOOL observer_console_enter(HANDLE input)
{
    INPUT_RECORD records[2]={0};DWORD written;
    if(observer_pty_input)return observer_pty_write("\r",1);
    records[0].EventType=KEY_EVENT;records[0].Event.KeyEvent.bKeyDown=TRUE;
    records[0].Event.KeyEvent.wRepeatCount=1;records[0].Event.KeyEvent.wVirtualKeyCode=VK_RETURN;
    records[0].Event.KeyEvent.wVirtualScanCode=0x1c;
    records[0].Event.KeyEvent.uChar.AsciiChar='\r';
    records[0].Event.KeyEvent.dwControlKeyState=NUMLOCK_ON;
    records[1]=records[0];records[1].Event.KeyEvent.bKeyDown=FALSE;
    return WriteConsoleInputA(input,records,2,&written) && written==2;
}

static BOOL observer_console_cell_is(HANDLE output,COORD position,char value)
{
    CHAR cell='\0';DWORD count=0;
    return ReadConsoleOutputCharacterA(output,&cell,1,position,&count) &&
        count==1 && cell==value;
}
/* Multiple independent frontends can share this desktop.  Resolve every
 * subsequent observation against the PID authenticated at CAI entry. */
static HWND find_window_by_pid(DWORD owner_pid, BOOL visible_only)
{
    HWND window=NULL;
    DWORD pid;
    while ((window=FindWindowExW(NULL,window,L"LibKvmWindow",NULL)) != NULL) {
        pid=0;
        if(GetWindowThreadProcessId(window,&pid) && pid==owner_pid &&
                (!visible_only || IsWindowVisible(window))) return window;
    }
    return NULL;
}

static HWND find_scripted_window(void)
{
    return find_window_by_pid(scripted_window_frontend,TRUE);
}

static HWND scripted_input_window(void)
{
    HWND window=NULL;
    ULONGLONG deadline=GetTickCount64()+5000;
    /* Each handoff may recreate the Window, but not its frontend owner.
     * This is private-desktop observation only, never global input. */
    if(!scripted_window_frontend)return NULL;
    do {
        window=find_scripted_window();
        if(window)break;
        Sleep(10);
    } while(GetTickCount64()<deadline);
    return window;
}
static DWORD scripted_window_key_messages, scripted_window_enters;
static const char *scripted_key_failure = "none";
static DWORD scripted_key_error;
static UINT scripted_key_message;
static WORD scripted_key_virtual;
/* SendMessage does not update a foreign thread's keyboard-state table.
 * Share only this owned private-desktop UI queue, then supply the same
 * explicit modifier/toggle facts as the Console INPUT_RECORD fixture.
 * No global SendInput, physical focus, guest write or production hook. */
static BOOL send_window_keyboard_message(HWND window, UINT message,
    WPARAM key, LPARAM bits, DWORD control, WORD virtual_key, BOOL down)
{
    char desktop[96]; DWORD needed, pid = 0, thread;
    BYTE saved[256], state[256] = {0}; MSG pending;
    DWORD_PTR result; BOOL sent = FALSE;
    scripted_key_message = message;
    scripted_key_virtual = virtual_key;
    scripted_key_failure = "window-owner";
    thread = GetWindowThreadProcessId(window, &pid);
    if (!thread || pid != scripted_window_frontend ||
        !GetUserObjectInformationA(GetThreadDesktop(GetCurrentThreadId()),
            UOI_NAME, desktop, sizeof(desktop), &needed) ||
        (strncmp(desktop, "NTVDMConsoleTest-", 17) &&
         !GetEnvironmentVariableA("MVDM_OBSERVER_CAF_OWNED_CONSOLE",NULL,0))) return FALSE;
    (void)PeekMessageW(&pending, NULL, 0, 0, PM_NOREMOVE);
    scripted_key_failure = "attach-input";
    if (!GetKeyboardState(saved) ||
        !AttachThreadInput(GetCurrentThreadId(), thread, TRUE)) return FALSE;
    state[VK_NUMLOCK] = (control & NUMLOCK_ON) ? 1 : 0;
    state[VK_CAPITAL] = (control & CAPSLOCK_ON) ? 1 : 0;
    state[VK_SCROLL] = (control & SCROLLLOCK_ON) ? 1 : 0;
    if (control & SHIFT_PRESSED) state[VK_SHIFT] = state[VK_LSHIFT] = 0x80;
    if (control & LEFT_CTRL_PRESSED) state[VK_CONTROL] = state[VK_LCONTROL] = 0x80;
    if (control & RIGHT_CTRL_PRESSED) state[VK_CONTROL] = state[VK_RCONTROL] = 0x80;
    if (control & LEFT_ALT_PRESSED) state[VK_MENU] = state[VK_LMENU] = 0x80;
    if (control & RIGHT_ALT_PRESSED) state[VK_MENU] = state[VK_RMENU] = 0x80;
    if (virtual_key < 256 && down) state[virtual_key] |= 0x80;
    /* Explicit negative diagnostic: prove uncontrolled Caps reproduces the
     * strict echo failure before Enter; never enabled by normal matrices. */
    if (GetEnvironmentVariableA("MVDM_OBSERVER_WINDOW_CAPS_DIAGNOSTIC",NULL,0))
        state[VK_CAPITAL] = 1;
    scripted_key_failure = "send-message";
    SetLastError(ERROR_SUCCESS);
    if (SetKeyboardState(state))
        sent = SendMessageTimeoutW(window, message, key, bits,
            SMTO_ABORTIFHUNG, 3000, &result) != 0;
    scripted_key_error = GetLastError();
    if (!AttachThreadInput(GetCurrentThreadId(), thread, FALSE)) {
        scripted_key_failure = "detach-input";
        scripted_key_error = GetLastError(); sent = FALSE;
    }
    if (!SetKeyboardState(saved)) {
        scripted_key_failure = "restore-state";
        scripted_key_error = GetLastError(); sent = FALSE;
    }
    if (sent) {
        scripted_key_failure = "none";
        ++scripted_window_key_messages;
        if (message == WM_KEYDOWN && virtual_key == VK_RETURN && down)
            ++scripted_window_enters;
    }
    return sent;
}
static BOOL write_window_key_records(const INPUT_RECORD *records,DWORD count)
{
    HWND window=scripted_input_window();DWORD index;
    if(!window)return FALSE;
    for(index=0;index<count;++index) {
        const KEY_EVENT_RECORD *key=&records[index].Event.KeyEvent;
        LPARAM bits=1|((LPARAM)key->wVirtualScanCode<<16);
        if(records[index].EventType!=KEY_EVENT)return FALSE;
        if(key->dwControlKeyState&ENHANCED_KEY)bits|=(LPARAM)1<<24;
        if(!key->bKeyDown)bits|=(LPARAM)0xc0000000;
        if(!send_window_keyboard_message(window,key->bKeyDown ? WM_KEYDOWN : WM_KEYUP,
            key->wVirtualKeyCode,bits,key->dwControlKeyState,
            key->wVirtualKeyCode,key->bKeyDown))return FALSE;
    }
    return TRUE;
}
static HANDLE scripted_target_process;
/* Only the test DOS program that owns the foreground prompt writes ready_path.
 * Its visible text in the active Console is checked separately after this chord. */
static BOOL fullscreen_prompt_chord(const char *ready_path,const char *token)
{
    INPUT_RECORD keys[4]={0};
    HWND window;
    BOOL sent;
    ULONGLONG deadline;
    unsigned i;
    if(!wait_for_report_marker_after(ready_path,token,0,20000))return FALSE;
    deadline=GetTickCount64()+5000;
    do {
        window=find_owned_kvm_window();
        if(window && IsWindowVisible(window))break;
        Sleep(25);
    } while(GetTickCount64()<deadline);
    if(!window || !IsWindowVisible(window))return FALSE;
    GetWindowThreadProcessId(window,&scripted_window_frontend);
    for(i=0;i<4;++i){
        KEY_EVENT_RECORD *key=&keys[i].Event.KeyEvent;
        BOOL alt=i==0 || i==3;
        keys[i].EventType=KEY_EVENT;
        key->bKeyDown=i<2;
        key->wRepeatCount=1;
        key->wVirtualKeyCode=alt ? VK_MENU : VK_RETURN;
        key->wVirtualScanCode=alt ? 0x38 : 0x1c;
        key->dwControlKeyState=i==3 ? 0 : LEFT_ALT_PRESSED;
    }
    sent=write_window_key_records(keys,4);
    scripted_window_frontend=0;
    return sent;
}
/* Verify the rendered mode of this observer's owned frontend, not key delivery. */
static BOOL wait_roundtrip_surface(BOOL graphics)
{
    ULONGLONG deadline=GetTickCount64()+20000;
    HWND window;
    DWORD pid;
    BOOL visible,text,bitmap;
    do {
        observed_window_frame frame;
        window=find_owned_kvm_window();
        visible=window && IsWindowVisible(window);
        pid=0;
        text=bitmap=FALSE;
        if(window)GetWindowThreadProcessId(window,&pid);
        if(visible) {
            HANDLE process=OpenProcess(PROCESS_VM_READ|SYNCHRONIZE,FALSE,pid);
            if(process) {
                if(observer_window_frame_read(process,window,&frame)) {
                    text=frame.frame.text!=NULL;
                    bitmap=frame.frame.graphics!=NULL;
                }
                CloseHandle(process);
            }
            if(graphics ? bitmap : text){scripted_window_frontend=pid;return TRUE;}
        }
        Sleep(25);
    } while(GetTickCount64()<deadline);
    fprintf(stderr,"roundtrip-surface expected=%s hwnd=%p visible=%d pid=%lu text=%d graphics=%d\n",
        graphics ? "graphics" : "text",(void *)window,visible,pid,text,bitmap);
    return FALSE;
}
static BOOL roundtrip_key(WORD key)
{
    INPUT_RECORD records[2]={0};
    records[0].EventType=records[1].EventType=KEY_EVENT;
    records[0].Event.KeyEvent.bKeyDown=TRUE;
    records[0].Event.KeyEvent.wRepeatCount=1;
    records[0].Event.KeyEvent.wVirtualKeyCode=key;
    records[0].Event.KeyEvent.wVirtualScanCode=(WORD)MapVirtualKeyA(key,MAPVK_VK_TO_VSC);
    records[1]=records[0];records[1].Event.KeyEvent.bKeyDown=FALSE;
    return write_window_key_records(records,2);
}
static BOOL roundtrip_start(const char *install,DWORD startup_budget_ms)
{
    char path[MAX_PATH];
    ULONGLONG started=GetTickCount64();
    BOOL ready;
    snprintf(path,sizeof(path),"%s\\PATCH\\WINDOW.BIN",install);
    ready=wait_for_report_marker_after(path,"WND1",0,startup_budget_ms);
    record_performance("roundtrip-start","guest-window",GetTickCount64()-started,ready);
    if(!ready)return FALSE;
    started=GetTickCount64();
    ready=wait_roundtrip_surface(TRUE);
    record_performance("roundtrip-start","graphics-surface",GetTickCount64()-started,ready);
    if(!ready)return FALSE;
    started=GetTickCount64();
    ready=roundtrip_key('W');
    record_performance("roundtrip-start","window-key-w",GetTickCount64()-started,ready);
    return ready;
}
static BOOL roundtrip_return(const char *install,const char *report_path)
{
    char ready[MAX_PATH],receipt[MAX_PATH],path[MAX_PATH];FILE *report;HWND window;
    snprintf(ready,sizeof(ready),"%s\\PATCH\\FULL.RUN",install);
    snprintf(receipt,sizeof(receipt),"%s\\PATCH\\RETURN.KEY",install);
    if(!wait_roundtrip_surface(FALSE) || !fullscreen_prompt_chord(ready,"READY") ||
       !wait_roundtrip_surface(TRUE))return FALSE;
    snprintf(path,sizeof(path),"%s\\PATCH\\RETURN.REQ",install);
    report=fopen(path,"w");if(!report)return FALSE;
    if(fclose(report))return FALSE;
    snprintf(path,sizeof(path),"%s\\PATCH\\RETURN.FOC",install);
    if(!wait_for_report_marker_after(path,"WND1",0,20000) || !roundtrip_key('R') ||
       !wait_for_report_marker_after(receipt,"READY",0,20000))return FALSE;
    window=find_owned_kvm_window();
    if(!window || !fullscreen_prompt_chord(ready,"READY") ||
       !wait_roundtrip_surface(FALSE) || !IsWindowVisible(window) ||
       find_owned_kvm_window()!=window)return FALSE;
    snprintf(path,sizeof(path),"%s.roundtrip.txt",report_path);
    report=fopen(path,"w");if(!report)return FALSE;
    fprintf(report,"window-input=1 fullscreen-text=1 returned-window-input=1 second-fullscreen=1 same-window=1\n");
    /* Diagnostic control: preserve both transitions, retire the child windowed. */
    if(GetEnvironmentVariableA("NTVDM_TEST_RETIRE_WINDOWED",NULL,0)) {
        if(!fullscreen_prompt_chord(ready,"READY") || !wait_roundtrip_surface(TRUE)) {
            fclose(report);return FALSE;
        }
        fprintf(report,"diagnostic-retire-windowed=1\n");
    }
    return fclose(report)==0;
}
static BOOL milestone_input;
static BOOL caps_echo_rejected;
static unsigned milestone_waits;
static ULONGLONG milestone_wait_ms;

static BOOL wait_input_milestone(HANDLE output, const char *echo,
                                const char *contains, const char *absent,
                                BOOL allow_exit)
{
    ULONGLONG started = GetTickCount64();
    ULONGLONG deadline = started + OBSERVATION_INPUT_READY_TIMEOUT_MS;
    BOOL completed = FALSE;
    observer_text_view last_view={0};
    unsigned readable=0;
    ++milestone_waits;
    do {
        observer_text_view view;
        HWND window = NULL;
        if (scripted_target_process &&
            WaitForSingleObject(scripted_target_process, 0) == WAIT_OBJECT_0)
            { completed = allow_exit; break; }
        /* This wait already has its own deadline/death handle. Do not nest
         * the five-second input-window lookup after the final Window closed. */
        if (scripted_window_frontend) {
            window = find_scripted_window();
        }
        if ((!scripted_window_frontend || window) && observer_text_read(output, window,
                scripted_window_frontend, &view)) {
            last_view=view;++readable;
            if (
            (!echo || observer_prompt_echo(&view, echo)) &&
            (!contains || observer_view_contains(&view, contains)) &&
            (!absent || !observer_view_contains(&view, absent))) { completed = TRUE; break; }
            /* A committed wrong-case line is decisive only after the ordinary
             * exact matcher rejected it. Partial or stale input must still wait. */
            if (window && echo && !strcmp(echo, "ver") &&
                GetEnvironmentVariableA("MVDM_OBSERVER_WINDOW_CAPS_DIAGNOSTIC", NULL, 0) &&
                observer_prompt_echo(&view, "VER")) {
                caps_echo_rejected = TRUE;
                break;
            }
        }
        /* Observation cadence, not unconditional keyboard/command delay. */
        if (scripted_target_process) {
            DWORD result = WaitForSingleObject(scripted_target_process, 10);
            if (result == WAIT_OBJECT_0) { completed = allow_exit; break; }
            if (result != WAIT_TIMEOUT) break;
        } else Sleep(10);
    } while (GetTickCount64() < deadline);
    milestone_wait_ms += GetTickCount64() - started;
    record_performance(contains ? "visible-text" : "prompt-echo",
        contains ? contains : echo, GetTickCount64() - started, completed);
    if(!completed) {
        fprintf(stderr,"milestone failed expected=%s readable=%u cursor=%d,%d\n",
            contains ? contains : (echo ? echo : ""),readable,
            last_view.cursor_column,last_view.cursor_row);
        for(unsigned row=0;row<last_view.rows;++row)
            fprintf(stderr,"%.*s\n",(int)last_view.columns,
                last_view.cells+row*last_view.columns);
    }
    return completed;
}

static BOOL write_console_input_text(HANDLE input, const char *text, DWORD line_delay_ms,
                                     HANDLE output, const char *report)
{
    const char *cursor;
    unsigned line = 0;
    char echo[OBSERVER_TEXT_COLUMNS + 1] = {0};
    unsigned echoed = 0;
    BOOL observed = milestone_input && line_delay_ms != 0;
    BOOL typeahead = !line_delay_ms && GetEnvironmentVariableA("MVDM_OBSERVER_TYPEAHEAD",NULL,0);
    unsigned burst = 0;
    char prefix[64];
    DWORD rounds=report ? GetEnvironmentVariableA("MVDM_OBSERVER_ROUND_PREFIX",prefix,sizeof(prefix)) : 0;
    if(rounds>=sizeof(prefix))return FALSE;

    if (input == NULL || input == INVALID_HANDLE_VALUE || text == NULL)
        return FALSE;
    if(observer_pty_input && !scripted_window_frontend && !line_delay_ms)
        return observer_pty_write(text,(DWORD)strlen(text));
    for (cursor = text; *cursor != '\0'; ++cursor) {
        INPUT_RECORD records[4];
        DWORD written = 0;
        DWORD record_count = 2;
        char character = *cursor == '\n' ? '\r' : *cursor;
        WORD key_code;
        WORD scan_code;
        /* `nt_event.c` starts a DOS boot with ToggleKeyState set to
         * NUMLOCK_ON.  A normal unmodified letter delivered by this fixed
         * Console must carry that same toggle bit: otherwise the original
         * SyncToggleKeys path first synthesizes a NumLock transition ahead of
         * the requested key.  This is Console-record fidelity, not a guest
         * state mutation. */
        DWORD control_state = NUMLOCK_ON;
        BOOL shifted;
        BOOL controlled;

        /* A new outer launch acquires a new Raw lease. Never start typing
         * into the batch parent's cooked queue between two leases. */
        if(rounds && (cursor==text || cursor[-1]=='\r')){
            char marker[96];
            snprintf(marker,sizeof(marker),"%s%u-READY",prefix,line+1);
            if(!wait_input_milestone(output,"",marker,NULL,FALSE))return FALSE;
        }
        if (!set1_key_for_ascii(character, &key_code, &scan_code,
                                &control_state))
            return FALSE;
        shifted = (control_state & SHIFT_PRESSED) != 0;
        controlled = (control_state & LEFT_CTRL_PRESSED) != 0;
        /* SendMessage does not set the target UI thread's physical Ctrl
         * state. Do not pretend an injected Window chord is a real one. */
        if (scripted_window_frontend && controlled) return FALSE;
        memset(records, 0, sizeof(records));
        if (shifted || controlled) {
            records[0].EventType = KEY_EVENT;
            records[0].Event.KeyEvent.bKeyDown = TRUE;
            records[0].Event.KeyEvent.wRepeatCount = 1;
            records[0].Event.KeyEvent.wVirtualKeyCode = controlled ? VK_CONTROL : VK_SHIFT;
            records[0].Event.KeyEvent.wVirtualScanCode = controlled ? 0x1d : 0x2a;
            records[0].Event.KeyEvent.dwControlKeyState = control_state;
            records[1] = records[0];
            records[1].Event.KeyEvent.wVirtualKeyCode = key_code;
            records[1].Event.KeyEvent.wVirtualScanCode = scan_code;
            records[1].Event.KeyEvent.uChar.AsciiChar = character;
            records[2] = records[1];
            records[2].Event.KeyEvent.bKeyDown = FALSE;
            records[3] = records[0];
            records[3].Event.KeyEvent.bKeyDown = FALSE;
            records[3].Event.KeyEvent.dwControlKeyState = NUMLOCK_ON;
            record_count = ARRAYSIZE(records);
        } else {
            records[0].EventType = KEY_EVENT;
            records[0].Event.KeyEvent.bKeyDown = TRUE;
            records[0].Event.KeyEvent.wRepeatCount = 1;
            records[0].Event.KeyEvent.wVirtualKeyCode = key_code;
            records[0].Event.KeyEvent.wVirtualScanCode = scan_code;
            records[0].Event.KeyEvent.uChar.AsciiChar = character;
            records[0].Event.KeyEvent.dwControlKeyState = control_state;
            records[1] = records[0];
            records[1].Event.KeyEvent.bKeyDown = FALSE;
        }
        if(scripted_window_frontend) {
            if(shifted) {
                HWND window=scripted_input_window();
                /* Exercise the public character-input route for shifted ASCII.
                 * The library owns its synthesized physical chord. This is
                 * not proof of real UI-thread Shift state or physical focus. */
                if(!window || !send_window_keyboard_message(window,WM_CHAR,
                    (unsigned char)character,1,NUMLOCK_ON,0,FALSE))return FALSE;
            } else if(!write_window_key_records(records,record_count))return FALSE;
        } else if (!WriteConsoleInputA(input, records, record_count, &written) ||
            written != record_count) return FALSE;
        if (observed) {
            if (character == '\r') {
                BOOL editor = !_stricmp(echo,"edit") || !_stricmp(echo,"edit.com");
                BOOL native_editor = cursor[1] == '\x11';
                /* The first-line event below holds a live guest open. Only
                 * after its release can that command return to the prompt. */
                BOOL gated = !line && report && GetEnvironmentVariableA(
                    "MVDM_OBSERVER_AFTER_FIRST_LINE_EVENT",NULL,0);
                /* Preserve application readiness even for the final line.
                 * Only the final ordinary prompt belongs to the outer wait;
                 * intermediate commands still acknowledge before more input. */
                if (!echoed || ((cursor[1] || editor) && !gated && !wait_input_milestone(output,
                    editor || native_editor ? NULL : "",
                    native_editor ? "[UTF-8]" : editor ? "Untitled" : NULL, NULL,
                    !editor && !native_editor))) return FALSE;
                echoed = 0; echo[0] = 0;
            } else if (character == '\x11') {
                if (!wait_input_milestone(output,"",NULL,NULL,FALSE)) return FALSE;
                echoed = 1; /* Ctrl+Q returns to CMD without echoing. */
            } else {
                if (echoed >= OBSERVER_TEXT_COLUMNS || (unsigned char)character < 32) return FALSE;
                echo[echoed++] = character; echo[echoed] = 0;
                /* Keep each burst below the DOS keyboard buffer capacity. Check
                 * actual full echo before another chunk or Enter. Missing
                 * keys fail the test, never re-inject/retry to conceal loss. */
                if ((echoed % 8 == 0 || cursor[1] == '\r' || cursor[1] == '\n' || !cursor[1]) &&
                    !wait_input_milestone(output,echo,NULL,NULL,FALSE)) return FALSE;
            }
        } else {
            /* Typeahead sends pairs without waiting for a prompt, including
             * across worker transitions. Keep a snapshot for every Enter. */
            if (typeahead) {
                if (++burst == 2 || character == '\r') {
                    Sleep(TYPEAHEAD_PAIR_INTERVAL_MS);
                    burst = 0;
                }
            } else if (!rounds && (!milestone_input || report)) Sleep(OBSERVATION_KEY_EVENT_INTERVAL_MS);
            if (character == '\r' && line_delay_ms) Sleep(line_delay_ms);
        }
        if (character == '\r' && report) {
            char path[MAX_PATH];
            snprintf(path, sizeof(path), "%s.line-%02u", report, ++line);
            write_console_snapshot(output, path);
            if(line==1) {
                char event_name[160];
                DWORD named=GetEnvironmentVariableA("MVDM_OBSERVER_AFTER_FIRST_LINE_EVENT",
                    event_name,sizeof(event_name));
                if(named || GetEnvironmentVariableA("MVDM_OBSERVER_WAIT_PROMPT_AFTER_FIRST_LINE",NULL,0)) {
                    if(named) {
                        if(named>=sizeof(event_name))return FALSE;
                        HANDLE gate=OpenEventA(SYNCHRONIZE,FALSE,event_name);
                        DWORD waited=gate ? WaitForSingleObject(gate,30000) : WAIT_FAILED;
                        if(gate)CloseHandle(gate);
                        if(waited!=WAIT_OBJECT_0)return FALSE;
                    }
                    /* Send the remaining commands only after a fresh empty
                     * prompt, not into a native target's retained input. */
                    DWORD began=GetTickCount(); BOOL prompt=FALSE;
                    do {
                        CONSOLE_SCREEN_BUFFER_INFO info; char row[1025]; DWORD got;
                        BOOL opened;
                        HANDLE current=observer_open_active_output(output,&opened);
                        if(GetConsoleScreenBufferInfo(current,&info) && info.dwSize.X<1025) {
                            COORD pos={0,info.dwCursorPosition.Y};
                            if(ReadConsoleOutputCharacterA(current,row,info.dwSize.X,pos,&got)) {
                                char *end; row[got]=0; end=strchr(row,'>');
                                if(got>2 && row[1]==':' && end &&
                                    strspn(end+1," ")==strlen(end+1))prompt=TRUE;
                            }
                        }
                        if(opened)CloseHandle(current);
                        if(!prompt)Sleep(25);
                    } while(!prompt && GetTickCount()-began<30000);
                    if(!prompt)return FALSE;
                }
            }
        }
        /* A Console input queue is asynchronous.  Once the original DOS line
         * input boundary has been observed, this deliberately tiny two-line
         * sequence is ordinary queued Console input; it is not paced against
         * individual device callbacks because that would manufacture a host
         * acknowledgement contract that neither Console nor SoftPC offers.
         * Its result is the source-owned command output and final process
         * exit observed by the caller. */
    }
    return TRUE;
}

/* A callback installation (stage 8) can itself cause an older mouse callback
 * to return.  Attribute an observation record only when its source-owned IRQ
 * queue stage precedes its callback-return stage in the report tail. */
static BOOL wait_for_mouse_roundtrip_after(const char *path,
                                           DWORD start_offset,
                                           DWORD timeout_ms)
{
    DWORD started_at = GetTickCount();
    char buffer[65537];

    if (path == NULL) return FALSE;
    for (;;) {
        HANDLE file = CreateFileA(path, GENERIC_READ,
                                  FILE_SHARE_READ | FILE_SHARE_WRITE,
                                  NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL,
                                  NULL);
        if (file != INVALID_HANDLE_VALUE) {
            DWORD size = GetFileSize(file, NULL);
            if (size != INVALID_FILE_SIZE && size > start_offset) {
                DWORD remaining = size - start_offset;
                DWORD to_read = remaining < (DWORD)(sizeof(buffer) - 1u) ?
                    remaining : (DWORD)(sizeof(buffer) - 1u);
                DWORD read = 0;
                SetFilePointer(file, (LONG)start_offset, NULL, FILE_BEGIN);
                if (ReadFile(file, buffer, to_read, &read, NULL)) {
                    char *queued;
                    buffer[read] = '\0';
                    queued = strstr(buffer, "MVDM-MOUSE stage=2");
                    if (queued != NULL && strstr(queued,
                            "MVDM-MOUSE stage=7") != NULL) {
                        CloseHandle(file);
                        return TRUE;
                    }
                }
            }
            CloseHandle(file);
        }
        if ((DWORD)(GetTickCount() - started_at) >= timeout_ms) return FALSE;
        Sleep(25u);
    }
}

/* Feed an ordinary public Console mouse sequence through the same CONIN$
 * queue and original event worker as physical conhost input. The observer
 * accepts a record only after the original queue and callback-return stages
 * prove it was delivered; it does not assume a wall-clock startup boundary. */
static BOOL write_console_mouse_sequence(HANDLE input, const char *report_path)
{
    const DWORD buttons[] = { 0u, FROM_LEFT_1ST_BUTTON_PRESSED,
        FROM_LEFT_1ST_BUTTON_PRESSED, 0u };
    const DWORD flags[] = { MOUSE_MOVED, 0u, MOUSE_MOVED, 0u };
    const SHORT x[] = { 26, 26, 54, 54 };
    const SHORT y[] = { 11, 11, 21, 21 };
    DWORD index;

    if (input == NULL || input == INVALID_HANDLE_VALUE || report_path == NULL)
        return FALSE;
    Sleep(500u);
    for (index = 0u; index < ARRAYSIZE(buttons); ++index) {
        DWORD attempt;
        for (attempt = 0u; attempt != 3u; ++attempt) {
            INPUT_RECORD record;
            DWORD written = 0u;
            DWORD report_offset = report_size_bytes(report_path);

            memset(&record, 0, sizeof(record));
            record.EventType = MOUSE_EVENT;
            record.Event.MouseEvent.dwMousePosition.X = x[index];
            record.Event.MouseEvent.dwMousePosition.Y = y[index];
            record.Event.MouseEvent.dwButtonState = buttons[index];
            record.Event.MouseEvent.dwEventFlags = flags[index];
            if (!WriteConsoleInputA(input, &record, 1u, &written) || written != 1u)
                return FALSE;
            if (wait_for_mouse_roundtrip_after(report_path, report_offset,
                    OBSERVATION_KEY_DRAIN_TIMEOUT_MS))
                break;
            /* OpenNT itself may discard records during its short render-mode
             * transition.  Do not alter that policy: retry only this external
             * observation record after its bounded source-owned interval. */
            Sleep(500u);
        }
        if (attempt == 3u) return FALSE;
    }
    return TRUE;
}

/* A prompt marker is a complete, idle prompt only when nothing follows its
 * final '>'.  A substring search alone accepts an echoed command such as
 * "O:\\WINNT>run16 command" as the next prompt, then injects the following
 * scripted line while the worker is still taking over input.  Text markers
 * intentionally retain substring semantics; only prompt-shaped markers need
 * this stricter readiness rule. */
static BOOL console_row_has_marker(const char *row, DWORD count,
                                   const char *marker)
{
    const char *found;
    size_t marker_length;
    DWORD index;

    if (marker == NULL) {
        /* This is only the initial outer-CMD gate: no scripted input has
         * been delivered yet, so its historical loose drive-prompt test
         * cannot race a worker handoff.  Some fresh Conhost buffers expose
         * their untouched tail in a form that is not safely comparable as
         * printable cells.  Later explicit prompt markers remain strict. */
        return count > 2 && row[1] == ':' && memchr(row, '>', count) != NULL;
    } else {
        marker_length = strlen(marker);
        found = strstr(row, marker);
        /* DOS canonicalizes drive paths to uppercase; CMD may preserve the
         * on-disk spelling. Compare only complete drive-qualified prompt
         * markers case-insensitively. Text witnesses remain exact. */
        if(found == NULL && marker_length >= 3 && marker[1] == ':' &&
            marker[marker_length - 1] == '>' && marker_length <= count) {
            for(index=0;index<=count-marker_length;++index) {
                if(!_strnicmp(row+index,marker,marker_length)) {
                    found=row+index;break;
                }
            }
        }
        if (found == NULL) return FALSE;
        if (!marker_length || marker[marker_length - 1] != '>') return TRUE;
        found += marker_length;
    }
    index = (DWORD)(found - row);
    /* A newly allocated native Console can expose unpainted cells as NUL,
     * while a normal painted Console returns spaces.  Both mean the prompt
     * is idle; neither may hide a real character after it. */
    while (index < count && (row[index] == ' ' || row[index] == '\0')) ++index;
    return index == count;
}

/* Observe the real COMMAND prompt, not a diagnostic CPU hook. Retiring
 * the INTx observer must not turn source cleanup into a test-only failure. */
static BOOL wait_for_console_prompt(HANDLE output, DWORD timeout_ms,
                                    const char *marker)
{
    DWORD begin=GetTickCount();
    /* The fullscreen probe writes its own fresh FULL.RUN/B.RUN before
     * displaying the marker. Its raw page starts at row zero, while the
     * short ConHost viewport can scroll past that row after the CR/LF. */
    BOOL fullscreen=marker && !strcmp(marker,"S14_DOS_FULLSCREEN_READY") &&
        GetEnvironmentVariableA("MVDM_OBSERVER_FULLSCREEN_READY",NULL,0);
    CPINFO encoding;
    BOOL single_byte=GetCPInfo(GetConsoleOutputCP(),&encoding) && encoding.MaxCharSize==1;
    do {
        CONSOLE_SCREEN_BUFFER_INFO info;
        char page[32769]; DWORD count=0; SHORT y;
        BOOL opened=FALSE;
        HANDLE current=observer_open_active_output(output,&opened);
        if(GetConsoleScreenBufferInfo(current,&info) && info.dwSize.X>2 &&
           info.dwSize.X<=1024) {
            /* COMMAND can paint its prompt before the public Console cursor
             * settles on that row.  Identify the same drive-qualified prompt
             * in the visible buffer instead of treating cursor timing as a
             * guest readiness contract. */
            SHORT bottom=fullscreen?(SHORT)(info.dwSize.Y-1):info.srWindow.Bottom;
            DWORD width=info.dwSize.X;
            for(y=fullscreen?0:info.srWindow.Top;y<=bottom;) {
                COORD pos={0,y};
                DWORD rows=single_byte?min((DWORD)(bottom-y+1),(DWORD)(sizeof(page)-1)/width):1;
                y+=(SHORT)rows;
                if(!ReadConsoleOutputCharacterA(current,page,rows*width,pos,&count) ||
                   count!=rows*width)continue;
                page[count]='\0';
                for(DWORD i=0;i<count;i+=width) {
                    char next=page[i+width];
                    page[i+width]='\0';
                    if(console_row_has_marker(page+i,width,marker)) {
                        if(opened)CloseHandle(current);
                        return TRUE;
                    }
                    page[i+width]=next;
                }
            }
        }
        if(opened)CloseHandle(current);
        Sleep(25);
    } while(GetTickCount()-begin<timeout_ms);
    return FALSE;
}

/* Later scripted inputs must be gated by a new screen state, not merely by a
 * marker which is still visible from an earlier Setup page.  This is test
 * transport only: it neither changes product input timing nor treats an echo
 * as proof that a guest command completed. */
static BOOL console_screen_fingerprint(HANDLE output, DWORD *fingerprint)
{
    CONSOLE_SCREEN_BUFFER_INFO info;
    char row[1025];
    DWORD count, hash = 2166136261u;
    SHORT y;
    BOOL opened=FALSE;
    HANDLE current=observer_open_active_output(output,&opened);

    if (fingerprint == NULL || !GetConsoleScreenBufferInfo(current, &info) ||
        info.dwSize.X < 1 || info.dwSize.X >= (SHORT)sizeof(row)) {
        if(opened)CloseHandle(current);
        return FALSE;
    }
    for (y = info.srWindow.Top; y <= info.srWindow.Bottom; ++y) {
        COORD pos = { 0, y };
        DWORD index;
        if (!ReadConsoleOutputCharacterA(current, row, info.dwSize.X, pos,
                                         &count) || count != (DWORD)info.dwSize.X) {
            if(opened)CloseHandle(current);
            return FALSE;
        }
        for (index = 0; index != count; ++index) {
            hash ^= (unsigned char)row[index];
            hash *= 16777619u;
        }
    }
    hash ^= (WORD)info.dwCursorPosition.X;
    hash *= 16777619u;
    hash ^= (WORD)info.dwCursorPosition.Y;
    hash *= 16777619u;
    *fingerprint = hash;
    if(opened)CloseHandle(current);
    return TRUE;
}

static BOOL wait_for_fresh_console_prompt(HANDLE output, DWORD timeout_ms,
                                          const char *marker, DWORD prior)
{
    DWORD begin = GetTickCount();
    do {
        DWORD current;
        if (console_screen_fingerprint(output, &current) && current != prior &&
            wait_for_console_prompt(output, 0u, marker)) return TRUE;
        Sleep(25u);
    } while (GetTickCount() - begin < timeout_ms);
    return FALSE;
}

/* The original INT 33h entry turns off stream I/O and the host transition
 * enables mouse/window Console records. Observe that public handle state
 * directly: a synthetic diagnostic stage is neither an activation boundary
 * nor a substitute for it. */
static BOOL wait_for_console_mouse_mode(HANDLE input, DWORD *mode_out,
                                        DWORD timeout_ms)
{
    DWORD started_at = GetTickCount();
    DWORD mode;

    if (input == NULL || input == INVALID_HANDLE_VALUE || mode_out == NULL)
        return FALSE;
    do {
        if (GetConsoleMode(input, &mode) &&
            (mode & (ENABLE_MOUSE_INPUT | ENABLE_EXTENDED_FLAGS)) ==
                (ENABLE_MOUSE_INPUT | ENABLE_EXTENDED_FLAGS) &&
            (mode & ENABLE_QUICK_EDIT_MODE) == 0u) {
            *mode_out = mode;
            return TRUE;
        }
        Sleep(20u);
    } while ((DWORD)(GetTickCount() - started_at) < timeout_ms);
    return FALSE;
}

/* Run the same observer on a private desktop when requested. No desktop
 * switch, global input injection or foreground manipulation is performed.
 * Clearing the opt-in in the child's environment prevents recursive launch.
 * This container does not put the product in a kill-on-close Job: lifecycle
 * evidence must describe the product's own completion, not Job teardown. */
/* Dismiss only missing COM-port dialogs belonging to the selected disposable
 * NTVDM image. All other errors remain visible to the test. */
static BOOL CALLBACK ignore_test_serial_warning(HWND window, LPARAM context)
{
    const char *expected = (const char *)context;
    char image[MAX_PATH], message[1024], label[32];
    DWORD pid = 0, size = sizeof(image);
    DWORD_PTR reply;
    HANDLE process;
    HWND text, button;
    unsigned port;
    GetWindowThreadProcessId(window, &pid);
    process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!process) return TRUE;
    if (!QueryFullProcessImageNameA(process, 0, image, &size) ||
        _stricmp(image, expected) != 0) { CloseHandle(process); return TRUE; }
    CloseHandle(process);
    text = GetDlgItem(window, 104);
    button = GetDlgItem(window, 102);
    if (!text || !button || !IsWindowVisible(window) ||
        !IsWindowVisible(button) || !IsWindowEnabled(button)) return TRUE;
    GetWindowTextA(text, message, sizeof(message));
    GetWindowTextA(button, label, sizeof(label));
    if (strcmp(label, "&Ignore") != 0) return TRUE;
    for (port = 1; port <= 4; ++port) {
        char expected_message[128];
        sprintf_s(expected_message, sizeof(expected_message),
                  "The system cannot open COM%u port requested by the application.", port);
        if (strstr(message, expected_message)) {
            BOOL sent = SendMessageTimeoutA(button, BM_CLICK, 0, 0,
                SMTO_ABORTIFHUNG, 1000, &reply) != 0;
            fprintf(stderr, "test-serial-ignore COM%u sent=%u\n", port, sent ? 1u : 0u);
            break;
        }
    }
    return TRUE;
}

/* Only the second observer on its own desktop receives the two output
 * pipes. Its normal launch still gives the tested program CONIN$/CONOUT$. */
static BOOL start_private_child(char *command,DWORD flags,STARTUPINFOA *startup,
                                PROCESS_INFORMATION *child,BOOL stream)
{
    if(!stream)return CreateProcessA(NULL,command,NULL,NULL,FALSE,flags,NULL,NULL,startup,child);
    STARTUPINFOEXA isolated={0};
    SIZE_T bytes=0;
    HANDLE handles[]={GetStdHandle(STD_OUTPUT_HANDLE),GetStdHandle(STD_ERROR_HANDLE),NULL};
    isolated.StartupInfo=*startup;
    isolated.StartupInfo.cb=sizeof(isolated);
    isolated.StartupInfo.dwFlags|=STARTF_USESTDHANDLES;
    isolated.StartupInfo.hStdOutput=handles[0];
    isolated.StartupInfo.hStdError=handles[1];
    for(unsigned i=0;i<2;++i)
        if(GetFileType(handles[i])!=FILE_TYPE_PIPE ||
           !SetHandleInformation(handles[i],HANDLE_FLAG_INHERIT,HANDLE_FLAG_INHERIT))return FALSE;
    InitializeProcThreadAttributeList(NULL,1,0,&bytes);
    isolated.lpAttributeList=malloc(bytes);
    if(!isolated.lpAttributeList)return FALSE;
    BOOL ok=InitializeProcThreadAttributeList(isolated.lpAttributeList,1,0,&bytes);
    if(ok) {
        SECURITY_ATTRIBUTES inherit={sizeof(inherit),NULL,TRUE};
        handles[2]=CreateFileA("NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&inherit,OPEN_EXISTING,0,NULL);
        isolated.StartupInfo.hStdInput=handles[2];
        ok=handles[2]!=INVALID_HANDLE_VALUE &&
            UpdateProcThreadAttribute(isolated.lpAttributeList,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                                      handles,sizeof(handles),NULL,NULL) &&
            CreateProcessA(NULL,command,NULL,NULL,TRUE,flags|EXTENDED_STARTUPINFO_PRESENT,
                           NULL,NULL,&isolated.StartupInfo,child);
        if(handles[2]!=INVALID_HANDLE_VALUE)CloseHandle(handles[2]);
        DeleteProcThreadAttributeList(isolated.lpAttributeList);
    }
    free(isolated.lpAttributeList);
    return ok;
}

static int private_desktop_observer(BOOL stream)
{
    char name[64];
    char target[MAX_PATH];
    char *command;
    HDESK desktop;
    STARTUPINFOA startup = { sizeof(startup) };
    PROCESS_INFORMATION child = { 0 };
    DWORD result = 69;
    DWORD wait;
    char serial_image[MAX_PATH];
    DWORD serial_length;

    sprintf_s(name, sizeof(name), "NTVDMConsoleTest-%lu", GetCurrentProcessId());
    desktop = CreateDesktopA(name, NULL, NULL, 0, GENERIC_ALL, NULL);
    if (!desktop) return 69;
    if (!observer_desktop_path(desktop, target)) { CloseDesktop(desktop); return 69; }
    command = _strdup(GetCommandLineA());
    if (!command) { CloseDesktop(desktop); return 69; }
    startup.lpDesktop = target;
    /* Give the disposable Console a stable initial title, independent of
     * build-path spelling. Title-specific fixtures set their own explicit
     * titles after this baseline; no user's Console is changed. */
    startup.lpTitle = "NTVDM observation";
    startup.dwFlags = STARTF_USESHOWWINDOW;
    startup.wShowWindow = SW_HIDE;
    SetEnvironmentVariableA("MVDM_OBSERVER_PRIVATE_DESKTOP", NULL);
    /* The regular child allocates its own conhost after joining the job.
     * Only early or externally managed paths skip that allocation. */
    DWORD flags = GetEnvironmentVariableA("MVDM_OBSERVER_CLIPBOARD_ACCESS_PROBE", NULL, 0) ||
                  GetEnvironmentVariableA("MVDM_OBSERVER_OWNED_PTY", NULL, 0)
                  ? CREATE_NEW_CONSOLE : DETACHED_PROCESS;
    if (start_private_child(command,flags,&startup,&child,stream)) {
        CloseHandle(child.hThread);
        /* The nested private-desktop controller must outlive the bounded
         * observation it hosts.  Keep a small teardown allowance rather than
         * silently truncating an explicitly permitted diagnostic interval. */
        serial_length = GetEnvironmentVariableA("MVDM_OBSERVER_SERIAL_NTVDM",
                                                serial_image, sizeof(serial_image));
        if (serial_length && serial_length < sizeof(serial_image)) {
            ULONGLONG deadline = GetTickCount64() + PRIVATE_DESKTOP_OBSERVER_TIMEOUT_MS;
            do {
                wait = WaitForSingleObject(child.hProcess, 500);
                if (wait != WAIT_TIMEOUT) break;
                EnumDesktopWindows(desktop, ignore_test_serial_warning, (LPARAM)serial_image);
            } while (GetTickCount64() < deadline);
        } else {
            wait = WaitForSingleObject(child.hProcess,
                                       PRIVATE_DESKTOP_OBSERVER_TIMEOUT_MS);
        }
        if (wait == WAIT_OBJECT_0) GetExitCodeProcess(child.hProcess, &result);
        else {
            /* Test timeout is a failure, never a successful task completion. */
            TerminateProcess(child.hProcess, 69);
            WaitForSingleObject(child.hProcess, 1000);
        }
        CloseHandle(child.hProcess);
    }
    free(command);
    CloseDesktop(desktop);
    return (int)result;
}

/* Test only the runner's Clipboard access before a fixture can change
 * Clipboard contents.  The private-desktop parent above remains responsible
 * for creating and owning the disposable Desktop; this re-executed child
 * opens and closes the Clipboard without reading or changing any format. */
static int clipboard_access_probe(const char *report_path)
{
    FILE *report;
    BOOL opened;
    DWORD open_error = ERROR_SUCCESS;
    DWORD close_error = ERROR_SUCCESS;

    SetLastError(ERROR_SUCCESS);
    opened = OpenClipboard(NULL);
    if (!opened) open_error = GetLastError();
    else if (!CloseClipboard()) close_error = GetLastError();
    if (fopen_s(&report, report_path, "wb") != 0 || !report) return 70;
    fprintf(report, "result=clipboard-access\nopen=%u open-error=%lu close-error=%lu\n",
            opened ? 1u : 0u, (unsigned long)open_error,
            (unsigned long)close_error);
    if (fclose(report) != 0) return 70;
    return opened && close_error == ERROR_SUCCESS ? 0 : 67;
}

static BOOL graphics_window_return(HANDLE input,HANDLE output,const char *report_path)
{
    char desktop[96],path[MAX_PATH];DWORD needed,pid=0,written;
    WCHAR image[MAX_PATH];DWORD image_length=MAX_PATH;
    HWND window=NULL;HANDLE process=NULL;FILE *report;BOOL ok=FALSE;
    ULONGLONG deadline;INPUT_RECORD keys[2]={0};DWORD_PTR result;
    if(!GetUserObjectInformationA(GetThreadDesktop(GetCurrentThreadId()),UOI_NAME,
        desktop,sizeof(desktop),&needed) || strncmp(desktop,"NTVDMConsoleTest-",17))return FALSE;
    snprintf(path,sizeof(path),"%s.graphics.txt",report_path);
    report=fopen(path,"w");if(!report)return FALSE;
    deadline=GetTickCount64()+15000;
    do {
        window=FindWindowW(L"LibKvmWindow",NULL);
        if(window && IsWindowVisible(window))break;
        Sleep(25);
    } while(GetTickCount64()<deadline);
    if(!window || !IsWindowVisible(window))goto done;
    GetWindowThreadProcessId(window,&pid);
    process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,pid);
    if(!process || !QueryFullProcessImageNameW(process,0,image,&image_length))goto done;
    { const WCHAR *name=wcsrchr(image,L'\\');
      if(!name || _wcsicmp(name+1,L"ntcon.exe"))goto done; }
    fprintf(report,"automatic-graphics-window=1 frontend=%lu\n",pid);
    if(!SendMessageTimeoutW(window,WM_CLOSE,0,0,SMTO_ABORTIFHUNG,3000,&result))goto done;
    Sleep(500);
    if(!IsWindowVisible(window) || WaitForSingleObject(process,0)!=WAIT_TIMEOUT)goto done;
    fprintf(report,"graphics-x-keeps-window-and-frontend=1\n");
    if(!SendMessageTimeoutW(window,WM_KEYDOWN,'G',1|(0x22<<16),SMTO_ABORTIFHUNG,3000,&result) ||
       !SendMessageTimeoutW(window,WM_KEYUP,'G',(LPARAM)0xc0220001,SMTO_ABORTIFHUNG,3000,&result))goto done;
    if(!wait_for_console_prompt(output,10000,"S6_GRAPHICS_TEXT_READY"))goto done;
    deadline=GetTickCount64()+5000;
    while(IsWindow(window) && GetTickCount64()<deadline)Sleep(25);
    if(IsWindow(window) || WaitForSingleObject(process,0)!=WAIT_TIMEOUT)goto done;
    fprintf(report,"text-closes-window-frontend-alive=1\n");
    keys[0].EventType=KEY_EVENT;keys[0].Event.KeyEvent.bKeyDown=TRUE;
    keys[0].Event.KeyEvent.wRepeatCount=1;keys[0].Event.KeyEvent.wVirtualKeyCode='T';
    keys[0].Event.KeyEvent.wVirtualScanCode=0x14;keys[0].Event.KeyEvent.uChar.UnicodeChar=L't';
    keys[1]=keys[0];keys[1].Event.KeyEvent.bKeyDown=FALSE;
    ok=WriteConsoleInputW(input,keys,2,&written) && written==2;
done:
    fprintf(report,"result=%s error=%lu\n",ok ? "pass" : "fail",GetLastError());
    if(process)CloseHandle(process);fclose(report);return ok;
}

/* Test-only KVM output injection. The pinned hook runs on frontend's Window
 * thread; protocol, IRQ and guest callback delivery remain production code. */
static BOOL window_mouse_probe(const char *launcher,const char *report_path,BOOL edit_ready)
{
    char desktop[96],dll[MAX_PATH],path[MAX_PATH],image[MAX_PATH],expected[MAX_PATH];
    DWORD needed,pid=0,thread=0,length=MAX_PATH,mode,burst=0,index;
    char burst_text[16];WCHAR acknowledgment_name[96];HANDLE acknowledgment=NULL;
    HWND window=NULL;HANDLE process=NULL;HMODULE module=NULL;HHOOK hook=NULL;
    HOOKPROC procedure;FILE *report=NULL;BOOL ok=FALSE;ULONGLONG deadline;
    if(!GetEnvironmentVariableA("MVDM_OBSERVER_MOUSE_HOOK",dll,sizeof(dll)))return FALSE;
    if(!GetUserObjectInformationA(GetThreadDesktop(GetCurrentThreadId()),UOI_NAME,
        desktop,sizeof(desktop),&needed) || strncmp(desktop,"NTVDMConsoleTest-",17))return FALSE;
    snprintf(path,sizeof(path),"%s.mouse-window.txt",report_path);
    report=fopen(path,"w");if(!report)return FALSE;
    /* The verifier passes a Windows root as argv[2], while a direct probe
     * may pass system32. Pin the sibling frontend from the exact launcher,
     * not a guess at the working/package-directory argument. */
    if(strcpy_s(expected,sizeof(expected),launcher)!=0)goto done;
    {
        char *separator=strrchr(expected,'\\');
        if(!separator)separator=strrchr(expected,'/');
        if(!separator || strcpy_s(separator+1,sizeof(expected)-(size_t)(separator+1-expected),"ntcon.exe")!=0)goto done;
    }
    deadline=GetTickCount64()+15000;
    do {
        window=FindWindowW(L"LibKvmWindow",NULL);
        if(window && IsWindowVisible(window))break;
        Sleep(25);
    } while(GetTickCount64()<deadline);
    if(!window || !IsWindowVisible(window))goto done;
    thread=GetWindowThreadProcessId(window,&pid);
    process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,pid);
    if(!process || !QueryFullProcessImageNameA(process,0,image,&length))goto done;
    /* Compare file identity too, since a SUBST launch can resolve physically. */
    {
        HANDLE a=CreateFileA(expected,0,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,0,NULL);
        HANDLE b=CreateFileA(image,0,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,0,NULL);
        BY_HANDLE_FILE_INFORMATION x,y;BOOL same=FALSE;
        if(a!=INVALID_HANDLE_VALUE && b!=INVALID_HANDLE_VALUE && GetFileInformationByHandle(a,&x) &&
            GetFileInformationByHandle(b,&y))same=x.dwVolumeSerialNumber==y.dwVolumeSerialNumber &&
                x.nFileIndexHigh==y.nFileIndexHigh && x.nFileIndexLow==y.nFileIndexLow;
        if(a!=INVALID_HANDLE_VALUE)CloseHandle(a);if(b!=INVALID_HANDLE_VALUE)CloseHandle(b);
        if(!same)goto done;
    }
    module=LoadLibraryA(dll);if(!module)goto done;
    procedure=(HOOKPROC)GetProcAddress(module,"MouseInputHook");if(!procedure)goto done;
    hook=SetWindowsHookExW(WH_GETMESSAGE,procedure,module,thread);if(!hook)goto done;
    swprintf_s(acknowledgment_name,96,L"Local\\NTVDM-Mouse-Probe-%lu-%lu",pid,thread);
    acknowledgment=CreateEventW(NULL,TRUE,FALSE,acknowledgment_name);
    if(!acknowledgment || GetLastError()==ERROR_ALREADY_EXISTS)goto done;
    /* The graphics guest settles for 40 BIOS ticks before its callback.
     * EDIT is injected only after its actual document-ready milestone. */
    if(!edit_ready)Sleep(3500);
    mode=GetEnvironmentVariableA("MVDM_OBSERVER_MOUSE_RETIRE",NULL,0) ? 0x80000000u : 0;
    if(GetEnvironmentVariableA("MVDM_OBSERVER_MOUSE_BURST",burst_text,sizeof(burst_text))) {
        burst=strtoul(burst_text,NULL,10);
        if(!burst || burst>1000 || (burst&1))goto done;
        mouse_burst_started=GetTickCount64();
        /* Alternating motion has zero net displacement but cannot be treated
         * as a single click. Larger runs deliberately stress the worker FIFO;
         * overflow/fault is a failure, never a reason to lower the assertion. */
        for(index=0;index<burst;++index)
            if(!PostMessageW(window,WM_APP+0x5f0,0,MAKELPARAM((index&1) ? -1 : 1,0)))goto done;
    }
    if(!edit_ready) {
        LPARAM movement=(GetEnvironmentVariableA("MVDM_OBSERVER_MOUSE_MOVE_ONLY",NULL,0) ||
            GetEnvironmentVariableA("MVDM_OBSERVER_MOUSE_CLICK_CENTER",NULL,0)) ?
            MAKELPARAM(160,80) : MAKELPARAM(16,8);
        if(!PostMessageW(window,WM_APP+0x5f0,0,movement))goto done;
        Sleep(250);
        if(!GetEnvironmentVariableA("MVDM_OBSERVER_MOUSE_MOVE_ONLY",NULL,0)) {
            if(!PostMessageW(window,WM_APP+0x5f0,1,0))goto done;
            Sleep(250);
            if(!PostMessageW(window,WM_APP+0x5f0,mode,0))goto done;
        }
    }
    if(GetEnvironmentVariableA("MVDM_OBSERVER_SINK_KEY",NULL,0)) {
        char trace_path[MAX_PATH]; FILE *trace_file=NULL;
        if(GetEnvironmentVariableA("MVDM_CONTINUATION_TRACE",trace_path,sizeof(trace_path))) {
            trace_file=fopen(trace_path,"ab");
            if(trace_file){fputs("TEST-SINK-KEY-BEGIN\n",trace_file);fclose(trace_file);}
        }
        if(!PostMessageW(window,WM_APP+0x5f2,1,0) || !PostMessageW(window,WM_APP+0x5f2,0,0))goto done;
    }
    /* Posting is not consumption. Keep the hook installed until the Window
     * thread accepts every sample and processes this FIFO tail marker. */
    if(!PostMessageW(window,WM_APP+0x5f1,burst+(GetEnvironmentVariableA("MVDM_OBSERVER_SINK_KEY",NULL,0) ? 2 : 0)+(edit_ready ? 0 :
        (GetEnvironmentVariableA("MVDM_OBSERVER_MOUSE_MOVE_ONLY",NULL,0) ? 1 : 3)),0))goto done;
    ok=WaitForSingleObject(acknowledgment,20000)==WAIT_OBJECT_0;
done:
    fprintf(report,"burst-records=%lu\n",burst);
    fprintf(report,"workload=%s\n",edit_ready ? "EDIT-document-movement" : "graphics-guest");
    fprintf(report,"frontend=%lu thread=%lu posted=%s error=%lu\n",pid,thread,ok ? "pass" : "fail",GetLastError());
    fprintf(report,"input-sink-acknowledged=%s\n",ok ? "yes" : "no");
    if(acknowledgment)CloseHandle(acknowledgment);
    if(hook)UnhookWindowsHookEx(hook);if(module)FreeLibrary(module);if(process)CloseHandle(process);
    if(fclose(report)!=0)ok=FALSE;return ok;
}

/* Match check-nesticle-frames.mjs before sending the next Escape. Ignore
 * the animated cursor and sample the same unscaled menu glyphs. */
static BOOL observer_menu_matches(const observed_window_frame *frame,const lib_u32 *pixels,BOOL hidden)
{
    static const BYTE menu[]={
        0x23,0xcc,0x9e,0x02,0xd7,0xf6,0x82,0xbd,0x99,0x63,0xa2,0xe8,0x5a,0x48,0x63,0xc9,
        0x2c,0x09,0x96,0x7f,0x8b,0x7a,0x6b,0x6f,0xcc,0x1e,0x0d,0x4d,0x75,0xa3,0xee,0xae
    };
    BYTE mask[8*160],digest[sizeof(menu)];
    lib_size scale=frame->graphics.width/320;
    if(!scale || frame->graphics.width!=scale*320 || frame->graphics.height!=scale*200)return FALSE;
    for(lib_size y=0;y<8;++y)for(lib_size x=40;x<200;++x) {
        lib_u32 c=pixels[(y*frame->graphics.stride+x)*scale];
        BYTE lit=(BYTE)(((c>>16)&255)>120 && ((c>>8)&255)>120 && (c&255)>120);
        if(hidden && lit)return FALSE;
        mask[y*160+x-40]=lit;
    }
    return hidden || (BCryptHash(BCRYPT_SHA256_ALG_HANDLE,NULL,0,mask,sizeof(mask),digest,sizeof(digest))==0 &&
        !memcmp(digest,menu,sizeof(menu)));
}

/* Capture the actual pinned Window graphics frame, never a parked Console. */
static BOOL observer_capture_window_frame(const BOOL *menu_hidden,unsigned *stable)
{
    HWND window=find_scripted_window(); DWORD pid=0; HANDLE process=NULL;
    observed_window_frame first,second; lib_u32 *pixels=NULL,*verify;
    SIZE_T bytes; BOOL ok=FALSE;
    if(!window || !IsWindowVisible(window))return FALSE;
    GetWindowThreadProcessId(window,&pid);
    if(pid!=scripted_window_frontend || !(process=OpenProcess(PROCESS_VM_READ|SYNCHRONIZE,FALSE,pid)))return FALSE;
    if(!observer_window_frame_read(process,window,&first))goto done;
    if(first.frame.text) {
        kvm_types_text_cell *cells=NULL,*check; lib_size text_bytes;
        if(menu_hidden)goto done;
        if(kvm_base_frame_extent(first.text.text_columns,first.text.text_rows,first.text.stride,
            sizeof(*cells),&text_bytes)!=LIB_STATUS_OK || text_bytes>64u*1024u*1024u ||
            first.text.capacity<text_bytes/sizeof(*cells) || !(cells=malloc(text_bytes*2)))goto done;
        check=(kvm_types_text_cell *)((BYTE *)cells+text_bytes);
        ok=!menu_hidden && observer_read_bytes(process,first.text.cells,cells,text_bytes) &&
            observer_read_bytes(process,first.text.cells,check,text_bytes) && !memcmp(cells,check,text_bytes) &&
            observer_window_frame_read(process,window,&second) && !memcmp(&first,&second,sizeof(first));
        free(cells);
        goto done;
    }
    if(!first.frame.graphics ||
        !first.graphics.width || !first.graphics.height ||
        first.graphics.stride<first.graphics.width ||
        first.graphics.height>SIZE_MAX/first.graphics.stride/sizeof(*pixels))goto done;
    bytes=(SIZE_T)first.graphics.stride*first.graphics.height*sizeof(*pixels);
    if(first.graphics.capacity<bytes/sizeof(*pixels) || bytes>64u*1024u*1024u ||
        !(pixels=malloc(bytes*2)))goto done;
    verify=(lib_u32 *)((BYTE *)pixels+bytes);
    if(!observer_read_bytes(process,first.graphics.pixels,pixels,bytes) ||
        !observer_read_bytes(process,first.graphics.pixels,verify,bytes) ||
        memcmp(pixels,verify,bytes) || !observer_window_frame_read(process,window,&second) ||
        memcmp(&first,&second,sizeof(first)))goto done;
    if(stable)++*stable;
    if(menu_hidden && !observer_menu_matches(&first,pixels,*menu_hidden))goto done;
    ok=TRUE;
done:
    free(pixels);CloseHandle(process);return ok;
}

/* Opt-in graphics startup witness on the observer's private desktop. Reuse
 * frame capture and scoped key delivery; never activate the user's desktop. */
static BOOL observer_graphics_escape_witness(const char *launcher,FILE *record)
{
    char desktop[96],image[MAX_PATH],expected[MAX_PATH],*slash;
    DWORD needed,pid=0,length=sizeof(image); HANDLE process;
    HWND window; INPUT_RECORD keys[2]={0}; BOOL ok=FALSE;
    const char *suffixes[]={"graphics-before","graphics-hidden","graphics-restored"};
    unsigned phase;
    if(!GetUserObjectInformationA(GetThreadDesktop(GetCurrentThreadId()),UOI_NAME,
        desktop,sizeof(desktop),&needed) || strncmp(desktop,"NTVDMConsoleTest-",17) ||
        strlen(launcher)>=sizeof(expected))return FALSE;
    strcpy(expected,launcher);slash=strrchr(expected,'\\');
    if(!slash)slash=strrchr(expected,'/');
    if(!slash)return FALSE;
    strcpy(slash+1,"ntcon.exe");
    window=FindWindowW(L"LibKvmWindow",NULL);
    if(!window || !IsWindowVisible(window))return FALSE;
    GetWindowThreadProcessId(window,&pid);
    process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    if(!process)return FALSE;
    ok=QueryFullProcessImageNameA(process,0,image,&length) && !_stricmp(image,expected);
    CloseHandle(process);if(!ok)return FALSE;
    scripted_window_frontend=pid;
    keys[0].EventType=KEY_EVENT;keys[0].Event.KeyEvent.bKeyDown=TRUE;
    keys[0].Event.KeyEvent.wRepeatCount=1;keys[0].Event.KeyEvent.wVirtualKeyCode=VK_ESCAPE;
    keys[0].Event.KeyEvent.wVirtualScanCode=1;
    keys[1]=keys[0];keys[1].Event.KeyEvent.bKeyDown=FALSE;
    for(phase=0;phase<3;++phase) {
        ULONGLONG deadline;
        unsigned attempts=0,stable=0;
        BOOL hidden=phase==1;
        if(phase && !write_window_key_records(keys,2)) {
            fprintf(record,"%s input=%s error=%lu\n",suffixes[phase],scripted_key_failure,scripted_key_error);
            return FALSE;
        }
        deadline=GetTickCount64()+(phase ? 2500 : 2000);
        do {
            ++attempts;
            ok=observer_capture_window_frame(&hidden,&stable);
            if(!ok)Sleep(25);
        }while(!ok && GetTickCount64()<deadline);
        fprintf(record,"%s attempts=%u stable=%u matched=%d\n",suffixes[phase],attempts,stable,ok);
        if(!ok)return FALSE;
    }
    return TRUE;
}

static BOOL CALLBACK find_dos_error_panel(HWND window, LPARAM found)
{
    char klass[32];
    if (!IsWindowVisible(window) ||
        !GetClassNameA(window, klass, sizeof(klass)) || strcmp(klass, "#32770") ||
        !GetDlgItem(window, 100) || !GetDlgItem(window, 102)) return TRUE;
    *(HWND *)found = window;
    return FALSE;
}

/* C29.COM opens no configured COM medium. The original DOS error panel
 * supplies ID 100 (Terminate) and 102 (Ignore) in nt_uis.h. */
static BOOL observe_dos_error_mouse(HANDLE input, HANDLE output, const char *report_path,
                                   const char *profile, const char *prompt,
                                   const char *runtime)
{
    char desktop[96], path[MAX_PATH];
    DWORD needed, window_thread = 0;
    DWORD_PTR result;
    GUITHREADINFO gui = { sizeof(gui) };
    RECT original_clip, captured_clip, prompt_clip;
    HWND window = NULL, panel = NULL, button;
    BOOL window_mode = strcmp(profile, "console") != 0;
    BOOL capture = !strcmp(profile, "captured") || !strcmp(profile, "terminate");
    BOOL terminate = !strcmp(profile, "terminate");
    BOOL ok = FALSE;
    ULONGLONG deadline;
    FILE *report;
    char command[MAX_PATH];
    const char *phase = "prompt";

    if (!GetUserObjectInformationA(GetThreadDesktop(GetCurrentThreadId()), UOI_NAME,
        desktop, sizeof(desktop), &needed) || strncmp(desktop, "NTVDMConsoleTest-", 17))
        return FALSE;
    snprintf(path, sizeof(path), "%s.dos-dialog.txt", report_path);
    report = fopen(path, "w");
    if (!report) return FALSE;
    if (!wait_for_console_prompt(output, OBSERVATION_INPUT_READY_TIMEOUT_MS, prompt)) goto done;
    if (window_mode) {
        phase = "caf";
        if (!console_caf_return(input, report_path, NULL) ||
            !(window = scripted_input_window()) ||
            !(window_thread = GetWindowThreadProcessId(window, NULL))) goto done;
    }
    if (capture) {
        phase = "capture";
        if (!GetClipCursor(&original_clip) ||
            !SendMessageTimeoutW(window, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(30, 30),
                SMTO_ABORTIFHUNG, 3000, &result) ||
            !GetGUIThreadInfo(window_thread, &gui) || gui.hwndCapture != window ||
            !GetClipCursor(&captured_clip) || EqualRect(&captured_clip, &original_clip)) goto done;
        fprintf(report, "captured=1 clip-changed=1\n");
    }
    phase = "launch-fixture";
    if (snprintf(command, sizeof(command), "%s\\tests\\C29.COM\r", runtime) >= (int)sizeof(command) ||
        !write_console_input_text(input, command, 0, output, NULL)) goto done;
    phase = "observe-panel";
    deadline = GetTickCount64() + 8000;
    do {
        EnumWindows(find_dos_error_panel, (LPARAM)&panel);
        if (panel) break;
        Sleep(10);
    } while (GetTickCount64() < deadline);
    if (!panel) {
        observer_text_view view;
        if (observer_text_read(output, window, scripted_window_frontend, &view)) {
            for (unsigned row = 0; row < view.rows; ++row)
                fprintf(report, "%.*s\n", (int)view.columns, view.cells + row * view.columns);
        }
        goto done;
    }
    phase = "release-at-visibility";
    if (window && (!GetGUIThreadInfo(window_thread, &gui) || gui.hwndCapture == window))
        goto done;
    if (capture && (!GetClipCursor(&prompt_clip) || !EqualRect(&prompt_clip, &original_clip)))
        goto done;
    fprintf(report, "panel-visible=1 window-capture=0 selection=%s\n",
        terminate ? "terminate" : "ignore");
    phase = "click";
    button = GetDlgItem(panel, terminate ? 100 : 102);
    if (!button || !IsWindowVisible(button) ||
        !PostMessageW(button, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(5, 5)) ||
        !PostMessageW(button, WM_LBUTTONUP, 0, MAKELPARAM(5, 5))) goto done;
    phase = "outcome";
    if (terminate) {
        ok = scripted_target_process &&
            WaitForSingleObject(scripted_target_process, 10000) == WAIT_OBJECT_0;
    } else {
        ok = wait_input_milestone(output, NULL, "S29_COMMS_OK", NULL, FALSE) &&
            write_console_input_text(input, "mem\r", 0, output, NULL) &&
            wait_input_milestone(output, NULL, "bytes total conventional memory", NULL, FALSE) &&
            write_console_input_text(input, "exit\r", 0, output, NULL);
    }
done:
    fprintf(report, "result=%s phase=%s win32=%lu\n", ok ? "pass" : "fail", phase, GetLastError());
    fclose(report);
    return ok;
}

static BOOL verify_case_jobs(void);

/* Capability checks are test prerequisites, not product acceptance. Never
 * switch desktops, move the pointer, clear the Clipboard or play audio here. */
static int observe_environment(const char *flags_text, const char *path)
{
    char *end;
    unsigned long flags = strtoul(flags_text, &end, 10);
    unsigned long missing = 0;
    DWORD session = 0;
    FILE *report;
    if (!flags_text[0] || *end || flags > 31) return 64;
    report = fopen(path, "w");
    if (!report) return 70;
    ProcessIdToSessionId(GetCurrentProcessId(), &session);
    fprintf(report, "session=%lu remote-session=%d required=%lu\n",
            session, GetSystemMetrics(SM_REMOTESESSION), flags);
    if (flags & 1) {
        char name[64];
        HDESK desktop;
        sprintf_s(name, sizeof(name), "ntvdm-preflight-%lu", GetCurrentProcessId());
        desktop = CreateDesktopA(name, NULL, NULL, 0,
                DESKTOP_CREATEWINDOW | DESKTOP_READOBJECTS | DESKTOP_WRITEOBJECTS, NULL);
        fprintf(report, "private-desktop=%d error=%lu\n", desktop != NULL,
                desktop ? 0 : GetLastError());
        if (desktop) CloseDesktop(desktop); else missing |= 1;
        if (desktop && !verify_case_jobs()) {
            fputs("Case ownership or sibling isolation failed\n", stderr);
            fclose(report);
            return 1;
        }
    }
    if (flags & 2) {
        POINT point;
        HDESK desktop = OpenInputDesktop(0, FALSE, DESKTOP_READOBJECTS);
        BOOL ready = desktop && GetCursorPos(&point);
        fprintf(report, "input-desktop=%d error=%lu\n", ready,
                ready ? 0 : GetLastError());
        if (desktop) CloseDesktop(desktop);
        if (!ready) missing |= 2;
    }
    if (flags & 4) {
        BOOL ready = OpenClipboard(NULL);
        fprintf(report, "clipboard=%d error=%lu\n", ready,
                ready ? 0 : GetLastError());
        if (ready) CloseClipboard(); else missing |= 4;
    }
    if (flags & 24) {
        typedef UINT (WINAPI *count_fn)(void);
        typedef MMRESULT (WINAPI *caps_fn)(UINT_PTR, LPWAVEOUTCAPSW, UINT);
        HMODULE mm = LoadLibraryW(L"winmm.dll");
        if (flags & 8) {
            count_fn wave = mm ? (count_fn)GetProcAddress(mm, "waveOutGetNumDevs") : NULL;
            caps_fn caps = mm ? (caps_fn)GetProcAddress(mm, "waveOutGetDevCapsW") : NULL;
            UINT i, count = wave ? wave() : 0, compatible = 0;
            for (i = 0; caps && i < count; ++i) {
                WAVEOUTCAPSW wc;
                if (caps(i, &wc, sizeof(wc)) == MMSYSERR_NOERROR &&
                        (wc.dwFormats & (WAVE_FORMAT_1M08 | WAVE_FORMAT_4M08)) ==
                        (WAVE_FORMAT_1M08 | WAVE_FORMAT_4M08)) ++compatible;
            }
            fprintf(report, "wave-devices=%u compatible-wave-devices=%u\n", count, compatible);
            if (!compatible) missing |= 8;
        }
        if (flags & 16) {
            count_fn midi = mm ? (count_fn)GetProcAddress(mm, "midiOutGetNumDevs") : NULL;
            UINT count = midi ? midi() : 0;
            fprintf(report, "midi-devices=%u\n", count);
            if (!count) missing |= 16;
        }
        if (mm) FreeLibrary(mm);
    }
    fprintf(report, "missing=%lu result=%s\n", missing,
            missing ? "environment-blocked" : "ready");
    if (fclose(report)) return 70;
    return missing ? 42 : 0;
}

static BOOL is_session_child(DWORD pid, DWORD parent);

static HANDLE new_case_job(void)
{
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits = {0};
    HANDLE job = CreateJobObjectW(NULL, NULL);
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (job && !SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits))) {
        CloseHandle(job);
        return NULL;
    }
    return job;
}

/* A case owns the descendants launched after admission. The only persistent
 * handle belongs to the Node runner, including on an unhandled failure. */
static int claim_test_job(const char *parent)
{
    char *end;
    DWORD pid = strtoul(parent, &end, 10);
    HANDLE owner, job, remote;
    WCHAR path[MAX_PATH];
    DWORD length = ARRAYSIZE(path);
    int status = 1;
    if (!pid || *end || !private_desktop(GetThreadDesktop(GetCurrentThreadId()))) return 64;
    owner = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_SET_QUOTA |
        PROCESS_TERMINATE | PROCESS_DUP_HANDLE, FALSE, pid);
    if (!owner) return 1;
    job = new_case_job();
    if (job && is_session_child(GetCurrentProcessId(), pid) &&
        QueryFullProcessImageNameW(owner, 0, path, &length) && length >= 9 &&
        !_wcsicmp(path + length - 9, L"\\node.exe") &&
        DuplicateHandle(GetCurrentProcess(), job, owner, &remote, JOB_OBJECT_QUERY, FALSE, 0)) {
        if (AssignProcessToJobObject(job, owner)) {
            printf("%llu\n", (unsigned long long)(ULONG_PTR)remote);
            status = 0;
        } else {
            DuplicateHandle(owner, remote, NULL, NULL, 0, FALSE, DUPLICATE_CLOSE_SOURCE);
        }
    }
    if (job) CloseHandle(job);
    CloseHandle(owner);
    return status;
}

static BOOL job_member(HANDLE job, HANDLE process)
{
    BOOL member = FALSE;
    return IsProcessInJob(process, job, &member) && member;
}

/* Borrow query access for this snapshot only. A stale PID or handle must
 * fail closed, never silently broaden a query to sibling instances. */
static BOOL test_job(HANDLE *job)
{
    char value[64], *end;
    DWORD size = GetEnvironmentVariableA("NTVDM_TEST_JOB", value, sizeof(value));
    *job = NULL;
    if (!size) return GetLastError() == ERROR_ENVVAR_NOT_FOUND;
    if (size >= sizeof(value)) return FALSE;
    DWORD pid = strtoul(value, &end, 10);
    if (!pid || *end != ':') return FALSE;
    HANDLE key = (HANDLE)(ULONG_PTR)strtoull(end + 1, &end, 10);
    if (!key || *end) return FALSE;
    HANDLE owner = OpenProcess(PROCESS_DUP_HANDLE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!owner) return FALSE;
    BOOL ok = DuplicateHandle(owner, key, GetCurrentProcess(), job, JOB_OBJECT_QUERY, FALSE, 0);
    if (ok && (!job_member(*job, owner) || !job_member(*job, GetCurrentProcess()))) {
        CloseHandle(*job);
        ok = FALSE;
    }
    CloseHandle(owner);
    return ok;
}

/* Test-only broker discovery. Unknown paths remain conflicts for the caller. */
enum package_query { LIST_USERS, REQUIRE_EMPTY, CHECK_BUSY, RETIRE_USERS, RETIRE_BATCH, FIND_WORKERS, LIST_FRONTENDS, FIRST_FRONTEND };

/* Read one test launcher's tree without serial WMI queries.  Only open
 * descendants. The caller still pins each exact image before fault injection. */
static int report_test_children(DWORD parent, HANDLE list, unsigned depth, const char *target, BOOL *ready)
{
    PROCESSENTRY32W row = {0};
    DWORD children[32], count = 0;
    row.dwSize = sizeof(row);
    if (!parent || depth > 12 || !Process32FirstW(list, &row)) return 1;
    do {
        if (row.th32ParentProcessID == parent && row.th32ProcessID != GetCurrentProcessId()) {
            if (count == ARRAYSIZE(children)) return 1;
            children[count++] = row.th32ProcessID;
        }
    } while (Process32NextW(list, &row));
    if (GetLastError() != ERROR_NO_MORE_FILES) return 1;
    for (DWORD i = 0; i < count; ++i) {
        WCHAR file[MAX_PATH];
        char utf8[MAX_PATH * 4];
        DWORD length = ARRAYSIZE(file);
        HANDLE child = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, children[i]);
        if (!child) continue;
        if (QueryFullProcessImageNameW(child, 0, file, &length) &&
            WideCharToMultiByte(CP_UTF8, 0, file, -1, utf8, sizeof(utf8), NULL, NULL)) {
            printf("%lu %lu %s\n", children[i], parent, utf8);
            if (!_stricmp(utf8, target)) *ready = TRUE;
        }
        CloseHandle(child);
        if (report_test_children(children[i], list, depth + 1, target, ready)) return 1;
    }
    return 0;
}

static void report_package_user(DWORD pid, const WCHAR *image)
{
    char utf8[32768 * 4];
    if (!WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, image, -1, utf8, sizeof(utf8), NULL, NULL))
        utf8[0] = 0;
    printf("%lu\t%s\n", pid, utf8);
}

/* Only a read-only inventory of a quiescent package needs a machine-wide
 * snapshot. Instance queries use the kernel's actual nested membership. */
static int inventory_users(const WCHAR *directory)
{
    PROCESSENTRY32W row = {sizeof(row)};
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    size_t n = directory ? wcslen(directory) : 0;
    if (snapshot == INVALID_HANDLE_VALUE) return 1;
    if (!Process32FirstW(snapshot, &row)) {
        CloseHandle(snapshot);
        return 1;
    }
    do {
        if (!directory && _wcsicmp(row.szExeFile, L"ntsrv.exe")) continue;
        HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, row.th32ProcessID);
        WCHAR image[32768];
        DWORD size = ARRAYSIZE(image);
        if (process && QueryFullProcessImageNameW(process, 0, image, &size)) {
            if (!directory || (!_wcsnicmp(image, directory, n) && image[n] == L'\\'))
                report_package_user(row.th32ProcessID, image);
        } else if (!directory && GetLastError() != ERROR_INVALID_PARAMETER) printf("%lu\t\n", row.th32ProcessID);
        if (process) CloseHandle(process);
    } while (Process32NextW(snapshot, &row));
    DWORD error = GetLastError();
    CloseHandle(snapshot);
    return error != ERROR_NO_MORE_FILES || ferror(stdout);
}

static JOBOBJECT_BASIC_PROCESS_ID_LIST *job_members(HANDLE job)
{
    for (DWORD size = 512; size; size *= 2) {
        JOBOBJECT_BASIC_PROCESS_ID_LIST *ids = malloc(size);
        if (!ids) break;
        if (QueryInformationJobObject(job, JobObjectBasicProcessIdList, ids, size, NULL)) return ids;
        DWORD error = GetLastError();
        free(ids);
        if (error != ERROR_MORE_DATA) break;
    }
    return NULL;
}

/* Same image, different owners. Neither suspended witness runs user code.
 * Dropping A's last handle models a failed runner without touching B. */
static BOOL verify_case_jobs(void)
{
    WCHAR image[MAX_PATH];
    STARTUPINFOW start = {sizeof(start)};
    PROCESS_INFORMATION children[2] = {0};
    HANDLE jobs[2] = {0};
    BOOL ok = FALSE;
    DWORD length = GetModuleFileNameW(NULL, image, ARRAYSIZE(image));
    if (!length || length >= ARRAYSIZE(image) || !private_desktop(GetThreadDesktop(GetCurrentThreadId()))) return FALSE;
    for (int i = 0; i < 2; i++) {
        jobs[i] = new_case_job();
        if (!jobs[i] || !CreateProcessW(image, NULL, NULL, NULL, FALSE,
                CREATE_NO_WINDOW | CREATE_SUSPENDED, NULL, NULL, &start, &children[i])) goto done;
        if (!AssignProcessToJobObject(jobs[i], children[i].hProcess)) {
            TerminateProcess(children[i].hProcess, ERROR_CANCELLED);
            goto done;
        }
    }
    for (int i = 0; i < 2; i++) {
        JOBOBJECT_BASIC_PROCESS_ID_LIST *ids = job_members(jobs[i]);
        BOOL unique = ids && ids->NumberOfProcessIdsInList == 1 && ids->ProcessIdList[0] == children[i].dwProcessId;
        free(ids);
        if (!unique || !job_member(jobs[i], children[i].hProcess) || job_member(jobs[i], children[1-i].hProcess)) goto done;
    }
    CloseHandle(jobs[0]);
    jobs[0] = NULL;
    ok = WaitForSingleObject(children[0].hProcess, 5000) == WAIT_OBJECT_0 &&
        WaitForSingleObject(children[1].hProcess, 0) == WAIT_TIMEOUT;
done:
    for (int i = 0; i < 2; i++) {
        if (jobs[i]) CloseHandle(jobs[i]);
        if (children[i].hProcess) {
            if (WaitForSingleObject(children[i].hProcess, 5000) != WAIT_OBJECT_0) ok = FALSE;
            CloseHandle(children[i].hProcess);
            CloseHandle(children[i].hThread);
        }
    }
    return ok;
}

/* An enumerated PID may have exited before OpenProcess. Only a fresh
 * kernel membership list can distinguish that race from an access error. */
static BOOL job_pid_gone(HANDLE job, DWORD pid)
{
    JOBOBJECT_BASIC_PROCESS_ID_LIST *ids = job_members(job);
    if (!ids) return FALSE;
    DWORD i;
    for (i = 0; i < ids->NumberOfProcessIdsInList && ids->ProcessIdList[i] != pid; i++) {}
    BOOL gone = i == ids->NumberOfProcessIdsInList;
    free(ids);
    return gone;
}

static int observe_package_processes(const char *root, enum package_query query)
{
    WCHAR directory[MAX_PATH];
    HANDLE job;
    BOOL retire = query == RETIRE_USERS || query == RETIRE_BATCH;
    BOOL found = FALSE, failure = FALSE;
    DWORD frontend = 0;
    if (root && !MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, root, -1, directory, ARRAYSIZE(directory))) return 1;
    if (!root) return query == LIST_USERS ? inventory_users(NULL) : 1;
    if (retire && !observer_stage_receipt(directory, L"")) {
        fprintf(stderr, "Invalid product receipt %s (error %lu)\n", root, GetLastError());
        return 1;
    }
    if (!test_job(&job)) {
        fprintf(stderr, "Invalid case job (query %d error %lu)\n", query, GetLastError());
        return 1;
    }
    if (!job) return query == LIST_USERS ? inventory_users(directory) : 1;
    JOBOBJECT_BASIC_PROCESS_ID_LIST *ids = job_members(job);
    size_t n = wcslen(directory);
    if (!ids) {
        fprintf(stderr, "Cannot enumerate job members (error %lu)\n", GetLastError());
        CloseHandle(job);
        return 1;
    }
    DWORD pinned = 0;
    for (DWORD i = 0; i < ids->NumberOfProcessIdsInList; i++) {
        DWORD pid = (DWORD)ids->ProcessIdList[i];
        HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE |
            (retire ? PROCESS_TERMINATE : 0), FALSE, pid);
        if (!process) {
            DWORD error = GetLastError();
            if (!job_pid_gone(job, pid)) {
                fprintf(stderr, "Cannot open job member %lu (query %d error %lu)\n", pid, query, error);
                failure = TRUE;
            }
            continue;
        }
        WCHAR image[32768];
        DWORD size = ARRAYSIZE(image);
        if (WaitForSingleObject(process, 0) == WAIT_TIMEOUT && job_member(job, process)) {
            if (!QueryFullProcessImageNameW(process, 0, image, &size)) {
                DWORD error = GetLastError();
                // An exiting image can disappear before the process object
                // signals. Only the pinned handle can prove that it exited.
                if (WaitForSingleObject(process, 5000) != WAIT_OBJECT_0) {
                    fprintf(stderr, "Cannot identify job member %lu (query %d error %lu)\n", pid, query, error);
                    failure = TRUE;
                }
            } else if (!_wcsnicmp(image, directory, n) && image[n] == L'\\') {
                const WCHAR *file = image + n + 1;
                const WCHAR *name = !_wcsnicmp(file, L"system32\\", 9) ? file + 9 : file;
                if (query == FIRST_FRONTEND || query == LIST_FRONTENDS) {
                    if (_wcsicmp(name, L"ntcon.exe")) goto next;
                    if (frontend && query == FIRST_FRONTEND) {
                        fprintf(stderr, "Ambiguous case frontends %lu and %lu\n", frontend, pid);
                        failure = TRUE;
                    }
                    frontend = pid;
                }
                if (query == FIND_WORKERS && _wcsicmp(file, L"ntvdm.exe")) goto next;
                found = TRUE;
                if (query == REQUIRE_EMPTY) {
                    fprintf(stderr, "Leaked job member %lu %ls\n", pid, image);
                    failure = TRUE;
                }
                if (retire && (!_wcsicmp(name, L"ntsrv.exe") || !_wcsicmp(name, L"ntvdm.exe") ||
                    !_wcsicmp(name, L"ntcon.exe") || !_wcsicmp(name, L"run16.exe") || !_wcsicmp(name, L"ntvwm.exe"))) {
                    /* The broker may tear down the entire tree on exit.
                     * Pin all matching handles before stopping any member. */
                    ids->ProcessIdList[pinned++] = (ULONG_PTR)process;
                    process = NULL;
                }
                if (query != RETIRE_BATCH && query != CHECK_BUSY && query != FIRST_FRONTEND)
                    report_package_user(pid, image);
            }
        }
next:
        if (process) CloseHandle(process);
    }
    for (DWORD i = 0; i < pinned; i++) {
        HANDLE process = (HANDLE)ids->ProcessIdList[i];
        DWORD error = TerminateProcess(process, ERROR_CANCELLED) ? 0 : GetLastError();
        if (WaitForSingleObject(process, 5000) != WAIT_OBJECT_0) {
            fprintf(stderr, "Job member %lu did not exit (error %lu)\n", GetProcessId(process), error);
            failure = TRUE;
        }
        CloseHandle(process);
    }
    free(ids);
    CloseHandle(job);
    if (failure || ferror(stdout)) return 1;
    if (query == FIRST_FRONTEND) printf("%lu\n", frontend);
    return (query == CHECK_BUSY && found) || (query == FIND_WORKERS && !found) ? 2 : 0;
}

static int observe_worker_module(const char *pid_text, const char *worker, const char *module_path)
{
    char *end, image[MAX_PATH];
    DWORD pid = strtoul(pid_text, &end, 10), length = ARRAYSIZE(image);
    HANDLE process, snapshot;
    MODULEENTRY32 module = {0};
    int result = 1;

    if (!pid || pid == ULONG_MAX || *end) return 64;
    process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE, FALSE, pid);
    if (!process) return 1;
    if (!QueryFullProcessImageNameA(process, 0, image, &length) || _stricmp(image, worker)) {
        CloseHandle(process);
        return 1;
    }
    snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    module.dwSize = sizeof(module);
    if (snapshot != INVALID_HANDLE_VALUE) {
        if (Module32First(snapshot, &module)) do {
            if (!_stricmp(module.szExePath, module_path) && WaitForSingleObject(process, 0) == WAIT_TIMEOUT) {
                printf("pid=%lu module=%s\n", pid, module.szExePath);
                result = 0;
                break;
            }
        } while (Module32Next(snapshot, &module));
        CloseHandle(snapshot);
    }
    CloseHandle(process);
    return result;
}

/* Retain the actual handles across a test-only loss or close. The host CMD
 * is admitted only as the direct child of the verified staged worker. */
static HANDLE open_session_process(DWORD pid, const WCHAR *expected)
{
    HANDLE job;
    if (!test_job(&job) || !job) return NULL;
    HANDLE process = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION |
        PROCESS_TERMINATE, FALSE, pid);
    WCHAR image[MAX_PATH];
    DWORD length = ARRAYSIZE(image);
    if (process && (!job_member(job, process) || !QueryFullProcessImageNameW(process, 0, image, &length) ||
            _wcsicmp(image, expected) || WaitForSingleObject(process, 0) != WAIT_TIMEOUT)) {
        CloseHandle(process);
        process = NULL;
    }
    CloseHandle(job);
    return process;
}


static int stop_exact_package_process(const char *root, const char *role, const char *pid_text,
    const char *creation, const char *owner_text)
{
    WCHAR directory[MAX_PATH], image[MAX_PATH], system[MAX_PATH];
    DWORD owner_pid = 0, system_length;
    HANDLE owner = NULL;
    FILETIME created, exited, kernel, user;
    char actual[17];
    DWORD pid;
    HANDLE process;
    int result = 1;
    const WCHAR *name = NULL;
    BOOL chain_cmd = !strcmp(role, "chain-cmd");
    BOOL chain_launcher = !strcmp(role, "chain-launcher");
    BOOL chain_worker = !strcmp(role, "chain-worker");
    BOOL chain_broker = !strcmp(role, "chain-broker");
    BOOL chain_frontend = !strcmp(role, "chain-frontend");
    if (chain_cmd != (owner_text != NULL)) return 64;
    if (chain_worker || !strcmp(role, "worker")) name = L"system32\\ntvdm.exe";
    else if (chain_broker || !strcmp(role, "broker")) name = L"system32\\ntsrv.exe";
    else if (!strcmp(role, "observation-child")) name = L"tests\\OBS\\P.EXE";
    else if (chain_launcher) name = L"system32\\run16.exe";
    else if (chain_frontend) name = L"system32\\ntcon.exe";
    else if (!chain_cmd) return 64;
    if (!pid_text[0] || strspn(pid_text, "0123456789") != strlen(pid_text) ||
            !(pid = strtoul(pid_text, NULL, 10)) || pid == ULONG_MAX ||
            strlen(creation) != 16 || strspn(creation, "0123456789abcdefABCDEF") != 16 ||
            !MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, root, -1, directory, ARRAYSIZE(directory)) ||
            !observer_stage_receipt(directory, L"")) return 64;
    if (chain_cmd) {
        if (!owner_text[0] || strspn(owner_text, "0123456789") != strlen(owner_text) ||
                !(owner_pid = strtoul(owner_text, NULL, 10)) || owner_pid == ULONG_MAX ||
                swprintf_s(image, ARRAYSIZE(image), L"%ls\\system32\\ntvwm.exe", directory) < 0)
            return 64;
        system_length = GetSystemDirectoryW(system, ARRAYSIZE(system));
        if (!system_length || system_length >= ARRAYSIZE(system)) return 64;
        owner = open_session_process(owner_pid, image);
        if (!owner) return 65;
        if (swprintf_s(image, ARRAYSIZE(image), L"%ls\\cmd.exe", system) < 0) {
            CloseHandle(owner);
            return 64;
        }
    } else if (swprintf_s(image, ARRAYSIZE(image), L"%ls\\%ls", directory, name) < 0) return 64;

    process = open_session_process(pid, image);
    if (!process) result = 65;
    else {
        if (GetProcessTimes(process, &created, &exited, &kernel, &user) &&
                sprintf_s(actual, sizeof(actual), "%08lx%08lx", created.dwHighDateTime, created.dwLowDateTime) == 16) {
            if (_stricmp(actual, creation) || (owner && !is_session_child(pid, owner_pid))) result = 65;
            else if (TerminateProcess(process,
                    chain_cmd || chain_launcher || chain_worker || chain_broker || chain_frontend ?
                    MAXDWORD : ERROR_CANCELLED) &&
                    WaitForSingleObject(process, 5000) == WAIT_OBJECT_0) result = 0;
        }
        CloseHandle(process);
    }
    if (owner) CloseHandle(owner);
    return result;
}

static BOOL session_flag(const char *file)
{
    DWORD attributes = GetFileAttributesA(file);
    return attributes != INVALID_FILE_ATTRIBUTES &&
        !(attributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT));
}

static BOOL publish_session_flag(const char *file)
{
    HANDLE flag = CreateFileA(file, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (flag == INVALID_HANDLE_VALUE) return FALSE;
    return CloseHandle(flag);
}

static BOOL is_session_child(DWORD pid, DWORD parent)
{
    PROCESSENTRY32W row = {sizeof(row)};
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    BOOL match = FALSE;
    if (snapshot == INVALID_HANDLE_VALUE) return FALSE;
    if (Process32FirstW(snapshot, &row)) {
        do {
            if (row.th32ProcessID == pid && row.th32ParentProcessID == parent) {
                match = TRUE;
                break;
            }
        } while (Process32NextW(snapshot, &row));
    }
    CloseHandle(snapshot);
    return match;
}

static int hold_test_session(const char *root, DWORD worker_pid, DWORD target_pid,
    DWORD frontend_pid, const char *mode, const char *report)
{
    WCHAR directory[MAX_PATH], image[MAX_PATH], system[MAX_PATH];
    char ready[MAX_PATH], inject[MAX_PATH], injected[MAX_PATH], cleanup[MAX_PATH];
    HANDLE worker = NULL, target = NULL, frontend = NULL, victim = NULL;
    DWORD attributes, started;
    int result = 1;
    if (!worker_pid || !target_pid ||
        !MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, root, -1, directory, ARRAYSIZE(directory)) ||
        !observer_stage_receipt(directory, L"")) return 64;
    if (snprintf(ready, sizeof(ready), "%s.ready", report) >= sizeof(ready) ||
        snprintf(inject, sizeof(inject), "%s.inject", report) >= sizeof(inject) ||
        snprintf(injected, sizeof(injected), "%s.injected", report) >= sizeof(injected) ||
        snprintf(cleanup, sizeof(cleanup), "%s.cleanup", report) >= sizeof(cleanup) ||
        session_flag(ready) || session_flag(inject) || session_flag(injected) || session_flag(cleanup)) return 64;
    if (swprintf_s(image, ARRAYSIZE(image), L"%ls\\system32\\ntvwm.exe", directory) < 0) return 64;
    worker = open_session_process(worker_pid, image);
    if (!worker || !is_session_child(target_pid, worker_pid)) goto done;
    attributes = GetSystemDirectoryW(system, ARRAYSIZE(system));
    if (!attributes || attributes >= ARRAYSIZE(system) ||
        swprintf_s(image, ARRAYSIZE(image), L"%ls\\cmd.exe", system) < 0) goto done;
    target = open_session_process(target_pid, image);
    if (!target || !is_session_child(target_pid, worker_pid)) goto done;
    if (frontend_pid) {
        if (swprintf_s(image, ARRAYSIZE(image), L"%ls\\system32\\ntcon.exe", directory) < 0) goto done;
        frontend = open_session_process(frontend_pid, image);
        if (!frontend) goto done;
    }
    if (!strcmp(mode, "worker-loss")) victim = worker;
    else if (!strcmp(mode, "frontend-loss") && frontend) victim = frontend;
    else if (strcmp(mode, "frontend-close") || !frontend) goto done;
    if (!publish_session_flag(ready)) goto done;

    started = GetTickCount();
    if (victim) {
        while (!session_flag(inject)) {
            if (session_flag(cleanup) || GetTickCount() - started >= 15000) goto retire_target;
            Sleep(20);
        }
        if (WaitForSingleObject(victim, 0) != WAIT_TIMEOUT || !TerminateProcess(victim, ERROR_CANCELLED) ||
                WaitForSingleObject(victim, 5000) != WAIT_OBJECT_0 || !publish_session_flag(injected)) goto retire_target;
    }
    while (!session_flag(cleanup)) {
        if (GetTickCount() - started >= 40000) goto retire_target;
        Sleep(20);
    }
    result = 0;
retire_target:
    if (WaitForSingleObject(target, 0) == WAIT_TIMEOUT &&
            (!TerminateProcess(target, ERROR_CANCELLED) || WaitForSingleObject(target, 5000) != WAIT_OBJECT_0)) result = 1;
done:
    if (frontend) CloseHandle(frontend);
    if (target) CloseHandle(target);
    if (worker) CloseHandle(worker);
    return result;
}

/* Optional test evidence for short-lived native shells. Holding each
 * descendant's handle keeps its PID tied to that process across snapshots. */
typedef struct command_exit_capture {
    HANDLE stop;
    DWORD root;
    unsigned count;
    BOOL incomplete;
    struct {
        DWORD pid;
        HANDLE handle;
        BOOL command;
    } entries[128];
} command_exit_capture;

static int command_capture_index(const command_exit_capture *capture, DWORD pid)
{
    unsigned index;
    for (index = 0; index < capture->count; ++index)
        if (capture->entries[index].pid == pid) return (int)index;
    return -1;
}

static void command_capture_sample(command_exit_capture *capture)
{
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    PROCESSENTRY32W row = {sizeof(row)};
    unsigned pass;
    if (snapshot == INVALID_HANDLE_VALUE) {
        capture->incomplete = TRUE;
        return;
    }
    for (pass = 0; pass < 8; ++pass) {
        BOOL added = FALSE;
        if (Process32FirstW(snapshot, &row)) do {
            HANDLE process;
            unsigned slot;
            if (row.th32ProcessID == capture->root ||
                command_capture_index(capture, row.th32ProcessID) >= 0 ||
                (row.th32ParentProcessID != capture->root &&
                 command_capture_index(capture, row.th32ParentProcessID) < 0)) continue;
            if (capture->count == ARRAYSIZE(capture->entries)) {
                capture->incomplete = TRUE;
                break;
            }
            process = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, row.th32ProcessID);
            if (!process) continue;
            slot = capture->count++;
            capture->entries[slot].pid = row.th32ProcessID;
            capture->entries[slot].handle = process;
            if (!_wcsicmp(row.szExeFile, L"cmd.exe")) {
                WCHAR image[MAX_PATH];
                DWORD length = ARRAYSIZE(image);
                if (QueryFullProcessImageNameW(process, 0, image, &length)) {
                    const WCHAR *name = wcsrchr(image, L'\\');
                    capture->entries[slot].command = name && !_wcsicmp(name + 1, L"cmd.exe");
                }
            }
            added = TRUE;
        } while (Process32NextW(snapshot, &row));
        if (!added || capture->incomplete) break;
    }
    CloseHandle(snapshot);
}

static DWORD WINAPI capture_command_exits(void *context)
{
    command_exit_capture *capture = context;
    do {
        command_capture_sample(capture);
    } while (!capture->incomplete && WaitForSingleObject(capture->stop, 25) == WAIT_TIMEOUT);
    return 0;
}

static void report_command_exits(FILE *report, const command_exit_capture *capture)
{
    unsigned index;
    fprintf(report, "cmd-receipts-complete=%u\n", !capture->incomplete);
    for (index = 0; index < capture->count; ++index) {
        DWORD code = 0;
        HANDLE process = capture->entries[index].handle;
        if (!capture->entries[index].command) continue;
        if (WaitForSingleObject(process, 0) == WAIT_OBJECT_0 && GetExitCodeProcess(process, &code))
            fprintf(report, "cmd-exit pid=%lu code=%08lx\n", capture->entries[index].pid, code);
    }
}

static DWORD watch_exact_process(HANDLE process, DWORD pid, DWORD timeout)
{
    MODULEENTRY32 module;
    ULONGLONG deadline = GetTickCount64() + timeout;
    DWORD wait;

    if (read_process_module(pid, TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, &module) &&
        WaitForSingleObject(process, 0) == WAIT_TIMEOUT)
        printf("module base=0x%p size=0x%lX\n", (void *)module.modBaseAddr, module.modBaseSize);
    do {
        FILETIME created, exited, kernel, user;
        ULONGLONG now, remaining;

        if (GetProcessTimes(process, &created, &exited, &kernel, &user)) {
            ULONGLONG ticks = ((ULONGLONG)kernel.dwHighDateTime << 32) + kernel.dwLowDateTime +
                              ((ULONGLONG)user.dwHighDateTime << 32) + user.dwLowDateTime;
            printf("cpu-100ns=%llu\n", ticks);
        }
        fflush(stdout);
        now = GetTickCount64();
        if (now >= deadline) return WaitForSingleObject(process, 0);
        remaining = deadline - now;
        wait = WaitForSingleObject(process, remaining < 1000 ? (DWORD)remaining : 1000);
    } while (wait == WAIT_TIMEOUT);
    return wait;
}

static BOOL process_identity(HANDLE process, const char *expected, FILETIME *created)
{
    char image[MAX_PATH];
    DWORD size = MAX_PATH;
    FILETIME exited, kernel, user;
    return (!expected || (QueryFullProcessImageNameA(process, 0, image, &size) &&
                          !_stricmp(image, expected))) &&
           GetProcessTimes(process, created, &exited, &kernel, &user);
}

/* Hold one set of process objects across an externally triggered retirement.
 * A handle stays valid even if the PID is reused before the final check. */
static int watch_process_group(int argc, char **args)
{
    HANDLE handles[MAXIMUM_WAIT_OBJECTS];
    FILETIME creation[MAXIMUM_WAIT_OBJECTS];
    DWORD count = (DWORD)argc / 2, opened = 0, i, code;
    int result = 1;
    if (!count || count > MAXIMUM_WAIT_OBJECTS || argc % 2) return 2;
    for (i = 0; i < count; ++i) {
        char *end;
        DWORD pid = strtoul(args[2*i], &end, 10);
        if (!pid || *end) goto done;
        handles[i] = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE, FALSE, pid);
        if (!handles[i]) goto done;
        ++opened;
        if (!process_identity(handles[i], args[2*i+1], &creation[i])) goto done;
    }
    puts("ready"); fflush(stdout);
    if (getchar() != 'P' || WaitForMultipleObjects(count, handles, FALSE, 0) != WAIT_TIMEOUT) goto done;
    for (i = 0; i < count; ++i)
        printf("%s%lu:%08lx%08lx", i ? " " : "", GetProcessId(handles[i]),
               creation[i].dwHighDateTime, creation[i].dwLowDateTime);
    puts(""); fflush(stdout);
    if (getchar() != 'E' || WaitForMultipleObjects(count, handles, TRUE, 30000) != WAIT_OBJECT_0) goto done;
    for (i = 0; i < count; ++i) {
        if (!GetExitCodeProcess(handles[i], &code)) goto done;
        printf("%s%lu", i ? " " : "", code);
    }
    puts(""); fflush(stdout);
    result = 0;
done:
    while (opened) CloseHandle(handles[--opened]);
    return result;
}

static int wait_exact_process_exit(const char *pid_text, const char *expected,
                                   const char *creation_text, const char *watch_text)
{
    char *end;
    DWORD pid = strtoul(pid_text, &end, 10), code;
    ULONGLONG expected_creation = 0;
    DWORD timeout = 30000;
    FILETIME created;
    HANDLE process;
    int result = 1;

    if (!pid || *end) return 2;
    if (creation_text) {
        if (strlen(creation_text) != 16 || strspn(creation_text, "0123456789abcdefABCDEF") != 16)
            return 2;
        expected_creation = _strtoui64(creation_text, NULL, 16);
        if (!expected_creation) return 2;
        timeout = 6600000;
    }
    if (watch_text) {
        timeout = strtoul(watch_text, &end, 10);
        if (!timeout || *end || timeout > 1230000) return 2;
    }
    process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE, FALSE, pid);
    if (!process) return 1;
    if (process_identity(process, creation_text && !strcmp(expected, "-") ? NULL : expected, &created) &&
        WaitForSingleObject(process, 0) == WAIT_TIMEOUT) {
        ULONGLONG actual_creation = ((ULONGLONG)created.dwHighDateTime << 32) | created.dwLowDateTime;
        ULONGLONG difference = actual_creation > expected_creation
                              ? actual_creation - expected_creation : expected_creation - actual_creation;
        if (creation_text && difference > 10000000) {
            CloseHandle(process);
            return 1;
        }
        printf("pinned pid=%lu created=%08lx%08lx\n", pid, created.dwHighDateTime, created.dwLowDateTime);
        fflush(stdout);
        if ((watch_text ? watch_exact_process(process, pid, timeout) : WaitForSingleObject(process, timeout)) == WAIT_OBJECT_0 &&
            GetExitCodeProcess(process, &code)) {
            printf("exit=%lu\n", code);
            result = 0;
        }
    }
    CloseHandle(process);
    return result;
}

static BOOL test_event_base(const char *name)
{
    static const char prefix[] = "Local\\NtvTestInput-";
    const char *id;
    if (strncmp(name, prefix, sizeof(prefix) - 1)) return FALSE;
    id = name + sizeof(prefix) - 1;
    return strlen(id) == 32 &&
        strspn(id, "0123456789abcdef") == 32;
}

static BOOL test_event_name(const char *base, const char *suffix, char *name, size_t size)
{
    size_t length = strlen(suffix);
    return test_event_base(base) && length && length <= 24 &&
        strspn(suffix, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-") == length &&
        sprintf_s(name, size, "%s-%s", base, suffix) >= 0;
}

static int operate_test_event(const char *base, const char *suffix, const char *action)
{
    HANDLE event;
    char name[96];
    DWORD wait = 0, status;
    BOOL set = !strcmp(action, "set");
    if (!test_event_name(base, suffix, name, sizeof(name))) return 2;
    if (!set) {
        if (!*action || strspn(action, "0123456789") != strlen(action)) return 2;
        wait = strtoul(action, NULL, 10);
        if (wait > 30000) return 2;
    }
    event = OpenEventA(set ? EVENT_MODIFY_STATE : SYNCHRONIZE, FALSE, name);
    if (!event) return 2;
    status = set ? (SetEvent(event) ? WAIT_OBJECT_0 : WAIT_FAILED) : WaitForSingleObject(event, wait);
    CloseHandle(event);
    return status == WAIT_OBJECT_0 ? 0 : status == WAIT_TIMEOUT ? 1 : 2;
}

static int hold_test_event_group(const char *base, int count, char **suffixes)
{
    HANDLE events[8] = {0};
    char name[96];
    int result = 1;
    if (!test_event_base(base) || count < 1 || count > (int)ARRAYSIZE(events)) return 2;
    for (int i = 0; i < count; ++i) {
        if (!test_event_name(base, suffixes[i], name, sizeof(name))) goto done;
        events[i] = CreateEventA(NULL, TRUE, FALSE, name);
        if (!events[i] || GetLastError() == ERROR_ALREADY_EXISTS) goto done;
    }
    puts("ready");
    fflush(stdout);
    for (;;) {
        int command = getchar();
        if (command == EOF) {
            result = 0;
            break;
        }
        int index = command - '0';
        if (index < 0 || index >= count || !SetEvent(events[index])) goto done;
        puts("released");
        fflush(stdout);
    }
done:
    for (int i = 0; i < count; ++i) if (events[i]) CloseHandle(events[i]);
    return result;
}

static int control_test_input_event(const char *name)
{
    HANDLE event;
    int result = 1;

    if (!test_event_base(name)) return 2;
    event = CreateEventA(NULL, TRUE, FALSE, name);
    if (!event) return 1;
    if (GetLastError() != ERROR_ALREADY_EXISTS) {
        puts("ready");
        fflush(stdout);
        if (getchar() == '1' && SetEvent(event)) {
            puts("released");
            fflush(stdout);
            /* Keep the event alive until the caller finishes observing the guest. */
            result = getchar() == EOF ? 0 : 2;
        }
    }
    CloseHandle(event);
    return result;
}

static int require_free_instance(const char *id, const char *root)
{
    common_base_srv_broker_rpc_scope scope;
    RPC_WSTR endpoint=NULL;
    RPC_BINDING_HANDLE binding=NULL;
    common_base_srv_broker_run16_id=strtoul(id,NULL,10);
    if(!common_base_srv_broker_run16_id || !common_base_srv_broker_rpc_capture_scope(&scope))return 1;
    if(RpcStringBindingComposeW(NULL,(RPC_WSTR)L"ncalrpc",NULL,
        (RPC_WSTR)scope.endpoint,NULL,&endpoint))return 1;
    RPC_STATUS status=RpcBindingFromStringBindingW(endpoint,&binding);
    RpcStringFreeW(&endpoint);
    if(status)return 1;
    status=RpcMgmtIsServerListening(binding);
    RpcBindingFree(&binding);
    if (status == RPC_S_NOT_LISTENING || status == RPC_S_SERVER_UNAVAILABLE)
        return root ? observe_package_processes(root, REQUIRE_EMPTY) : 0;
    fprintf(stderr,"Instance %lu RPC status %ld\n",common_base_srv_broker_run16_id,status);
    return 1;
}

/* Only the observer process is shared. A request always reopens the
 * stage, enumerates live users and verifies a fresh empty snapshot. */
static int retirement_batch(const char *id, const char *root)
{
    int action;
    if (require_free_instance(id, root)) return 1;
    puts("ready");
    while (!fflush(stdout) && (action = getchar()) != EOF) {
        if (action == 'F') {
            if (observe_package_processes(root, FIRST_FRONTEND)) return 1;
            continue;
        }
        if (action == 'W') {
            ULONGLONG deadline = GetTickCount64() + 12000;
            int status;
            while ((status = observe_package_processes(root, CHECK_BUSY)) == 2) {
                if (GetTickCount64() >= deadline) return 1;
                Sleep(250);
            }
            if (status) return 1;
            puts("empty");
            continue;
        }
        if (action != 'R' && action != 'I' && action != 'E') return 64;
        /* E must detect a leaked process before retirement can hide it. */
        if (action != 'E' && observe_package_processes(root, RETIRE_BATCH)) return 1;
        if (action == 'I' ? require_free_instance(id, root) :
                observe_package_processes(root, REQUIRE_EMPTY)) return 1;
        puts("empty");
    }
    return ferror(stdin) || ferror(stdout);
}

static BOOL game_tiles(HANDLE process, HWND window, unsigned player, FILE *trace)
{
    ULONGLONG deadline = GetTickCount64() + OBSERVATION_INPUT_READY_TIMEOUT_MS;
    lib_u32 colors[3] = {0};
    lib_size width = 0, height = 0;
    do {
        observed_window_frame frame;
        if (observer_window_frame_read(process, window, &frame) && frame.frame.graphics) {
            width = frame.graphics.width;
            height = frame.graphics.height;
            lib_size sx = width / 320, sy = height / 200;
            if (!sx || !sy || width != 320 * sx || height != 200 * sy) {
                Sleep(16);
                continue;
            }
            for (unsigned i = 0; i < 3; ++i) {
                lib_size offset = 100 * frame.graphics.stride * sy + (120 + 32 * i) * sx;
                if (offset >= frame.graphics.capacity ||
                    !observer_read_bytes(process, (const lib_u32 *)frame.graphics.pixels + offset,
                        &colors[i], sizeof(lib_u32))) {
                    fprintf(trace, "game read failure %lu\n", GetLastError());
                    return FALSE;
                }
                /* Mode 13h palette channels have six significant bits. */
                colors[i] &= 0xfcfcfc;
            }
            if (colors[0] == (player == 0 ? 0xfcfcfcu : 0) &&
                colors[1] == (player == 1 ? 0xfcfcfcu : 0) &&
                colors[2] == (player == 2 ? 0x54fc54u : 0xfcfc54u)) return TRUE;
        }
        Sleep(16);
    } while (GetTickCount64() < deadline);
    fprintf(trace, "game stage %u %zux%zu colors %lx %lx %lx\n", player, (size_t)width, (size_t)height,
        (unsigned long)colors[0], (unsigned long)colors[1], (unsigned long)colors[2]);
    return FALSE;
}

static BOOL play_game(HANDLE input, HANDLE output, const char *report)
{
    char path[MAX_PATH];
    snprintf(path, sizeof(path), "%s.game", report);
    FILE *trace = open_record(path,"w","game");
    if (!trace) return FALSE;
    BOOL sent = write_console_input_text(input, "match.com\r", 1, output, NULL);
    BOOL graphics = sent && wait_roundtrip_surface(TRUE);
    fprintf(trace, "sent=%d graphics=%d pid=%lu\n", sent, graphics, scripted_window_frontend);
    HWND window = find_scripted_window();
    HANDLE process = OpenProcess(PROCESS_VM_READ | SYNCHRONIZE, FALSE, scripted_window_frontend);
    BOOL won = graphics && process && game_tiles(process, window, 1, trace) &&
        roundtrip_key('A') && game_tiles(process, window, 0, trace) &&
        roundtrip_key('D') && game_tiles(process, window, 1, trace) &&
        roundtrip_key('D') && game_tiles(process, window, 2, trace);
    if (process) CloseHandle(process);
    fprintf(trace, "won=%d\n", won);
    finish_record(trace);
    return won && roundtrip_key(VK_ESCAPE) && wait_roundtrip_surface(FALSE) &&
        wait_input_milestone(output, "", NULL, NULL, FALSE);
}

static BOOL edit_document(HANDLE input, HANDLE output, const char *report, const char *document)
{
    char path[MAX_PATH], command[64];
    INPUT_RECORD alt[2] = {0};
    DWORD written;
    if (!wait_input_milestone(output, "", NULL, NULL, FALSE)) return FALSE;
    snprintf(path, sizeof(path), "%s.shell", report);
    write_console_snapshot(output, path);
    snprintf(command, sizeof(command), "edit.com %s\r", document);
    if (!write_console_input_text(input, command, 1, output, NULL) ||
        !wait_input_milestone(output, NULL, "original", NULL, FALSE)) return FALSE;
    ULONGLONG ready = GetTickCount64();
    if (!write_console_input_text(input, "notes", 0, output, NULL) ||
        !wait_input_milestone(output, NULL, "notesoriginal", NULL, FALSE)) return FALSE;

    if (scripted_window_frontend) {
        alt[0].EventType = KEY_EVENT;
        alt[0].Event.KeyEvent = (KEY_EVENT_RECORD){TRUE, 1, VK_MENU, 0x38, {0}, NUMLOCK_ON | LEFT_ALT_PRESSED};
        alt[1] = alt[0];
        alt[1].Event.KeyEvent.bKeyDown = FALSE;
        alt[1].Event.KeyEvent.dwControlKeyState = NUMLOCK_ON;
        if (!write_window_key_records(alt, 2) ||
            !write_console_input_text(input, "f", 0, output, NULL)) return FALSE;
    } else {
        /* One physical click on File. Only EDIT opening the menu proves delivery. */
        CONSOLE_SCREEN_BUFFER_INFO view;
        INPUT_RECORD mouse = {0};
        /* nt_event.c discards the first 110 * (2 + 1) ms after a mode change. */
        ULONGLONG elapsed = GetTickCount64() - ready;
        if (elapsed < 350) Sleep((DWORD)(350 - elapsed));
        if (!GetConsoleScreenBufferInfo(output, &view)) return FALSE;
        mouse.EventType = MOUSE_EVENT;
        mouse.Event.MouseEvent.dwMousePosition = (COORD){(SHORT)(view.srWindow.Left + 4), view.srWindow.Top};
        mouse.Event.MouseEvent.dwEventFlags = MOUSE_MOVED;
        if (!WriteConsoleInputA(input, &mouse, 1, &written) || written != 1) return FALSE;
        mouse.Event.MouseEvent.dwEventFlags = 0;
        mouse.Event.MouseEvent.dwButtonState = FROM_LEFT_1ST_BUTTON_PRESSED;
        if (!WriteConsoleInputA(input, &mouse, 1, &written) || written != 1) return FALSE;
        BOOL opened = wait_input_milestone(output, NULL, "Exit", NULL, FALSE);
        mouse.Event.MouseEvent.dwButtonState = 0;
        if (!WriteConsoleInputA(input, &mouse, 1, &written) || written != 1 || !opened) return FALSE;
    }
    return wait_input_milestone(output, NULL, "Exit", NULL, FALSE) &&
        write_console_input_text(input, "x", 0, output, NULL) &&
        wait_input_milestone(output, NULL, "Yes", "Exit", FALSE) &&
        write_console_input_text(input, "\r", 0, output, NULL) &&
        wait_input_milestone(output, "", NULL, NULL, FALSE) &&
        (!scripted_window_frontend || play_game(input, output, report)) &&
        write_console_input_text(input, "mem\rexit\r", 1, output, NULL);
}

int main(int argc, char **argv)
{
    command_exit_capture command_capture = {0};
    HANDLE command_capture_thread = NULL;
    STARTUPINFOA startup = { sizeof(startup) };
    PROCESS_INFORMATION child = { 0 };
    SECURITY_ATTRIBUTES inherit = { sizeof(inherit), NULL, TRUE };
    HANDLE input;
    HANDLE output;
    DWORD wait_status;
    DWORD exit_code = STILL_ACTIVE;
    observer_guest_context timed_context = { 0 };
    DWORD timed_stack[OBSERVATION_STACK_WORDS] = { 0 };
    observation_thread_context timed_threads[OBSERVATION_THREAD_LIMIT] = { 0 };
    BOOL have_timed_context = FALSE;
    BOOL have_timed_stack = FALSE;
    SIZE_T timed_stack_bytes = 0;
    DWORD timed_thread_count = 0;
    char timed_fault_text[256] = { 0 };
    BOOL have_timed_fault_text = FALSE;
    BOOL scripted_console_input = FALSE;
    const char *document = NULL;
    BOOL observe_console_mouse_mode = FALSE;
    BOOL observed_console_mouse_mode = FALSE;
    DWORD observed_console_input_mode = 0u;
    BOOL observe_console_mouse_input = FALSE;
    BOOL observed_console_mouse_input_ready = FALSE;
    BOOL observed_console_mouse_input_delivered = FALSE;
    const char *scripted_console_input_text = "ver\rexit\r";
    char scripted_console_input_escaped[512];
    char scripted_console_input_next_escaped[512];
    char scripted_console_input_next2_escaped[512];
    char scripted_console_input_next3_escaped[512];
    char scripted_console_input_next4_escaped[512];
    char scripted_console_input_next5_escaped[512];
    char scripted_console_input_next6_escaped[512];
    const char *scripted_console_input_sequence = "ver+exit";
    const char *scripted_console_input_marker = NULL;
    const char *scripted_console_input_next_marker = NULL;
    const char *scripted_console_input_next_text = NULL;
    const char *scripted_console_input_next2_marker = NULL;
    const char *scripted_console_input_next2_text = NULL;
    const char *scripted_console_input_next3_marker = NULL;
    const char *scripted_console_input_next3_text = NULL;
    const char *scripted_console_input_next4_marker = NULL;
    const char *scripted_console_input_next4_text = NULL;
    const char *scripted_console_input_next5_marker = NULL;
    const char *scripted_console_input_next5_text = NULL;
    const char *scripted_console_input_next6_marker = NULL;
    const char *scripted_console_input_next6_text = NULL;
    DWORD scripted_console_line_delay_ms = 0;
    unsigned scripted_console_function_key = 0;
    BOOL scripted_console_input_ready = FALSE;
    BOOL scripted_console_input_next_ready = FALSE;
    BOOL scripted_console_input_next2_ready = FALSE;
    BOOL scripted_console_input_next3_ready = FALSE;
    BOOL scripted_console_input_next4_ready = FALSE;
    BOOL scripted_console_input_next5_ready = FALSE;
    BOOL scripted_console_input_next6_ready = FALSE;
    BOOL scripted_console_input_delivered = FALSE;
    DWORD scripted_console_screen_after_input = 0u;
    BOOL graphics_handshake=FALSE,graphics_handshake_ok=FALSE;
    DWORD scripted_console_input_remaining = 0;
    BOOL scripted_console_input_remaining_known = FALSE;
    observation_image_identity image_identity = { 0 };
    BOOL symbols_initialized = FALSE;
    DWORD suspend_result = (DWORD)-1;
    DWORD observation_started_at = 0u;
    DWORD observation_elapsed_ms;
    DWORD observation_wait_ms;
    DWORD observation_timeout_ms = OBSERVATION_TIMEOUT_MS;
    DWORD post_exit_observation_ms = 0;
    unsigned long parsed_timeout_ms;
    char *timeout_parse_end;
    /* The staged helper and its arguments may each carry an absolute path. */
    char command_line[MAX_PATH * 8];
    char exception_report_path[MAX_PATH];
    char previous_exception_report_path[MAX_PATH];
    char main_return_report_path[MAX_PATH];
    char previous_main_return_report_path[MAX_PATH];
    char base_vdm_report_path[MAX_PATH];
    char console_input_preinput_snapshot_path[MAX_PATH];
    char console_mouse_postinput_snapshot_path[MAX_PATH];
    char report_base_path[MAX_PATH];
    DWORD report_base_path_length;
    DWORD previous_exception_report_length;
    DWORD previous_main_return_report_length;
    BOOL had_previous_exception_report;
    BOOL had_previous_main_return_report;
    char fixed_system_root[MAX_PATH];
    char fixed_system_root_short[MAX_PATH];
    DWORD fixed_system_root_short_length = 0;
    FILE *report = NULL;
    int report_failed = 0;
    BOOL own_job = FALSE;
    BOOL dedicated_console = FALSE;
    char launch_desktop[MAX_PATH];

    if (argc == 3 && !strcmp(argv[1], "--claim-test-job"))
        return claim_test_job(argv[2]);
    if (argc == 4 && !strcmp(argv[1], "--test-children")) {
        DWORD root = strtoul(argv[2], NULL, 10);
        ULONGLONG deadline = GetTickCount64() + 10000;
        do {
            BOOL ready = FALSE;
            HANDLE list = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
            if (list == INVALID_HANDLE_VALUE) return 1;
            puts("snapshot");
            int status = report_test_children(root, list, 0, argv[3], &ready);
            CloseHandle(list);
            if (status || ready) return status;
            Sleep(30);
        } while (GetTickCount64() < deadline);
        return 1;
    }
    if (argc == 4 && !strcmp(argv[1], "--retirement-batch"))
        return retirement_batch(argv[2], argv[3]);
    if (argc == 5 && !strcmp(argv[1], "--retire-package-users") && !strcmp(argv[3], "--verify-empty")) {
        if (observe_package_processes(argv[2], RETIRE_USERS)) return 1;
        return require_free_instance(argv[4], argv[2]);
    }
    if ((argc == 3 || argc == 4) && !strcmp(argv[1], "--require-free-instance"))
        return require_free_instance(argv[2], argv[3]);
    if (argc == 2 && strcmp(argv[1], "--package-brokers") == 0)
        return observe_package_processes(NULL, LIST_USERS);
    if ((argc == 6 || argc == 7) && strcmp(argv[1], "--stop-exact-package-process") == 0)
        return stop_exact_package_process(argv[2], argv[3], argv[4], argv[5], argc == 7 ? argv[6] : NULL);
    if (argc >= 4 && !strcmp(argv[1], "--watch-process-group"))
        return watch_process_group(argc - 2, argv + 2);
    if ((argc == 4 || argc == 5) && strcmp(argv[1], "--wait-exact-process-exit") == 0)
        return wait_exact_process_exit(argv[2], argv[3], argc == 5 ? argv[4] : NULL, NULL);
    if (argc == 5 && strcmp(argv[1], "--watch-exact-process") == 0)
        return wait_exact_process_exit(argv[2], argv[3], NULL, argv[4]);
    if (argc == 5 && strcmp(argv[1], "--test-event-operation") == 0)
        return operate_test_event(argv[2], argv[3], argv[4]);
    if (argc >= 4 && strcmp(argv[1], "--hold-test-event-group") == 0)
        return hold_test_event_group(argv[2], argc - 3, argv + 3);
    if (argc == 3 && strcmp(argv[1], "--control-test-input-event") == 0)
        return control_test_input_event(argv[2]);
    if (argc == 3 && !strcmp(argv[1], "--find-workers")) {
        /* Bound a single discovery burst. The caller owns launch completion and deadline. */
        ULONGLONG end = GetTickCount64() + 500;
        for (;;) {
            int status = observe_package_processes(argv[2], FIND_WORKERS);
            if (status != 2) return status;
            if (GetTickCount64() >= end) return 0;
            Sleep(50);
        }
    }
    if (argc == 4 && !strcmp(argv[1], "--watch-frontends")) {
        HANDLE owner = OpenProcess(SYNCHRONIZE, FALSE, strtoul(argv[3], NULL, 10));
        DWORD status = WAIT_FAILED;
        if (!owner) return 1;
        while (!observe_package_processes(argv[2], LIST_FRONTENDS)) {
            status = WaitForSingleObject(owner, 100);
            if (status != WAIT_TIMEOUT) break;
        }
        CloseHandle(owner);
        return status == WAIT_OBJECT_0 ? 0 : 1;
    }
    if (argc == 3 && strcmp(argv[1], "--package-users") == 0)
        return observe_package_processes(argv[2], LIST_USERS);
    if (argc == 5 && strcmp(argv[1], "--observe-worker-module") == 0)
        return observe_worker_module(argv[2], argv[3], argv[4]);
    if ((argc == 3 || (argc == 4 && !strcmp(argv[3], "--verify-empty"))) && !strcmp(argv[1], "--retire-package-users"))
        return observe_package_processes(argv[2], RETIRE_USERS) ||
            (argc == 4 && observe_package_processes(argv[2], REQUIRE_EMPTY));
    if (argc == 8 && strcmp(argv[1], "--hold-test-session") == 0) {
        DWORD pid[3];
        for (unsigned index = 0; index < ARRAYSIZE(pid); ++index) {
            const char *number = argv[3 + index];
            if (!number[0] || strspn(number, "0123456789") != strlen(number)) return 64;
            pid[index] = strtoul(number, NULL, 10);
            if (pid[index] == ULONG_MAX) return 64;
        }
        return hold_test_session(argv[2], pid[0], pid[1], pid[2], argv[6], argv[7]);
    }
    if (argc == 4 && strcmp(argv[1], "--environment-check") == 0)
        return observe_environment(argv[2], argv[3]);
    if (argc > 4 && !strcmp(argv[argc - 1], "--observer-own-job")) {
        own_job = TRUE;
        argv[--argc] = NULL;
    }
    if (argc < 4) return 64;
    {
        char delay[16];
        DWORD length = GetEnvironmentVariableA("MVDM_OBSERVER_POST_EXIT_MS", delay, sizeof(delay));
        if (length >= sizeof(delay)) return 64;
        if (length) {
            char *end;
            unsigned long value = strtoul(delay, &end, 10);
            if (!delay[0] || *end || value > 5000) return 64;
            post_exit_observation_ms = (DWORD)value;
        }
    }
    BOOL stream=!strcmp(argv[3],"-");
    if(stream) {
        if(GetEnvironmentVariableA("MVDM_OBSERVER_PRIVATE_DESKTOP",NULL,0))
            return private_desktop_observer(TRUE);
        if(!bind_receipt())return 70;
        strcpy_s(report_base_path,sizeof(report_base_path),"-");
    } else {
        report_base_path_length = GetFullPathNameA(argv[3],
            (DWORD)sizeof(report_base_path), report_base_path, NULL);
        if (report_base_path_length == 0 ||
            report_base_path_length >= sizeof(report_base_path)) return 68;
        /* Missing evidence must not look like a successful observation. Check
         * the destination before starting a target, then check the final write
         * independently: the destination may fail during the run. */
        {
            errno_t report_error = fopen_s(&report, argv[3], "wb");
            if (report_error || !report) {
                fprintf(stderr, "observer: cannot create report %s (errno=%d)\n",
                        argv[3], (int)report_error);
                return 70;
            }
            if (fputs("result=not-started\n", report) == EOF) report_failed = 1;
            if (fclose(report) != 0) report_failed = 1;
            report = NULL;
            if (report_failed) return 70;
        }
        if (GetEnvironmentVariableA("MVDM_OBSERVER_PRIVATE_DESKTOP", NULL, 0))
            return private_desktop_observer(FALSE);
    }
    if (GetEnvironmentVariableA("MVDM_OBSERVER_CLIPBOARD_ACCESS_PROBE", NULL, 0))
        return clipboard_access_probe(argv[3]);
    if (own_job || GetEnvironmentVariableA("MVDM_OBSERVER_OWN_JOB", NULL, 0)) {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits={0};
        HANDLE owned_job=CreateJobObjectW(NULL,NULL);
        limits.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        if(!owned_job || !SetInformationJobObject(owned_job,JobObjectExtendedLimitInformation,
            &limits,sizeof(limits)) || !AssignProcessToJobObject(owned_job,GetCurrentProcess()))return 65;
        /* Deliberately retained until observer exit: its OS handle cleanup
         * kills only this test process and its descendants, never Terminal. */
    }
    /* App derives SystemRoot from the image directory itself.  Keep this
     * observer report aligned with that original-layout package contract;
     * argv[2] is the stage and product working directory. */
    if (snprintf(fixed_system_root, sizeof(fixed_system_root), "%s",
                 argv[2]) < 0) return 68;
    fixed_system_root_short_length = GetShortPathNameA(fixed_system_root,
        fixed_system_root_short, (DWORD)sizeof(fixed_system_root_short));
    /* This container must own an actual Console, not inherit the controller's
     * Console or ConPTY endpoint.  The product authenticates a borrowed
     * frontend by its Console HWND; an inherited ConPTY has usable CONIN$/
     * CONOUT$ handles but no HWND, which is deliberately not a valid product
     * frontend.  Always detach first, including the ordinary interactive
     * case, so every observation has the same isolated conhost baseline. */
    BOOL owned_pty = GetEnvironmentVariableA("MVDM_OBSERVER_OWNED_PTY",NULL,0) != 0;
    if (!observer_desktop_path(GetThreadDesktop(GetCurrentThreadId()), launch_desktop)) return 69;
    startup.lpDesktop = launch_desktop;
    if (!owned_pty) {
        if (!observer_hidden_start()) return 69;
        (void)FreeConsole();
        if (!AllocConsole()) return 65;
    } else {
        char handle_text[32];
        if(GetEnvironmentVariableA("MVDM_OBSERVER_PTY_INPUT",handle_text,sizeof(handle_text))) {
            observer_pty_input=(HANDLE)(ULONG_PTR)_strtoui64(handle_text,NULL,16);
            if(!SetHandleInformation(observer_pty_input,HANDLE_FLAG_INHERIT,0))return 65;
        }
    }
    if (GetEnvironmentVariableA("MVDM_OBSERVER_RECORD_CONTROL", NULL, 0)) {
        if (snprintf(control_event_report, sizeof(control_event_report),
                     "%s.control.bin", argv[3]) < 0 ||
            !SetConsoleCtrlHandler(record_console_control, TRUE)) return 65;
    }
    input = CreateFileA("CONIN$", GENERIC_READ | GENERIC_WRITE,
                        FILE_SHARE_READ | FILE_SHARE_WRITE, &inherit,
                        OPEN_EXISTING, 0, NULL);
    output = CreateFileA("CONOUT$", GENERIC_READ | GENERIC_WRITE,
                         FILE_SHARE_READ | FILE_SHARE_WRITE, &inherit,
                         OPEN_EXISTING, 0, NULL);
    if (input == INVALID_HANDLE_VALUE || output == INVALID_HANDLE_VALUE) return 66;
    if(GetEnvironmentVariableA("MVDM_OBSERVER_INITIAL_MOUSE_INPUT",NULL,0)) {
        DWORD initial_mode;
        if(!GetConsoleMode(input,&initial_mode) ||
           !SetConsoleMode(input,initial_mode|ENABLE_MOUSE_INPUT))return 66;
    }

    /* AllocConsole just created an empty buffer. Only the supplied PTY
     * can have previous output. Input is flushed independently below. */
    if (owned_pty) clear_console(output);
    /* A private desktop can inherit a 53x15 Console even though Setup's
     * original text UI has choices on rows 16--24.  The opt-in setup fixture
     * establishes a conventional 80x25 surface before the child inherits
     * CONIN$/CONOUT$.  It is test-only: no product Console or worker setting
     * is queried or changed. */
    if (GetEnvironmentVariableA("MVDM_OBSERVER_SETUP_CONSOLE", NULL, 0)) {
        SMALL_RECT tiny = {0, 0, 0, 0};
        SMALL_RECT window = {0, 0, 79, 24};
        COORD size = {80, 9001};
        CONSOLE_FONT_INFOEX font = {sizeof(font)};
        if (!GetCurrentConsoleFontEx(output, FALSE, &font)) return 93;
        font.dwFontSize.X = 4;
        font.dwFontSize.Y = 8;
        if (!SetCurrentConsoleFontEx(output, FALSE, &font) ||
            !SetConsoleWindowInfo(output, TRUE, &tiny) ||
            !SetConsoleScreenBufferSize(output, size) ||
            !SetConsoleWindowInfo(output, TRUE, &window)) return 93;
    }
    /* Explicit native-TUI baseline geometry on a disposable private Console.
     * Keep the real viewport/font: a narrow RDP desktop uses its scrollbar.
     * Never confuse a wrapped readiness marker with product completion. */
    {
        char columns[16],*end;DWORD length;
        length=GetEnvironmentVariableA("MVDM_OBSERVER_BUFFER_COLUMNS",columns,sizeof(columns));
        if(length) {
            unsigned long width;CONSOLE_SCREEN_BUFFER_INFO info;
            if(length>=sizeof(columns))return 93;
            width=strtoul(columns,&end,10);
            if(!width || *end || width>32767 || !GetConsoleScreenBufferInfo(output,&info))return 93;
            info.dwSize.X=(SHORT)width;
            if(!SetConsoleScreenBufferSize(output,info.dwSize))return 93;
        }
    }
    /* Reproduce the previously failing short-window/history profile with
     * observed native geometry, never silently accept a failed resize. */
    if (GetEnvironmentVariableA("MVDM_OBSERVER_SHORT_HISTORY", NULL, 0)) {
        SMALL_RECT tiny={0,0,19,4}, window={0,0,79,4};
        COORD size={80,300}, origin={0,0};
        CONSOLE_SCREEN_BUFFER_INFO info;
        DWORD written; unsigned int row;
        char geometry_path[MAX_PATH]; FILE *geometry;
        char short_history[8];
        const char *prior = GetEnvironmentVariableA("MVDM_OBSERVER_SHORT_HISTORY", short_history, sizeof(short_history)) == 5 &&
            !memcmp(short_history, "blank", 5) ?
            "                  \r\n" : "prior shell output\r\n";
        unsigned step=1;
        BOOL ok=SetConsoleWindowInfo(output,TRUE,&tiny);
        if(ok){step=2;ok=SetConsoleCursorPosition(output,origin);}
        if(ok){step=3;ok=SetConsoleScreenBufferSize(output,size);}
        if(ok && GetLargestConsoleWindowSize(output).X<80) {
            /* RDP desktop pixels can limit an otherwise valid 80-column
             * native window. Change only this disposable test Console font. */
            CONSOLE_FONT_INFOEX font={sizeof(font)};
            step=5;ok=GetCurrentConsoleFontEx(output,FALSE,&font);
            if(ok){font.dwFontSize.X=4;font.dwFontSize.Y=8;ok=SetCurrentConsoleFontEx(output,FALSE,&font);}
        }
        if(ok){step=4;ok=SetConsoleWindowInfo(output,TRUE,&window);}
        snprintf(geometry_path,sizeof(geometry_path),"%s.geometry.txt",argv[3]);
        if(!ok) {
            DWORD error=GetLastError(); GetConsoleScreenBufferInfo(output,&info);
            if(fopen_s(&geometry,geometry_path,"w")!=0)geometry=NULL;
            if(geometry){fprintf(geometry,"FAILED step=%u error=%lu buffer=%d,%d view=%d,%d,%d,%d\n",step,error,info.dwSize.X,info.dwSize.Y,info.srWindow.Left,info.srWindow.Top,info.srWindow.Right,info.srWindow.Bottom);fclose(geometry);}
            return 93;
        }
        for(row=0;row<40;row++) WriteConsoleA(output,prior,20,&written,NULL);
        if(!GetConsoleScreenBufferInfo(output,&info) ||
           info.srWindow.Right-info.srWindow.Left+1!=80 ||
           info.srWindow.Bottom-info.srWindow.Top+1!=5 ||
           info.dwCursorPosition.Y!=40) return 94;
        snprintf(geometry_path,sizeof(geometry_path),"%s.geometry.txt",argv[3]);
        if(fopen_s(&geometry,geometry_path,"w")!=0 || !geometry)return 95;
        fprintf(geometry,"buffer=%d,%d view=%d,%d,%d,%d cursor=%d,%d prefill=40\n",
            info.dwSize.X,info.dwSize.Y,info.srWindow.Left,info.srWindow.Top,
            info.srWindow.Right,info.srWindow.Bottom,info.dwCursorPosition.X,info.dwCursorPosition.Y);
        fclose(geometry);
    }
    /* A newly allocated Console can retain an inherited key event from the
     * launcher context.  This fixed container models an untouched interactive
     * session, so establish an empty CONIN$ queue before the product inherits
     * it.  It never writes to the child or to guest input. */
    if (!FlushConsoleInputBuffer(input)) return 66;
    SetStdHandle(STD_INPUT_HANDLE, input);
    SetStdHandle(STD_OUTPUT_HANDLE, output);
    SetStdHandle(STD_ERROR_HANDLE, output);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = input;
    startup.hStdOutput = output;
    startup.hStdError = output;
    /* Explicit startup-show comparison on the owned test process only. */
    {
        char show[16];
        DWORD count=GetEnvironmentVariableA("MVDM_OBSERVER_STARTUP_SHOW",show,sizeof(show));
        if(count) {
            if(count>=sizeof(show))return 64;
            if(!strcmp(show,"hidden"))startup.wShowWindow = SW_HIDE;
            else if(!strcmp(show,"normal"))startup.wShowWindow = SW_SHOWNORMAL;
            else if(!strcmp(show,"minimized"))startup.wShowWindow = SW_SHOWMINIMIZED;
            else return 64;
            startup.dwFlags |= STARTF_USESHOWWINDOW;
        }
    }
    {
        size_t command_length = 0u;
        int argument_index;

        command_line[0] = '\0';
        /* argv[1] is historically a launcher command line, not merely an
         * executable pathname.  Keep a real pathname safely quoted, but do
         * not quote an already-tokenized launcher such as
         * "C:\\Windows\\System32\\cmd.exe /d /k" into one nonexistent
         * image name. */
        if (GetFileAttributesA(argv[1]) == INVALID_FILE_ATTRIBUTES) {
            command_length = strlen(argv[1]);
            if (command_length == 0 || command_length >= sizeof(command_line))
                return 68;
            memcpy(command_line, argv[1], command_length + 1u);
        } else if (!append_command_line_argument(command_line,
                                                   sizeof(command_line),
                                                   &command_length, argv[1])) {
            return 68;
        }
        if (argc >= 6 && !strcmp(argv[argc-2], "--observe-run16-id")) {
            char option[32];
            const char *id = argv[argc-1];
            if (!*id || id[strspn(id, "0123456789")] || strlen(id)>10 ||
                strtoull(id,NULL,10)>MAXDWORD) return 68;
            snprintf(option,sizeof(option),"--id=%s",id);
            if (!append_command_line_argument(command_line,sizeof(command_line),&command_length,option)) return 68;
            argc-=2;
        }
        if (argc == 4) {
            if (!append_command_line_argument(command_line, sizeof(command_line),
                                              &command_length, "-f") ||
                !append_command_line_argument(command_line, sizeof(command_line),
                                              &command_length, "-o") ||
                !append_command_line_argument(command_line, sizeof(command_line),
                                              &command_length, "--command") ||
                !append_command_line_argument(command_line, sizeof(command_line),
                                              &command_length, "EXIT")) return 68;
        } else {
            for (argument_index = 4; argument_index < argc; ++argument_index) {
                if (strcmp(argv[argument_index], "--observe-console-function-key") == 0) {
                    unsigned long key;
                    if (++argument_index >= argc) return 68;
                    key=strtoul(argv[argument_index],&timeout_parse_end,10);
                    if(timeout_parse_end==argv[argument_index] || *timeout_parse_end || key<1 || key>12)return 68;
                    scripted_console_function_key=(unsigned)key;
                    scripted_console_input=TRUE;
                    scripted_console_input_text="";
                    scripted_console_input_sequence="explicit-observer-function-key";
                    continue;
                }
                if (strcmp(argv[argument_index], "--observe-console-input-marker") == 0) {
                    if (++argument_index >= argc || !argv[argument_index][0] ||
                        strlen(argv[argument_index]) > 80) return 68;
                    scripted_console_input_marker = argv[argument_index];
                    continue;
                }
                if (strcmp(argv[argument_index], "--observe-console-input-text") == 0) {
                    if (++argument_index >= argc) return 68;
                    scripted_console_input = TRUE;
                    scripted_console_input_text = argv[argument_index];
                    scripted_console_input_sequence = "explicit-observer-text";
                    scripted_console_line_delay_ms = 1500;
                    continue;
                }
                if (strcmp(argv[argument_index], "--observe-console-input-escaped") == 0) {
                    if (++argument_index >= argc ||
                        !decode_console_input_escapes(argv[argument_index],
                            scripted_console_input_escaped,
                            sizeof(scripted_console_input_escaped))) return 68;
                    scripted_console_input = TRUE;
                    scripted_console_input_text = scripted_console_input_escaped;
                    scripted_console_input_sequence = "explicit-observer-escaped-text";
                    scripted_console_line_delay_ms = 1500;
                    continue;
                }
                /* Each later input is intentionally gated by a fresh visible
                 * screen marker.  This keeps Setup diagnostics from turning
                 * a human multi-page choice into typeahead: success writing C
                 * must not be mistaken for the later Welcome page accepting
                 * Enter. */
                if (strcmp(argv[argument_index],
                           "--observe-console-input-next-marker") == 0) {
                    if (++argument_index >= argc || !argv[argument_index][0] ||
                        strlen(argv[argument_index]) > 80) return 68;
                    scripted_console_input_next_marker = argv[argument_index];
                    continue;
                }
                if (strcmp(argv[argument_index],
                           "--observe-console-input-next-escaped") == 0) {
                    if (++argument_index >= argc ||
                        !decode_console_input_escapes(argv[argument_index],
                            scripted_console_input_next_escaped,
                            sizeof(scripted_console_input_next_escaped))) return 68;
                    scripted_console_input_next_text = scripted_console_input_next_escaped;
                    continue;
                }
                if (strcmp(argv[argument_index],
                           "--observe-console-input-next2-marker") == 0) {
                    if (++argument_index >= argc || !argv[argument_index][0] ||
                        strlen(argv[argument_index]) > 80) return 68;
                    scripted_console_input_next2_marker = argv[argument_index];
                    continue;
                }
                if (strcmp(argv[argument_index],
                           "--observe-console-input-next2-escaped") == 0) {
                    if (++argument_index >= argc ||
                        !decode_console_input_escapes(argv[argument_index],
                            scripted_console_input_next2_escaped,
                            sizeof(scripted_console_input_next2_escaped))) return 68;
                    scripted_console_input_next2_text = scripted_console_input_next2_escaped;
                    continue;
                }
                if (strcmp(argv[argument_index],
                           "--observe-console-input-next3-marker") == 0) {
                    if (++argument_index >= argc || !argv[argument_index][0] ||
                        strlen(argv[argument_index]) > 80) return 68;
                    scripted_console_input_next3_marker = argv[argument_index];
                    continue;
                }
                if (strcmp(argv[argument_index],
                           "--observe-console-input-next3-escaped") == 0) {
                    if (++argument_index >= argc ||
                        !decode_console_input_escapes(argv[argument_index],
                            scripted_console_input_next3_escaped,
                            sizeof(scripted_console_input_next3_escaped))) return 68;
                    scripted_console_input_next3_text = scripted_console_input_next3_escaped;
                    continue;
                }
                if (strcmp(argv[argument_index],
                           "--observe-console-input-next4-marker") == 0) {
                    if (++argument_index >= argc || !argv[argument_index][0] ||
                        strlen(argv[argument_index]) > 80) return 68;
                    scripted_console_input_next4_marker = argv[argument_index];
                    continue;
                }
                if (strcmp(argv[argument_index],
                           "--observe-console-input-next4-escaped") == 0) {
                    if (++argument_index >= argc ||
                        !decode_console_input_escapes(argv[argument_index],
                            scripted_console_input_next4_escaped,
                            sizeof(scripted_console_input_next4_escaped))) return 68;
                    scripted_console_input_next4_text = scripted_console_input_next4_escaped;
                    continue;
                }
                if (strcmp(argv[argument_index],
                           "--observe-console-input-next5-marker") == 0) {
                    if (++argument_index >= argc || !argv[argument_index][0] ||
                        strlen(argv[argument_index]) > 80) return 68;
                    scripted_console_input_next5_marker = argv[argument_index];
                    continue;
                }
                if (strcmp(argv[argument_index],
                           "--observe-console-input-next5-escaped") == 0) {
                    if (++argument_index >= argc ||
                        !decode_console_input_escapes(argv[argument_index],
                            scripted_console_input_next5_escaped,
                            sizeof(scripted_console_input_next5_escaped))) return 68;
                    scripted_console_input_next5_text = scripted_console_input_next5_escaped;
                    continue;
                }
                if (strcmp(argv[argument_index],
                           "--observe-console-input-next6-marker") == 0) {
                    if (++argument_index >= argc || !argv[argument_index][0] ||
                        strlen(argv[argument_index]) > 80) return 68;
                    scripted_console_input_next6_marker = argv[argument_index];
                    continue;
                }
                if (strcmp(argv[argument_index],
                           "--observe-console-input-next6-escaped") == 0) {
                    if (++argument_index >= argc ||
                        !decode_console_input_escapes(argv[argument_index],
                            scripted_console_input_next6_escaped,
                            sizeof(scripted_console_input_next6_escaped))) return 68;
                    scripted_console_input_next6_text = scripted_console_input_next6_escaped;
                    continue;
                }
                if (strcmp(argv[argument_index],
                           "--observe-console-line-delay-ms") == 0) {
                    if (++argument_index >= argc ||
                        (parsed_timeout_ms = strtoul(argv[argument_index],
                                                     &timeout_parse_end, 10),
                         timeout_parse_end == argv[argument_index] ||
                         *timeout_parse_end != '\0') ||
                        parsed_timeout_ms > OBSERVATION_TIMEOUT_MAX_MS)
                        return 68;
                    scripted_console_line_delay_ms = (DWORD)parsed_timeout_ms;
                    continue;
                }
                if (strcmp(argv[argument_index], "--edit-document") == 0) {
                    if (++argument_index >= argc) return 68;
                    document = argv[argument_index];
                    continue;
                }
                if (strcmp(argv[argument_index], "--observe-console-input") == 0) {
                    scripted_console_input = TRUE;
                    continue;
                }
                if (strcmp(argv[argument_index],
                           "--observe-console-input-ver-only") == 0) {
                    scripted_console_input = TRUE;
                    scripted_console_input_text = "ver\r";
                    scripted_console_input_sequence = "ver";
                    continue;
                }
                if (strcmp(argv[argument_index],
                           "--observe-console-mouse-mode") == 0) {
                    observe_console_mouse_mode = TRUE;
                    continue;
                }
                if (strcmp(argv[argument_index],
                           "--observe-console-mouse-input") == 0) {
                    observe_console_mouse_input = TRUE;
                    continue;
                }
                if (!strcmp(argv[argument_index], "--dedicated-console")) {
                    dedicated_console = TRUE;
                    continue;
                }
                /* An explicit observer-only extension is permitted solely
                 * for a bounded end-to-end keyboard-drain proof.  The
                 * default remains the S7 fixed ten-second container. */
                if (strcmp(argv[argument_index],
                           "--observation-timeout-ms") == 0) {
                    if (++argument_index >= argc ||
                        (parsed_timeout_ms = strtoul(argv[argument_index],
                                                      &timeout_parse_end, 10),
                         timeout_parse_end == argv[argument_index] ||
                         *timeout_parse_end != '\0') ||
                        parsed_timeout_ms < OBSERVATION_TIMEOUT_MS ||
                        parsed_timeout_ms > OBSERVATION_TIMEOUT_MAX_MS)
                        return 68;
                    observation_timeout_ms = (DWORD)parsed_timeout_ms;
                    continue;
                }
                if (!append_command_line_argument(command_line,
                                                  sizeof(command_line),
                                                  &command_length,
                                                  argv[argument_index])) return 68;
            }
        }
    }

    snprintf(exception_report_path, sizeof(exception_report_path), "%s.exception.txt",
             report_base_path);
    snprintf(main_return_report_path, sizeof(main_return_report_path), "%s.return.txt",
             report_base_path);
    snprintf(console_input_preinput_snapshot_path,
             sizeof(console_input_preinput_snapshot_path),
             "%s.pre-input-console.txt", report_base_path);
    snprintf(console_mouse_postinput_snapshot_path,
             sizeof(console_mouse_postinput_snapshot_path),
             "%s.mouse-post-input-console.txt", report_base_path);
    /* Diagnostic-only witness: when a bounded observation fails before the
     * guest starts, preserve the exact command line that this test container
     * gave CreateProcess.  This is not a product command transformation. */
    if(!stream) {
        char command_path[MAX_PATH];
        FILE *command_file;
        if (snprintf(command_path, sizeof(command_path), "%s.command-line.txt",
                     report_base_path) > 0 &&
            fopen_s(&command_file, command_path, "wb") == 0 && command_file) {
            fputs(command_line, command_file);
            fputc('\n', command_file);
            fclose(command_file);
        }
    }
    snprintf(base_vdm_report_path, sizeof(base_vdm_report_path), "%s.base-vdm.txt",
             report_base_path);
    previous_exception_report_length = GetEnvironmentVariableA(
        "MVDM_EXCEPTION_REPORT_PATH", previous_exception_report_path,
        (DWORD)sizeof(previous_exception_report_path));
    had_previous_exception_report = previous_exception_report_length != 0 &&
        previous_exception_report_length < sizeof(previous_exception_report_path);
    previous_main_return_report_length = GetEnvironmentVariableA(
        "MVDM_MAIN_RETURN_REPORT_PATH", previous_main_return_report_path,
        (DWORD)sizeof(previous_main_return_report_path));
    had_previous_main_return_report = previous_main_return_report_length != 0 &&
        previous_main_return_report_length < sizeof(previous_main_return_report_path);
    SetEnvironmentVariableA("MVDM_EXCEPTION_REPORT_PATH", stream ? NULL : exception_report_path);
    SetEnvironmentVariableA("MVDM_MAIN_RETURN_REPORT_PATH", stream ? NULL : main_return_report_path);
    SetEnvironmentVariableA("MVDM_BASE_VDM_REPORT_PATH", stream ? NULL : base_vdm_report_path);

    {
        char requested[40],path[MAX_PATH];CONSOLE_SCREEN_BUFFER_INFO info;
        CONSOLE_FONT_INFOEX font={sizeof(font)};FILE *initial;
        DWORD n=GetEnvironmentVariableA("MVDM_OBSERVER_INITIAL_GEOMETRY",requested,sizeof(requested));
        BOOL exact_buffer=GetEnvironmentVariableA("MVDM_OBSERVER_INITIAL_EXACT_BUFFER",NULL,0)!=0;
        if(n) {
            int columns,rows;SMALL_RECT view,tiny={0,0,0,0};COORD size;
            if(n>=sizeof(requested) || sscanf_s(requested,"%d,%d",&columns,&rows)!=2 ||
                columns<1 || columns>32767 || rows<1 || rows>32767 ||
                !GetConsoleScreenBufferInfo(output,&info))return 93;
            /* This observer owns a newly allocated Console.  Establish the
             * requested physical baseline before starting the product, rather
             * than letting a narrow controller/RDP viewport truncate the
             * witness rows.  Product code never sees or performs this step. */
            if(GetLargestConsoleWindowSize(output).X<columns ||
               GetLargestConsoleWindowSize(output).Y<rows) {
                font.dwFontSize.X=4;font.dwFontSize.Y=8;
                if(!SetCurrentConsoleFontEx(output,FALSE,&font) ||
                   !GetConsoleScreenBufferInfo(output,&info))return 93;
            }
            if(GetLargestConsoleWindowSize(output).X<columns ||
               GetLargestConsoleWindowSize(output).Y<rows ||
               !SetConsoleWindowInfo(output,TRUE,&tiny) ||
               !SetConsoleCursorPosition(output,(COORD){0,0}))return 93;
            /* AllocConsole normally supplies a large scrollback store.  An
             * explicit exact-buffer witness instead models a ConPTY's
             * physical 80xN canvas, so geometry-sensitive product cases do
             * not silently exercise a different Console shape. */
            size=(COORD){(SHORT)columns,(SHORT)(exact_buffer ? rows : max(info.dwSize.Y,rows))};
            if(!SetConsoleScreenBufferSize(output,size))return 93;
            view=(SMALL_RECT){0,0,(SHORT)(columns-1),(SHORT)(rows-1)};
            if(!SetConsoleWindowInfo(output,TRUE,&view) ||
               !GetConsoleScreenBufferInfo(output,&info) ||
               info.dwSize.X!=columns ||
               info.srWindow.Right-info.srWindow.Left+1!=columns ||
               info.srWindow.Bottom-info.srWindow.Top+1!=rows)return 93;
        }
        if(!GetConsoleScreenBufferInfo(output,&info) || !GetCurrentConsoleFontEx(output,FALSE,&font))return 93;
        snprintf(path,sizeof(path),"%s.initial-console.txt",argv[3]);initial=open_record(path,"w","initial");
        if(!initial)return 70;
        HWND window = GetConsoleWindow();
        fprintf(initial,"console-window=%p\n",(void *)window);
        fprintf(initial,"launch-desktop=%s dedicated=%d pty=%d\n",launch_desktop,dedicated_console,owned_pty);
        {
            DWORD host_pid=0,length=MAX_PATH;char host_path[MAX_PATH]={0};HANDLE host_process;
            DWORD thread = GetWindowThreadProcessId(window,&host_pid);
            /* A pseudoconsole may only have a message-queue HWND. Its host
             * is not the local display, so check the observer desktop above. */
            if (!owned_pty) {
                char actual[MAX_PATH], type[128];
                if (!thread || !observer_desktop_path(GetThreadDesktop(thread), actual) ||
                    !GetClassNameA(window, type, sizeof(type))) {
                    finish_record(initial);
                    return 69;
                }
                fprintf(initial,"console-desktop=%s thread=%lu class=%s visible=%d tick=%llu\n",
                        actual,thread,type,IsWindowVisible(window),GetTickCount64());
                if (strcmp(launch_desktop, actual)) { finish_record(initial); return 69; }
            }
            host_process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,host_pid);
            if(host_process){QueryFullProcessImageNameA(host_process,0,host_path,&length);CloseHandle(host_process);}
            fprintf(initial,"observer-pid=%lu console-window-owner-pid=%lu console-window-owner=%s\n",GetCurrentProcessId(),host_pid,host_path);
        }
        fprintf(initial,"buffer=%d,%d viewport=%d,%d,%d,%d maximum=%d,%d font=%d,%d\n",
            info.dwSize.X,info.dwSize.Y,info.srWindow.Left,info.srWindow.Top,
            info.srWindow.Right,info.srWindow.Bottom,info.dwMaximumWindowSize.X,info.dwMaximumWindowSize.Y,
            font.dwFontSize.X,font.dwFontSize.Y);finish_record(initial);
    }
    /* Joining the launcher's Console changes its initial ownership decision.
       In this mode observe only process completion, with no inherited I/O. */
    if (dedicated_console) {
        /* A new CUI without an explicit hidden launch can delegate its
         * presentation to a terminal outside this window station. */
        if ((startup.dwFlags & STARTF_USESHOWWINDOW) && startup.wShowWindow != SW_HIDE) return 64;
        startup.dwFlags = STARTF_USESHOWWINDOW;
        startup.wShowWindow = SW_HIDE;
        startup.hStdInput = startup.hStdOutput = startup.hStdError = NULL;
    }
    if (!CreateProcessA(NULL, command_line, NULL, NULL, !dedicated_console,
                        dedicated_console ? CREATE_NEW_CONSOLE : 0, NULL, argv[2],
                        &startup, &child)) {
        if (had_previous_exception_report)
            SetEnvironmentVariableA("MVDM_EXCEPTION_REPORT_PATH",
                                    previous_exception_report_path);
        else
            SetEnvironmentVariableA("MVDM_EXCEPTION_REPORT_PATH", NULL);
        if (had_previous_main_return_report)
            SetEnvironmentVariableA("MVDM_MAIN_RETURN_REPORT_PATH",
                                    previous_main_return_report_path);
        else
            SetEnvironmentVariableA("MVDM_MAIN_RETURN_REPORT_PATH", NULL);
        CloseHandle(input);
        CloseHandle(output);
        return 67;
    }
    if (GetEnvironmentVariableA("MVDM_OBSERVER_CAPTURE_CMD_EXITS", NULL, 0)) {
        command_capture.root = child.dwProcessId;
        command_capture.stop = CreateEventW(NULL, TRUE, FALSE, NULL);
        if (command_capture.stop)
            command_capture_thread = CreateThread(NULL, 0, capture_command_exits, &command_capture, 0, NULL);
        command_capture.incomplete = !command_capture_thread;
    }
    observation_started_at = GetTickCount();
    performance_timeline = GetEnvironmentVariableA("MVDM_OBSERVER_PERFORMANCE",NULL,0) != 0 ||
        GetEnvironmentVariableA("MVDM_OBSERVER_FULLSCREEN_ROUNDTRIP",NULL,0) != 0;
    performance_origin = GetTickCount64();
    scripted_target_process = child.hProcess;
    milestone_input = GetEnvironmentVariableA("MVDM_OBSERVER_MILESTONE_INPUT",NULL,0) != 0;
    /* Publish identity before the optional input gate, so a lifecycle test
     * can select this exact child without assuming a relay process layout. */
    {
        FILE *identity = open_record(argv[3],"w","identity");
        if (identity) {
            fprintf(identity, "pid=%lu\nresult=running\n", child.dwProcessId);
            finish_record(identity);
        }
    }
    if (had_previous_exception_report)
        SetEnvironmentVariableA("MVDM_EXCEPTION_REPORT_PATH",
                                previous_exception_report_path);
    else
        SetEnvironmentVariableA("MVDM_EXCEPTION_REPORT_PATH", NULL);
    if (had_previous_main_return_report)
        SetEnvironmentVariableA("MVDM_MAIN_RETURN_REPORT_PATH",
                                previous_main_return_report_path);
    else
        SetEnvironmentVariableA("MVDM_MAIN_RETURN_REPORT_PATH", NULL);
    graphics_handshake=GetEnvironmentVariableA("MVDM_OBSERVER_GRAPHICS_RETURN",NULL,0)!=0;
    /* Lifecycle probe only: enter the real CAI presentation and leave it
     * open for the external authenticated NTMON-close test.  The private
     * desktop guard remains in console_caf_return, so this never sends CAI
     * to an interactive user's Console. */
    if(GetEnvironmentVariableA("MVDM_OBSERVER_CAF_HOLD",NULL,0)) {
        DWORD frontend=0,mode=0;HANDLE frontend_process=NULL;BOOL close_ok=FALSE;
        BOOL immediate=FALSE,after_enter=FALSE,recovered_echo=FALSE,active_immediate=FALSE,active_after_enter=FALSE,caf_ready=FALSE;
        COORD character_position={0,0},active_character_position={0,0};
        FILE *caf_report;char outer_command[MAX_PATH * 2];DWORD outer_length;
        /* Establish the injection baseline before attributing an absent echo
         * to the CAI handoff.  This exercises precisely the same records
         * against the same outer cmd, but before Run16/NTCON exists. */
        if(GetEnvironmentVariableA("MVDM_OBSERVER_CONSOLE_ECHO_BASELINE",NULL,0)) {
            BOOL baseline_echo=FALSE;COORD baseline_position={0,0};char path[MAX_PATH];
            BOOL baseline_ready=wait_for_console_prompt(output,
                OBSERVATION_INPUT_READY_TIMEOUT_MS,NULL);
            if(baseline_ready) {
                (void)observer_console_char_echoes(input,output,'q',750,&baseline_echo,
                                                    &baseline_position);
                (void)observer_console_enter(input);
            }
            snprintf(path,sizeof(path),"%s.caf.txt",argv[3]);caf_report=fopen(path,"a");
            if(caf_report) {
                fprintf(caf_report,"baseline-ready=%d baseline-echo=%d cell=%d,%d\n",baseline_ready,baseline_echo,
                    baseline_position.X,baseline_position.Y);
                fclose(caf_report);
            }
            (void)write_console_input_text(input,"exit\r",0,output,NULL);
        } else {
        outer_length=GetEnvironmentVariableA("MVDM_OBSERVER_CAF_OUTER_COMMAND",
            outer_command,sizeof(outer_command));
        caf_ready=GetEnvironmentVariableA("MVDM_OBSERVER_WINDOW_INPUT",NULL,0)!=0 &&
            wait_for_console_prompt(output,OBSERVATION_INPUT_READY_TIMEOUT_MS,
                outer_length ? NULL : scripted_console_input_marker);
        /* The reproduction needs a real parent cmd that is already blocked
         * in ReadConsole when its nested run16 child is removed.  Feed that
         * parent only after its initial prompt, then require a fresh nested
         * prompt before injecting CAI. */
        if(caf_ready && outer_length) {
            DWORD fingerprint=0;
            if(outer_length>=sizeof(outer_command) ||
               !console_screen_fingerprint(output,&fingerprint) ||
               !write_console_input_text(input,outer_command,0,output,NULL) ||
               !(GetEnvironmentVariableA("MVDM_OBSERVER_CAF_DIRECT_NTMON",NULL,0) ?
                 wait_input_milestone(output,NULL,"NTVDM Task Monitor",NULL,FALSE) :
                 wait_for_fresh_console_prompt(output,OBSERVATION_INPUT_READY_TIMEOUT_MS,
                                               scripted_console_input_marker,fingerprint))) caf_ready=FALSE;
        }
        if(!caf_ready || !console_caf_return(input,argv[3],&frontend)) {
            char path[MAX_PATH];
            snprintf(path,sizeof(path),"%s.caf-preclose-screen.txt",argv[3]);
            write_console_snapshot(output,path);
            snprintf(path,sizeof(path),"%s.caf.txt",argv[3]);caf_report=fopen(path,"a");
            if(caf_report) { fprintf(caf_report,"caf-prompt-ready=%d\n",caf_ready);fclose(caf_report); }
            report_failed=1;
        }
        if(!report_failed && GetEnvironmentVariableA("MVDM_OBSERVER_CAF_EXIT_IN_WINDOW",NULL,0)) {
            DWORD fingerprint=0,mode_after_exit=0;BOOL exit_returned=FALSE,exit_echo=FALSE,frontend_alive=FALSE;
            COORD exit_position={0,0};char path[MAX_PATH];
            if(console_screen_fingerprint(output,&fingerprint) &&
               write_console_input_text(input,"exit\r",0,output,NULL)) {
                /* The existing callback route owns this input; only after
                 * the inner cmd's natural exit is the outer cmd allowed to
                 * resume reading the borrowed Console. */
                scripted_window_frontend=0;
                exit_returned=wait_for_fresh_console_prompt(output,
                    OBSERVATION_INPUT_READY_TIMEOUT_MS,scripted_console_input_marker,fingerprint);
                if(exit_returned) {
                    HANDLE natural_frontend_process=OpenProcess(SYNCHRONIZE,FALSE,frontend);
                    if(natural_frontend_process){frontend_alive=WaitForSingleObject(natural_frontend_process,0)==WAIT_TIMEOUT;CloseHandle(natural_frontend_process);}
                    (void)GetConsoleMode(input,&mode_after_exit);
                    (void)observer_console_char_echoes(input,output,'q',750,
                                                        &exit_echo,&exit_position);
                    /* Remove the test character; never execute a PATH q.cmd. */
                    (void)write_console_input_text(input,"\b",0,output,NULL);
                }
            }
            snprintf(path,sizeof(path),"%s.caf.txt",argv[3]);caf_report=fopen(path,"a");
            if(caf_report) {
                fprintf(caf_report,"caf-natural-exit-returned=%d input-mode=0x%08lx echo=%d cell=%d,%d frontend-alive=%d\n",
                    exit_returned,(unsigned long)mode_after_exit,exit_echo,
                    exit_position.X,exit_position.Y,frontend_alive);
                fclose(caf_report);
            }
            (void)write_console_input_text(input,"exit\r",0,output,NULL);
            if(!exit_returned || !exit_echo || !frontend_alive)report_failed=1;
        }
        /* The ordinary external runner is intentionally not trusted to share
         * our ncalrpc scope.  When requested, make the exact NTMON-equivalent
         * close from this Console-owning process and then observe the outer
         * cmd reader's single-character echo before and after Enter. */
        if(!report_failed && !GetEnvironmentVariableA("MVDM_OBSERVER_CAF_EXIT_IN_WINDOW",NULL,0) &&
           (GetEnvironmentVariableA("MVDM_OBSERVER_MANAGEMENT_CLOSE_TOOL",NULL,0) ||
            GetEnvironmentVariableA("MVDM_OBSERVER_CAF_SELF_NTMON",NULL,0))) {
            ULONGLONG deadline=GetTickCount64()+15000;
            DWORD members[32],member_count=0,queue_before=0,queue_after_key=0,queue_after_enter=0;
            HANDLE active_output=INVALID_HANDLE_VALUE;
            CONSOLE_SCREEN_BUFFER_INFO active_before={0};
            if(GetEnvironmentVariableA("MVDM_OBSERVER_CAF_RETURN_BEFORE_CLOSE",NULL,0) &&
               !observer_return_caf_window(frontend,argv[3])) report_failed=1;
            frontend_process=OpenProcess(SYNCHRONIZE,FALSE,frontend);
            if(GetEnvironmentVariableA("MVDM_OBSERVER_CAF_SELF_NTMON",NULL,0)) {
                INPUT_RECORD keys[2]={0};char expected[80];
                BOOL paced=GetEnvironmentVariableA("MVDM_OBSERVER_SELF_PACE",NULL,0)!=0;
                if(paced)Sleep(1500); /* Diagnostic human-paced control only. */
                /* Exercise the real in-worker UI caller, not the external
                 * RPC control. Validate the exact selected Console before Y. */
                snprintf(expected,sizeof(expected),"End Console %lu [Y/N]?",frontend);
                close_ok=(GetEnvironmentVariableA("MVDM_OBSERVER_CAF_DIRECT_NTMON",NULL,0) ||
                    write_console_input_text(input,"ntmon\r",0,output,NULL)) &&
                    wait_input_milestone(output,NULL,"NTVDM Task Monitor",NULL,FALSE);
                if(paced && close_ok)Sleep(1500);
                keys[0].EventType=KEY_EVENT;keys[0].Event.KeyEvent.bKeyDown=TRUE;
                keys[0].Event.KeyEvent.wRepeatCount=1;
                keys[0].Event.KeyEvent.wVirtualKeyCode=VK_DELETE;
                keys[0].Event.KeyEvent.wVirtualScanCode=0x53;
                keys[0].Event.KeyEvent.dwControlKeyState=NUMLOCK_ON|ENHANCED_KEY;
                keys[1]=keys[0];keys[1].Event.KeyEvent.bKeyDown=FALSE;
                if(close_ok)close_ok=write_window_key_records(keys,2) &&
                    wait_input_milestone(output,NULL,expected,NULL,FALSE);
                if(paced && close_ok)Sleep(1500);
                if(close_ok && observer_pty_input &&
                   GetEnvironmentVariableA("MVDM_OBSERVER_DETACH_BEFORE_CLOSE",NULL,0))
                    close_ok=FreeConsole();
                if(close_ok)close_ok=write_console_input_text(input,"y",0,output,NULL);
                { char path[MAX_PATH];FILE *self_report;
                  snprintf(path,sizeof(path),"%s.caf.txt",argv[3]);
                  self_report=fopen(path,"a");
                  if(self_report){fprintf(self_report,"self-ntmon-confirmed=%d target=%lu\n",close_ok,frontend);fclose(self_report);} }
            } else close_ok=observer_management_console_close(argv[3],frontend);
            if(frontend_process) {
                if(WaitForSingleObject(frontend_process,15000)!=WAIT_OBJECT_0)close_ok=FALSE;
                CloseHandle(frontend_process);
            } else close_ok=FALSE;
            if(close_ok)scripted_window_frontend=0; /* Subsequent input belongs to outer CMD. */
            if(observer_pty_input && GetEnvironmentVariableA("MVDM_OBSERVER_DETACH_BEFORE_CLOSE",NULL,0)) {
                char path[MAX_PATH];FILE *detached_report;
                snprintf(path,sizeof(path),"%s.caf.txt",argv[3]);
                detached_report=fopen(path,"a");
                if(detached_report) {
                    fprintf(detached_report,"detached-close-complete=%d q-tick=%llu\n",close_ok,GetTickCount64());fflush(detached_report);
                    if(close_ok) {
                        observer_pty_write("q",1);Sleep(750);
                        fprintf(detached_report,"erase-enter-tick=%llu\n",GetTickCount64());fflush(detached_report);
                        observer_pty_write("\b\r",2);Sleep(250);
                        fprintf(detached_report,"r-tick=%llu\n",GetTickCount64());fflush(detached_report);
                        observer_pty_write("r",1);Sleep(750);
                        fprintf(detached_report,"cleanup-tick=%llu\n",GetTickCount64());
                        observer_pty_write("\bexit\r",6);
                    }
                    fclose(detached_report);
                }
                if(!close_ok)report_failed=1;
                goto managed_close_done;
            }
            while(GetTickCount64()<deadline) {
                if(GetConsoleMode(input,&mode) &&
                    (mode&(ENABLE_PROCESSED_INPUT|ENABLE_LINE_INPUT|ENABLE_ECHO_INPUT))==
                    (ENABLE_PROCESSED_INPUT|ENABLE_LINE_INPUT|ENABLE_ECHO_INPUT))break;
                Sleep(20);
            }
            /* CONOUT$ names the currently active screen buffer.  Standard
             * output can remain a handle to an earlier buffer after a
             * fullscreen frontend swaps buffers, so compare both without
             * presuming either is authoritative. */
            active_output=CreateFileA("CONOUT$",GENERIC_READ|GENERIC_WRITE,
                FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
            member_count=GetConsoleProcessList(members,ARRAYSIZE(members));
            (void)GetNumberOfConsoleInputEvents(input,&queue_before);
            /* Enumerating members can let the outer shell finish printing
             * its prompt. Sample both cursors after that diagnostic query,
             * adjacent to injection, not at different prompt epochs. */
            if(active_output!=INVALID_HANDLE_VALUE &&
               GetConsoleScreenBufferInfo(active_output,&active_before))
                active_character_position=active_before.dwCursorPosition;
            if(close_ok && observer_console_char_echoes(input,output,'q',750,&immediate,
                                                         &character_position)) {
                char screen_path[MAX_PATH];
                if(immediate)active_character_position=character_position;
                (void)GetNumberOfConsoleInputEvents(input,&queue_after_key);
                snprintf(screen_path,sizeof(screen_path),"%s.caf-before-enter.txt",argv[3]);
                write_console_snapshot(output,screen_path);
                if(active_output!=INVALID_HANDLE_VALUE) {
                    snprintf(screen_path,sizeof(screen_path),"%s.caf-before-enter.active.txt",argv[3]);
                    write_console_snapshot(active_output,screen_path);
                    active_immediate=observer_console_cell_is(active_output,active_character_position,'q');
                }
                /* Never execute the diagnostic character: q.cmd can exist on
                 * PATH and terminate the very shell being observed. */
                if(!write_console_input_text(input,"\b",0,output,NULL) ||
                   !observer_console_enter(input))close_ok=FALSE;
                Sleep(250);
                (void)GetNumberOfConsoleInputEvents(input,&queue_after_enter);
                after_enter=observer_console_cell_is(output,character_position,'q');
                snprintf(screen_path,sizeof(screen_path),"%s.caf-after-enter.txt",argv[3]);
                write_console_snapshot(output,screen_path);
                if(active_output!=INVALID_HANDLE_VALUE) {
                    snprintf(screen_path,sizeof(screen_path),"%s.caf-after-enter.active.txt",argv[3]);
                    write_console_snapshot(active_output,screen_path);
                    active_after_enter=observer_console_cell_is(active_output,active_character_position,'q');
                }
                /* The reported user symptom is not merely that the pending
                 * q later appears: Enter restores the next character's echo.
                 * Probe that fresh post-Enter read cycle at its new cursor. */
                {
                    COORD recovered_position={0,0};
                    (void)observer_console_char_echoes(input,output,'r',750,
                                                        &recovered_echo,&recovered_position);
                }
            } else close_ok=FALSE;
            {
                char path[MAX_PATH];
                snprintf(path,sizeof(path),"%s.caf.txt",argv[3]);caf_report=fopen(path,"a");
                if(caf_report) {
                    fprintf(caf_report,"management-close-complete=%d input-mode=0x%08lx\n",
                        close_ok,(unsigned long)mode);
                    fprintf(caf_report,"echo-before-enter=%d echo-after-enter=%d cell=%d,%d\n",
                        immediate,after_enter,character_position.X,character_position.Y);
                    fprintf(caf_report,"echo-after-recovery-enter=%d\n",recovered_echo);
                    fprintf(caf_report,"active-echo-before-enter=%d active-echo-after-enter=%d active-cell=%d,%d active-buffer=%d\n",
                        active_immediate,active_after_enter,active_character_position.X,
                        active_character_position.Y,active_output!=INVALID_HANDLE_VALUE);
                    fprintf(caf_report,"console-members=%lu",member_count);
                    { DWORD index;for(index=0;index<member_count && index<ARRAYSIZE(members);++index)
                        fprintf(caf_report," %lu",members[index]); }
                    fprintf(caf_report,"\ninput-queue-before=%lu after-key=%lu after-enter=%lu\n",
                        queue_before,queue_after_key,queue_after_enter);
                    fclose(caf_report);
                }
            }
            if(active_output!=INVALID_HANDLE_VALUE)CloseHandle(active_output);
            /* Remove the second probe character before exiting the owned
             * shell. Never turn either diagnostic character into a command. */
            (void)write_console_input_text(input,"\bexit\r",0,output,NULL);
            if(!close_ok)report_failed=1;
managed_close_done: ;
        }
        }
    }
    {
        char profile[16];
        DWORD size = GetEnvironmentVariableA("MVDM_OBSERVER_DOS_DIALOG_MOUSE", profile, sizeof(profile));
        if (size && (size >= sizeof(profile) ||
            !observe_dos_error_mouse(input, output, argv[3], profile,
                scripted_console_input_marker, argv[2]))) report_failed = 1;
    }
    if(GetEnvironmentVariableA("MVDM_OBSERVER_TEXT_CURSOR",NULL,0)) {
        HWND window;DWORD_PTR result;
        if(!GetEnvironmentVariableA("MVDM_OBSERVER_WINDOW_INPUT",NULL,0) ||
           !wait_for_console_prompt(output,15000,"S7_TEXT_CURSOR_READY") ||
           !console_caf_return(input,argv[3],NULL) || !(window=scripted_input_window()) ||
           !SendMessageTimeoutW(window,WM_KEYDOWN,'T',1|(0x14<<16),SMTO_ABORTIFHUNG,3000,&result) ||
           !SendMessageTimeoutW(window,WM_KEYUP,'T',(LPARAM)0xc0140001,SMTO_ABORTIFHUNG,3000,&result))report_failed=1;
    }
    if(GetEnvironmentVariableA("MVDM_OBSERVER_MOUSE_HOOK",NULL,0) &&
        !GetEnvironmentVariableA("MVDM_OBSERVER_MOUSE_STAGE",NULL,0) &&
        !window_mouse_probe(argv[1],argv[3],FALSE))report_failed=1;
    {
        char ready_path[MAX_PATH];
        DWORD length=GetEnvironmentVariableA("MVDM_OBSERVER_FULLSCREEN_READY",ready_path,sizeof(ready_path));
        DWORD elapsed=(DWORD)(GetTickCount()-observation_started_at);
        DWORD startup_budget=elapsed<observation_timeout_ms ? observation_timeout_ms-elapsed : 0;
        if(length && GetEnvironmentVariableA("MVDM_OBSERVER_FULLSCREEN_ROUNDTRIP",NULL,0) &&
           !roundtrip_start(argv[2],startup_budget))report_failed=1;
        if(length && (report_failed || length>=sizeof(ready_path) || !fullscreen_prompt_chord(ready_path,
            GetEnvironmentVariableA("MVDM_OBSERVER_PROMPT_PAIR",NULL,0) ? "B" : "READY")))report_failed=1;
    }
    {
        char name[64];
        DWORD length=GetEnvironmentVariableA("MVDM_OBSERVER_PROMPT_EVENT",name,sizeof(name));
        if(length) {
            HANDLE event=length<sizeof(name)?OpenEventA(EVENT_MODIFY_STATE,FALSE,name):NULL;
            if(!event || !wait_for_console_prompt(output,15000,NULL) || !SetEvent(event))report_failed=1;
            if(event)CloseHandle(event);
        }
    }
    if(graphics_handshake)
        graphics_handshake_ok=graphics_window_return(input,output,argv[3]);
    if (scripted_console_input) {
        /* Await visible COMMAND readiness, without an execution-core hook. */
        scripted_console_input_ready = wait_for_console_prompt(output,
            OBSERVATION_INPUT_READY_TIMEOUT_MS, scripted_console_input_marker);
        record_performance("startup-ready", scripted_console_input_marker,
            GetTickCount64() - performance_origin, scripted_console_input_ready);
        if (scripted_console_input_ready) {
            /* Snapshot the exact shared CONOUT$ buffer after original guest
             * stream output but before this observer queues any key. */
            write_console_snapshot(output, console_input_preinput_snapshot_path);
            /* Test-only gate: let the controller stop its broker before the
             * first guest keystroke. No product or guest state is modified. */
            {
                char gate_name[128];
                DWORD gate_length = GetEnvironmentVariableA("MVDM_OBSERVER_INPUT_GATE",
                    gate_name, sizeof(gate_name));
                if (gate_length) {
                    HANDLE gate = gate_length < sizeof(gate_name) ?
                        OpenEventA(SYNCHRONIZE, FALSE, gate_name) : NULL;
                    if (gate == NULL) return 90;
                    if (WaitForSingleObject(gate, 15000) != WAIT_OBJECT_0) {
                        CloseHandle(gate);
                        return 91;
                    }
                    CloseHandle(gate);
                }
            }
            if (GetEnvironmentVariableA("MVDM_OBSERVER_HOLD_INPUT", NULL, 0)) {
                char release[MAX_PATH];
                DWORD started = GetTickCount();
                if (snprintf(release, sizeof(release), "%s.release", argv[3]) >= sizeof(release)) return 90;
                while (GetFileAttributesA(release) == INVALID_FILE_ATTRIBUTES) {
                    if (GetTickCount() - started >= 15000 || WaitForSingleObject(child.hProcess, 25) != WAIT_TIMEOUT)
                        return 91;
                }
            }
            {
                char control[16];
                if (GetEnvironmentVariableA("MVDM_OBSERVER_CLOSE_CONSOLE",NULL,0)) {
                    HWND window=GetConsoleWindow();
                    char desktop_name[128];
                    DWORD name_bytes;
                    if (!GetUserObjectInformationA(GetThreadDesktop(GetCurrentThreadId()),
                        UOI_NAME,desktop_name,sizeof(desktop_name),&name_bytes) ||
                        strncmp(desktop_name,"NTVDMConsoleTest-",sizeof("NTVDMConsoleTest-")-1))
                        return 96; /* Never close a Console on the user's desktop. */
                    /* This observer owns the isolated test Console. The
                     * external controller retains process handles and checks
                     * cleanup; the native close also ends this observer. */
                    if (!window || !PostMessageW(window,WM_CLOSE,0,0)) return 96;
                    Sleep(10000);
                    return 97; /* Native close did not end the container. */
                }
                DWORD length = GetEnvironmentVariableA("MVDM_OBSERVER_SEND_CONTROL",
                    control, sizeof(control));
                if (length) {
                    DWORD event;
                    FILE *witness;
                    char path[MAX_PATH];
                    if (length >= sizeof(control)) return 92;
                    if (!strcmp(control, "c")) event = CTRL_C_EVENT;
                    else if (!strcmp(control, "break")) event = CTRL_BREAK_EVENT;
                    else return 92;
                    if (!SetConsoleCtrlHandler(keep_control_observer, TRUE) ||
                        !GenerateConsoleCtrlEvent(event, 0)) return 92;
                    /* Record successful real-event generation; subsequent
                     * guest text/exit assertions prove the session survived. */
                    if (snprintf(path, sizeof(path), "%s.generated-control.txt", argv[3]) < 0)
                        return 92;
                    if (fopen_s(&witness, path, "w") != 0) return 92;
                    if (!witness) return 92;
                    fprintf(witness, "generated-control=%lu\n", event);
                    fclose(witness);
                    Sleep(200);
                }
            }
            scripted_console_input_delivered =
                ((!GetEnvironmentVariableA("MVDM_OBSERVER_CAF_RETURN",NULL,0) &&
                  !GetEnvironmentVariableA("MVDM_OBSERVER_WINDOW_INPUT",NULL,0)) || console_caf_return(input,argv[3],NULL));
            record_performance("route-ready", scripted_window_frontend ? "Window" : "Console",
                0, scripted_console_input_delivered);
            if(scripted_console_input_delivered &&
               GetEnvironmentVariableA("MVDM_OBSERVER_FULLSCREEN_ROUNDTRIP",NULL,0))
                scripted_console_input_delivered=roundtrip_return(argv[2],argv[3]);
            if (scripted_console_input_delivered)
                scripted_console_input_delivered = console_screen_fingerprint(output,
                    &scripted_console_screen_after_input);
            if (scripted_console_input_delivered) {
                scripted_console_input_delivered = write_console_input_text(input,scripted_console_input_text,
                    scripted_console_line_delay_ms,output,argv[3]);
                if (scripted_console_input_delivered && document)
                    scripted_console_input_delivered = edit_document(input, output, argv[3], document);
            }
            if (scripted_console_input_delivered &&
                GetEnvironmentVariableA("MVDM_OBSERVER_PROMPT_PAIR",NULL,0)) {
                char path[MAX_PATH]; observed_window_frame frame;
                DWORD frontend=scripted_window_frontend;
                HANDLE owner=OpenProcess(PROCESS_VM_READ|SYNCHRONIZE,FALSE,frontend);
                ULONGLONG deadline=GetTickCount64()+20000;
                BOOL graphics=FALSE;
                snprintf(path,sizeof(path),"%s\\PATCH\\B.KEY",argv[2]);
                scripted_console_input_delivered=owner && fullscreen_prompt_chord(path,"B");
                scripted_window_frontend=frontend;
                while(scripted_console_input_delivered && GetTickCount64()<deadline){
                    HWND w=find_scripted_window();
                    if(w && observer_window_frame_read(owner,w,&frame) && frame.frame.graphics){
                        graphics=TRUE;break;
                    }
                    Sleep(25);
                }
                if(owner)CloseHandle(owner);
                if(graphics) {
                    FILE *request;
                    snprintf(path,sizeof(path),"%s\\PATCH\\B.REQ",argv[2]);
                    request=fopen(path,"wb");
                    graphics=request && fputs("B",request)>=0;
                    if(request && fclose(request))graphics=FALSE;
                    snprintf(path,sizeof(path),"%s\\PATCH\\B.FOC",argv[2]);
                    graphics=graphics && wait_for_report_marker_after(path,"B",0,20000);
                }
                snprintf(path,sizeof(path),"%s\\PATCH\\A.FOC",argv[2]);
                scripted_console_input_delivered=graphics &&
                    write_console_input_text(input,"b",0,output,NULL) &&
                    wait_for_report_marker_after(path,"A",0,20000) &&
                    write_console_input_text(input,"a",0,output,NULL);
            }
            if (scripted_console_input_delivered &&
                GetEnvironmentVariableA("MVDM_OBSERVER_MOUSE_STAGE",NULL,0)) {
                char stage[MAX_PATH];
                DWORD length=GetEnvironmentVariableA("MVDM_OBSERVER_MOUSE_STAGE",stage,sizeof(stage));
                ULONGLONG deadline=GetTickCount64()+60000;
                if(!length || length>=sizeof(stage)) scripted_console_input_delivered=FALSE;
                else {
                    while(GetFileAttributesA(stage)==INVALID_FILE_ATTRIBUTES && GetTickCount64()<deadline)
                        Sleep(25);
                    if(GetFileAttributesA(stage)!=INVALID_FILE_ATTRIBUTES) {
                        (void)observer_capture_window_frame(NULL,NULL);
                        scripted_console_input_delivered=window_mouse_probe(argv[1],argv[3],FALSE);
                        Sleep(500);
                        (void)observer_capture_window_frame(NULL,NULL);
                        if(scripted_console_input_delivered &&
                           GetEnvironmentVariableA("MVDM_OBSERVER_MOUSE_FRAME_UPDATE",NULL,0)) {
                            INPUT_RECORD keys[2]={0};
                            char trace_path[MAX_PATH]; FILE *trace_file=NULL;
                            if(GetEnvironmentVariableA("MVDM_CONTINUATION_TRACE",trace_path,sizeof(trace_path))) {
                                trace_file=fopen(trace_path,"ab");
                                if(trace_file) { fputs("TEST-KEY-BEGIN\n",trace_file);fclose(trace_file); }
                            }
                            if(GetEnvironmentVariableA("MVDM_OBSERVER_WINDOW_FROZEN",NULL,0)) {
                                HWND w=find_scripted_window(); DWORD pid=0; BYTE frozen=0xff; SIZE_T n=0;
                                HANDLE p; char path[MAX_PATH]; FILE *f=NULL; kvm_window_state state;
                                if(w) GetWindowThreadProcessId(w,&pid);
                                p=pid==scripted_window_frontend ? OpenProcess(PROCESS_VM_READ,FALSE,pid) : NULL;
                                if(p && observer_window_state(p,w,&state)){frozen=state.mode.frozen;n=sizeof(frozen);}
                                if(p)CloseHandle(p);
                                snprintf(path,sizeof(path),"%s.window-frozen.txt",argv[3]);
                                f=fopen(path,"w");if(f){fprintf(f,"frozen=%lu bytes=%zu\n",(unsigned long)frozen,n);fclose(f);}
                            }
                            keys[0].EventType=KEY_EVENT;
                            keys[0].Event.KeyEvent.bKeyDown=TRUE;
                            keys[0].Event.KeyEvent.wRepeatCount=1;
                            keys[0].Event.KeyEvent.wVirtualKeyCode='A';
                            keys[0].Event.KeyEvent.wVirtualScanCode=0x1e;
                            keys[0].Event.KeyEvent.uChar.UnicodeChar='a';
                            keys[1]=keys[0];keys[1].Event.KeyEvent.bKeyDown=FALSE;
                            scripted_console_input_delivered=write_window_key_records(keys,2);
                            Sleep(1000);
                            (void)observer_capture_window_frame(NULL,NULL);
                        }
                    } else scripted_console_input_delivered=FALSE;
                }
            }
            if (scripted_console_input_delivered &&
                (scripted_console_input_next_marker || scripted_console_input_next_text)) {
                if (!scripted_console_input_next_marker || !scripted_console_input_next_text) {
                    scripted_console_input_delivered = FALSE;
                } else {
                    scripted_console_input_next_ready = wait_for_fresh_console_prompt(output,
                        OBSERVATION_INPUT_READY_TIMEOUT_MS,
                        scripted_console_input_next_marker,
                        scripted_console_screen_after_input);
                    if (scripted_console_input_next_ready)
                        scripted_console_input_next_ready = console_screen_fingerprint(output,
                            &scripted_console_screen_after_input);
                    if (scripted_console_input_next_ready)
                        scripted_console_input_delivered = write_console_input_text(input,
                            scripted_console_input_next_text,
                            scripted_console_line_delay_ms,output,argv[3]);
                    else scripted_console_input_delivered = FALSE;
                }
            }
            if (scripted_console_input_delivered &&
                (scripted_console_input_next2_marker || scripted_console_input_next2_text)) {
                if (!scripted_console_input_next2_marker || !scripted_console_input_next2_text) {
                    scripted_console_input_delivered = FALSE;
                } else {
                    scripted_console_input_next2_ready = wait_for_fresh_console_prompt(output,
                        OBSERVATION_INPUT_READY_TIMEOUT_MS,
                        scripted_console_input_next2_marker,
                        scripted_console_screen_after_input);
                    if (scripted_console_input_next2_ready)
                        scripted_console_input_next2_ready = console_screen_fingerprint(output,
                            &scripted_console_screen_after_input);
                    if (scripted_console_input_next2_ready)
                        scripted_console_input_delivered = write_console_input_text(input,
                            scripted_console_input_next2_text,
                            scripted_console_line_delay_ms,output,argv[3]);
                    else scripted_console_input_delivered = FALSE;
                }
            }
            if (scripted_console_input_delivered &&
                (scripted_console_input_next3_marker || scripted_console_input_next3_text)) {
                if (!scripted_console_input_next3_marker || !scripted_console_input_next3_text) {
                    scripted_console_input_delivered = FALSE;
                } else {
                    scripted_console_input_next3_ready = wait_for_fresh_console_prompt(output,
                        OBSERVATION_INPUT_READY_TIMEOUT_MS,
                        scripted_console_input_next3_marker,
                        scripted_console_screen_after_input);
                    if (scripted_console_input_next3_ready)
                        scripted_console_input_next3_ready = console_screen_fingerprint(output,
                            &scripted_console_screen_after_input);
                    if (scripted_console_input_next3_ready)
                        scripted_console_input_delivered = write_console_input_text(input,
                            scripted_console_input_next3_text,
                            scripted_console_line_delay_ms,output,argv[3]);
                    else scripted_console_input_delivered = FALSE;
                }
            }
            if (scripted_console_input_delivered &&
                (scripted_console_input_next4_marker || scripted_console_input_next4_text)) {
                if (!scripted_console_input_next4_marker || !scripted_console_input_next4_text) {
                    scripted_console_input_delivered = FALSE;
                } else {
                    scripted_console_input_next4_ready = wait_for_fresh_console_prompt(output,
                        OBSERVATION_INPUT_READY_TIMEOUT_MS,
                        scripted_console_input_next4_marker,
                        scripted_console_screen_after_input);
                    if (scripted_console_input_next4_ready)
                        scripted_console_input_next4_ready = console_screen_fingerprint(output,
                            &scripted_console_screen_after_input);
                    if (scripted_console_input_next4_ready)
                        scripted_console_input_delivered = write_console_input_text(input,
                            scripted_console_input_next4_text,
                            scripted_console_line_delay_ms,output,argv[3]);
                    else scripted_console_input_delivered = FALSE;
                }
            }
            if (scripted_console_input_delivered &&
                (scripted_console_input_next5_marker || scripted_console_input_next5_text)) {
                if (!scripted_console_input_next5_marker || !scripted_console_input_next5_text) {
                    scripted_console_input_delivered = FALSE;
                } else {
                    scripted_console_input_next5_ready = wait_for_fresh_console_prompt(output,
                        OBSERVATION_INPUT_READY_TIMEOUT_MS,
                        scripted_console_input_next5_marker,
                        scripted_console_screen_after_input);
                    if (scripted_console_input_next5_ready)
                        scripted_console_input_next5_ready = console_screen_fingerprint(output,
                            &scripted_console_screen_after_input);
                    if (scripted_console_input_next5_ready)
                        scripted_console_input_delivered = write_console_input_text(input,
                            scripted_console_input_next5_text,
                            scripted_console_line_delay_ms,output,argv[3]);
                    else scripted_console_input_delivered = FALSE;
                }
            }
            if (scripted_console_input_delivered &&
                (scripted_console_input_next6_marker || scripted_console_input_next6_text)) {
                if (!scripted_console_input_next6_marker || !scripted_console_input_next6_text) {
                    scripted_console_input_delivered = FALSE;
                } else {
                    scripted_console_input_next6_ready = wait_for_fresh_console_prompt(output,
                        OBSERVATION_INPUT_READY_TIMEOUT_MS,
                        scripted_console_input_next6_marker,
                        scripted_console_screen_after_input);
                    if (scripted_console_input_next6_ready)
                        scripted_console_input_next6_ready = console_screen_fingerprint(output,
                            &scripted_console_screen_after_input);
                    if (scripted_console_input_next6_ready)
                        scripted_console_input_delivered = write_console_input_text(input,
                            scripted_console_input_next6_text,
                            scripted_console_line_delay_ms,output,argv[3]);
                    else scripted_console_input_delivered = FALSE;
                }
            }
            if(scripted_console_input_delivered && scripted_console_function_key) {
                INPUT_RECORD keys[2]={0};DWORD written=0;
                unsigned key=scripted_console_function_key;
                keys[0].EventType=KEY_EVENT;keys[0].Event.KeyEvent.bKeyDown=TRUE;
                keys[0].Event.KeyEvent.wRepeatCount=1;
                keys[0].Event.KeyEvent.wVirtualKeyCode=(WORD)(VK_F1+key-1);
                keys[0].Event.KeyEvent.wVirtualScanCode=(WORD)(key<=10 ? 0x3a+key : 0x57+key-11);
                keys[1]=keys[0];keys[1].Event.KeyEvent.bKeyDown=FALSE;
                scripted_console_input_delivered=scripted_window_frontend ?
                    write_window_key_records(keys,2) :
                    WriteConsoleInputW(input,keys,2,&written) && written==2;
            }
        }
    }
    if (observe_console_mouse_mode) {
        observed_console_mouse_mode = wait_for_console_mouse_mode(input,
            &observed_console_input_mode, OBSERVATION_INPUT_READY_TIMEOUT_MS);
    }
    if (observe_console_mouse_input) {
        observed_console_mouse_input_ready = wait_for_console_mouse_mode(input,
            &observed_console_input_mode, OBSERVATION_INPUT_READY_TIMEOUT_MS);
        if (observed_console_mouse_input_ready)
            observed_console_mouse_input_delivered = write_console_mouse_sequence(
                input, argv[3]);
        if (observed_console_mouse_input_delivered)
            write_console_snapshot(output, console_mouse_postinput_snapshot_path);
    }
    observation_elapsed_ms = (DWORD)(GetTickCount() - observation_started_at);
    if(scripted_window_frontend) {
        char timing_path[MAX_PATH];FILE *timing;
        snprintf(timing_path,sizeof(timing_path),"%s.window-input.txt",argv[3]);
        timing=open_record(timing_path,"w","timing");
        if(timing) { fprintf(timing,"frontend=%lu input-delivered=%d elapsed-before-exit-wait-ms=%lu timeout-ms=%lu\n",
            scripted_window_frontend,scripted_console_input_delivered,observation_elapsed_ms,observation_timeout_ms);finish_record(timing); }
    }
    observation_wait_ms = observation_elapsed_ms >= observation_timeout_ms ? 0u :
        observation_timeout_ms - observation_elapsed_ms;
    wait_status = WaitForSingleObject(child.hProcess, caps_echo_rejected ? 0 : observation_wait_ms);
    record_performance("direct-completion", "run16 receipt/exit", 0,
        wait_status == WAIT_OBJECT_0);
    if(mouse_burst_started)mouse_burst_elapsed=(DWORD)(GetTickCount64()-mouse_burst_started);
    capture_process_image(child.dwProcessId, &image_identity);
    /* The launcher must still be waiting for Enter, within the original
     * observation budget. Cancel this owned root without reporting a timeout. */
    if (caps_echo_rejected && observation_wait_ms && wait_status == WAIT_TIMEOUT) {
        if (!TerminateProcess(child.hProcess, ERROR_CANCELLED) ||
            WaitForSingleObject(child.hProcess, 1000) != WAIT_OBJECT_0) report_failed = 1;
    } else if (wait_status == WAIT_TIMEOUT) {
        if(GetEnvironmentVariableA("MVDM_OBSERVER_GRAPHICS_ESCAPE_WITNESS",NULL,0)) {
            char witness[MAX_PATH];FILE *record;
            snprintf(witness,sizeof(witness),"%s.graphics-witness.txt",argv[3]);
            if((record=fopen(witness,"w"))!=NULL) {
                BOOL ok=observer_graphics_escape_witness(argv[1],record);
                fprintf(record,"capture-and-input=%s\n",ok ? "pass" : "fail");fclose(record);
            }
        }
        /* Preserve peer state before terminating the launcher: its death can
         * cancel bootstrap/request I/O and erase the original wait relation.
         * Child snapshots restore their own suspend increments. */
        char live_path[MAX_PATH];
        FILE *live = NULL;
        if (snprintf(live_path, sizeof(live_path), "%s.timeout-live.txt", argv[3]) > 0 &&
            strlen(argv[3]) + sizeof(".timeout-live.txt") <= sizeof(live_path) &&
            (live=open_record(live_path,"wb","timeout"))!=NULL) {
            fprintf(live, "phase=before-launcher-termination\nlauncher=%lu\nwait=%lu\n",
                child.dwProcessId, WaitForSingleObject(child.hProcess, 0));
            report_private_timeout_windows(live);
            report_direct_children(live, child.dwProcessId, TRUE,stream ? NULL : argv[3]);
            finish_record(live);
        }
        /* The fixed container observes the product without a debugger.  A
         * bounded suspension gives the evidence record one architectural
         * stop state before the existing watchdog terminates the process.
         * It neither changes product inputs nor resumes/modifies the thread.
         */
        suspend_result = SuspendThread(child.hThread);
        if (suspend_result != (DWORD)-1) {
            memset(&timed_context, 0, sizeof(timed_context));
            timed_context.ContextFlags = OBSERVER_GUEST_FLAGS;
            have_timed_context = observer_get_guest_context(child.hThread, &timed_context);
            if (have_timed_context) {
                have_timed_stack = ReadProcessMemory(
                    child.hProcess, (LPCVOID)(ULONG_PTR)timed_context.Esp,
                    timed_stack, sizeof(timed_stack), &timed_stack_bytes) &&
                    timed_stack_bytes == sizeof(timed_stack);
                have_timed_fault_text = capture_fault_text(child.hProcess,
                    timed_context.Esp, timed_fault_text,
                    sizeof(timed_fault_text));
            }
            symbols_initialized = SymInitialize(child.hProcess, NULL, TRUE);
            timed_thread_count = capture_process_threads(child.hProcess,
                                                         child.dwProcessId,
                                                         timed_threads,
                                                         OBSERVATION_THREAD_LIMIT,FALSE);
        }
        TerminateProcess(child.hProcess, OBSERVATION_TIMEOUT_EXIT);
        WaitForSingleObject(child.hProcess, 1000);
    }
    if (command_capture_thread) {
        SetEvent(command_capture.stop);
        if (WaitForSingleObject(command_capture_thread, 5000) != WAIT_OBJECT_0) return 70;
        CloseHandle(command_capture_thread);
    }
    GetExitCodeProcess(child.hProcess, &exit_code);
    /* Let normal worker teardown complete before measuring residual Console
     * attachments. Do not kill a worker to manufacture an empty Console. */
    if (wait_status == WAIT_OBJECT_0 && post_exit_observation_ms) {
        char name[96];
        DWORD length = GetEnvironmentVariableA("MVDM_OBSERVER_POST_EXIT_GATE", name, sizeof(name));
        if (length) {
            /* The UI witness can arrive before or after the shell exits. */
            HANDLE gate = length < sizeof(name) && test_event_base(name) ?
                OpenEventA(SYNCHRONIZE, FALSE, name) : NULL;
            DWORD started = GetTickCount();
            if (!gate || WaitForSingleObject(gate, post_exit_observation_ms) != WAIT_OBJECT_0)
                report_failed = 1;
            post_exit_observation_ms = GetTickCount() - started;
            if (gate) CloseHandle(gate);
        } else Sleep(post_exit_observation_ms);
    }
    if (scripted_console_input) {
        scripted_console_input_remaining_known =
            GetNumberOfConsoleInputEvents(input,
                                          &scripted_console_input_remaining);
    }
    if (!dedicated_console) write_console_snapshot(output, argv[3]);
    report=open_record(argv[3],"wb","report");
    if (report) {
        fprintf(report, "container=%s\n", dedicated_console ? "dedicated-console" : "console-owning-nondebug");
        fprintf(report, "pid=%lu\n", (unsigned long)child.dwProcessId);
        fprintf(report, "result=%s\n", wait_status != WAIT_TIMEOUT ? "exited" :
            caps_echo_rejected && observation_wait_ms ? "input-rejected" : "timeout");
        fprintf(report, "exit=0x%08lx\n", (unsigned long)exit_code);
        if(mouse_burst_started)fprintf(report,"mouse-burst-to-target-exit-ms=%lu\n",mouse_burst_elapsed);
        fprintf(report,"graphics-handshake=%s\n",graphics_handshake ?
            (graphics_handshake_ok ? "pass" : "fail") : "none");
        fprintf(report, "post-exit-observation-ms=%lu\n", post_exit_observation_ms);
        if (!dedicated_console) {
            DWORD members[64];
            DWORD count = GetConsoleProcessList(members, ARRAYSIZE(members));
            DWORD index;
            fprintf(report, "console-owner-observer=%lu\n", GetCurrentProcessId());
            fprintf(report, "console-members-after-wait=%lu\n", count);
            for (index = 0; index < count && index < ARRAYSIZE(members); ++index)
                fprintf(report, "console-member=%lu\n", members[index]);
        }
        report_direct_children(report, child.dwProcessId,wait_status==WAIT_TIMEOUT,NULL);
        if (command_capture.root) report_command_exits(report, &command_capture);
        fprintf(report, "timeout-ms=%lu\n", (unsigned long)observation_timeout_ms);
        fprintf(report,"milestone-input=%u milestone-waits=%u milestone-wait-ms=%llu\n",
            (unsigned)milestone_input,milestone_waits,milestone_wait_ms);
        fprintf(report,"window-key-message-count=%lu window-enter-count=%lu\n",
            scripted_window_key_messages,scripted_window_enters);
        fprintf(report,"window-key-failure=%s error=%lu message=%u key=%u\n",
            scripted_key_failure,scripted_key_error,scripted_key_message,
            (unsigned)scripted_key_virtual);
        if (performance_timeline) {
            unsigned index;
            fprintf(report,"performance-samples=%u overflow=%u\n",performance_count,(unsigned)performance_overflow);
            for (index=0;index<performance_count;++index)
                fprintf(report,"performance phase=%s elapsed-ms=%llu wait-ms=%llu observed=%u detail=%s\n",
                    performance_samples[index].phase,performance_samples[index].elapsed_ms,
                    performance_samples[index].wait_ms,(unsigned)performance_samples[index].observed,
                    performance_samples[index].detail);
            if (performance_overflow) report_failed=1;
        }
        fprintf(report, "scripted-console-input=%s\n",
                scripted_console_input ?
                    (scripted_console_input_delivered ? "delivered" : "failed") :
                    "none");
        fprintf(report, "console-mouse-mode-observed=%s\n",
                observed_console_mouse_mode ? "yes" : "no");
        if (observe_console_mouse_mode && observed_console_mouse_mode)
            fprintf(report, "console-input-mode=0x%08lx\n",
                    (unsigned long)observed_console_input_mode);
        fprintf(report, "console-mouse-input=%s\n", observe_console_mouse_input ?
                (observed_console_mouse_input_delivered ? "delivered" : "failed") :
                "none");
        if (observe_console_mouse_input)
            fprintf(report, "console-mouse-input-ready=%s\n",
                    observed_console_mouse_input_ready ? "yes" : "no");
        if (scripted_console_input) {
            fprintf(report, "scripted-console-input-trigger=%s\n",
                scripted_console_input_marker ? scripted_console_input_marker :
                "visible-command-prompt");
            if (scripted_console_input_next_marker)
                fprintf(report, "scripted-console-input-next-trigger=%s\n",
                    scripted_console_input_next_marker);
            if (scripted_console_input_next2_marker)
                fprintf(report, "scripted-console-input-next2-trigger=%s\n",
                    scripted_console_input_next2_marker);
            if (scripted_console_input_next3_marker)
                fprintf(report, "scripted-console-input-next3-trigger=%s\n",
                    scripted_console_input_next3_marker);
            if (scripted_console_input_next4_marker)
                fprintf(report, "scripted-console-input-next4-trigger=%s\n",
                    scripted_console_input_next4_marker);
            if (scripted_console_input_next5_marker)
                fprintf(report, "scripted-console-input-next5-trigger=%s\n",
                    scripted_console_input_next5_marker);
            if (scripted_console_input_next6_marker)
                fprintf(report, "scripted-console-input-next6-trigger=%s\n",
                    scripted_console_input_next6_marker);
            fprintf(report, "scripted-console-input-sequence=%s\n",
                    scripted_console_input_sequence);
            fprintf(report, "scripted-console-input-ready=%s\n",
                scripted_console_input_ready ? "yes" : "no");
            if (scripted_console_input_next_marker)
                fprintf(report, "scripted-console-input-next-ready=%s\n",
                    scripted_console_input_next_ready ? "yes" : "no");
            if (scripted_console_input_next2_marker)
                fprintf(report, "scripted-console-input-next2-ready=%s\n",
                    scripted_console_input_next2_ready ? "yes" : "no");
            if (scripted_console_input_next3_marker)
                fprintf(report, "scripted-console-input-next3-ready=%s\n",
                    scripted_console_input_next3_ready ? "yes" : "no");
            if (scripted_console_input_next4_marker)
                fprintf(report, "scripted-console-input-next4-ready=%s\n",
                    scripted_console_input_next4_ready ? "yes" : "no");
            if (scripted_console_input_next5_marker)
                fprintf(report, "scripted-console-input-next5-ready=%s\n",
                    scripted_console_input_next5_ready ? "yes" : "no");
            if (scripted_console_input_next6_marker)
                fprintf(report, "scripted-console-input-next6-ready=%s\n",
                    scripted_console_input_next6_ready ? "yes" : "no");
            if (scripted_console_input_remaining_known && scripted_console_input_remaining) {
                INPUT_RECORD events[32];
                DWORD count;
                if (PeekConsoleInputW(input, events, ARRAYSIZE(events), &count))
                    for (DWORD i = 0; i < count; ++i)
                        fprintf(report, "remaining-event=%u\n", (unsigned)events[i].EventType);
            }
            if (scripted_console_input_remaining_known)
                fprintf(report, "scripted-console-input-remaining=%lu\n",
                        (unsigned long)scripted_console_input_remaining);
            else
                fprintf(report, "scripted-console-input-remaining=unavailable\n");
        }
        fprintf(report, "fixed-system-root=%s\n", fixed_system_root);
        fprintf(report, "fixed-system-root-chars=%lu\n",
                (unsigned long)strlen(fixed_system_root));
        fprintf(report, "fixed-system-root-short-chars=%lu\n",
                (unsigned long)fixed_system_root_short_length);
        if (fixed_system_root_short_length != 0 &&
            fixed_system_root_short_length < sizeof(fixed_system_root_short))
            fprintf(report, "fixed-system-root-short=%s\n",
                    fixed_system_root_short);
        if (image_identity.available) {
            fprintf(report, "image-module=%s\n", image_identity.module_name);
            fprintf(report, "image-path=%s\n", image_identity.module_path);
            fprintf(report, "image-base=0x%08lx\n",
                    (unsigned long)image_identity.base_address);
            fprintf(report, "image-size=0x%08lx\n",
                    (unsigned long)image_identity.image_size);
        } else {
            fprintf(report, "image-identity=unavailable\n");
        }
        if (have_timed_context) {
            fprintf(report, "stop-eip=0x%08lx\n", (unsigned long)timed_context.Eip);
            fprintf(report, "stop-esp=0x%08lx\n", (unsigned long)timed_context.Esp);
            fprintf(report, "stop-ebp=0x%08lx\n", (unsigned long)timed_context.Ebp);
            fprintf(report, "stop-eax=0x%08lx\n", (unsigned long)timed_context.Eax);
            fprintf(report, "stop-ebx=0x%08lx\n", (unsigned long)timed_context.Ebx);
            fprintf(report, "stop-ecx=0x%08lx\n", (unsigned long)timed_context.Ecx);
            fprintf(report, "stop-edx=0x%08lx\n", (unsigned long)timed_context.Edx);
            if (have_timed_fault_text)
                fprintf(report, "stop-fault=%s\n", timed_fault_text);
            if (have_timed_stack) {
                DWORD stack_index;
                for (stack_index = 0; stack_index < OBSERVATION_STACK_WORDS;
                     ++stack_index) {
                    fprintf(report, "stop-stack-%02lu=0x%08lx\n",
                            (unsigned long)stack_index,
                            (unsigned long)timed_stack[stack_index]);
                }
            } else {
                fprintf(report, "stop-stack=unavailable\n");
            }
            {
                DWORD thread_index;
                for (thread_index = 0; thread_index < timed_thread_count;
                     ++thread_index) {
                    observation_thread_context *thread =
                        &timed_threads[thread_index];
                    if (thread->context_available) {
                        DWORD frame_index;
                        fprintf(report,
                                "thread-%02lu=id:0x%08lx,eip:0x%08lx,esp:0x%08lx\n",
                                (unsigned long)thread_index,
                                (unsigned long)thread->thread_id,
                                (unsigned long)thread->context.Eip,
                                (unsigned long)thread->context.Esp);
                        for (frame_index = 0; frame_index < thread->frame_count;
                             ++frame_index) {
                            fprintf(report, "thread-%02lu-frame-%02lu=0x%08llx\n",
                                    (unsigned long)thread_index,
                                    (unsigned long)frame_index,
                                    (unsigned long long)thread->frames[frame_index]);
                        }
                    } else {
                        fprintf(report, "thread-%02lu=id:0x%08lx,context:unavailable\n",
                                (unsigned long)thread_index,
                                (unsigned long)thread->thread_id);
                    }
                }
            }
        } else if (wait_status == WAIT_TIMEOUT) {
            fprintf(report, "stop-context=unavailable\n");
        }
        if (ferror(report)) report_failed = 1;
        if (finish_record(report) != 0) report_failed = 1;
    } else {
        fprintf(stderr, "observer: cannot write final report %s\n", argv[3]);
        report_failed = 1;
    }
    if (command_capture.stop) CloseHandle(command_capture.stop);
    for (unsigned index = 0; index < command_capture.count; ++index)
        CloseHandle(command_capture.entries[index].handle);
    if (symbols_initialized) SymCleanup(child.hProcess);
    CloseHandle(child.hThread);
    CloseHandle(child.hProcess);
    CloseHandle(input);
    CloseHandle(output);
    return report_failed ? 70 : 0;
}
