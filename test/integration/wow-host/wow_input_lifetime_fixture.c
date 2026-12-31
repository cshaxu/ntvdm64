/* Exercise the real production links on a private desktop. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "wow_input_queue_witness.h"
static LONG attaches,detaches;
static BOOL fail_native;
static BOOL WINAPI input_attach(DWORD first, DWORD second, BOOL attach)
{
    BOOL result;
    if (attach) {
        ++attaches;
        if (fail_native && attaches == 3) { SetLastError(ERROR_ACCESS_DENIED); return FALSE; }
    } else ++detaches;
    result = AttachThreadInput(first, second, attach);
    fprintf(stderr,"INPUT_NATIVE first=%lu second=%lu attach=%u result=%u\n",first,second,attach,result);
    return result;
}
#define AttachThreadInput input_attach
#include "../../../src/compat/wow/task_input_interface.h"
#undef AttachThreadInput

static unsigned errors;
#define CHECK(x) do { if (!(x)) { ++errors; fprintf(stderr,"FAIL line=%d error=%lu\n",__LINE__,GetLastError()); } } while (0)
/* Failure callback is an explicit test seam, not the production fail-fast
 * implementation. It proves refusal after a partially successful mutation;
 * native lifecycle fixtures separately link the actual production owner. */
__declspec(noreturn) void WINAPI compat_wow_user_native_call_failed(const char *stage, DWORD error)
{
    fprintf(stderr,"INPUT_TERMINAL stage=%s error=%lu attaches=%ld\n",stage,error,attaches);
    ExitProcess(91);
}
typedef struct peer {
    HDESK desktop;
    HANDLE ready, request, reply, stop, thread;
    DWORD id;
    BOOL ok;
    volatile LONG write_marker;
    input_queue_witness witness;
    HWND caret, dispatch;
} peer;
static DWORD WINAPI peer_main(void *argument)
{
    peer *p = argument;
    HANDLE events[2] = {p->stop,p->request};
    MSG msg;
    p->ok = SetThreadDesktop(p->desktop);
    if (p->ok) {
        (void)IsGUIThread(TRUE); p->ok = IsGUIThread(FALSE);
        p->dispatch = CreateWindowExW(0,L"STATIC",NULL,0,0,0,0,0,HWND_MESSAGE,NULL,GetModuleHandleW(NULL),NULL);
        p->ok = p->ok && p->dispatch != NULL;
    }
    SetEvent(p->ready);
    for (;;) {
        DWORD result = MsgWaitForMultipleObjects(2,events,FALSE,10000,QS_ALLINPUT);
        if (result == WAIT_OBJECT_0) { input_witness_close(&p->witness); DestroyWindow(p->dispatch); return 0; }
        if (result == WAIT_OBJECT_0+2) {
            while (PeekMessageW(&msg,NULL,0,0,PM_REMOVE)) DispatchMessageW(&msg);
            continue;
        }
        if (result != WAIT_OBJECT_0+1) return 2;
        {
            LONG marker = InterlockedExchange(&p->write_marker,0);
            if (marker) CHECK(input_witness_set(&p->witness,marker));
        }
        p->ok = input_witness_read(&p->caret); SetEvent(p->reply);
    }
}
static void start_peer(peer *p, HDESK desktop)
{
    p->desktop = desktop;
    p->ready = CreateEventW(NULL,FALSE,FALSE,NULL);
    p->request = CreateEventW(NULL,FALSE,FALSE,NULL);
    p->reply = CreateEventW(NULL,FALSE,FALSE,NULL);
    p->stop = CreateEventW(NULL,TRUE,FALSE,NULL);
    p->thread = CreateThread(NULL,0,peer_main,p,0,&p->id);
    if (!p->thread || WaitForSingleObject(p->ready,5000) != WAIT_OBJECT_0 || !p->ok) ExitProcess(92);
}
/* Synchronize every surviving queue before creating the next caret.
   A kernel request alone does not require USER to dispatch on the reader. */
static void dispatch_group(peer *first, unsigned count)
{
    for (unsigned i = 0; i < count; ++i)
        CHECK(SendMessageTimeoutW(first[i].dispatch,WM_NULL,0,0,SMTO_BLOCK,5000,NULL));
}
static void sample(peer *p, int marker)
{
    InterlockedExchange(&p->write_marker,marker);
    CHECK(SetEvent(p->request));
    if (WaitForSingleObject(p->reply,5000) != WAIT_OBJECT_0) ExitProcess(93);
    CHECK(p->ok);
    fprintf(stderr,"INPUT_CARET tid=%lu marker=%d window=%p\n",p->id,marker,(void *)p->caret);
}
static DWORD WINAPI exercise(void *desktop)
{
    Task *head=NULL,members[4]={0};
    peer peers[4] = {0};
    input_queue_witness witness = {0};
    HWND local = NULL;
    MSG queue_probe;
    LONG before;
    unsigned i;
    if (!SetThreadDesktop((HDESK)desktop)) return 95;
    (void)IsGUIThread(TRUE); if (!IsGUIThread(FALSE)) return 95;
    PeekMessageW(&queue_probe,NULL,0,0,PM_NOREMOVE);
    CHECK(input_witness_set(&witness,'Z') && input_witness_read(&local));
    fprintf(stderr,"INPUT_NATIVE_CONTROL private_caret=%u before_group=1\n",local == witness.windows['Z'-'A']);
    if (local != witness.windows['Z'-'A']) return 95;
    peers[0].id = GetCurrentThreadId();
    for (i = 1; i < 4; ++i) start_peer(&peers[i],(HDESK)desktop);
    for (i = 0; i < 4; ++i) members[i].id=peers[i].id;
    CHECK(compat_wow_join_input(&head,&members[0]));
    CHECK(compat_wow_join_input(&head,&members[1]));
    before=attaches;
    CHECK(compat_wow_join_input(&head,&members[1]) && attaches==before);
    CHECK(input_witness_set(&witness,'A'));
    sample(&peers[1],0); CHECK(peers[1].caret == witness.windows['A'-'A']);
    {
        /* An application-owned duplicate is not ours to remove. */
        CHECK(AttachThreadInput(peers[0].id,peers[1].id,TRUE));
        CHECK(compat_wow_leave_input(&head,&members[1])&&head==&members[0]);
        CHECK(input_witness_set(&witness,'B'));
        sample(&peers[1],0); CHECK(peers[1].caret == witness.windows['B'-'A']);
        CHECK(AttachThreadInput(peers[0].id,peers[1].id,FALSE));
        CHECK(input_witness_set(&witness,'C'));
        sample(&peers[1],0); CHECK(!(peers[1].caret == witness.windows['C'-'A']));
        CHECK(compat_wow_join_input(&head,&members[1]));
    }
    if(fail_native){
        CHECK(!compat_wow_join_input(&head,&members[2])&&GetLastError()==ERROR_ACCESS_DENIED);
        CHECK(head==&members[1] && !members[2].next);
        if(!errors)fprintf(stderr,"INPUT_ATTACH_ROLLBACK error=5 unchanged=1\n");
    }
    CHECK(compat_wow_join_input(&head,&members[2]));
    CHECK(compat_wow_leave_input(&head,&members[0]));
    dispatch_group(&peers[1],2);
    sample(&peers[1],'D'); sample(&peers[2],0); CHECK(peers[2].caret == peers[1].witness.windows['D'-'A']);
    CHECK(compat_wow_join_input(&head,&members[3]));
    dispatch_group(&peers[1],3);
    sample(&peers[1],'E'); sample(&peers[2],0); sample(&peers[3],0);
    CHECK((peers[2].caret == peers[1].witness.windows['E'-'A']) && (peers[3].caret == peers[1].witness.windows['E'-'A']));
    before = attaches; CHECK(compat_wow_join_input(&head,&members[2])); CHECK(before == attaches);
    CHECK(compat_wow_leave_input(&head,&members[1]));
    dispatch_group(&peers[2],2);
    sample(&peers[2],'F'); sample(&peers[3],0); CHECK(peers[3].caret == peers[2].witness.windows['F'-'A']);
    CHECK(compat_wow_join_input(&head,&members[1]));
    CHECK(compat_wow_leave_input(&head,&members[3]));
    dispatch_group(&peers[1],2);
    sample(&peers[1],'G');
    CHECK(peers[1].caret==peers[1].witness.windows['G'-'A']);
    sample(&peers[2],0);
    CHECK(peers[2].caret==peers[1].witness.windows['G'-'A']);
    CHECK(compat_wow_leave_input(&head,&members[1])&&compat_wow_leave_input(&head,&members[2]));
    CHECK(!head&&attaches-detaches==(fail_native?1:0));
    for (i = 1; i < 4; ++i) {
        DWORD code;
        SetEvent(peers[i].stop);
        if (WaitForSingleObject(peers[i].thread,5000) != WAIT_OBJECT_0) ExitProcess(97);
        CHECK(GetExitCodeThread(peers[i].thread,&code) && !code);
        CloseHandle(peers[i].thread); CloseHandle(peers[i].ready);
        CloseHandle(peers[i].request); CloseHandle(peers[i].reply); CloseHandle(peers[i].stop);
    }
    input_witness_close(&witness);
    fprintf(stderr,"WOW_INPUT_LIFETIME errors=%u private_native=1 idempotent=1 external_reference=1 origin_exit=1 rejoin=1 middle_exit=1 last_exit=1 live=%ld\n",errors,attaches-detaches-(fail_native?1:0));
    return errors != 0;
}
static int exercise_desktop(const char *mode)
{
    WCHAR name[80];
    HDESK desktop;
    HANDLE thread;
    DWORD code;
    attaches = detaches = 0;
    errors = 0;
    fail_native = !strcmp(mode,"--native-failure");
    wsprintfW(name,L"WowInputLifetime-%lu-%d",GetCurrentProcessId(),fail_native);
    /* Never activate the desktop or send input to another application. */
    desktop = CreateDesktopW(name,NULL,NULL,0,GENERIC_ALL,NULL);
    fprintf(stderr,"INPUT_SCOPE owned_threads=1 private_desktop=1 send_input=0 hidden_windows=1\n");
    if (!desktop) return 98;
    thread = CreateThread(NULL,0,exercise,desktop,0,NULL);
    if (!thread || WaitForSingleObject(thread,45000) != WAIT_OBJECT_0) ExitProcess(99);
    if (!GetExitCodeThread(thread,&code)) return 98;
    CloseHandle(thread); CHECK(CloseDesktop(desktop));
    return code || errors;
}

int __cdecl main(int argc, char **argv)
{
    LARGE_INTEGER start,end,frequency;
    int i;
    if(argc<2 || !QueryPerformanceFrequency(&frequency))return 2;
    for(i=1;i<argc;++i){
        int result;
        QueryPerformanceCounter(&start);
        result=exercise_desktop(argv[i]);
        if(result)return result;
        QueryPerformanceCounter(&end);
        fprintf(stderr,"VECTOR %s us=%lld\n",argv[i],(end.QuadPart-start.QuadPart)*1000000/frequency.QuadPart);
    }
    return 0;
}
