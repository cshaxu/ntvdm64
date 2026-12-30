/* Selected native provider boundary only, not Win16 networking acceptance.
 * Socket traffic is confined to this process's IPv4 loopback pair. */
#define WIN32_LEAN_AND_MEAN
/* WOW deliberately selects the 1.1 blocking-hook contract being measured. */
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <winsock2.h>
#include <windows.h>
#include <stdio.h>

static DWORD owner_thread, slot=TLS_OUT_OF_INDEXES;
static unsigned calls, wrong_owner, not_blocking;
static BOOL cancel_request;
static HANDLE receiving;
static int cancel_result;
static INT_PTR WINAPI blocking_hook(void)
{
    ++calls;
    if(GetCurrentThreadId()!=owner_thread || TlsGetValue(slot)!=(PVOID)1)
        ++wrong_owner;
    if(!WSAIsBlocking())++not_blocking;
    if(cancel_request)cancel_result=WSACancelBlockingCall();
    else if(receiving)SetEvent(receiving);
    return FALSE;
}

static DWORD WINAPI delayed_send(LPVOID context)
{
    SOCKET peer=*(SOCKET *)context;
    if(WaitForSingleObject(receiving,2000)!=WAIT_OBJECT_0)return 1;
    return send(peer,"K",1,0)==1 ? 0 : 1;
}

int main(void)
{
    typedef FARPROC (WSAAPI *set_hook_fn)(FARPROC);
    WSADATA data;
    struct sockaddr_in address={0};
    SOCKET listener=INVALID_SOCKET,client=INVALID_SOCKET,peer=INVALID_SOCKET;
    HANDLE sender=NULL;
    HMODULE provider=NULL;
    set_hook_fn set_hook=NULL;
    FARPROC previous=NULL;
    BOOL started=FALSE;
    const char *stage="startup";
    int size=sizeof(address),result=1,received,error;
    DWORD timeout=2000,thread_result;
    unsigned pass;
    char byte;
    owner_thread=GetCurrentThreadId();
    stage="WSAStartup";
    if(WSAStartup(MAKEWORD(1,1),&data))goto done;
    started=TRUE;
    stage="LoadLibrary";
    provider=LoadLibraryW(L"wsock32.dll");
    if(!provider)goto done;
    stage="provider exports";
    set_hook=(set_hook_fn)(void *)GetProcAddress(provider,(LPCSTR)109);
    if(!set_hook || !GetProcAddress(provider,(LPCSTR)1000))goto done;
    stage="TLS";
    slot=TlsAlloc();
    if(slot==TLS_OUT_OF_INDEXES || !TlsSetValue(slot,(PVOID)1))goto done;
    stage="set hook";
    previous=set_hook(blocking_hook);
    if(!previous)goto done;
    stage="reject null hook";
    if(set_hook(NULL)!=NULL || WSAGetLastError()!=WSAEFAULT)goto done;
    stage="listener";
    stage="socket listener";
    listener=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    if(listener==INVALID_SOCKET)goto done;
    address.sin_family=AF_INET;address.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    stage="bind listener";
    if(bind(listener,(SOCKADDR *)&address,sizeof(address)))goto done;
    stage="listen";
    if(listen(listener,1))goto done;
    stage="getsockname";
    if(getsockname(listener,(SOCKADDR *)&address,&size))goto done;
    stage="socket client";
    client=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    if(client==INVALID_SOCKET)goto done;
    stage="connect client";
    if(connect(client,(SOCKADDR *)&address,sizeof(address)))goto done;
    stage="accept peer";
    peer=accept(listener,NULL,NULL);
    if(peer==INVALID_SOCKET)goto done;
    stage="set receive timeout";
    if(setsockopt(client,SOL_SOCKET,SO_RCVTIMEO,
            (const char *)&timeout,sizeof(timeout)))goto done;
    receiving=CreateEventW(NULL,FALSE,FALSE,NULL);
    if(!receiving)goto done;
    for(pass=0;pass<2;++pass){
        unsigned before=calls;
        stage="delayed peer";
        if(!ResetEvent(receiving))goto done;
        sender=CreateThread(NULL,0,delayed_send,&peer,0,NULL);
        if(!sender)goto done;
        received=recv(client,&byte,1,0);
        if(WaitForSingleObject(sender,4000)!=WAIT_OBJECT_0 ||
            !GetExitCodeThread(sender,&thread_result) || thread_result)goto done;
        CloseHandle(sender);sender=NULL;
        stage="received peer byte";
        if(received!=1 || byte!='K' || calls==before || WSAIsBlocking() ||
            TlsGetValue(slot)!=(PVOID)1)goto done;
    }
    stage="cancel blocking receive";
    cancel_request=TRUE;cancel_result=SOCKET_ERROR;
    received=recv(client,&byte,1,0);error=WSAGetLastError();
    if(received!=SOCKET_ERROR || error!=WSAEINTR || cancel_result ||
        WSAIsBlocking() || wrong_owner || not_blocking)goto done;
    stage="restore hook";
    if(set_hook(previous)!=blocking_hook)goto done;
    previous=NULL;
    result=0;
done:
    fprintf(stderr,"WINSOCK_PROVIDER result=%d stage=%s calls=%u foreign=%u outside_blocking=%u cancel=%d error=%d\n",
        result,stage,calls,wrong_owner,not_blocking,cancel_result,WSAGetLastError());
    if(sender){WaitForSingleObject(sender,4000);CloseHandle(sender);}
    if(previous && set_hook)set_hook(previous);
    if(receiving)CloseHandle(receiving);
    if(peer!=INVALID_SOCKET)closesocket(peer);
    if(client!=INVALID_SOCKET)closesocket(client);
    if(listener!=INVALID_SOCKET)closesocket(listener);
    if(slot!=TLS_OUT_OF_INDEXES)TlsFree(slot);
    if(provider)FreeLibrary(provider);
    if(started)WSACleanup();
    return result;
}
