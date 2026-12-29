#define WIN32_LEAN_AND_MEAN
#include <nt.h>
#include <stdio.h>
#include <wchar.h>
#include "compat/guest-fs/guest_fs.c"

#define COMPAT_GUEST_FS_TEST_ITERATIONS 256u
typedef struct compat_guest_fs_test_instance {
    compat_guest_fs_drives *drives;
    HANDLE start,stop,request,switched;
    WCHAR directories[2][32];
    compat_guest_fs_path root;
    DWORD identity,switches,pairs,files;
    LONG failure;
} compat_guest_fs_test_instance;

static BOOL compat_guest_fs_test_same_parent(PCWSTR first, PCWSTR second)
{
    PCWSTR a=wcsrchr(first,L'\\'), b=wcsrchr(second,L'\\');
    return a && b && a-first==b-second && !wcsncmp(first,second,(size_t)(a-first));
}

/* Force the split-call interleaving before the concurrent readers start. */
static BOOL compat_guest_fs_test_split_pair(compat_guest_fs_test_instance *state)
{
    compat_guest_fs_path x,y;
    return compat_guest_fs_resolve_pair(state->drives,L"a.dat",&x,NULL,NULL) &&
        compat_guest_fs_set_directory(state->drives,state->directories[1]) &&
        compat_guest_fs_resolve_pair(state->drives,L"b.dat",&y,NULL,NULL) &&
        !compat_guest_fs_test_same_parent(x.physical,y.physical) &&
        compat_guest_fs_set_directory(state->drives,state->directories[0]);
}

static DWORD WINAPI compat_guest_fs_test_switch_directory(void *argument)
{
    compat_guest_fs_test_instance *state=argument;
    if(WaitForSingleObject(state->start,10000)!=WAIT_OBJECT_0)return 1;
    HANDLE events[]={state->stop,state->request};
    for(;;){
        DWORD ready=WaitForMultipleObjects(2,events,FALSE,INFINITE);
        if(ready==WAIT_OBJECT_0)return 0;
        if(ready!=WAIT_OBJECT_0+1)return 1;
        /* Race each resolve, not the file I/O that follows it. */
        do{
            if(!compat_guest_fs_set_directory(state->drives,state->directories[state->switches&1u])){
                InterlockedExchange(&state->failure,1);return 2;
            }
            ++state->switches;
            if(ready==WAIT_OBJECT_0+1 && !SetEvent(state->switched))return 4;
            ready=WaitForMultipleObjects(2,events,FALSE,0);
        }while(ready==WAIT_TIMEOUT);
        if(ready==WAIT_OBJECT_0)return 0;
        if(ready!=WAIT_OBJECT_0+1 || !SetEvent(state->switched))return 4;
    }
}

static DWORD WINAPI compat_guest_fs_test_use_paths(void *argument)
{
    compat_guest_fs_test_instance *state=argument;
    DWORD index;
    if(WaitForSingleObject(state->start,10000)!=WAIT_OBJECT_0 ||
        WaitForSingleObject(state->stop,0)!=WAIT_TIMEOUT)return 1;
    for(index=0;index<COMPAT_GUEST_FS_TEST_ITERATIONS;++index){
        compat_guest_fs_path x,y;
        WCHAR *first=x.physical,*second=y.physical;
        HANDLE file=INVALID_HANDLE_VALUE;
        DWORD data[2]={state->identity,index},readback[2]={0},done=0;
        BOOL ok=FALSE;
        if(!SetEvent(state->request) || WaitForSingleObject(state->switched,10000)!=WAIT_OBJECT_0)goto finish;
        BOOL resolved=compat_guest_fs_resolve_pair(state->drives,L"a.dat",&x,L"b.dat",&y);
        if(!SetEvent(state->request) || WaitForSingleObject(state->switched,10000)!=WAIT_OBJECT_0 || !resolved)goto finish;
        if(_wcsnicmp(first,state->root.physical,wcslen(state->root.physical)) ||
            _wcsnicmp(second,state->root.physical,wcslen(state->root.physical)))goto finish;
        if(!compat_guest_fs_test_same_parent(first,second)){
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
        if(!ok){InterlockedExchange(&state->failure,1);return 3;}
    }
    return 0;
}

int wmain(int argc,WCHAR **argv)
{
    compat_guest_fs_test_instance states[2]={0};
    HANDLE threads[4]={0},users[2],start=NULL,stop=NULL;
    WCHAR target[2048],ini[2048],directory[2048],before[32768],after[32768];
    DWORD mask,index,exit_code,result=1,created=0;
    BOOL joined=FALSE;
    if(argc!=2)return 64;
    if(!GetCurrentDirectoryW(32768,before) || !(mask=GetLogicalDrives()))return 65;
    start=CreateEventW(NULL,TRUE,FALSE,NULL);stop=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!start || !stop)goto finish;
    for(index=0;index<2;++index){
        compat_guest_fs_test_instance *state=&states[index];
        unsigned side;
        state->identity=index+1;state->start=start;state->stop=stop;
        state->request=CreateEventW(NULL,FALSE,FALSE,NULL);
        state->switched=CreateEventW(NULL,FALSE,FALSE,NULL);
        if(!state->request || !state->switched)goto finish;
        swprintf_s(target,2048,L"%ls\\instance%lu",argv[1],index);
        swprintf_s(ini,2048,L"%ls\\instance%lu.ini",argv[1],index);
        if(!CreateDirectoryW(target,NULL) || !WritePrivateProfileStringW(L"Drives",L"C",target,ini))goto finish;
        for(side=0;side<2;++side){
            swprintf_s(state->directories[side],32,L"C:\\owner%lu-%u",index,side);
            swprintf_s(directory,2048,L"%ls%ls",target,state->directories[side]+2);
            if(!CreateDirectoryW(directory,NULL))goto finish;
        }
        if(compat_guest_fs_drives_open(ini,&state->drives) ||
            !compat_guest_fs_set_directory(state->drives,state->directories[0]) ||
            !compat_guest_fs_resolve(state->drives,L"C:\\",&state->root) ||
            !compat_guest_fs_test_split_pair(state))goto finish;
        threads[created]=CreateThread(NULL,0,compat_guest_fs_test_switch_directory,state,0,NULL);
        if(!threads[created])goto finish;
        ++created;
        threads[created]=CreateThread(NULL,0,compat_guest_fs_test_use_paths,state,0,NULL);
        if(!threads[created])goto finish;
        users[index]=threads[created++];
    }
    if(!SetEvent(start))goto finish;
    if(WaitForMultipleObjects(2,users,TRUE,30000)!=WAIT_OBJECT_0)goto finish;
    SetEvent(stop);
    if(WaitForMultipleObjects(created,threads,TRUE,5000)!=WAIT_OBJECT_0)goto finish;
    joined=TRUE;
    for(index=0;index<2;++index){
        compat_guest_fs_test_instance *state=&states[index];
        printf("instance=%lu switches=%lu pairs=%lu files=%lu failure=%ld\n",
            state->identity,state->switches,state->pairs,state->files,state->failure);
        if(state->switches<COMPAT_GUEST_FS_TEST_ITERATIONS || state->pairs!=COMPAT_GUEST_FS_TEST_ITERATIONS || state->files!=COMPAT_GUEST_FS_TEST_ITERATIONS || state->failure)goto finish;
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
        if(states[index].request)CloseHandle(states[index].request);
        if(states[index].switched)CloseHandle(states[index].switched);
        compat_guest_fs_drives_close(states[index].drives);
    }
    if(start)CloseHandle(start);if(stop)CloseHandle(stop);
    printf("concurrent-paths-result=%lu retired-before-close=1\n",result);
    return (int)result;
}
