/* Snapshot an owner's still-running Console after a reported native/DOS
 * handoff. Optional refresh-last-row rewrites exactly the existing cells. */
#define _WIN32_WINNT 0x0601
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <io.h>
#include <fcntl.h>
#include <string.h>

/* Only after the isolated launcher has acquired its dedicated Console. */
static BOOL type_setup_keys(const char *text)
{
    HANDLE input=CreateFileW(L"CONIN$",GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
        NULL,OPEN_EXISTING,0,NULL);
    BOOL ok=input!=INVALID_HANDLE_VALUE;
    INPUT_RECORD keys[64];
    DWORD used=0;
    while(ok && *text) {
        INPUT_RECORD *pair=keys+used;
        ZeroMemory(pair,2*sizeof(*pair));
        KEY_EVENT_RECORD *event=&pair[0].Event.KeyEvent;
        DWORD count;
        char c=*text++;
        /* ASCII record/unit separators encode setup menu up/down. */
        SHORT vk=c=='\x1e'?VK_UP:c=='\x1f'?VK_DOWN:VkKeyScanA(c);
        if(vk==VK_UP || vk==VK_DOWN)c=0;
        if(vk==-1){ok=FALSE;break;}
        pair[0].EventType=KEY_EVENT;
        event->bKeyDown=TRUE;
        event->wRepeatCount=1;
        event->wVirtualKeyCode=LOBYTE(vk);
        event->wVirtualScanCode=(WORD)MapVirtualKeyW(LOBYTE(vk),MAPVK_VK_TO_VSC);
        event->uChar.AsciiChar=c;
        if(HIBYTE(vk)&1)event->dwControlKeyState=SHIFT_PRESSED;
        pair[1]=pair[0];
        pair[1].Event.KeyEvent.bKeyDown=FALSE;
        used+=2;
        if(!*text || used==ARRAYSIZE(keys)) {
            ok=WriteConsoleInputA(input,keys,used,&count) && count==used;
            used=0;
        }
    }
    if(input!=INVALID_HANDLE_VALUE)CloseHandle(input);
    return ok;
}

/* Observe one complete dialogue on the observer's fixed 80x25 Console.
 * Each argument pair describes one prompt and its single reply. */
static int setup_dialog(FILE *log, int count, char **steps)
{
    char frame[80*25+1], previous[80*25+1]="";
    ULONGLONG start=GetTickCount64();
    for(int i=0;i<count;i+=2) {
        while(1) {
            DWORD n;
            /* NTCON can replace the active screen buffer during startup. */
            HANDLE current=CreateFileW(L"CONOUT$",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,
                NULL,OPEN_EXISTING,0,NULL);
            if(current==INVALID_HANDLE_VALUE)return 1;
            BOOL ok=ReadConsoleOutputCharacterA(current,frame,sizeof(frame)-1,(COORD){0,0},&n);
            CloseHandle(current);
            if(!ok || n!=sizeof(frame)-1) return 1;
            for(DWORD k=0;k<n;k++)if(!frame[k])frame[k]=' ';
            frame[n]=0;
            BOOL prompt=strstr(frame,steps[i])!=NULL;
            if(prompt && !memcmp(frame,previous,n)) break;
            if(memcmp(frame+23*80,previous+23*80,80) && strstr(frame+23*80,"Copying file"))
                fprintf(log,"%llu %.80s\n",GetTickCount64()-start,frame+23*80);
            memcpy(previous,frame,n);
            // Confirm a visible prompt with a second independent buffer read.
            if(!prompt)Sleep(5);
        }
        fprintf(log,"step=%d ms=%llu marker=%s\n",i/2,GetTickCount64()-start,steps[i]);
        for(int row=0;row<25;row++) fprintf(log,"%.80s\n",frame+80*row);
        if(fflush(log) || !type_setup_keys(steps[i+1])) return 1;
    }
    return 0;
}

// Buffer toggling and margin changes are used by the terminal observer. They only
// report success through the exit code and never transport a snapshot.
static int manipulate(const char *action)
{
    HANDLE output=CreateFileW(L"CONOUT$",GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
        NULL,OPEN_EXISTING,0,NULL);
    CONSOLE_SCREEN_BUFFER_INFO info;
    CHAR_INFO *last_row=NULL;
    int result=1;
    size_t total,column;
    if(output==INVALID_HANDLE_VALUE)return 66;
    if(!GetConsoleScreenBufferInfo(output,&info) ||
        info.dwSize.X<=0 || info.dwSize.Y<=0)goto done;
    total=(size_t)info.dwSize.X*info.dwSize.Y;
    if(total>1000000)goto done;
    if(!strcmp(action,"buffer-toggle")) {
        HANDLE temporary=CreateConsoleScreenBuffer(GENERIC_READ|GENERIC_WRITE,
            FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,CONSOLE_TEXTMODE_BUFFER,NULL);
        if(temporary==INVALID_HANDLE_VALUE)goto done;
        if(!SetConsoleActiveScreenBuffer(temporary)) {
            CloseHandle(temporary);goto done;
        }
        if(!SetConsoleActiveScreenBuffer(output)) {
            CloseHandle(temporary);goto done;
        }
        CloseHandle(temporary);
    } else if(!strcmp(action,"vt-scroll-region-28")) {
        DWORD mode,written;
        COORD position=info.dwCursorPosition;
        if(!GetConsoleMode(output,&mode) ||
            !SetConsoleMode(output,mode|ENABLE_VIRTUAL_TERMINAL_PROCESSING) ||
            !(GetEnvironmentVariableA("MVDM_TEST_S34_MARGIN_WRITEFILE",NULL,0) ?
                WriteFile(output,"\x1b[1;28r",7,&written,NULL) :
                WriteConsoleA(output,"\x1b[1;28r",7,&written,NULL)) || written!=7) {
            SetConsoleMode(output,mode);goto done;
        }
        SetConsoleMode(output,mode);
        if(!SetConsoleCursorPosition(output,position))goto done;
    } else if(!strcmp(action,"vt-erase-prompt-tail")) {
        DWORD mode,written;
        COORD position=info.dwCursorPosition;
        if(!GetConsoleMode(output,&mode) ||
            !SetConsoleMode(output,mode|ENABLE_VIRTUAL_TERMINAL_PROCESSING) ||
            !WriteConsoleA(output,"\x1b[K",3,&written,NULL) || written!=3) {
            SetConsoleMode(output,mode);goto done;
        }
        SetConsoleMode(output,mode);
        if(!SetConsoleCursorPosition(output,position))goto done;
    } else if((!strcmp(action,"vt-refresh") ||
        !strcmp(action,"vt-resize-28") || !strcmp(action,"vt-resize-30"))) {
        DWORD mode,done;
        const char *sequence=!strcmp(action,"vt-refresh") ?
            "\x1b[7t" : !strcmp(action,"vt-resize-30") ?
            "\x1b[8;30;80t" : "\x1b[8;28;80t";
        DWORD length=(DWORD)strlen(sequence);
        if(!GetConsoleMode(output,&mode))goto done;
        if(!SetConsoleMode(output,mode|ENABLE_VIRTUAL_TERMINAL_PROCESSING) ||
            !WriteConsoleA(output,sequence,length,&done,NULL) || done!=length) {
            SetConsoleMode(output,mode);goto done;
        }
        SetConsoleMode(output,mode);
    } else if(!strcmp(action,"vt-clear-replay")) {
        COORD span=info.dwSize,origin={0,0};
        SMALL_RECT rect={0,0,span.X-1,span.Y-1};
        CHAR_INFO *all=(CHAR_INFO *)calloc(total,sizeof(*all));
        DWORD mode,done;
        if(!all || !ReadConsoleOutputW(output,all,span,origin,&rect) ||
            !GetConsoleMode(output,&mode)) { free(all);goto done; }
        if(!SetConsoleMode(output,mode|ENABLE_VIRTUAL_TERMINAL_PROCESSING) ||
            !WriteConsoleA(output,"\x1b[H\x1b[2J",7,&done,NULL) || done!=7) {
            SetConsoleMode(output,mode);free(all);goto done;
        }
        rect.Left=rect.Top=0;rect.Right=span.X-1;rect.Bottom=span.Y-1;
        if(!WriteConsoleOutputW(output,all,span,origin,&rect)) {
            SetConsoleMode(output,mode);free(all);goto done;
        }
        SetConsoleCursorPosition(output,info.dwCursorPosition);
        SetConsoleMode(output,mode);
        free(all);
    } else {
        if(strcmp(action,"refresh-last-row") && strcmp(action,"invalidate-last-row") && strcmp(action,"marker-last-row"))goto done;
        COORD span={info.dwSize.X,1},origin={0,0};
        SMALL_RECT rect={0,info.dwSize.Y-1,info.dwSize.X-1,info.dwSize.Y-1};
        CHAR_INFO *temporary=NULL;
        last_row=(CHAR_INFO *)calloc((size_t)span.X,sizeof(*last_row));
        if(!last_row || !ReadConsoleOutputW(output,last_row,span,origin,&rect))goto done;
        if(!strcmp(action,"invalidate-last-row") || !strcmp(action,"marker-last-row")) {
            temporary=(CHAR_INFO *)malloc((size_t)span.X*sizeof(*temporary));
            if(!temporary)goto done;
            memcpy(temporary,last_row,(size_t)span.X*sizeof(*temporary));
            if(!strcmp(action,"marker-last-row")) {
                static const WCHAR marker[]=L"<S34-CONSOLE-CELL-PROBE>";
                for(column=0;column<sizeof(marker)/sizeof(marker[0])-1 &&
                    column+10<(size_t)span.X;++column)
                    temporary[column+10].Char.UnicodeChar=marker[column];
            } else for(column=0;column<(size_t)span.X;++column)
                temporary[column].Attributes^=BACKGROUND_INTENSITY;
            rect.Left=0;rect.Right=info.dwSize.X-1;
            rect.Top=rect.Bottom=info.dwSize.Y-1;
            if(!WriteConsoleOutputW(output,temporary,span,origin,&rect)) {
                free(temporary);goto done;
            }
            if(!strcmp(action,"marker-last-row"))Sleep(5000);
            free(temporary);
        }
        rect.Left=0;rect.Right=info.dwSize.X-1;
        rect.Top=rect.Bottom=info.dwSize.Y-1;
        if(!WriteConsoleOutputW(output,last_row,span,origin,&rect))goto done;
    }
    result=0;
done:
    free(last_row);CloseHandle(output);
    return result;
}

// Read the current active buffer on each request. KVM may replace it
// between frames. The protocol uses tabs for rows and only printable cells.
static BOOL screen(BOOL viewport)
{
    HANDLE output=CreateFileW(L"CONOUT$",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,
        NULL,OPEN_EXISTING,0,NULL);
    CONSOLE_SCREEN_BUFFER_INFO info;
    BOOL ok=FALSE;
    WCHAR *cells=NULL;
    DWORD read;
    if(output==INVALID_HANDLE_VALUE)return FALSE;
    if(!GetConsoleScreenBufferInfo(output,&info) || info.dwSize.X<=0 || info.dwSize.Y<=0)goto done;
    SMALL_RECT area=viewport ? info.srWindow : (SMALL_RECT){0,0,info.dwSize.X-1,info.dwSize.Y-1};
    DWORD total=(DWORD)info.dwSize.X*(area.Bottom-area.Top+1);
    if(total>1000000 || !(cells=malloc(total*sizeof(*cells))))goto done;
    if(!ReadConsoleOutputCharacterW(output,cells,total,(COORD){0,area.Top},&read) || read!=total)goto done;
    fputs("screen",stdout);
    for(int y=area.Top;y<=area.Bottom;++y) {
        fputc('\t',stdout);
        for(int x=area.Left;x<=area.Right;++x) {
            WCHAR c=cells[(y-area.Top)*info.dwSize.X+x];
            fputc(c>=32 && c<127 ? (int)c : ' ',stdout);
        }
    }
    ok=TRUE;
done:
    free(cells);CloseHandle(output);
    return ok;
}

// The typed Enter key is a literal CR. Only LF terminates a command.
// Do not keep the console attached between requests or extend its lifetime.
static int batch(void)
{
    char line[4096];
    if(_setmode(_fileno(stdin),_O_BINARY)<0)return 1;
    puts("ready");fflush(stdout);
    while(fgets(line,sizeof(line),stdin)) {
        char *end=strchr(line,'\n'), *op;
        if(!end)return 64;
        *end=0;
        DWORD pid=strtoul(line,&op,10);
        if(!pid || *op++!=' ')return 64;
        BOOL viewport=!strcmp(op,"viewport"),keys=!strncmp(op,"keys ",5);
        if(!keys && !viewport && strcmp(op,"screen"))return 64;
        BOOL ok=AttachConsole(pid);
        /* A prompt and the following input use separate attachments. Only
         * reconnect before input, never repeat a possibly partial write. */
        if(!ok && keys) {
            DWORD error=GetLastError();
            HANDLE owner=OpenProcess(SYNCHRONIZE,FALSE,pid);
            for(DWORD pause=1;owner && !ok && pause<=64;pause*=2) {
                if(WaitForSingleObject(owner,pause)!=WAIT_TIMEOUT)break;
                ok=AttachConsole(pid);
            }
            if(owner)CloseHandle(owner);
            fprintf(stderr,"AttachConsole %lu error %lu recovered %d\n",pid,error,ok);
        }
        if(ok) {
            ok=keys ? type_setup_keys(op+5) : screen(viewport);
            if(!FreeConsole())return 1;
            if(!ok && keys)return 2;
        }
        if(!ok)puts("unavailable");
        else puts(keys?"sent":"");
        if(fflush(stdout))return 1;
    }
    return ferror(stdin)?1:0;
}

int main(int argc,char **argv)
{
    char *end;
    FreeConsole();
    if(argc==2 && !strcmp(argv[1],"--batch"))return batch();
    if(argc<3)return 64;
    DWORD pid=strtoul(argv[1],&end,10);
    if(!pid || *end)return 64;
    if(!AttachConsole(pid))return 65;
    if(argc>=5 && argc%2 && !strcmp(argv[2],"setup-dialog"))
        return setup_dialog(stdout,argc-3,argv+3);
    if(argc!=3)return 64;
    return manipulate(argv[2]);
}
