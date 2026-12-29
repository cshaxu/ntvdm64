/* Read-only AMD64 frontend probe. Compile against the exact current frame ABI.
 * Snapshot is non-atomic, never acceptance by dimensions alone. No input sent. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lib/window/win32/context.h"
static BOOL batch;
static DWORD wanted;
static const char *output;
static int result=1;
static BOOL CALLBACK visit(HWND window,LPARAM unused) {
    DWORD pid;char kind[128];SIZE_T got;lib_window *snapshot;
    lib_window_win32_surface *context;
    HANDLE process,file;void *pixels;DWORD size,written;
    (void)unused;
    GetWindowThreadProcessId(window,&pid);GetClassNameA(window,kind,sizeof(kind));
    if(pid!=wanted || strcmp(kind,"LibKvmWindow"))return TRUE;
    process=OpenProcess(PROCESS_VM_READ|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    if(!process)return TRUE;
    snapshot=malloc(sizeof(*snapshot));if(!snapshot){CloseHandle(process);return FALSE;}
    ULONG_PTR address=(ULONG_PTR)GetWindowLongPtrA(window,GWLP_USERDATA);
    if(!address || !ReadProcessMemory(process,(void*)address,snapshot,sizeof(*snapshot),&got) || got!=sizeof(*snapshot))goto done;
    context=&snapshot->surface;
    fprintf(batch ? stderr : stdout,"pid=%lu non-atomic=1 callback-context=%p width=%u height=%u context=%p pixels=%p\n",
        pid,snapshot->context,context->width,context->height,(void*)address,(void*)context->pixels);
    if(!context->pixels || !context->width || !context->height || context->width>4096 || context->height>4096)goto done;
    size=context->width*context->height*4;pixels=malloc(size);if(!pixels)goto done;
    if(ReadProcessMemory(process,context->pixels,pixels,size,&got)&&got==size) {
        BITMAPFILEHEADER header={0};BITMAPINFOHEADER info={0};
        header.bfType=0x4d42;header.bfOffBits=sizeof(header)+sizeof(info);header.bfSize=header.bfOffBits+size;
        info.biSize=sizeof(info);info.biWidth=context->width;info.biHeight=-(LONG)context->height;
        info.biPlanes=1;info.biBitCount=32;info.biSizeImage=size;
        file=CreateFileA(output,GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
        if(file!=INVALID_HANDLE_VALUE) {
            BOOL ok=WriteFile(file,&header,sizeof(header),&written,NULL)&&written==sizeof(header);
            ok=ok&&WriteFile(file,&info,sizeof(info),&written,NULL)&&written==sizeof(info);
            ok=ok&&WriteFile(file,pixels,size,&written,NULL)&&written==size;
            CloseHandle(file);if(ok)result=0;else if(batch)DeleteFileA(output);
        }
    }
    free(pixels);
done:free(snapshot);CloseHandle(process);return TRUE;
}
int main(int argc,char **argv) {
    batch=argc==5 && !strcmp(argv[4],"--batch");
    if((argc!=4 && !batch) || !(wanted=strtoul(argv[1],NULL,10)))return 64;
    output=argv[3];
    HDESK desktop=OpenDesktopA(argv[2],0,FALSE,DESKTOP_READOBJECTS|DESKTOP_ENUMERATE);
    if(!desktop)return 65;
    if(batch) {
        puts("ready");
        fflush(stdout);
        int request;
        while((request=getchar())=='S') {
            result=1;
            EnumDesktopWindows(desktop,visit,0);
            puts("done");
            fflush(stdout);
        }
        result=request==EOF && !ferror(stdin)?0:64;
    } else EnumDesktopWindows(desktop,visit,0);
    CloseDesktop(desktop);
    return result;
}
