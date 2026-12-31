/* Read-only AMD64 frontend probe. Compile against the exact current frame ABI.
 * Snapshot is non-atomic, never acceptance by dimensions alone. No input sent. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lib/window/win32/context.h"
static DWORD wanted;
static DWORD size;
static BITMAPINFOHEADER info;
static void *pixels;

static BOOL CALLBACK visit(HWND window,LPARAM unused) {
    DWORD pid;char kind[128];SIZE_T got;lib_window *snapshot;
    lib_window_win32_surface *context;
    HANDLE process;
    (void)unused;
    GetWindowThreadProcessId(window,&pid);GetClassNameA(window,kind,sizeof(kind));
    if(pid!=wanted || strcmp(kind,"LibKvmWindow"))return TRUE;
    process=OpenProcess(PROCESS_VM_READ|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    if(!process)return TRUE;
    snapshot=malloc(sizeof(*snapshot));if(!snapshot){CloseHandle(process);return FALSE;}
    ULONG_PTR address=(ULONG_PTR)GetWindowLongPtrA(window,GWLP_USERDATA);
    if(!address || !ReadProcessMemory(process,(void*)address,snapshot,sizeof(*snapshot),&got) || got!=sizeof(*snapshot))goto done;
    context=&snapshot->surface;
    if(!context->pixels || !context->width || !context->height || context->width>4096 || context->height>4096)goto done;
    size=context->width*context->height*4;
    pixels=malloc(size);
    if(!pixels)goto done;
    if(!ReadProcessMemory(process,context->pixels,pixels,size,&got)||got!=size) {
        free(pixels);
        pixels=NULL;
        goto done;
    }
    info.biSize=sizeof(info);
    info.biWidth=context->width;
    info.biHeight=-(LONG)context->height;
    info.biPlanes=1;
    info.biBitCount=32;
    info.biSizeImage=size;
done:
    free(snapshot);
    CloseHandle(process);
    return pixels==NULL;
}

// One S request, one length-prefixed frame. Preserve the exact top-down
// bytes used by desktop signatures. Zero clears the baseline. One means
// a fresh read matched the last valid frame, including its dimensions.
static BOOL send_bytes(const void *data,DWORD count) {
    DWORD written;
    return WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),data,count,&written,NULL)&&written==count;
}

int main(int argc,char **argv) {
    if(argc!=3 || !(wanted=strtoul(argv[1],NULL,10)))return 64;
    HDESK desktop=OpenDesktopA(argv[2],0,FALSE,DESKTOP_READOBJECTS|DESKTOP_ENUMERATE);
    if(!desktop)return 65;
    int request;
    void *previous=NULL;
    BITMAPINFOHEADER prior={0};
    while((request=getchar())=='S') {
        EnumDesktopWindows(desktop,visit,0);
        BITMAPFILEHEADER header={0};
        header.bfType=0x4d42;
        header.bfOffBits=sizeof(header)+sizeof(info);
        DWORD length=pixels?header.bfOffBits+size:0;
        header.bfSize=length;
        if(pixels && previous && !memcmp(&prior,&info,sizeof(info)) && !memcmp(previous,pixels,size)) {
            DWORD repeat=1;
            free(pixels);
            pixels=NULL;
            if(!send_bytes(&repeat,sizeof(repeat)))break;
            continue;
        }
        BOOL sent=send_bytes(&length,sizeof(length)) &&
            (!pixels || (send_bytes(&header,sizeof(header)) && send_bytes(&info,sizeof(info)) && send_bytes(pixels,size)));
        free(previous);
        previous=pixels;
        prior=info;
        pixels=NULL;
        if(!sent)break;
    }
    free(previous);
    CloseDesktop(desktop);
    return request==EOF && !ferror(stdin)?0:64;
}
