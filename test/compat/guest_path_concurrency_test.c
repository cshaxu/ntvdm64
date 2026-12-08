#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <wchar.h>
#include "compat/include/guest_drives.h"

#define ITERATIONS 256u
typedef struct instance {
    compat_guest_drives *drives;
    HANDLE start,stop,switched;
    WCHAR directories[2][32];
    PWSTR root;
    DWORD identity,switches,pairs,files;
    LONG failure;
    BOOL split_pair;
} instance;

static DWORD WINAPI switch_directory(void *argument)
{
    instance *state=argument;
    if(WaitForSingleObject(state->start,10000)!=WAIT_OBJECT_0)return 1;
    while(WaitForSingleObject(state->stop,0)==WAIT_TIMEOUT){
        if(compat_guest_drives_set_directory(state->drives,
            state->directories[state->switches&1u])){
            InterlockedExchange(&state->failure,1);return 2;
        }
        ++state->switches;
        if(state->switches==1 && !SetEvent(state->switched))return 4;
    }
    return 0;
}

static DWORD WINAPI use_paths(void *argument)
{
    instance *state=argument;
    DWORD index;
    if(WaitForSingleObject(state->switched,10000)!=WAIT_OBJECT_0 ||
        WaitForSingleObject(state->stop,0)!=WAIT_TIMEOUT)return 1;
    for(index=0;index<ITERATIONS;++index){
        PWSTR first=NULL,second=NULL,guest=NULL;
        WCHAR *first_name,*second_name;
        HANDLE file=INVALID_HANDLE_VALUE;
        DWORD data[2]={state->identity,index},readback[2]={0},done=0;
        BOOL ok=FALSE;
        if(state->split_pair){
            if(compat_guest_drives_resolve(state->drives,L"a.dat",&guest,&first))goto finish;
            compat_guest_drives_free(guest);guest=NULL;
            Sleep(1); /* Negative control: another directory state may intervene. */
            if(compat_guest_drives_resolve(state->drives,L"b.dat",&guest,&second))goto finish;
            compat_guest_drives_free(guest);guest=NULL;
        }else if(compat_guest_drives_resolve_pair(state->drives,L"a.dat",L"b.dat",&first,&second))goto finish;
        if(_wcsnicmp(first,state->root,wcslen(state->root)) ||
            _wcsnicmp(second,state->root,wcslen(state->root)))goto finish;
        first_name=wcsrchr(first,L'\\');second_name=wcsrchr(second,L'\\');
        if(!first_name || !second_name || first_name-first!=second_name-second ||
            wcsncmp(first,second,(size_t)(first_name-first))){
            printf("pair-directory-mismatch instance=%lu iteration=%lu\n",state->identity,index);
            goto finish;
        }
        ++state->pairs;
        file=CreateFileW(first,GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
        if(file==INVALID_HANDLE_VALUE || !WriteFile(file,data,sizeof(data),&done,NULL) || done!=sizeof(data))goto finish;
        CloseHandle(file);file=INVALID_HANDLE_VALUE;
        if(!MoveFileW(first,second))goto finish;
        file=CreateFileW(second,GENERIC_READ,0,NULL,OPEN_EXISTING,0,NULL);
        if(file==INVALID_HANDLE_VALUE || !ReadFile(file,readback,sizeof(readback),&done,NULL) ||
            done!=sizeof(readback) || readback[0]!=state->identity || readback[1]!=index)goto finish;
        CloseHandle(file);file=INVALID_HANDLE_VALUE;
        if(!DeleteFileW(second))goto finish;
        ++state->files;ok=TRUE;
finish:
        if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);
        compat_guest_drives_free(first);compat_guest_drives_free(second);
        compat_guest_drives_free(guest);
        if(!ok){InterlockedExchange(&state->failure,1);return 3;}
    }
    return 0;
}

int wmain(int argc,WCHAR **argv)
{
    instance states[2]={0};
    HANDLE threads[4]={0},users[2],start=NULL,stop=NULL;
    WCHAR target[2048],ini[2048],directory[2048],before[32768],after[32768];
    PWSTR guest=NULL;
    DWORD mask,index,exit_code,result=1,created=0;
    BOOL joined=FALSE;
    if(argc!=2 && !(argc==3 && !wcscmp(argv[2],L"--split-pair")))return 64;
    if(!GetCurrentDirectoryW(32768,before) || !(mask=GetLogicalDrives()))return 65;
    start=CreateEventW(NULL,TRUE,FALSE,NULL);stop=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!start || !stop)goto finish;
    for(index=0;index<2;++index){
        instance *state=&states[index];
        unsigned side;
        state->identity=index+1;state->start=start;state->stop=stop;
        state->switched=CreateEventW(NULL,TRUE,FALSE,NULL);
        if(!state->switched)goto finish;
        state->split_pair=argc==3;
        swprintf_s(target,2048,L"%ls\\instance%lu",argv[1],index);
        swprintf_s(ini,2048,L"%ls\\instance%lu.ini",argv[1],index);
        if(!CreateDirectoryW(target,NULL) || !WritePrivateProfileStringW(L"Drives",L"C",target,ini))goto finish;
        for(side=0;side<2;++side){
            swprintf_s(state->directories[side],32,L"C:\\owner%lu-%u",index,side);
            swprintf_s(directory,2048,L"%ls%ls",target,state->directories[side]+2);
            if(!CreateDirectoryW(directory,NULL))goto finish;
        }
        if(compat_guest_drives_open(ini,&state->drives) ||
            compat_guest_drives_set_directory(state->drives,state->directories[0]) ||
            compat_guest_drives_resolve(state->drives,L"C:\\",&guest,&state->root))goto finish;
        compat_guest_drives_free(guest);guest=NULL;
        threads[created]=CreateThread(NULL,0,switch_directory,state,0,NULL);
        if(!threads[created])goto finish;
        ++created;
        threads[created]=CreateThread(NULL,0,use_paths,state,0,NULL);
        if(!threads[created])goto finish;
        users[index]=threads[created++];
    }
    if(!SetEvent(start))goto finish;
    if(WaitForMultipleObjects(2,users,TRUE,30000)!=WAIT_OBJECT_0)goto finish;
    SetEvent(stop);
    if(WaitForMultipleObjects(created,threads,TRUE,5000)!=WAIT_OBJECT_0)goto finish;
    joined=TRUE;
    for(index=0;index<2;++index){
        instance *state=&states[index];
        printf("instance=%lu switches=%lu pairs=%lu files=%lu failure=%ld\n",
            state->identity,state->switches,state->pairs,state->files,state->failure);
        if(!state->switches || state->pairs!=ITERATIONS || state->files!=ITERATIONS || state->failure)goto finish;
    }
    for(index=0;index<created;++index){
        if(!GetExitCodeThread(threads[index],&exit_code) || exit_code)goto finish;
    }
    if(!GetCurrentDirectoryW(32768,after) || wcscmp(before,after) || GetLogicalDrives()!=mask)goto finish;
    result=0;
finish:
    if(stop)SetEvent(stop);
    if(start)SetEvent(start);
    for(index=0;index<2;++index)if(states[index].switched)SetEvent(states[index].switched);
    if(created && !joined && WaitForMultipleObjects(created,threads,TRUE,5000)!=WAIT_OBJECT_0){
        /* Never free live threads' instance state. The owned process exits. */
        puts("FAIL owned thread retirement deadline");ExitProcess(124);
    }
    for(index=0;index<created;++index)CloseHandle(threads[index]);
    for(index=0;index<2;++index){
        if(states[index].switched)CloseHandle(states[index].switched);
        compat_guest_drives_free(states[index].root);
        compat_guest_drives_close(states[index].drives);
    }
    compat_guest_drives_free(guest);
    if(start)CloseHandle(start);if(stop)CloseHandle(stop);
    printf("concurrent-paths-result=%lu retired-before-close=1\n",result);
    return (int)result;
}
