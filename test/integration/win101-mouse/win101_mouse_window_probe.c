/* Test-only output-boundary injection on the private frontend UI thread.
 * Does not test physical Raw Input/capture. Downstream is production code. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "../../support/window_frame_observation.h"
static DWORD wanted;
static HWND window;
static BOOL CALLBACK find(HWND w,LPARAM unused){
    DWORD pid;char name[64];(void)unused;
    GetWindowThreadProcessId(w,&pid);GetClassNameA(w,name,sizeof(name));
    if(pid==wanted && !strcmp(name,"LibKvmWindow")){window=w;return FALSE;}return TRUE;
}
static int probe(HDESK desktop,int argc,char **argv,FILE *report){
    DWORD thread,pid;HMODULE dll;HOOKPROC proc;HHOOK hook;
    HANDLE target,ack;WCHAR event[96];int result=1;
    const BOOL stream=report==stdout;
    BOOL console_key=(argc==10 || argc==14) && !strcmp(argv[4],"--console-key");
    BOOL records=argc>=10 && (argc-6)%4==0;
    BOOL keyboard=records && !strcmp(argv[4],"--key");
    BOOL mouse=records && !strcmp(argv[4],"--mouse");
    BOOL click=argc==8 && !strcmp(argv[4],"--click");
    BOOL frame=argc==5 && !strcmp(argv[3],"--frame");
    if(argc!=8 && !keyboard && !mouse && !console_key && !frame)return 64;
    window=NULL;
    if(!EnumDesktopWindows(desktop,find,0) && !window && !console_key){
        if(stream)return 68;
        fprintf(report,"enum-desktop-error=%lu\n",GetLastError());
        return 68;
    }
    if(!window && !console_key){
        if(stream)return 71;
        fprintf(report,"frontend=%lu awaiting-window=1\n",wanted);
        return 71;
    }
    thread=window?GetWindowThreadProcessId(window,&pid):0;pid=wanted;
    target=OpenProcess(SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION|(frame?PROCESS_VM_READ:0),FALSE,pid);
    if(!target)return 69;
    if(console_key){
        INPUT_RECORD input[2]={0};
        DWORD written, count=(DWORD)(argc-6)/4;
        HANDLE con;
        FreeConsole();
        if(!AttachConsole(pid)){CloseHandle(target);return 72;}
        con=CreateFileA("CONIN$",GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
        for(DWORD i=0;i<count;i++){
            char **fields=argv+5+4*i;
            KEY_EVENT_RECORD *key=&input[i].Event.KeyEvent;
            unsigned mods=strtoul(fields[3],NULL,0);
            input[i].EventType=KEY_EVENT;
            key->wRepeatCount=1;
            key->wVirtualScanCode=(WORD)strtoul(fields[0],NULL,0);
            key->wVirtualKeyCode=(WORD)strtoul(fields[1],NULL,0);
            key->bKeyDown=!!strtoul(fields[2],NULL,0);
            key->dwControlKeyState=((mods&1)?LEFT_CTRL_PRESSED:0)|((mods&2)?LEFT_ALT_PRESSED:0)|((mods&4)?SHIFT_PRESSED:0);
        }
        result=con!=INVALID_HANDLE_VALUE && WriteConsoleInputW(con,input,count,&written) && written==count?0:73;
        for(DWORD i=0;i<count;i++){
            const KEY_EVENT_RECORD *key=&input[i].Event.KeyEvent;
            fprintf(report,"console-key-delivered=%d scan=%u key=%u down=%u modifiers=%lu%c",!result,
                key->wVirtualScanCode,key->wVirtualKeyCode,(unsigned)key->bKeyDown,strtoul(argv[8+4*i],NULL,0),stream?'\t':'\n');
        }
        if(con!=INVALID_HANDLE_VALUE)CloseHandle(con);FreeConsole();
        CloseHandle(target);return result;
    }
    if(frame){
        observed_window_frame sample;
        if(observer_window_frame_read(target,window,&sample)){
            if(sample.frame.graphics){fprintf(report,"graphics %u %u\t",sample.graphics.width,sample.graphics.height);result=0;}
            else if(sample.text.text_columns<=1024 && sample.text.text_rows<=1024 && sample.text.stride<=1024 && sample.text.stride>=sample.text.text_columns){
                SIZE_T count=(SIZE_T)sample.text.stride*sample.text.text_rows;
                kvm_types_text_cell *cells=malloc(count*sizeof(*cells));
                if(cells && count<=sample.text.capacity && observer_read_bytes(target,sample.text.cells,cells,count*sizeof(*cells))){
                    fprintf(report,"text %u %u\t",sample.text.text_columns,sample.text.text_rows);
                    for(unsigned y=0;y<sample.text.text_rows;y++){for(unsigned x=0;x<sample.text.text_columns;x++){
                        unsigned c=observer_ascii(cells[y*sample.text.stride+x]);fputc(c>=32 && c<127?c:'.',report);
                    }fputc('\t',report);}result=0;
                }free(cells);
            }
        }
        CloseHandle(target);return result;
    }
    dll=LoadLibraryA(argv[3]);if(!dll){CloseHandle(target);return 70;}
    proc=(HOOKPROC)GetProcAddress(dll,"MouseInputHook");
    hook=proc?SetWindowsHookExW(WH_GETMESSAGE,proc,dll,thread):NULL;
    if(!hook){fprintf(report,"hook-error=%lu\n",GetLastError());goto done;}
    swprintf_s(event,96,L"Local\\NTVDM-Mouse-Probe-%lu-%lu-Input",pid,thread);
    /* Auto-reset consumes exactly one acceptance before the next record. */
    ack=CreateEventW(NULL,FALSE,FALSE,event);
    if(!ack || GetLastError()==ERROR_ALREADY_EXISTS) {if(ack)CloseHandle(ack);goto done;}
    UINT message=keyboard?WM_APP+0x5f2:click?WM_APP+0x5f3:WM_APP+0x5f0;
    /* --key scan vk down modifiers or --mouse dx dy buttons pause-ms.
     * The original three-argument mouse and click forms remain single actions. */
    for(int i=records?5:4;i<argc-1;i+=4) {
        char **a=argv+i;
        WPARAM value=keyboard?strtoul(a[1],NULL,0):strtoul(a[2],NULL,10);
        LPARAM position=keyboard?(LPARAM)(strtoul(a[0],NULL,0) |
            (strtoul(a[2],NULL,0)<<16) | (strtoul(a[3],NULL,0)<<24)):
            click?0:MAKELPARAM((SHORT)strtol(a[0],NULL,10),(SHORT)strtol(a[1],NULL,10));
        result=!(PostMessageW(window,message,value,position) &&
            WaitForSingleObject(ack,10000)==WAIT_OBJECT_0);
        fprintf(report,"frontend=%lu thread=%lu sink-accepted=%d ",pid,thread,!result);
        if(keyboard)fprintf(report,"scan=%s key=%s down=%s modifiers=%s",a[0],a[1],a[2],a[3]);
        else fprintf(report,"dx=%s dy=%s buttons=%s",a[0],a[1],a[2]);
        fputc(stream?'\t':'\n',report);
        if(result)break;
        if(mouse && strcmp(a[3],"0"))Sleep(strtoul(a[3],NULL,10));
    }
    CloseHandle(ack);
done:
    if(hook)UnhookWindowsHookEx(hook);FreeLibrary(dll);CloseHandle(target);return result;
}

/* Keep only the desktop across commands. A shell-out may replace the window. */
static int batch(HDESK desktop,char **argv){
    char line[1024],*args[70]={argv[0],argv[1],argv[2],argv[3]};
    puts("ready");fflush(stdout);
    while(fgets(line,sizeof(line),stdin)){
        int count=4;
        char *next=NULL;
        if(!strchr(line,'\n'))return 64;
        if(!strcmp(line,"--frame\n")){
            char *sample[]={argv[0],argv[1],argv[2],"--frame",NULL};
            int status=probe(desktop,5,sample,stdout);
            printf("frame %d\n",status);
            fflush(stdout);
            continue;
        }
        for(char *word=strtok_s(line," \r\n",&next);word;word=strtok_s(NULL," \r\n",&next)){
            if(count>=(int)_countof(args)-1)return 64;
            args[count++]=word;
        }
        if(count<9 || (count-5)%4 || (strcmp(args[4],"--key") && strcmp(args[4],"--mouse") && strcmp(args[4],"--console-key")))return 64;
        int result=probe(desktop,count+1,args,stdout);
        if(result==71){
            puts("awaiting-window");fflush(stdout);
            continue;
        }
        if(result)return result;
        puts("done");fflush(stdout);
    }
    return ferror(stdin)?64:0;
}

int main(int argc,char **argv){
    if(argc<5)return 64;
    wanted=strtoul(argv[1],NULL,10);
    if(strncmp(argv[2],"NTVDMConsoleTest-",17) &&
       (strcmp(argv[2],"Default") || !GetEnvironmentVariableA("NTVDM_VISIBLE_SETUP",NULL,0)))return 65;
    HDESK original=GetThreadDesktop(GetCurrentThreadId());
    HDESK desktop=OpenDesktopA(argv[2],0,FALSE,DESKTOP_READOBJECTS|DESKTOP_ENUMERATE|DESKTOP_HOOKCONTROL|DESKTOP_WRITEOBJECTS);
    if(!desktop)return 67;
    if(!SetThreadDesktop(desktop)){CloseDesktop(desktop);return 68;}
    int result;
    if(argc==5 && !strcmp(argv[4],"--batch")) result=batch(desktop,argv);
    else {
        FILE *report=fopen(argv[argc-1],"w");
        result=report?probe(desktop,argc,argv,report):66;
        if(report)fclose(report);
    }
    SetThreadDesktop(original);
    CloseDesktop(desktop);
    return result;
}
