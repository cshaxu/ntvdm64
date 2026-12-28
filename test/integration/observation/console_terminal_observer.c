/* Bounded real-ConPTY COMMAND -> MEM -> EDIT -> MEM twice regression.
 * The Job owns only the test process tree; native Console cell snapshots
 * distinguish renderer replay defects from upstream buffer corruption.
 * Usage: observer <columns> <rows> <capture>.raw
 */
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include "observer-desktop.h"
#include <tlhelp32.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "kvm/base/frame_interface.h"
static HANDLE read_pipe, write_pipe, raw_log;
static HANDLE host_resize_seen;
static HANDLE lpt_pipe_server;
static volatile LONG lpt_pipe_connected, lpt_pipe_received;
static int lpt_mapping_active;
static volatile LONG comms_error_dialog_dismissed;
static DWORD WINAPI serve_lpt_pipe(void *unused) {
    char value; DWORD read; (void)unused;
    if (ConnectNamedPipe(lpt_pipe_server,NULL) || GetLastError()==ERROR_PIPE_CONNECTED) {
        InterlockedExchange(&lpt_pipe_connected,1);
        if (ReadFile(lpt_pipe_server,&value,1,&read,NULL) && read==1 && value=='Z')
            InterlockedExchange(&lpt_pipe_received,1);
    }
    return 0;
}
static DWORD WINAPI copy_output(void *unused) {
    char data[8193]; DWORD n,w;
    const char resize_code[]="\x1b[8;28;80t";
    size_t matched=0;
    (void)unused;
    while(ReadFile(read_pipe,data,sizeof(data)-1,&n,NULL)&&n) {
        data[n]=0;
        WriteFile(raw_log,data,n,&w,NULL);
        for(DWORD i=0;i<n;i++) {
            if(data[i]==resize_code[matched]) {
                if(++matched==sizeof(resize_code)-1) {
                    if(host_resize_seen)SetEvent(host_resize_seen);
                    matched=0;
                }
            } else matched=data[i]==resize_code[0] ? 1 : 0;
            if(i+3<n && !memcmp(data+i,"\x1b[6n",4))
                WriteFile(write_pipe,"\x1b[1;1R",6,&w,NULL);
        }
    }
    return 0;
}
static void send_keys(const char *s) {DWORD w=0;if(!WriteFile(write_pipe,s,(DWORD)strlen(s),&w,NULL)||w!=strlen(s))fprintf(stderr,"console input write failed: %lu/%lu\n",GetLastError(),(unsigned long)w);}

/* The title sample is read from NTVWM's own Console, not from a Terminal tab
 * label or from the observer's ConPTY. This test-only process attaches just
 * long enough to read the title and never writes to that Console. */
static DWORD s36_process_pid(const char *runtime,const char *name)
{
    char expected[MAX_PATH];HANDLE image;
    BY_HANDLE_FILE_INFORMATION wanted;
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
    PROCESSENTRY32 entry={0};DWORD result=0;
    snprintf(expected,sizeof(expected),"%s\\%s",runtime,name);
    image=CreateFileA(expected,0,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
        NULL,OPEN_EXISTING,0,NULL);
    if(snapshot==INVALID_HANDLE_VALUE || image==INVALID_HANDLE_VALUE ||
        !GetFileInformationByHandle(image,&wanted)) {
        if(snapshot!=INVALID_HANDLE_VALUE)CloseHandle(snapshot);
        if(image!=INVALID_HANDLE_VALUE)CloseHandle(image);
        return 0;
    }
    entry.dwSize=sizeof(entry);
    if(Process32First(snapshot,&entry))do {
        char path[MAX_PATH];DWORD size=sizeof(path);
        HANDLE process;
        if(_stricmp(entry.szExeFile,name))continue;
        process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,entry.th32ProcessID);
        if(process && QueryFullProcessImageNameA(process,0,path,&size)) {
            HANDLE candidate=CreateFileA(path,0,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                NULL,OPEN_EXISTING,0,NULL);
            BY_HANDLE_FILE_INFORMATION actual;
            if(candidate!=INVALID_HANDLE_VALUE) {
                if(GetFileInformationByHandle(candidate,&actual) &&
                    actual.dwVolumeSerialNumber==wanted.dwVolumeSerialNumber &&
                    actual.nFileIndexHigh==wanted.nFileIndexHigh &&
                    actual.nFileIndexLow==wanted.nFileIndexLow)
                    result=entry.th32ProcessID;
                CloseHandle(candidate);
            }
        }
        if(process)CloseHandle(process);
        if(result)break;
    }while(Process32Next(snapshot,&entry));
    CloseHandle(snapshot);CloseHandle(image);return result;
}
static void s36_note(const char *stage,const char *value)
{
    char line[256];DWORD written;
    int length=snprintf(line,sizeof(line),"\r\nS36-PROBE %s <%s>\r\n",stage,value);
    if(length>0 && length<(int)sizeof(line))WriteFile(raw_log,line,(DWORD)length,&written,NULL);
}
static HANDLE caf_probe_job;
static void repeat_guest_keys(HANDLE job,const char *stage);
static int s36_sample_title(const char *runtime,const char *stage,char *title,DWORD capacity)
{
    DWORD pid=s36_process_pid(runtime,"ntvwm.exe"),length,error;
    if(!pid){s36_note(stage,"ntvwm-not-found");return 0;}
    FreeConsole();
    if(!AttachConsole(pid)){s36_note(stage,"attach-failed");return 0;}
    SetLastError(ERROR_SUCCESS);
    length=GetConsoleTitleA(title,capacity);
    error=GetLastError();
    if(capacity)title[capacity-1]=0;
    s36_note(stage,title);
    FreeConsole();
    return length || error==ERROR_SUCCESS;
}
static int s36_send_caf(DWORD console_pid)
{
    HANDLE input;INPUT_RECORD keys[2]={0};DWORD written=0;
    static unsigned caf_calls;
    ++caf_calls;
    FreeConsole();
    if(!AttachConsole(console_pid)){s36_note("caf","attach-failed");return 0;}
    input=CreateFileW(L"CONIN$",GENERIC_READ|GENERIC_WRITE,
        FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
    if(input==INVALID_HANDLE_VALUE){s36_note("caf","conin-failed");FreeConsole();return 0;}
    if(GetEnvironmentVariableA("MVDM_CAF_REAL_RECORDS",NULL,0)) {
        INPUT_RECORD sequence[6]={0},makes[3],breaks[3];DWORD first=0,last=0,make_count=0,break_count=0;
        char delay_text[16],selected[16]={0};DWORD delay=0;unsigned i;
        WORD vk[]={VK_CONTROL,VK_MENU,'I','I',VK_MENU,VK_CONTROL};
        WORD scan[]={0x1d,0x38,0x17,0x17,0x38,0x1d};
        DWORD flags[]={LEFT_CTRL_PRESSED,LEFT_CTRL_PRESSED|LEFT_ALT_PRESSED,
            LEFT_CTRL_PRESSED|LEFT_ALT_PRESSED,LEFT_CTRL_PRESSED|LEFT_ALT_PRESSED,
            LEFT_CTRL_PRESSED,0};
        if(GetEnvironmentVariableA("MVDM_CAF_RELEASE_DELAY",delay_text,sizeof(delay_text)))
            delay=(DWORD)strtoul(delay_text,NULL,10);
        if(caf_calls==1 && GetEnvironmentVariableA("MVDM_CAF_DELAY_SECOND_ONLY",NULL,0))delay=0;
        if(caf_calls>1)GetEnvironmentVariableA("MVDM_CAF_SINGLE_MODIFIER",selected,sizeof(selected));
        for(i=0;i<6;i++) {
            sequence[i].EventType=KEY_EVENT;sequence[i].Event.KeyEvent.bKeyDown=i<3;
            sequence[i].Event.KeyEvent.wRepeatCount=1;
            sequence[i].Event.KeyEvent.wVirtualKeyCode=vk[i];sequence[i].Event.KeyEvent.wVirtualScanCode=scan[i];
            sequence[i].Event.KeyEvent.dwControlKeyState=NUMLOCK_ON|flags[i];
            if((!strcmp(selected,"ctrl") && vk[i]==VK_MENU) ||
               (!strcmp(selected,"alt") && vk[i]==VK_CONTROL))continue;
            if(i<3)makes[make_count++]=sequence[i];else breaks[break_count++]=sequence[i];
        }
        if(caf_calls>1 && GetEnvironmentVariableA("MVDM_CAF_PREBALANCE",NULL,0)) {
            DWORD part=0,balanced=0,trigger=0;
            if(make_count>1 && break_count>1 &&
               WriteConsoleInputW(input,makes,make_count-1,&part) && part==make_count-1 &&
               WriteConsoleInputW(input,breaks+1,break_count-1,&balanced) && balanced==break_count-1 &&
               WriteConsoleInputW(input,makes+make_count-1,1,&trigger) && trigger==1)
                first=make_count;
            s36_note("prebalance",first==make_count ? "sent" : "failed");
        } else WriteConsoleInputW(input,makes,make_count,&first);
        if(first==make_count) {
            if(delay)Sleep(delay);
            if(delay && caf_probe_job)repeat_guest_keys(caf_probe_job,"guest-keys-before-late-release");
            WriteConsoleInputW(input,breaks,break_count,&last);
            if(delay && caf_probe_job) {
                Sleep(150);
                repeat_guest_keys(caf_probe_job,"guest-keys-after-late-release");
            }
        }
        CloseHandle(input);FreeConsole();s36_note("caf-physical-records",first==make_count && last==break_count ? "sent" : "failed");
        return first==make_count && last==break_count;
    }
    keys[0].EventType=KEY_EVENT;keys[0].Event.KeyEvent.bKeyDown=TRUE;
    keys[0].Event.KeyEvent.wRepeatCount=1;keys[0].Event.KeyEvent.wVirtualKeyCode='I';
    keys[0].Event.KeyEvent.wVirtualScanCode=0x17;
    keys[0].Event.KeyEvent.dwControlKeyState=NUMLOCK_ON|LEFT_CTRL_PRESSED|LEFT_ALT_PRESSED;
    keys[1]=keys[0];keys[1].Event.KeyEvent.bKeyDown=FALSE;
    WriteConsoleInputW(input,keys,2,&written);
    CloseHandle(input);FreeConsole();s36_note("caf",written==2?"sent":"write-failed");return written==2;
}
static int s36_window_title(const char *runtime,const char *stage,const char *expected)
{
    DWORD pid=s36_process_pid(runtime,"ntcon.exe"),actual_pid=0;
    char caption[128]={0};HWND window=FindWindowW(L"LibKvmWindow",NULL);
    if(!pid || !window || !IsWindowVisible(window)){
        s36_note(stage,"window-not-visible");return 0;
    }
    GetWindowThreadProcessId(window,&actual_pid);
    if(pid!=actual_pid || !GetWindowTextA(window,caption,sizeof(caption))){
        s36_note(stage,"window-owner-or-title-failed");return 0;
    }
    s36_note(stage,caption);return !strcmp(caption,expected);
}
static int s36_close_window(void)
{
    HWND window=FindWindowW(L"LibKvmWindow",NULL);
    ULONGLONG deadline=GetTickCount64()+5000;
    if(!window || !PostMessageW(window,WM_CLOSE,0,0)){
        s36_note("close-window","not-found-or-post-failed");return 0;
    }
    while(IsWindow(window) && GetTickCount64()<deadline)Sleep(25);
    s36_note("close-window",IsWindow(window)?"still-open":"closed");
    return !IsWindow(window);
}
#include "../../support/window_frame_observation.h"
static int s37_unrequested_30,s37_requested_100x40,s37_returned_80x43;
static int s37_window_geometry(char *last,size_t capacity)
{
    HWND window=FindWindowW(L"LibKvmWindow",NULL);
    RECT client;DWORD pid;HANDLE process;observed_window_frame sample;
    char current[160],line[200];DWORD written;
    if(!window || !GetClientRect(window,&client))return 0;
    GetWindowThreadProcessId(window,&pid);
    process=OpenProcess(PROCESS_VM_READ,FALSE,pid);
    if(!process)return 0;
    if(!observer_window_frame_read(process,window,&sample)){CloseHandle(process);return 0;}
    if(sample.frame.graphics)
        snprintf(current,sizeof(current),"client=%ldx%ld graphics=%ux%u",
            client.right,client.bottom,sample.graphics.width,sample.graphics.height);
    else
        snprintf(current,sizeof(current),"client=%ldx%ld text=%ux%u font=%u",
            client.right,client.bottom,sample.text.text_columns,
            sample.text.text_rows,sample.text.font_height);
    if(!sample.frame.graphics) {
        if(sample.text.text_columns==80 && sample.text.text_rows==30)
            s37_unrequested_30=1;
        if(sample.text.text_columns==100 && sample.text.text_rows==40)
            s37_requested_100x40=1;
        if(sample.text.text_columns==80 && sample.text.text_rows==43)
            s37_returned_80x43=1;
    }
    CloseHandle(process);
    if(strcmp(current,last)) {
        int length=snprintf(line,sizeof(line),"\r\nS37-GEOM %s\r\n",current);
        if(length>0 && length<(int)sizeof(line))
            WriteFile(raw_log,line,(DWORD)length,&written,NULL);
        strcpy_s(last,capacity,current);
    }
    return 1;
}
static int s37_window_text(const char *text)
{
    HWND window=FindWindowW(L"LibKvmWindow",NULL);
    if(!window)return 0;
    while(*text) {
        if(!PostMessageW(window,WM_CHAR,(WPARAM)(BYTE)*text,1))return 0;
        ++text;
    }
    return 1;
}

/* Test-owned NTCON Window only. The hook executes on the Window thread and
 * gives native GetKeyboardState the same Ctrl/Alt transitions as the messages. */
static int repeat_window_caf(void)
{
    HWND window=FindWindowW(L"LibKvmWindow",NULL);
    HMODULE module;HHOOK hook;DWORD_PTR result;DWORD tid;
    char path[MAX_PATH];unsigned i;
    const UINT messages[]={WM_KEYDOWN,WM_SYSKEYDOWN,WM_SYSKEYDOWN,
        WM_SYSKEYUP,WM_SYSKEYUP,WM_KEYUP};
    const WPARAM keys[]={VK_CONTROL,VK_MENU,'I','I',VK_MENU,VK_CONTROL};
    const LPARAM params[]={1|(0x1dL<<16),1|(0x38L<<16)|(1L<<29),
        1|(0x17L<<16)|(1L<<29),1|(0x17L<<16)|(1L<<29)|(1L<<30)|(1L<<31),
        1|(0x38L<<16)|(1L<<29)|(1L<<30)|(1L<<31),1|(0x1dL<<16)|(1L<<30)|(1L<<31)};
    if(GetEnvironmentVariableW(L"MVDM_TEST_WINDOW_CLOSE_CONTROL",NULL,0)) {
        if(!window)return 0;
        s36_note("window-caf","using-window-close-control");
        return SendMessageTimeoutW(window,WM_CLOSE,0,0,SMTO_ABORTIFHUNG,3000,&result)!=0;
    }
    if(GetEnvironmentVariableW(L"MVDM_TEST_WINDOW_ATTACHED_KEYS",NULL,0)) {
        BYTE saved[256],state[256];MSG message;BOOL attached=FALSE,ok=TRUE;
        if(!window)return 0;
        tid=GetWindowThreadProcessId(window,NULL);
        /* Both threads belong to this private, test-owned desktop. Ensure
         * the observer has a queue before temporarily sharing its key state. */
        PeekMessageW(&message,NULL,WM_USER,WM_USER,PM_NOREMOVE);
        if(!AttachThreadInput(GetCurrentThreadId(),tid,TRUE))return 0;
        attached=TRUE;
        if(!GetKeyboardState(saved))ok=FALSE;
        if(ok)memcpy(state,saved,sizeof(state));
        for(i=0;ok && i<6;i++) {
            BOOL down=i<3;
            if(keys[i]==VK_CONTROL) {
                state[VK_CONTROL]=(BYTE)((state[VK_CONTROL]&1)|(down ? 0x80 : 0));
                state[VK_LCONTROL]=(BYTE)((state[VK_LCONTROL]&1)|(down ? 0x80 : 0));
            } else if(keys[i]==VK_MENU) {
                state[VK_MENU]=(BYTE)((state[VK_MENU]&1)|(down ? 0x80 : 0));
                state[VK_LMENU]=(BYTE)((state[VK_LMENU]&1)|(down ? 0x80 : 0));
            }
            if(!SetKeyboardState(state)) {ok=FALSE;break;}
            if(!IsWindow(window))break;
            if(!SendMessageTimeoutW(window,messages[i],keys[i],params[i],SMTO_ABORTIFHUNG,3000,&result))break;
        }
        if(ok && !SetKeyboardState(saved))ok=FALSE;
        if(attached && !AttachThreadInput(GetCurrentThreadId(),tid,FALSE))ok=FALSE;
        s36_note("window-caf",ok && i>=3 ? "attached-input" : "attached-input-failed");
        return ok && i>=3;
    }
    if(!window || !GetEnvironmentVariableA("MVDM_CAF_HOOK_DLL",path,sizeof(path)))return 0;
    module=LoadLibraryA(path);if(!module){fprintf(stderr,"window input: LoadLibrary error %lu\n",GetLastError());return 0;}
    tid=GetWindowThreadProcessId(window,NULL);
    hook=SetWindowsHookExA(WH_CALLWNDPROC,(HOOKPROC)GetProcAddress(module,"caf_probe_hook"),module,tid);
    if(!hook){fprintf(stderr,"window input: SetWindowsHookEx error %lu thread %lu\n",GetLastError(),tid);FreeLibrary(module);return 0;}
    for(i=0;i<6;i++) {
        if(!IsWindow(window))break;
        if(!SendMessageTimeoutW(window,messages[i],keys[i],params[i],SMTO_ABORTIFHUNG,3000,&result))break;
    }
    UnhookWindowsHookEx(hook);FreeLibrary(module);
    s36_note("window-caf",i==6 ? "sent" : "partial");
    return i>=3;
}

static int repeat_window_physical(const char *text)
{
    HWND window=FindWindowW(L"LibKvmWindow",NULL);HMODULE module;HHOOK hook;
    char path[MAX_PATH];DWORD tid,pid=0;DWORD_PTR result;int ok=1;FARPROC callback;
    BOOL plain=GetEnvironmentVariableW(L"MVDM_TEST_WINDOW_CLOSE_CONTROL",NULL,0)!=0 ||
        GetEnvironmentVariableW(L"MVDM_TEST_WINDOW_ATTACHED_KEYS",NULL,0)!=0;
    if(!window || (!plain && !GetEnvironmentVariableA("MVDM_CAF_HOOK_DLL",path,sizeof(path))))return 0;
    module=NULL;hook=NULL;
    if(!plain) {
        module=LoadLibraryA(path);if(!module){fprintf(stderr,"window key: LoadLibrary error %lu\n",GetLastError());return 0;}
        tid=GetWindowThreadProcessId(window,&pid);
        callback=GetProcAddress(module,"caf_probe_hook");
        if(!callback){fprintf(stderr,"window key: GetProcAddress error %lu module %s\n",GetLastError(),path);FreeLibrary(module);return 0;}
        hook=SetWindowsHookExA(WH_CALLWNDPROC,(HOOKPROC)callback,module,tid);
        if(!hook){
            DWORD failure=GetLastError(),length=MAX_PATH;char target[MAX_PATH]={0};
            HANDLE process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
            if(process){QueryFullProcessImageNameA(process,0,target,&length);CloseHandle(process);}
            fprintf(stderr,"window key: SetWindowsHookEx error %lu process %lu thread %lu target %s module %s\n",failure,pid,tid,target,path);
            FreeLibrary(module);return 0;
        }
    }
    while(*text && ok) {
        SHORT mapping=VkKeyScanA(*text++);UINT key=(BYTE)mapping;
        UINT scan=MapVirtualKeyW(key,MAPVK_VK_TO_VSC);
        if(mapping==-1 || (mapping&0xff00) || !scan){fprintf(stderr,"window key: cannot map key %u\n",key);ok=0;break;}
        ok=SendMessageTimeoutW(window,WM_KEYDOWN,key,1|((LPARAM)scan<<16),SMTO_ABORTIFHUNG,3000,&result)!=0;
        if(ok)ok=SendMessageTimeoutW(window,WM_KEYUP,key,1|((LPARAM)scan<<16)|(1L<<30)|(1L<<31),SMTO_ABORTIFHUNG,3000,&result)!=0;
        if(!ok)fprintf(stderr,"window key: SendMessageTimeout error %lu key %u\n",GetLastError(),key);
    }
    if(hook)UnhookWindowsHookEx(hook);if(module)FreeLibrary(module);return ok;
}

static int repeat_window_modifiers(void)
{
    HWND window=FindWindowW(L"LibKvmWindow",NULL);DWORD_PTR result;unsigned i;
    char selected[16]={0};
    const WPARAM keys[]={VK_CONTROL,VK_CONTROL,VK_MENU,VK_MENU};
    const UINT msgs[]={WM_KEYDOWN,WM_KEYUP,WM_SYSKEYDOWN,WM_SYSKEYUP};
    const unsigned scans[]={0x1d,0x1d,0x38,0x38};
    if(!window)return 0;
    GetEnvironmentVariableA("MVDM_CAF_RECOVER",selected,sizeof(selected));
    for(i=0;i<4;i++) {
        if(!strcmp(selected,"ctrl") && i>=2)continue;
        if(!strcmp(selected,"alt") && i<2)continue;
        LPARAM lp=1|((LPARAM)scans[i]<<16);
        if(i==1 || i==3)lp|=(1L<<30)|(1L<<31);
        if(!SendMessageTimeoutW(window,msgs[i],keys[i],lp,SMTO_ABORTIFHUNG,3000,&result))return 0;
    }
    return 1;
}

static int repeat_window_contains(const char *needle,int diagnostic)
{
    HWND window=FindWindowW(L"LibKvmWindow",NULL);DWORD pid;HANDLE process;
    observed_window_frame sample;kvm_types_text_cell *cells;SIZE_T bytes,copied;char *text;
    size_t i;int found=0;
    if(!window)return 0;
    GetWindowThreadProcessId(window,&pid);process=OpenProcess(PROCESS_VM_READ,FALSE,pid);
    if(!process)return 0;
    if(!observer_window_frame_read(process,window,&sample) || !sample.frame.text ||
        sample.text.capacity>100000){CloseHandle(process);return 0;}
    bytes=sample.text.capacity*sizeof(*cells);
    cells=malloc(bytes);text=malloc(sample.text.capacity+1);
    if(cells && text && ReadProcessMemory(process,sample.text.cells,cells,bytes,&copied) && copied==bytes) {
        for(i=0;i<sample.text.capacity;i++)text[i]=observer_ascii(cells[i]);
        text[i]=0;found=strstr(text,needle)!=NULL;
        if(diagnostic && sample.text.text_columns && sample.text.cursor_row>=0 &&
           (unsigned)sample.text.cursor_row<sample.text.capacity/sample.text.text_columns) {
            size_t width=sample.text.text_columns;
            text[(sample.text.cursor_row+1)*width]=0;
            s36_note("cursor-row",text+sample.text.cursor_row*width);
        }
    }
    free(cells);free(text);CloseHandle(process);return found;
}

static int wait_window_text(const char *needle,DWORD timeout)
{
    ULONGLONG deadline=GetTickCount64()+timeout;
    do {
        if(repeat_window_contains(needle,0))return 1;
        Sleep(25);
    } while(GetTickCount64()<deadline);
    repeat_window_contains(needle,1);
    return 0;
}

static void repeat_frame_diagnostic(void)
{
    HWND window=FindWindowW(L"LibKvmWindow",NULL);DWORD pid=0;HANDLE process;
    observed_window_frame sample;char note[256];
    if(!window){s36_note("frame","no-window");return;}
    GetWindowThreadProcessId(window,&pid);process=OpenProcess(PROCESS_VM_READ,FALSE,pid);
    if(!process){snprintf(note,sizeof(note),"open-failed pid=%lu error=%lu",pid,GetLastError());s36_note("frame",note);return;}
    if(!observer_window_frame_read(process,window,&sample)) {
        snprintf(note,sizeof(note),"sample-failed pid=%lu error=%lu",pid,GetLastError());s36_note("frame",note);
    } else if(sample.frame.text) {
        snprintf(note,sizeof(note),"pid=%lu text=%ux%u cursor=%d,%d capacity=%lu",pid,
            sample.text.text_columns,sample.text.text_rows,sample.text.cursor_column,
            sample.text.cursor_row,(unsigned long)sample.text.capacity);s36_note("frame",note);
    } else s36_note("frame","graphics");
    CloseHandle(process);
}

/* Read-only observation of the installed worker's IsKeyDown array. Discover
 * the actual relocated operand from its unique machine-code signature; only
 * inspect a worker proven to belong to this probe's owned job. */
static void repeat_guest_keys(HANDLE job,const char *stage)
{
    const BYTE prefix[]={0x8b,0x44,0x24,0x04,0x8b,0x04,0x85};
    HANDLE file=INVALID_HANDLE_VALUE,snapshot=INVALID_HANDLE_VALUE,process=NULL,modules=INVALID_HANDLE_VALUE;
    BYTE *image=NULL;DWORD size=0,read=0,rva=0,found=0;SIZE_T got;unsigned i;
    IMAGE_DOS_HEADER *dos;IMAGE_NT_HEADERS32 *nt;IMAGE_SECTION_HEADER *sections;
    PROCESSENTRY32 entry={0};MODULEENTRY32 module={0};char note[256];
    file=CreateFileA("O:\\winnt\\system32\\ntvdm.exe",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,
        NULL,OPEN_EXISTING,0,NULL);
    if(file==INVALID_HANDLE_VALUE)goto fail;
    size=GetFileSize(file,NULL);if(size<sizeof(*dos) || size>100000000)goto fail;
    image=malloc(size);if(!image || !ReadFile(file,image,size,&read,NULL) || read!=size)goto fail;
    dos=(IMAGE_DOS_HEADER *)image;
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE || dos->e_lfanew<0 || (DWORD)dos->e_lfanew>size-sizeof(*nt))goto fail;
    nt=(IMAGE_NT_HEADERS32 *)(image+dos->e_lfanew);
    if(nt->Signature!=IMAGE_NT_SIGNATURE || nt->OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR32_MAGIC)goto fail;
    sections=IMAGE_FIRST_SECTION(nt);
    for(i=0;i<nt->FileHeader.NumberOfSections;i++) {
        DWORD j,start=sections[i].PointerToRawData,end=start+sections[i].SizeOfRawData;
        if(end<start || end>size)goto fail;
        if(!(sections[i].Characteristics&IMAGE_SCN_MEM_EXECUTE))continue;
        for(j=start;j+12<=end;j++)if(!memcmp(image+j,prefix,sizeof(prefix)) && image[j+11]==0xc3) {
            rva=sections[i].VirtualAddress+j-start;++found;
        }
    }
    if(found!=1)goto fail;
    snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);entry.dwSize=sizeof(entry);
    if(snapshot==INVALID_HANDLE_VALUE || !Process32First(snapshot,&entry))goto fail;
    do {
        BOOL owned=FALSE;char path[MAX_PATH];DWORD length=sizeof(path);
        if(_stricmp(entry.szExeFile,"ntvdm.exe"))continue;
        process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ,FALSE,entry.th32ProcessID);
        if(!process)continue;
        if(!IsProcessInJob(process,job,&owned) || !owned ||
           !QueryFullProcessImageNameA(process,0,path,&length) || _stricmp(path,"O:\\winnt\\system32\\ntvdm.exe")) {
            CloseHandle(process);process=NULL;continue;
        }
        break;
    }while(Process32Next(snapshot,&entry));
    if(!process)goto fail;
    modules=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,entry.th32ProcessID);
    module.dwSize=sizeof(module);
    if(modules==INVALID_HANDLE_VALUE || !Module32First(modules,&module))goto fail;
    {
        BYTE instruction[12];DWORD array;int ctrl=0,alt=0;
        if(!ReadProcessMemory(process,module.modBaseAddr+rva,instruction,sizeof(instruction),&got) ||
           got!=sizeof(instruction) || memcmp(instruction,prefix,sizeof(prefix)) || instruction[11]!=0xc3)goto fail;
        memcpy(&array,instruction+7,sizeof(array));
        if(!ReadProcessMemory(process,(void *)(ULONG_PTR)(array+58*sizeof(int)),&ctrl,sizeof(ctrl),&got) || got!=sizeof(ctrl) ||
           !ReadProcessMemory(process,(void *)(ULONG_PTR)(array+60*sizeof(int)),&alt,sizeof(alt),&got) || got!=sizeof(alt))goto fail;
        snprintf(note,sizeof(note),"pid=%lu ctrl=%d alt=%d code_rva=%lx array=%lx",entry.th32ProcessID,ctrl,alt,rva,array);
        s36_note(stage,note);
    }
    goto done;
fail:
    snprintf(note,sizeof(note),"unavailable error=%lu signature_count=%lu",GetLastError(),found);s36_note(stage,note);
done:
    if(modules!=INVALID_HANDLE_VALUE)CloseHandle(modules);
    if(process)CloseHandle(process);
    if(snapshot!=INVALID_HANDLE_VALUE)CloseHandle(snapshot);
    if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);
    free(image);
}

static char *read_terminal_log(const char *path) {
    HANDLE file; DWORD size,read; char *data=NULL;
    file=CreateFileA(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
    if(file==INVALID_HANDLE_VALUE)return NULL;
    size=GetFileSize(file,NULL);
    if(size!=INVALID_FILE_SIZE && size<1024*1024) {
        data=HeapAlloc(GetProcessHeap(),0,size+1);
        if(data && ReadFile(file,data,size,&read,NULL) && read==size) {
            /* PTY output can contain NUL between console updates. */
            for (DWORD i=0;i<read;i++) if(!data[i])data[i]='\1';
            data[read]=0;
        } else if(data) {
            HeapFree(GetProcessHeap(),0,data);
            data=NULL;
        }
    }
    CloseHandle(file);return data;
}
static int log_contains(const char *path,const char *needle) {
    char *data=read_terminal_log(path);
    if(!data)return 0;
    int found=strstr(data,needle)!=NULL;
    HeapFree(GetProcessHeap(),0,data);
    return found;
}
/* The first physical page containing the command output must still contain
 * the caller's banner.  NTCON may now project a 28-row DOS page into a
 * 30-row visible Console, so the physical buffer height is not a VGA mode. */
static int s33_first_command_page_kept_text(const char *raw_path,const char *expected) {
    char path[MAX_PATH],line[256];FILE *file=NULL;
    int in_page=0,banner=0,version=0;
    if(snprintf(path,sizeof(path),"%s.cells.txt",raw_path)<=0 ||
        fopen_s(&file,path,"r") || !file)return 0;
    while(fgets(line,sizeof(line),file)) {
        if(!strncmp(line,"t=",2)) {
            if(version)break;
            in_page=1;banner=0;version=0;
        } else if(in_page) {
            if(strstr(line,"Microsoft(R) Windows NT DOS") || strstr(line,"Microsoft(R) Windows DOS"))banner=1;
            if(strstr(line,expected))version=1;
        }
    }
    fclose(file);return in_page && banner && version;
}

static int s34_prompt_has_directory_tail(const char *raw_path) {
    char path[MAX_PATH],line[256];FILE *file=NULL;
    int dirty=0;
    if(snprintf(path,sizeof(path),"%s.cells.txt",raw_path)<=0 ||
        fopen_s(&file,path,"r") || !file)return -1;
    while(fgets(line,sizeof(line),file))
        if(strstr(line,"Dir(s)") && strchr(line,'>') &&
            ((line[3]>='A' && line[3]<='Z') ||
             (line[3]>='a' && line[3]<='z')) && line[4]==':' && line[5]=='\\')
            dirty=1;
    fclose(file);return dirty;
}

static int guest_command_failed(const char *path) {
    return log_contains(path,"Bad command or filename") ||
        log_contains(path,"is not recognized as an internal or external command");
}

/* S29 alone exercises the original missing-COM error direction.  The product
 * keeps the original modal ERRORPANEL and its explicit Abort/Ignore choices;
 * this test-only observer selects its source-defined IDCANCEL/Ignore branch
 * so a headless ConPTY run can prove return and cleanup rather than hang. */
static BOOL CALLBACK dismiss_comms_error_dialog(HWND window, LPARAM unused) {
    char title[128], klass[32];
    (void)unused;
    if (InterlockedCompareExchange(&comms_error_dialog_dismissed,0,0)) return FALSE;
    if (!GetClassNameA(window,klass,sizeof(klass)) || strcmp(klass,"#32770")) return TRUE;
    if (!GetWindowTextA(window,title,sizeof(title)) ||
        !strstr(title,"16 bit MS-DOS Subsystem")) return TRUE;
    if (PostMessageA(window,WM_COMMAND,MAKEWPARAM(IDCANCEL,0),0)) {
        InterlockedExchange(&comms_error_dialog_dismissed,1);
        return FALSE;
    }
    return TRUE;
}

static void dismiss_comms_error_dialog_until_seen(void) {
    for (int attempt=0; attempt<20 &&
         !InterlockedCompareExchange(&comms_error_dialog_dismissed,0,0); ++attempt) {
        EnumWindows(dismiss_comms_error_dialog,0);
        Sleep(250);
    }
}

/* An open CONOUT$ handle follows one buffer, not the active display.
 * Resolve it per snapshot across cooked/raw takeover and restoration.
 * Read cells by coordinates: a character stream may omit wide trailing cells. */
static DWORD active_cells(CONSOLE_SCREEN_BUFFER_INFO *info,CHAR_INFO *cells,DWORD capacity,DWORD *mode)
{
    HANDLE h=CreateFileA("CONOUT$",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
    if(h==INVALID_HANDLE_VALUE)return 0;
    DWORD count=0;
    if(GetConsoleScreenBufferInfo(h,info) && info->dwSize.X>0 && info->dwSize.Y>0){
        COORD grid={info->dwSize.X,(SHORT)min((DWORD)info->dwSize.Y,capacity/info->dwSize.X)};
        SMALL_RECT area={0,0,(SHORT)(grid.X-1),(SHORT)(grid.Y-1)};
        if(grid.Y && ReadConsoleOutputW(h,cells,grid,(COORD){0},&area) &&
           !area.Left && !area.Top && area.Right==grid.X-1 && area.Bottom==grid.Y-1){
            GetConsoleMode(h,mode);
            count=(DWORD)grid.X*grid.Y;
        }
    }
    CloseHandle(h);
    return count;
}

static DWORD WINAPI watch_cells(void *unused) {
    (void)unused;
    char path[MAX_PATH];GetEnvironmentVariableA("TEST_CELL_LOG",path,sizeof(path));
    FILE *f=fopen(path,"w");if(!f)return 1;
    DWORD previous=0,begin=GetTickCount();WCHAR data[16000];CHAR_INFO cells[16000];
    while(GetTickCount()-begin<45000) {
        CONSOLE_SCREEN_BUFFER_INFO info;DWORD count=0,hash=2166136261u,mode=0;
        count=active_cells(&info,cells,ARRAYSIZE(cells),&mode);
        if(count) {
            for(DWORD i=0;i<count;++i)data[i]=cells[i].Char.UnicodeChar;
            for(DWORD i=0;i<count;i++)hash=(hash^data[i])*16777619u;
            hash^=info.dwCursorPosition.X+info.dwCursorPosition.Y*4096u;
            hash^=mode;
            if(hash!=previous) {
                fprintf(f,"t=%lu buffer=%d,%d view=%d,%d,%d,%d cursor=%d,%d mode=%lu\n",GetTickCount()-begin,info.dwSize.X,info.dwSize.Y,info.srWindow.Left,info.srWindow.Top,info.srWindow.Right,info.srWindow.Bottom,info.dwCursorPosition.X,info.dwCursorPosition.Y,mode);
                for(DWORD row=0;row<count/info.dwSize.X;row++) {
                    fprintf(f,"%02lu|",row);
                    for(DWORD col=0;col<(DWORD)info.dwSize.X;col++){WCHAR c=data[row*info.dwSize.X+col];fputc(c>=32&&c<127?c:' ',f);}
                    fputc('\n',f);
                }
                fflush(f);previous=hash;
            }
        }Sleep(40);
    }fclose(f);return 0;
}

enum redirector_pipe { NO_SERVER, READ_BYTES, READ_DELAYED, WRITE_ASYNC, EXCHANGE };
typedef struct redirector_input_case {
    const char *probe, *result;
    enum redirector_pipe pipe;
    BOOL check_memory;
} redirector_input_case;

static const redirector_input_case redirector_input_cases[] = {
    {"VDMPASY\r", "ASYNC-OK", READ_DELAYED, TRUE},
    {"VDMPASW\r", "ASYNC-WRITE-OK", WRITE_ASYNC, TRUE},
    {"VDMNETAP\r", "NETAPI-OK", NO_SERVER, TRUE},
    {"VDMMSG\r", "NETMSG-REAL-ERROR-OK", NO_SERVER, TRUE},
    {"VDMPRDR\r", "READ-RETURNED VDMREDIR-TYPE-OK", READ_BYTES, TRUE},
    {"VDMPTX\r", "TRANSACT-OK", EXCHANGE, TRUE},
    {"VDMPCAL\r", "CALL-OK", EXCHANGE, TRUE},
    {"VDMPTMO\r", "PIPE-TIMEOUT-OK"},
    {"VDMMAIL\r", "MAILSLOT-OK"},
    {"VDMNEI\r", "NETENUM-OK"},
    {"VDMUSE\r", "NETUSE-ENUM-OK"},
    {"VDMWKSTA\r", "NETWKSTA-OK"},
    {"VDMWKSS\r", "NETWKSTA-SET-ORIGINAL-OK"},
    {"VDMSVC\r", "NETSVC-REAL-RESULT-OK"},
    {"VDMNETB\r", "NETBIOS-REAL-RESULT=", NO_SERVER, TRUE}
};

/* A fresh server per transaction, joined before reusing NTPTEST. */
static HANDLE named_pipe_server;
static DWORD WINAPI serve_named_pipe(void *arg)
{
    const redirector_input_case *test=arg;
    HANDLE pipe=named_pipe_server;
    DWORD count;
    if(!ConnectNamedPipe(pipe,NULL) && GetLastError()!=ERROR_PIPE_CONNECTED)return 1;
    if(test->pipe==EXCHANGE || test->pipe==WRITE_ASYNC) {
        char request[4];
        if(!ReadFile(pipe,request,sizeof(request),&count,NULL) ||
                count!=sizeof(request) || memcmp(request,"PING",4))return 2;
        if(test->pipe==WRITE_ASYNC)return 0;
    }
    if(test->pipe==READ_DELAYED) {
        char text[32];
        DWORD n=GetEnvironmentVariableA("MVDM_TEST_ASYNC_PIPE_DELAY_MS",text,sizeof(text));
        Sleep(n && n<sizeof(text) && strspn(text,"0123456789")==n ? (DWORD)strtoul(text,NULL,10) : 500);
    }
    const char *reply=test->pipe==READ_BYTES?"VDMREDIR-TYPE-OK\r\n":"PONG";
    DWORD size=(DWORD)strlen(reply);
    return WriteFile(pipe,reply,size,&count,NULL) && count==size ? 0 : 3;
}

static FILE *open_prompt_log(HANDLE process, const char *raw_path, char *prompt, size_t capacity)
{
    char runtime[MAX_PATH]="O:\\winnt",file[MAX_PATH];
    const ULONGLONG deadline=GetTickCount64()+12000;
    GetEnvironmentVariableA("TEST_RUNTIME_ROOT",runtime,sizeof(runtime));
    if(snprintf(prompt,capacity,"%s>",runtime)<0 ||
       snprintf(file,sizeof(file),"%s.cells.txt",raw_path)<0)return NULL;
    do {
        FILE *cells=fopen(file,"r");
        if(cells)return cells;
    } while(WaitForSingleObject(process,25)==WAIT_TIMEOUT && GetTickCount64()<deadline);
    return NULL;
}

/* The cursor must follow the exact expected line, with prerequisite output
 * above it in the same snapshot. Ignore partial rows from the live writer. */
static BOOL wait_prompt(FILE *cells, HANDLE process, const char *prompt, const char *after, DWORD timeout)
{
    const ULONGLONG deadline=GetTickCount64()+timeout;
    const size_t prompt_length=strlen(prompt);
    int cursor_x=-1,cursor_y=-1,marker_row=-1;
    char line[512];
    do {
        long start=ftell(cells);
        if(start<0)return FALSE;
        if(fgets(line,sizeof(line),cells)) {
            char *end=strchr(line,'\n'),*data=strchr(line,'|');
            int row;
            if(!end) {
                if(fseek(cells,start,SEEK_SET))return FALSE;
            } else if(line[0]=='t' && line[1]=='=') {
                char *cursor=strstr(line," cursor=");
                cursor_x=cursor_y=marker_row=-1;
                if(cursor)sscanf(cursor," cursor=%d,%d",&cursor_x,&cursor_y);
                continue;
            } else if(data && data-line==2 && sscanf(line,"%d",&row)==1) {
                ++data;
                /* A prior MEM report may still be visible above the new probe. */
                if(strstr(data,">VDM"))marker_row=-1;
                if(after && strstr(data,after))marker_row=row;
                if(row==cursor_y && cursor_x==(int)prompt_length &&
                        !_strnicmp(data,prompt,prompt_length) &&
                        strspn(data+prompt_length," \r\n")==strlen(data+prompt_length) &&
                        (!after || (marker_row>=0 && marker_row<row))) return TRUE;
                continue;
            } else continue;
        } else clearerr(cells);
        if(WaitForSingleObject(process,25)!=WAIT_TIMEOUT)return FALSE;
    } while(GetTickCount64()<deadline);
    return FALSE;
}

static BOOL run_redirector_probe(const redirector_input_case *test, FILE *cells, HANDLE process, const char *prompt)
{
    HANDLE server=NULL;
    ULONGLONG begin=GetTickCount64();
    if(test->pipe!=NO_SERVER) {
        BOOL exchange=test->pipe==EXCHANGE;
        named_pipe_server=CreateNamedPipeA("\\\\.\\pipe\\NTPTEST",
            exchange || test->pipe==WRITE_ASYNC ? PIPE_ACCESS_DUPLEX : PIPE_ACCESS_OUTBOUND,
            exchange ? PIPE_TYPE_MESSAGE|PIPE_READMODE_MESSAGE : PIPE_TYPE_BYTE,1,64,64,0,NULL);
        if(named_pipe_server==INVALID_HANDLE_VALUE)return FALSE;
        server=CreateThread(NULL,0,serve_named_pipe,(void *)test,0,NULL);
        if(!server){CloseHandle(named_pipe_server);return FALSE;}
    }
    send_keys(test->probe);
    BOOL ready=wait_prompt(cells,process,prompt,test->result,12000);
    DWORD status=0;
    if(server) {
        if(!ready)CancelSynchronousIo(server);
        ready=WaitForSingleObject(server,5000)==WAIT_OBJECT_0 &&
            GetExitCodeThread(server,&status) && status==0 && ready;
        CloseHandle(server);
        CloseHandle(named_pipe_server);
    }
    printf("%s ready=%d server=%lu elapsed-ms=%llu\n",test->result,ready,status,GetTickCount64()-begin);
    return ready;
}

static BOOL redirector_drive_input(HANDLE process, const char *raw_path)
{
    char prompt[MAX_PATH+1];
    FILE *cells=open_prompt_log(process,raw_path,prompt,sizeof(prompt));
    if(!cells)return FALSE;
    BOOL ready=wait_prompt(cells,process,prompt,NULL,12000);
    if(ready) {
        send_keys("system32\\REDIR.EXE\r");
        ready=wait_prompt(cells,process,prompt,"system32\\REDIR.EXE",12000);
    }
    for(size_t i=0;ready && i<ARRAYSIZE(redirector_input_cases);i++) {
        const redirector_input_case *test=&redirector_input_cases[i];
        ready=run_redirector_probe(test,cells,process,prompt);
        if(ready && test->check_memory) {
            send_keys("MEM\r");
            ready=wait_prompt(cells,process,prompt,"bytes total conventional memory",12000);
        }
    }
    if(ready)send_keys("exit\r");
    fclose(cells);
    return ready;
}

int main(int argc,char **argv) {
    char target[MAX_PATH];
    if(!observer_desktop_path(GetThreadDesktop(GetCurrentThreadId()),target))return 79;
    if(argc==2) {
        SECURITY_ATTRIBUTES sa={sizeof(sa),NULL,TRUE};DWORD mode=0,n;
        HANDLE ci=CreateFileA("CONIN$",GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,0,NULL);
        HANDLE co=CreateFileA("CONOUT$",GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,0,NULL);
        if(ci==INVALID_HANDLE_VALUE || co==INVALID_HANDLE_VALUE)return 66;
        char msg[128];snprintf(msg,sizeof(msg),"PTY child console input=%d output=%d\r\n",GetConsoleMode(ci,&mode),GetConsoleMode(co,&mode));WriteFile(co,msg,(DWORD)strlen(msg),&n,NULL);
        SetStdHandle(STD_INPUT_HANDLE,ci);SetStdHandle(STD_OUTPUT_HANDLE,co);SetStdHandle(STD_ERROR_HANDLE,co);
        CloseHandle(CreateThread(NULL,0,watch_cells,NULL,0,NULL));
        STARTUPINFOA startup={sizeof(startup)};PROCESS_INFORMATION child={0};
        char runtime[MAX_PATH]="O:\\winnt",cmd[MAX_PATH+32],system_directory[MAX_PATH];
        GetEnvironmentVariableA("TEST_RUNTIME_ROOT",runtime,sizeof(runtime));
        { char initial[MAX_PATH] = "COMMAND.COM";
          GetEnvironmentVariableA("MVDM_TEST_INITIAL_COMMAND",initial,sizeof(initial));
          if(GetEnvironmentVariableA("MVDM_TEST_DIRECT_CMD",NULL,0)) {
              if(!GetSystemDirectoryA(system_directory,sizeof(system_directory)))return 66;
              snprintf(cmd,sizeof(cmd),"%s\\cmd.exe /d /k",system_directory);
          }
          else {
              char launcher[MAX_PATH];
              snprintf(launcher,sizeof(launcher),"%s\\system32\\run16.exe",runtime);
              if(GetFileAttributesA(launcher)==INVALID_FILE_ATTRIBUTES)
                  snprintf(launcher,sizeof(launcher),"%s\\run16.exe",runtime);
              snprintf(cmd,sizeof(cmd),"\"%s\" --id=%lu %s",launcher,GetCurrentProcessId(),initial);
          } }
        {
            char launch[2 * MAX_PATH + 32];
            snprintf(launch,sizeof(launch),"PTY child runtime=%s command=%s\r\n",runtime,cmd);
            WriteFile(co,launch,(DWORD)strlen(launch),&n,NULL);
        }
        startup.dwFlags=STARTF_USESTDHANDLES;startup.hStdInput=ci;startup.hStdOutput=startup.hStdError=co;
        startup.lpDesktop=target;
        if(!CreateProcessA(NULL,cmd,NULL,NULL,TRUE,0,NULL,runtime,&startup,&child))return 66;
        WaitForSingleObject(child.hProcess,INFINITE);GetExitCodeProcess(child.hProcess,&n);
        /* Redirector already observed the final cells before sending exit. */
        if(strcmp(argv[1],"--redir-child"))Sleep(400);
        return n;
    }
    HANDLE in_read,out_write,thread,job;
    HPCON pty;
    STARTUPINFOEXA si={0};PROCESS_INFORMATION pi={0};SIZE_T bytes=0;
    HDESK s36_desktop=NULL;char s36_desktop_name[64]={0};
    COORD size;
    BOOL redirector_input=argc==5 && !strcmp(argv[4],"--vdmredir");
if(argc!=4 && (argc!=5 || (strcmp(argv[4],"--s38-window-reentry") && strcmp(argv[4],"--s38-idle-command") && strcmp(argv[4],"--s37-window-geometry") && strcmp(argv[4],"--s36-nested-title") && strcmp(argv[4],"--s33-first-ver") && strcmp(argv[4],"--s33-first-dir") && strcmp(argv[4],"--s34-full-dir") && strcmp(argv[4],"--mouse") && strcmp(argv[4],"--resize") && strcmp(argv[4],"--video-int10") && strcmp(argv[4],"--system-capability") && strcmp(argv[4],"--bios-capability") && strcmp(argv[4],"--support-capability") && strcmp(argv[4],"--disks-capability") && strcmp(argv[4],"--comms-capability") && strcmp(argv[4],"--comms-host-medium") && strcmp(argv[4],"--comms-loopback") && strcmp(argv[4],"--lpt-host-medium") && strcmp(argv[4],"--dosx-himem-capability") && strcmp(argv[4],"--pure-dos-capability") && strcmp(argv[4],"--ems-capability") && !redirector_input)))return 64;
    size.X=(SHORT)atoi(argv[1]);size.Y=(SHORT)atoi(argv[2]);
    if(argc==5 && !strcmp(argv[4],"--lpt-host-medium")) {
        lpt_pipe_server=CreateNamedPipeA("\\\\.\\pipe\\NTVDMLPTTEST",PIPE_ACCESS_INBOUND,PIPE_TYPE_BYTE|PIPE_WAIT,1,16,16,0,NULL);
        if(lpt_pipe_server==INVALID_HANDLE_VALUE)return 68;
        if(!DefineDosDeviceA(DDD_RAW_TARGET_PATH,"LPT1","\\Device\\NamedPipe\\NTVDMLPTTEST")){CloseHandle(lpt_pipe_server);return 69;}
        lpt_mapping_active=1; CloseHandle(CreateThread(NULL,0,serve_lpt_pipe,NULL,0,NULL));
    }
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits={0};
    char executable[MAX_PATH], command[MAX_PATH+16];
    GetModuleFileNameA(NULL,executable,sizeof(executable));
    snprintf(command,sizeof(command),"\"%s\" %s",executable,redirector_input?"--redir-child":"--child");
    { char path[MAX_PATH];snprintf(path,sizeof(path),"%s.cells.txt",argv[3]);SetEnvironmentVariableA("TEST_CELL_LOG",path); }
    raw_log=CreateFileA(argv[3],GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_ALWAYS,0,NULL);
    if(raw_log==INVALID_HANDLE_VALUE) {
        fprintf(stderr,"cannot create raw log (error %lu)\n",GetLastError());
        return 69;
    }
    host_resize_seen=CreateEventW(NULL,TRUE,FALSE,NULL);
    CreatePipe(&in_read,&write_pipe,NULL,0);CreatePipe(&read_pipe,&out_write,NULL,0);
    if(FAILED(CreatePseudoConsole(size,in_read,out_write,0,&pty)))return 65;
    CloseHandle(in_read);CloseHandle(out_write);
    thread=CreateThread(NULL,0,copy_output,NULL,0,NULL);
    InitializeProcThreadAttributeList(NULL,1,0,&bytes);
    si.lpAttributeList=HeapAlloc(GetProcessHeap(),0,bytes);
    InitializeProcThreadAttributeList(si.lpAttributeList,1,0,&bytes);
    UpdateProcThreadAttribute(si.lpAttributeList,0,PROC_THREAD_ATTRIBUTE_PSEUDOCONSOLE,pty,sizeof(pty),NULL,NULL);
    si.StartupInfo.cb=sizeof(si);
    if(argc==5 && (!strcmp(argv[4],"--s38-window-reentry") || !strcmp(argv[4],"--s36-nested-title") ||
        !strcmp(argv[4],"--s37-window-geometry"))) {
        snprintf(s36_desktop_name,sizeof(s36_desktop_name),"NTVDMConsoleTest-S36-%lu",GetCurrentProcessId());
        s36_desktop=CreateDesktopA(s36_desktop_name,NULL,NULL,0,GENERIC_ALL,NULL);
        if(!s36_desktop || !SetThreadDesktop(s36_desktop))return 79;
        if(!observer_desktop_path(s36_desktop,target))return 79;
    }
    si.StartupInfo.lpDesktop=target;
    job=CreateJobObjectA(NULL,NULL); limits.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    SetInformationJobObject(job,JobObjectExtendedLimitInformation,&limits,sizeof(limits));
    HANDLE saved_in=GetStdHandle(STD_INPUT_HANDLE),saved_out=GetStdHandle(STD_OUTPUT_HANDLE),saved_err=GetStdHandle(STD_ERROR_HANDLE);
    SetStdHandle(STD_INPUT_HANDLE,NULL);SetStdHandle(STD_OUTPUT_HANDLE,NULL);SetStdHandle(STD_ERROR_HANDLE,NULL);
    char work[MAX_PATH];
    DWORD length=GetEnvironmentVariableA("TEST_RUNTIME_ROOT",work,sizeof(work));
    if(!length || length>=sizeof(work))return 66;
    if(!CreateProcessA(NULL,command,NULL,NULL,FALSE,EXTENDED_STARTUPINFO_PRESENT|CREATE_SUSPENDED,NULL,work,&si.StartupInfo,&pi)) {
        DWORD error=GetLastError();
        SetStdHandle(STD_ERROR_HANDLE,saved_err);
        fprintf(stderr,"PTY child startup failed, error %lu\n",error);
        return 66;
    }
    SetStdHandle(STD_INPUT_HANDLE,saved_in);SetStdHandle(STD_OUTPUT_HANDLE,saved_out);SetStdHandle(STD_ERROR_HANDLE,saved_err);
    AssignProcessToJobObject(job,pi.hProcess);ResumeThread(pi.hThread);
    printf("launcher=%lu width=%d height=%d\n",pi.dwProcessId,size.X,size.Y);fflush(stdout);
    send_keys("\x1b[I");
    if(redirector_input) {
        BOOL ready=redirector_drive_input(pi.hProcess,argv[3]);
        DWORD wait=ready ? WaitForSingleObject(pi.hProcess,5000) : WAIT_TIMEOUT;
        DWORD code=0;
        GetExitCodeProcess(pi.hProcess,&code);
        printf("%s wait=%lu exit=%lu\n",argv[4],wait,code);
        CloseHandle(job);ClosePseudoConsole(pty);CloseHandle(write_pipe);
        WaitForSingleObject(thread,3000);CloseHandle(raw_log);
        char *data=read_terminal_log(argv[3]);
        if(!data)return 1;
        for(size_t i=0;i<ARRAYSIZE(redirector_input_cases);i++)
            if(!strstr(data,redirector_input_cases[i].result))ready=FALSE;
        if(!strstr(data,"bytes total conventional memory"))ready=FALSE;
        HeapFree(GetProcessHeap(),0,data);
        return ready && wait==WAIT_OBJECT_0 && code==1 ? 0:1;
    }
    FILE *prompt_log=NULL;
    char prompt[MAX_PATH+16];
    if(argc==5 && (!strcmp(argv[4],"--s34-full-dir") ||
            (!strcmp(argv[4],"--s38-window-reentry") && GetEnvironmentVariableA("MVDM_CAF_THREE_PROBE",NULL,0)))) {
        prompt_log=open_prompt_log(pi.hProcess,argv[3],prompt,sizeof(prompt));
        if(!prompt_log || !wait_prompt(prompt_log,pi.hProcess,prompt,NULL,12000)) {
            fprintf(stderr,"initial prompt not observed\n");
            return 80;
        }
    } else { char boot_wait_text[16]; DWORD boot_wait=6000;
      if(GetEnvironmentVariableA("MVDM_TEST_BOOT_WAIT_MS",boot_wait_text,
          sizeof(boot_wait_text))) boot_wait=(DWORD)strtoul(boot_wait_text,0,10);
      Sleep(boot_wait); }
    if(argc==5 && !strcmp(argv[4],"--s38-idle-command")) {
        char runtime[MAX_PATH]="O:\\winnt",launch[MAX_PATH+32];
        GetEnvironmentVariableA("TEST_RUNTIME_ROOT",runtime,sizeof(runtime));
        snprintf(launch,sizeof(launch),"%s\\run16 --id=%lu command\r",runtime,GetCurrentProcessId());
        send_keys(launch);
        Sleep(15000);
        send_keys("echo S38-OUTER-STATUS=%errorlevel%\r");Sleep(500);
        send_keys("mem\r");Sleep(3000);
        send_keys("exit\r");Sleep(800);send_keys("exit\r");
        WaitForSingleObject(pi.hProcess,5000);
        CloseHandle(job);ClosePseudoConsole(pty);CloseHandle(write_pipe);
        WaitForSingleObject(thread,3000);CloseHandle(raw_log);
        printf("s38-idle-command log=%s\n",argv[3]);
        return 0;
    }
    if(argc==5 && !strcmp(argv[4],"--s38-window-reentry")) {
        char runtime[MAX_PATH]="O:\\winnt",launch[MAX_PATH+32];
        if(GetEnvironmentVariableA("MVDM_CAF_THREE_PROBE",NULL,0)) {
            ULONGLONG deadline;int first=0,second=0;HWND w=NULL;
            caf_probe_job=job;
            if(!s36_send_caf(pi.dwProcessId))return 90;
            if(!wait_window_text(">",10000))return 91;
            w=FindWindowW(L"LibKvmWindow",NULL);if(!w)return 91;
            if(!repeat_window_physical("firstcaf"))return 92;
            first=wait_window_text("firstcaf",8000);
            s36_note("first-input",first ? "observed" : "missing");
            repeat_frame_diagnostic();
            repeat_guest_keys(job,"guest-keys-first");
            if(!repeat_window_caf())return 93;
            deadline=GetTickCount64()+8000;
            while(IsWindow(w) && GetTickCount64()<deadline)Sleep(25);
            if(IsWindow(w)){s36_note("second-caf","window-still-open");return 94;}
            s36_note("second-caf","window-retired");
            strcat_s(prompt,sizeof(prompt),"firstcaf");
            if(!wait_prompt(prompt_log,pi.hProcess,prompt,NULL,12000)) {
                s36_note("second-caf","console-input-not-restored");
                return 94;
            }
            fclose(prompt_log);
            if(!s36_send_caf(pi.dwProcessId))return 95;
            if(!wait_window_text(">firstcaf",10000))return 96;
            if(!repeat_window_physical("thirdcaf"))return 97;
            second=wait_window_text("thirdcaf",8000);
            s36_note("third-input",second ? "observed" : "missing");
            repeat_frame_diagnostic();
            repeat_guest_keys(job,"guest-keys-third");
            if(first && !second) {
                int recovered=0;
                if(repeat_window_modifiers() && repeat_window_physical("recovercaf")) {
                    recovered=wait_window_text("recovercaf",5000);
                }
                s36_note("modifier-recovery",recovered ? "observed" : "missing");
                repeat_guest_keys(job,"guest-keys-recovered");
            }
            printf("caf-three first=%d third=%d\n",first,second);fflush(stdout);
            s36_close_window();CloseHandle(job);ClosePseudoConsole(pty);CloseHandle(write_pipe);
            WaitForSingleObject(thread,3000);CloseHandle(raw_log);
            return first && second ? 0 : 1;
        }
        GetEnvironmentVariableA("TEST_RUNTIME_ROOT",runtime,sizeof(runtime));
        snprintf(launch,sizeof(launch),"%s\\run16 --id=%lu command\r",runtime,GetCurrentProcessId());
        send_keys(launch);Sleep(3000);
        if(!s36_send_caf(pi.dwProcessId))return 90;
        Sleep(1000);
        if(!s37_window_text("exit\r"))return 91;
        Sleep(3000);
        s36_note("second-launch","begin");
        send_keys(launch);Sleep(12000);
        s36_note("second-launch","after-12s");
        send_keys("mem\r");Sleep(3000);
        send_keys("exit\r");Sleep(800);send_keys("exit\r");
        WaitForSingleObject(pi.hProcess,5000);
        CloseHandle(job);ClosePseudoConsole(pty);CloseHandle(write_pipe);
        WaitForSingleObject(thread,3000);CloseHandle(raw_log);
        printf("s38-window-reentry log=%s\n",argv[3]);
        return 0;
    }
    if(argc==5 && !strcmp(argv[4],"--s37-window-geometry")) {
            char runtime[MAX_PATH]="O:\\winnt",launch[MAX_PATH+32],last[160]={0};
            ULONGLONG until;unsigned samples=0;
            int roundtrip=GetEnvironmentVariableA("MVDM_S37_ROUNDTRIP",NULL,0)!=0;
            int resize=GetEnvironmentVariableA("MVDM_S37_RESIZE",NULL,0)!=0;
            GetEnvironmentVariableA("TEST_RUNTIME_ROOT",runtime,sizeof(runtime));
            snprintf(launch,sizeof(launch),"%s\\run16 --id=%lu command\r",runtime,GetCurrentProcessId());
            send_keys(launch);Sleep(3000);
            if(!s36_send_caf(pi.dwProcessId))return 90;
            Sleep(800);
            if(!s37_window_geometry(last,sizeof(last)))return 91;
            if(!s37_window_text("ver\r"))return 92;
            until=GetTickCount64()+4000;
            while(GetTickCount64()<until) {
                samples+=(unsigned)s37_window_geometry(last,sizeof(last));
                Sleep(10);
            }
            if(roundtrip) {
                if(!s37_window_text("cmd\r"))return 94;
                until=GetTickCount64()+4000;
                while(GetTickCount64()<until) {
                    samples+=(unsigned)s37_window_geometry(last,sizeof(last));
                    Sleep(10);
                }
                if(resize) {
                    if(!s37_window_text("mode con cols=100 lines=40\r"))return 96;
                    until=GetTickCount64()+4000;
                    while(GetTickCount64()<until) {
                        samples+=(unsigned)s37_window_geometry(last,sizeof(last));
                        Sleep(10);
                    }
                }
                if(!s37_window_text("exit\r"))return 95;
                until=GetTickCount64()+4000;
                while(GetTickCount64()<until) {
                    samples+=(unsigned)s37_window_geometry(last,sizeof(last));
                    Sleep(10);
                }
            }
            if(!s36_close_window())return 93;
            send_keys("exit\r");Sleep(500);send_keys("exit\r");
            WaitForSingleObject(pi.hProcess,5000);
            CloseHandle(job);ClosePseudoConsole(pty);CloseHandle(write_pipe);
            WaitForSingleObject(thread,3000);CloseHandle(raw_log);
            printf("s37-window-geometry samples=%u unexpected30=%d native100x40=%d dos80x43=%d\n",
                samples,s37_unrequested_30,s37_requested_100x40,s37_returned_80x43);
            return samples && !s37_unrequested_30 &&
                (!resize || (s37_requested_100x40 && s37_returned_80x43)) ? 0 : 1;
    }
    if(argc==5 && !strcmp(argv[4],"--s36-nested-title")) {
        char runtime[MAX_PATH]="O:\\winnt",launch[MAX_PATH+32],title[128]={0};
        int outer,nested,inner,after,window_outer,window_nested,window_inner,window_after;
        GetEnvironmentVariableA("TEST_RUNTIME_ROOT",runtime,sizeof(runtime));
        snprintf(launch,sizeof(launch),"%s\\run16 --id=%lu cmd\r",runtime,GetCurrentProcessId());
        send_keys(launch);Sleep(3000);
        send_keys("title S36-OUTER\r");Sleep(1000);
        outer=s36_sample_title(runtime,"outer",title,sizeof(title)) &&
            !strcmp(title,"S36-OUTER");
        if(!s36_send_caf(pi.dwProcessId))return 80;
        Sleep(1200);
        window_outer=s36_window_title(runtime,"outer","S36-OUTER");
        if(!s36_close_window())return 81;
        send_keys("cmd\r");Sleep(1500);
        nested=s36_sample_title(runtime,"nested-before-title",title,sizeof(title)) &&
            !strcmp(title,"S36-OUTER - cmd");
        if(!s36_send_caf(pi.dwProcessId))return 86;
        Sleep(1200);
        window_nested=s36_window_title(runtime,"nested-before-title","S36-OUTER - cmd");
        if(!s36_close_window())return 87;
        send_keys("title S36-INNER\r");Sleep(1000);
        inner=s36_sample_title(runtime,"inner",title,sizeof(title)) &&
            !strcmp(title,"S36-INNER");
        if(!s36_send_caf(pi.dwProcessId))return 82;
        Sleep(1200);
        window_inner=s36_window_title(runtime,"inner","S36-INNER");
        if(!s36_close_window())return 83;
        send_keys("exit\r");Sleep(1500);
        after=s36_sample_title(runtime,"after-inner-exit",title,sizeof(title));
        if(!s36_send_caf(pi.dwProcessId))return 84;
        Sleep(1200);
        window_after=after && s36_window_title(runtime,"after-inner-exit",title);
        if(!s36_close_window())return 85;
        send_keys("exit\r");Sleep(500);send_keys("exit\r");
        WaitForSingleObject(pi.hProcess,5000);
        CloseHandle(job);ClosePseudoConsole(pty);CloseHandle(write_pipe);
        WaitForSingleObject(thread,3000);CloseHandle(raw_log);
        printf("s36-title outer=%d nested=%d inner=%d after=%d window=%d/%d/%d/%d\n",
            outer,nested,inner,after,window_outer,window_nested,window_inner,window_after);
        return outer && nested && inner && after && window_outer && window_nested &&
            window_inner && window_after ? 0 : 1;
    }
    if(argc==5 && (!strcmp(argv[4],"--s33-first-ver") || !strcmp(argv[4],"--s33-first-dir"))) {
        char runtime[MAX_PATH]="O:\\winnt",launch[MAX_PATH+32];
        int dir=!strcmp(argv[4],"--s33-first-dir");
        DWORD wait,code=STILL_ACTIVE;
        GetEnvironmentVariableA("TEST_RUNTIME_ROOT",runtime,sizeof(runtime));
        snprintf(launch,sizeof(launch),"%s\\run16 --id=%lu command\r",runtime,GetCurrentProcessId());
        send_keys(launch);Sleep(3000);
        send_keys(dir ? "dir AUTOEXEC.NT\r" : "ver\r");Sleep(7000);
        wait=WaitForSingleObject(pi.hProcess,0);
        send_keys("mem\r");Sleep(1500);
        send_keys("exit\r");Sleep(1200);send_keys("exit\r");
        WaitForSingleObject(pi.hProcess,5000);GetExitCodeProcess(pi.hProcess,&code);
        CloseHandle(job);ClosePseudoConsole(pty);CloseHandle(write_pipe);
        WaitForSingleObject(thread,3000);CloseHandle(raw_log);
        { int preserved=s33_first_command_page_kept_text(argv[3],
              dir ? "Directory of" : "Microsoft Windows [Version");
          int dos_alive=log_contains(argv[3],"bytes total conventional memory");
          printf("s33-child-after-command=%lu final=%lu preserved=%d dos-alive=%d\n",
              wait,code,preserved,dos_alive);
          return wait==WAIT_TIMEOUT && preserved && dos_alive ? 0 : 1; }
    }
    if(argc==5 && !strcmp(argv[4],"--s34-full-dir")) {
        char runtime[MAX_PATH]="O:\\winnt",launch[2*MAX_PATH+16],launcher[MAX_PATH],guest[MAX_PATH];
        DWORD wait,code=STILL_ACTIVE;
        int dirty,entered;BOOL directory_complete;
        GetEnvironmentVariableA("TEST_RUNTIME_ROOT",runtime,sizeof(runtime));
        snprintf(launcher,sizeof(launcher),"%s\\system32\\run16.exe",runtime);
        if(GetFileAttributesA(launcher)==INVALID_FILE_ATTRIBUTES)
            snprintf(launcher,sizeof(launcher),"%s\\run16.exe",runtime);
        snprintf(guest,sizeof(guest),"%s\\system32\\command.com",runtime);
        if(GetFileAttributesA(guest)==INVALID_FILE_ATTRIBUTES)
            snprintf(guest,sizeof(guest),"%s\\command.com",runtime);
        /* The package root is the test working directory, not an application
         * search path. Select the real guest just as we select the launcher. */
        snprintf(launch,sizeof(launch),"\"%s\" --id=%lu \"%s\"\r",launcher,GetCurrentProcessId(),guest);
        send_keys(launch);
        if(!wait_prompt(prompt_log,pi.hProcess,prompt,"Microsoft(R) Windows",12000)) {
            fprintf(stderr,"DOS prompt not observed\n");
            return 81;
        }
        {
            char probe[MAX_PATH];
            if(GetEnvironmentVariableA("MVDM_TEST_S34_SCROLL_MARGIN",probe,sizeof(probe))) {
                STARTUPINFOA start={sizeof(start)};PROCESS_INFORMATION helper={0};
                char line[3*MAX_PATH];
                if(WaitForSingleObject(host_resize_seen,7000)!=WAIT_OBJECT_0)return 76;
                snprintf(line,sizeof(line),"\"%s\" %lu \"%s.margin.txt\" vt-scroll-region-28",
                    probe,pi.dwProcessId,argv[3]);
                if(!CreateProcessA(NULL,line,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&start,&helper))
                    return 77;
                if(WaitForSingleObject(helper.hProcess,5000)!=WAIT_OBJECT_0 ||
                    !GetExitCodeProcess(helper.hProcess,&code) || code) {
                    CloseHandle(helper.hThread);CloseHandle(helper.hProcess);return 78;
                }
                CloseHandle(helper.hThread);CloseHandle(helper.hProcess);
            }
        }
        send_keys("dir\r");
        if((GetEnvironmentVariableA("MVDM_TEST_HOST_RETURNS_GEOMETRY",NULL,0) ||
            GetEnvironmentVariableA("MVDM_TEST_HOST_HONORS_GEOMETRY",NULL,0)) &&
            WaitForSingleObject(host_resize_seen,7000)==WAIT_OBJECT_0) {
            COORD host_size=size;
            if(GetEnvironmentVariableA("MVDM_TEST_HOST_HONORS_GEOMETRY",NULL,0))
                host_size.Y=28;
            ResizePseudoConsole(pty,host_size);
        }
        directory_complete=wait_prompt(prompt_log,pi.hProcess,prompt,"Dir(s)",20000);
        if(!directory_complete)
            fprintf(stderr,"first directory prompt not observed before deadline\n");
        {
            char probe[MAX_PATH];
            if(GetEnvironmentVariableA("MVDM_TEST_S34_BUFFER_TOGGLE",probe,sizeof(probe))) {
                STARTUPINFOA start={sizeof(start)};PROCESS_INFORMATION helper={0};
                char line[3*MAX_PATH];
                snprintf(line,sizeof(line),"\"%s\" %lu \"%s.toggle.txt\" buffer-toggle",
                    probe,pi.dwProcessId,argv[3]);
                if(!CreateProcessA(NULL,line,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&start,&helper))
                    return 74;
                if(WaitForSingleObject(helper.hProcess,5000)!=WAIT_OBJECT_0 ||
                    !GetExitCodeProcess(helper.hProcess,&code) || code) {
                    CloseHandle(helper.hThread);CloseHandle(helper.hProcess);return 75;
                }
                CloseHandle(helper.hThread);CloseHandle(helper.hProcess);
                send_keys("ver\r");Sleep(4000);
            } else if(GetEnvironmentVariableA("MVDM_TEST_S34_REPEAT_DIR",NULL,0)) {
                /* A second DIR must produce its own summary and clean prompt. */
                if(fseek(prompt_log,0,SEEK_END))return 82;
                send_keys("dir\r");
                directory_complete=directory_complete && wait_prompt(prompt_log,pi.hProcess,prompt,"Dir(s)",20000);
            }
        }
        wait=WaitForSingleObject(pi.hProcess,0);
        send_keys("exit\r");
        if(!wait_prompt(prompt_log,pi.hProcess,prompt,">exit",12000))return 83;
        fclose(prompt_log);
        send_keys("exit\r");
        WaitForSingleObject(pi.hProcess,5000);GetExitCodeProcess(pi.hProcess,&code);
        CloseHandle(job);ClosePseudoConsole(pty);CloseHandle(write_pipe);
        WaitForSingleObject(thread,3000);CloseHandle(raw_log);
        dirty=s34_prompt_has_directory_tail(argv[3]);
        entered=log_contains(argv[3],"Microsoft(R) Windows NT DOS") ||
                log_contains(argv[3],"Microsoft(R) Windows DOS");
        printf("s34-child-after-dir=%lu final=%lu entered-dos=%d dirty-prompt=%d\n",
            wait,code,entered,dirty);
        return directory_complete && wait==WAIT_TIMEOUT && entered && dirty==0 ? 0 : 1;
    }
    if(argc==5 && !strcmp(argv[4],"--video-int10")) {
        char video_command[MAX_PATH];
        if (!GetEnvironmentVariableA("MVDM_TEST_VIDEO_COMMAND",video_command,
                sizeof(video_command))) return 70;
        send_keys(video_command); send_keys("\r"); Sleep(2500);
        send_keys("mem\r"); Sleep(2000); send_keys("exit\r");
        { DWORD video_wait=WaitForSingleObject(pi.hProcess,5000),video_code=0;
          GetExitCodeProcess(pi.hProcess,&video_code);
          printf("video-int10 wait=%lu exit=%lu\n",video_wait,video_code); fflush(stdout);
          Sleep(300); CloseHandle(write_pipe); WaitForSingleObject(thread,3000);
          CloseHandle(raw_log);
          { int passed=video_wait==WAIT_OBJECT_0 && video_code==1 &&
              log_contains(argv[3],"S23_INT10_WRITER_OK") &&
              log_contains(argv[3],"VVVV") &&
              log_contains(argv[3],"S23I") &&
              log_contains(argv[3],"bytes total conventional memory") &&
              !guest_command_failed(argv[3]);
            CloseHandle(job);ClosePseudoConsole(pty);return passed?0:1; }
        }
    }
    if(argc==5 && !strcmp(argv[4],"--system-capability")) {
        char system_command[MAX_PATH];
        if (!GetEnvironmentVariableA("MVDM_TEST_SYSTEM_COMMAND",system_command,
                sizeof(system_command))) return 70;
        send_keys(system_command); send_keys("\r"); Sleep(5000);
        { DWORD system_wait=WaitForSingleObject(pi.hProcess,5000),system_code=0;
          GetExitCodeProcess(pi.hProcess,&system_code);
          printf("system-capability wait=%lu exit=%lu\n",system_wait,system_code); fflush(stdout);
          Sleep(300); CloseHandle(write_pipe); WaitForSingleObject(thread,3000);
          CloseHandle(raw_log);
          { int passed=log_contains(argv[3],"S24_SYSTEM_OK") &&
              !guest_command_failed(argv[3]);
            CloseHandle(job);ClosePseudoConsole(pty);return passed?0:1; }
        }
    }
    if(argc==5 && !strcmp(argv[4],"--bios-capability")) {
        char bios_command[MAX_PATH];
        if (!GetEnvironmentVariableA("MVDM_TEST_BIOS_COMMAND",bios_command,
                sizeof(bios_command))) return 70;
        send_keys(bios_command); send_keys("\r"); Sleep(3000);
        { DWORD bios_wait=WaitForSingleObject(pi.hProcess,5000),bios_code=0;
          GetExitCodeProcess(pi.hProcess,&bios_code);
          printf("bios-capability wait=%lu exit=%lu\n",bios_wait,bios_code); fflush(stdout);
          Sleep(300); CloseHandle(write_pipe); WaitForSingleObject(thread,3000);
          CloseHandle(raw_log);
          { int marker=log_contains(argv[3],"S26_BIOS_OK"),failed=guest_command_failed(argv[3]);
            int passed=marker && !failed;
            printf("bios-capability marker=%d guest-failure=%d\n",marker,failed); fflush(stdout);
            CloseHandle(job);ClosePseudoConsole(pty);return passed?0:1; }
        }
    }
    if(argc==5 && !strcmp(argv[4],"--support-capability")) {
        char support_command[MAX_PATH];
        if (!GetEnvironmentVariableA("MVDM_TEST_SUPPORT_COMMAND",support_command,
                sizeof(support_command))) return 70;
        send_keys(support_command); send_keys("\r"); Sleep(3000);
        { DWORD support_wait=WaitForSingleObject(pi.hProcess,5000),support_code=0;
          GetExitCodeProcess(pi.hProcess,&support_code);
          printf("support-capability wait=%lu exit=%lu\n",support_wait,support_code); fflush(stdout);
          Sleep(300); CloseHandle(write_pipe); WaitForSingleObject(thread,3000);
          CloseHandle(raw_log);
          { int marker=log_contains(argv[3],"S27_SUPPORT_OK"),failed=guest_command_failed(argv[3]);
            int passed=marker && !failed;
            printf("support-capability marker=%d guest-failure=%d\n",marker,failed); fflush(stdout);
            CloseHandle(job);ClosePseudoConsole(pty);return passed?0:1; }
        }
    }
    if(argc==5 && !strcmp(argv[4],"--disks-capability")) {
        char disks_command[MAX_PATH];
        if (!GetEnvironmentVariableA("MVDM_TEST_DISKS_COMMAND",disks_command,
                sizeof(disks_command))) return 71;
        send_keys(disks_command); send_keys("\r"); Sleep(3000);
        { DWORD disks_wait=WaitForSingleObject(pi.hProcess,5000),disks_code=0;
          GetExitCodeProcess(pi.hProcess,&disks_code);
          printf("disks-capability wait=%lu exit=%lu\n",disks_wait,disks_code); fflush(stdout);
          Sleep(300); CloseHandle(write_pipe); WaitForSingleObject(thread,3000);
          CloseHandle(raw_log);
          { int marker=log_contains(argv[3],"S28_DISKS_OK"),failed=guest_command_failed(argv[3]);
            int passed=marker && !failed;
            printf("disks-capability marker=%d guest-failure=%d\n",marker,failed); fflush(stdout);
            CloseHandle(job);ClosePseudoConsole(pty);return passed?0:1; }
        }
    }
    if(argc==5 && !strcmp(argv[4],"--comms-capability")) {
        char comms_command[MAX_PATH];
        if (!GetEnvironmentVariableA("MVDM_TEST_COMMS_COMMAND",comms_command,
                sizeof(comms_command))) return 72;
        send_keys(comms_command); send_keys("\r"); dismiss_comms_error_dialog_until_seen(); Sleep(1000);
        send_keys("mem\r"); Sleep(2000); send_keys("exit\r");
        { DWORD comms_wait=WaitForSingleObject(pi.hProcess,5000),comms_code=0;
          GetExitCodeProcess(pi.hProcess,&comms_code);
          printf("comms-capability wait=%lu exit=%lu\n",comms_wait,comms_code); fflush(stdout);
          Sleep(300); CloseHandle(write_pipe); WaitForSingleObject(thread,3000);
          CloseHandle(raw_log);
          { int marker=log_contains(argv[3],"S29_COMMS_OK"),failed=guest_command_failed(argv[3]);
            int dismissed=InterlockedCompareExchange(&comms_error_dialog_dismissed,0,0);
            int passed=comms_wait==WAIT_OBJECT_0 && comms_code==1 && dismissed && marker && !failed &&
                log_contains(argv[3],"bytes total conventional memory");
            printf("comms-capability dialog-ignore=%d marker=%d guest-failure=%d\n",dismissed,marker,failed); fflush(stdout);
            CloseHandle(job);ClosePseudoConsole(pty);return passed?0:1; }
        }
    }
    if(argc==5 && !strcmp(argv[4],"--comms-host-medium")) {
        { DWORD comms_wait=WaitForSingleObject(pi.hProcess,12000),comms_code=0;
          GetExitCodeProcess(pi.hProcess,&comms_code);
          printf("comms-host-medium wait=%lu exit=%lu\n",comms_wait,comms_code); fflush(stdout);
          Sleep(300); CloseHandle(write_pipe); WaitForSingleObject(thread,3000);
          CloseHandle(raw_log);
          { int marker=log_contains(argv[3],"S30_COM3_OPEN_OK") && log_contains(argv[3],"S30_COM3_TX_OK");
            int failed=log_contains(argv[3],"S30_COM3_OPEN_OR_TX_FAIL") || guest_command_failed(argv[3]);
            printf("comms-host-medium marker=%d guest-failure=%d\n",marker,failed); fflush(stdout);
            CloseHandle(job);ClosePseudoConsole(pty);return comms_wait==WAIT_OBJECT_0 && comms_code==0 && marker && !failed?0:1; }
        }
    }
    if(argc==5 && !strcmp(argv[4],"--comms-loopback")) {
        { DWORD comms_wait=WaitForSingleObject(pi.hProcess,12000),comms_code=0;
          GetExitCodeProcess(pi.hProcess,&comms_code);
          printf("comms-loopback wait=%lu exit=%lu\n",comms_wait,comms_code); fflush(stdout);
          Sleep(300); CloseHandle(write_pipe); WaitForSingleObject(thread,3000);
          CloseHandle(raw_log);
          { int marker=log_contains(argv[3],"S30_COM3_LOOPBACK_TX_RX_OK");
            int failed=log_contains(argv[3],"S30_COM3_LOOPBACK_TX_RX_FAIL") || guest_command_failed(argv[3]);
            printf("comms-loopback marker=%d guest-failure=%d\n",marker,failed); fflush(stdout);
            CloseHandle(job);ClosePseudoConsole(pty);return comms_wait==WAIT_OBJECT_0 && comms_code==0 && marker && !failed?0:1; }
        }
    }
    if(argc==5 && !strcmp(argv[4],"--lpt-host-medium")) {
        DWORD lpt_wait=WaitForSingleObject(pi.hProcess,12000),lpt_code=0;
        GetExitCodeProcess(pi.hProcess,&lpt_code); Sleep(300); CloseHandle(write_pipe); WaitForSingleObject(thread,3000); CloseHandle(raw_log);
        if(lpt_mapping_active) DefineDosDeviceA(DDD_RAW_TARGET_PATH|DDD_REMOVE_DEFINITION|DDD_EXACT_MATCH_ON_REMOVE,"LPT1","\\Device\\NamedPipe\\NTVDMLPTTEST");
        printf("lpt-host-medium connected=%ld received=%ld wait=%lu exit=%lu\n",lpt_pipe_connected,lpt_pipe_received,lpt_wait,lpt_code); fflush(stdout);
        CloseHandle(lpt_pipe_server); CloseHandle(job); ClosePseudoConsole(pty);
        return lpt_wait==WAIT_OBJECT_0 && lpt_code==0 && lpt_pipe_connected && lpt_pipe_received && log_contains(argv[3],"S30_LPT1_WRITE_OK")?0:1;
    }
    if(argc==5 && (!strcmp(argv[4],"--dosx-himem-capability") || !strcmp(argv[4],"--pure-dos-capability"))) {
        const char *marker=!strcmp(argv[4],"--dosx-himem-capability") ? "S30_HIMEM_DOSX_OK" : "S30_PURE_DOS_OK";
        const char *failure=!strcmp(argv[4],"--dosx-himem-capability") ? "S30_HIMEM_DOSX_FAIL" : "S30_PURE_DOS_FAIL";
        DWORD profile_wait=WaitForSingleObject(pi.hProcess,12000),profile_code=0;
        GetExitCodeProcess(pi.hProcess,&profile_code);
        printf("profile-capability wait=%lu exit=%lu\n",profile_wait,profile_code); fflush(stdout);
        Sleep(300); CloseHandle(write_pipe); WaitForSingleObject(thread,3000);
        CloseHandle(raw_log);
        { int found=log_contains(argv[3],marker),failed=log_contains(argv[3],failure) || guest_command_failed(argv[3]);
          printf("profile-capability marker=%d guest-failure=%d\n",found,failed); fflush(stdout);
          CloseHandle(job);ClosePseudoConsole(pty);return profile_wait==WAIT_OBJECT_0 && profile_code==0 && found && !failed?0:1; }
    }
    if(argc==5 && !strcmp(argv[4],"--ems-capability")) {
        { DWORD ems_wait=WaitForSingleObject(pi.hProcess,12000),ems_code=0;
          GetExitCodeProcess(pi.hProcess,&ems_code);
          printf("ems-capability wait=%lu exit=%lu\n",ems_wait,ems_code); fflush(stdout);
          Sleep(300); CloseHandle(write_pipe); WaitForSingleObject(thread,3000);
          CloseHandle(raw_log);
          { int marker=log_contains(argv[3],"S30_HIMEM_ONLY_OK") && log_contains(argv[3],"S30_EMS_STATUS_OK") && log_contains(argv[3],"S30_EMS_MAP_OK") &&
                log_contains(argv[3],"S30_EMS_UNMAP_OK") && log_contains(argv[3],"S30_EMS_FREE_OK");
            int failed=log_contains(argv[3],"S30_EMS_FAIL");
            int passed=ems_wait==WAIT_OBJECT_0 && ems_code==0 && marker && !failed;
            printf("ems-capability marker=%d guest-failure=%d\n",marker,failed); fflush(stdout);
            CloseHandle(job);ClosePseudoConsole(pty);return passed?0:1; }
        }
    }
    send_keys("mem\r");Sleep(2500);
    send_keys("edit\r");Sleep(3500);send_keys("\x1b");Sleep(500);
    if(argc==5 && !strcmp(argv[4],"--resize")) {
        COORD narrow={45,10}, wide={120,30};
        if(FAILED(ResizePseudoConsole(pty,narrow)))return 67; Sleep(400);
        if(FAILED(ResizePseudoConsole(pty,wide)))return 67; Sleep(400);
        if(FAILED(ResizePseudoConsole(pty,size)))return 67; Sleep(400);
    }
    if(argc==5 && !strcmp(argv[4],"--mouse")) {
        send_keys("\x1b[<35;20;10M");Sleep(250);
        send_keys("\x1b[<0;20;10M");Sleep(250);
        send_keys("\x1b[<0;20;10m");Sleep(250);
    }
    send_keys("\x1b" "f");Sleep(500);send_keys("x");Sleep(2000);
    send_keys("mem\r");Sleep(2500);send_keys("mem\r");Sleep(2500);
    send_keys("exit\r");
    DWORD wait=WaitForSingleObject(pi.hProcess,5000),code=0;GetExitCodeProcess(pi.hProcess,&code);
    printf("wait=%lu exit=%lu\n",wait,code);fflush(stdout);
    CloseHandle(job);ClosePseudoConsole(pty);CloseHandle(write_pipe);
    WaitForSingleObject(thread,3000);CloseHandle(raw_log);
    return wait==WAIT_OBJECT_0 && code==1?0:1;
}
