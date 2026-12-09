/* Test-only controller for an exact image on the observer's private desktop.
 * Reuses existing frame and keyboard witnesses; no guest memory writes. */
#define main setup_observer_original_main
#include "console_startup_observer.c"
#undef main
static BOOL CALLBACK report_owned_window(HWND window,LPARAM owner)
{
    DWORD pid=0;char title[256],kind[128];
    GetWindowThreadProcessId(window,&pid);
    if(pid!=(DWORD)owner)return TRUE;
    GetClassNameA(window,kind,sizeof(kind));GetWindowTextA(window,title,sizeof(title));
    printf("window=%p visible=%d class=%s title=%s\n",window,IsWindowVisible(window),kind,title);
    return TRUE;
}
int main(int argc,char **argv)
{
    DWORD pid,length=MAX_PATH;HANDLE process,threads;THREADENTRY32 row={sizeof(row)};
    char image[MAX_PATH],desktop_name[128];HDESK target=NULL;BOOL found=FALSE;
    INPUT_RECORD keys[2]={0};WORD key=0;ULONGLONG deadline;BOOL captured=FALSE;
    if((argc!=5 && argc!=6) || !(pid=strtoul(argv[1],NULL,10)))return 64;
    process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,pid);
    if(!process || !QueryFullProcessImageNameA(process,0,image,&length) ||
       _stricmp(image,argv[2]) || WaitForSingleObject(process,0)!=WAIT_TIMEOUT)return 65;
    if(!strcmp(argv[4],"console-escape")){
        HANDLE input;DWORD written=0;BOOL ok;
        FreeConsole();
        if(!AttachConsole(pid))return 75;
        input=CreateFileA("CONIN$",GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
        if(input==INVALID_HANDLE_VALUE)return 76;
        keys[0].EventType=KEY_EVENT;keys[0].Event.KeyEvent.bKeyDown=TRUE;
        keys[0].Event.KeyEvent.wRepeatCount=1;keys[0].Event.KeyEvent.wVirtualKeyCode=VK_ESCAPE;
        keys[0].Event.KeyEvent.wVirtualScanCode=1;keys[0].Event.KeyEvent.uChar.AsciiChar=27;
        keys[1]=keys[0];keys[1].Event.KeyEvent.bKeyDown=FALSE;
        ok=WriteConsoleInputA(input,keys,2,&written) && written==2;
        CloseHandle(input);FreeConsole();return ok?0:70;
    }
    if(!strcmp(argv[4],"console")){
        HANDLE output;
        FreeConsole();
        if(!AttachConsole(pid))return 75;
        output=CreateFileA("CONOUT$",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
        if(output==INVALID_HANDLE_VALUE)return 76;
        write_console_snapshot(output,argv[3]);CloseHandle(output);FreeConsole();return 0;
    }
    if(!strcmp(argv[4],"console-typefile")){
        char path[MAX_PATH],text[256];FILE *f=NULL;size_t n,i;
        HANDLE input;DWORD written;BOOL ok=TRUE;
        if(snprintf(path,sizeof(path),"%s.input.txt",argv[3])<0 || fopen_s(&f,path,"rb"))return 77;
        n=fread(text,1,sizeof(text),f);fclose(f);
        if(n==sizeof(text))return 77;
        FreeConsole();if(!AttachConsole(pid))return 75;
        input=CreateFileA("CONIN$",GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
        if(input==INVALID_HANDLE_VALUE)return 76;
        for(i=0;i<n && ok;i++){
            SHORT vk=VkKeyScanA(text[i]);
            if(vk==-1){ok=FALSE;break;}
            ZeroMemory(keys,sizeof(keys));
            keys[0].EventType=KEY_EVENT;keys[0].Event.KeyEvent.bKeyDown=TRUE;
            keys[0].Event.KeyEvent.wRepeatCount=1;keys[0].Event.KeyEvent.wVirtualKeyCode=(WORD)(vk&255);
            keys[0].Event.KeyEvent.wVirtualScanCode=(WORD)MapVirtualKeyW(vk&255,MAPVK_VK_TO_VSC);
            keys[0].Event.KeyEvent.uChar.AsciiChar=text[i];
            keys[0].Event.KeyEvent.dwControlKeyState=(vk&256)?SHIFT_PRESSED:0;
            keys[1]=keys[0];keys[1].Event.KeyEvent.bKeyDown=FALSE;
            ok=WriteConsoleInputA(input,keys,2,&written) && written==2;
        }
        CloseHandle(input);FreeConsole();return ok?0:70;
    }
    if(argc==6){
        if(strncmp(argv[5],"NTVDMConsoleTest-",17))return 67;
        strcpy_s(desktop_name,sizeof(desktop_name),argv[5]);
        target=OpenDesktopA(desktop_name,0,FALSE,GENERIC_ALL);
        if(target && SetThreadDesktop(target))found=TRUE;
        else {printf("private-desktop-error=%lu\n",GetLastError());return 67;}
    }
    threads=CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0);
    if(threads==INVALID_HANDLE_VALUE)return 66;
    if(!found && Thread32First(threads,&row))do {
        HDESK desktop;DWORD needed;
        if(row.th32OwnerProcessID!=pid)continue;
        desktop=GetThreadDesktop(row.th32ThreadID);
        if(desktop && GetUserObjectInformationA(desktop,UOI_NAME,desktop_name,sizeof(desktop_name),&needed) &&
           !strncmp(desktop_name,"NTVDMConsoleTest-",17)){
            target=OpenDesktopA(desktop_name,0,FALSE,GENERIC_ALL);
            if(target && SetThreadDesktop(target)){found=TRUE;break;}
        }
    }while(Thread32Next(threads,&row));
    CloseHandle(threads);
    if(!found)return 67;
    if(!strcmp(argv[4],"windows")){EnumWindows(report_owned_window,(LPARAM)pid);return 0;}
    if(!strcmp(argv[4],"ignore") || !strcmp(argv[4],"dialog")){
        HWND dialog=NULL;DWORD owner=0;DWORD_PTR result=0;
        EnumWindows(find_dos_error_panel,(LPARAM)&dialog);
        if(!dialog)return 72;
        GetWindowThreadProcessId(dialog,&owner);
        printf("ignore-dialog=%p owner=%lu\n",dialog,owner);
        if(owner!=pid)return 73;
        { HWND child;char text[1024];
          for(child=GetWindow(dialog,GW_CHILD);child;child=GetWindow(child,GW_HWNDNEXT))
            if(GetWindowTextA(child,text,sizeof(text)))printf("control=%d text=%s\n",GetDlgCtrlID(child),text);
        }
        if(!strcmp(argv[4],"dialog"))return 0;
        if(!IsWindowVisible(GetDlgItem(dialog,102)))return 73;
        return SendMessageTimeoutW(GetDlgItem(dialog,102),BM_CLICK,0,0,SMTO_ABORTIFHUNG,3000,&result)?0:74;
    }
    scripted_window_frontend=pid;scripted_target_process=process;
    printf("pid=%lu image=%s desktop=%s action=%s\n",pid,image,desktop_name,argv[4]);
    deadline=GetTickCount64()+3000;
    do {captured=observer_capture_window_graphics(argv[3],"before");if(!captured)Sleep(25);}
    while(!captured && GetTickCount64()<deadline);
    if(!captured)return 68;
    if(!strcmp(argv[4],"capture"))return 0;
    if(!strcmp(argv[4],"clearfield")){
        unsigned i;
        for(i=0;i<24;i++){
            WORD v=i?VK_BACK:VK_END;
            keys[0].EventType=KEY_EVENT;keys[0].Event.KeyEvent.bKeyDown=TRUE;
            keys[0].Event.KeyEvent.wRepeatCount=1;keys[0].Event.KeyEvent.wVirtualKeyCode=v;
            keys[0].Event.KeyEvent.wVirtualScanCode=(WORD)MapVirtualKeyW(v,MAPVK_VK_TO_VSC);
            keys[1]=keys[0];keys[1].Event.KeyEvent.bKeyDown=FALSE;
            if(!write_window_key_records(keys,2))return 70;
            Sleep(100);
        }
        return 0;
    }
    if(!strcmp(argv[4],"typefile")){
        char path[MAX_PATH],text[256];FILE *f=NULL;size_t n,i;
        if(snprintf(path,sizeof(path),"%s.input.txt",argv[3])<0 || fopen_s(&f,path,"rb"))return 77;
        n=fread(text,1,sizeof(text)-1,f);fclose(f);
        for(i=0;i<n;i++){
            SHORT vk=VkKeyScanA(text[i]);
            if(vk==-1)return 78;
            keys[0].EventType=KEY_EVENT;keys[0].Event.KeyEvent.bKeyDown=TRUE;
            keys[0].Event.KeyEvent.wRepeatCount=1;keys[0].Event.KeyEvent.wVirtualKeyCode=(WORD)(vk&255);
            keys[0].Event.KeyEvent.wVirtualScanCode=(WORD)MapVirtualKeyW(vk&255,MAPVK_VK_TO_VSC);
            keys[0].Event.KeyEvent.dwControlKeyState=(vk&256)?SHIFT_PRESSED:0;
            keys[1]=keys[0];keys[1].Event.KeyEvent.bKeyDown=FALSE;
            if(!write_window_key_records(keys,2))return 70;
            Sleep(150);
        }
        Sleep(500);return 0;
    }
    if(!strcmp(argv[4],"enter"))key=VK_RETURN;
    else if(!strcmp(argv[4],"tab"))key=VK_TAB;
    else if(!strcmp(argv[4],"space"))key=VK_SPACE;
    else if(!strcmp(argv[4],"home"))key=VK_HOME;
    else if(!strcmp(argv[4],"down"))key=VK_DOWN;
    else if(!strcmp(argv[4],"up"))key=VK_UP;
    else if(!strcmp(argv[4],"shiftend"))key=VK_END;
    else if(!strcmp(argv[4],"escape"))key=VK_ESCAPE;
    else if(!strcmp(argv[4],"ctrlescape"))key=VK_ESCAPE;
    else if(!strcmp(argv[4],"altf4"))key=VK_F4;
    else if(!strcmp(argv[4],"alttab"))key=VK_TAB;
    else if(strlen(argv[4])==4 && !strncmp(argv[4],"alt",3) && argv[4][3]>='A' && argv[4][3]<='Z')key=(WORD)argv[4][3];
    else if(strlen(argv[4])==1 && argv[4][0]>='A' && argv[4][0]<='Z')key=(WORD)argv[4][0];
    else return 69;
    keys[0].EventType=KEY_EVENT;keys[0].Event.KeyEvent.bKeyDown=TRUE;
    keys[0].Event.KeyEvent.wRepeatCount=1;keys[0].Event.KeyEvent.wVirtualKeyCode=key;
    keys[0].Event.KeyEvent.wVirtualScanCode=(WORD)MapVirtualKeyW(key,MAPVK_VK_TO_VSC);
    keys[0].Event.KeyEvent.dwControlKeyState=NUMLOCK_ON|(!strcmp(argv[4],"shiftend")?SHIFT_PRESSED:0)|(!strcmp(argv[4],"ctrlescape")?LEFT_CTRL_PRESSED:0)|(!strncmp(argv[4],"alt",3)?LEFT_ALT_PRESSED:0)|((key==VK_DOWN || key==VK_UP)?ENHANCED_KEY:0);
    keys[1]=keys[0];keys[1].Event.KeyEvent.bKeyDown=FALSE;
    if(!strcmp(argv[4],"ctrlescape") || !strncmp(argv[4],"alt",3)){
        INPUT_RECORD chord[4]={0};unsigned i;
        BOOL alt=!strncmp(argv[4],"alt",3);
        chord[0]=keys[0];chord[0].Event.KeyEvent.wVirtualKeyCode=alt?VK_MENU:VK_CONTROL;
        chord[0].Event.KeyEvent.wVirtualScanCode=alt?0x38:0x1d;
        chord[1]=keys[0];chord[2]=keys[1];chord[3]=chord[0];
        chord[3].Event.KeyEvent.bKeyDown=FALSE;chord[3].Event.KeyEvent.dwControlKeyState=NUMLOCK_ON;
        for(i=0;i<4;i++){
            if(!write_window_key_records(&chord[i],1))return 70;
            Sleep(100);
        }
    }else if(!write_window_key_records(keys,2))return 70;
    Sleep(1000);
    captured=observer_capture_window_graphics(argv[3],"after");
    printf("input-delivered=1 after-frame=%d\n",captured);
    return captured?0:71;
}
