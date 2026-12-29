/* Optional Win95 diagnosis. Sample only the observed worker's x86 audio
 * counters. Changes between samples, including short IRQs, are not events. */
#include <tlhelp32.h>
static HANDLE queue_process;
static const BYTE *queue_base;
static unsigned q_state,q_addr,q_pic,q_irq,q_src,q_rate,q_pause;
static DWORD queue_pid;
static ULONGLONG lookup_after;
static void queue_attach(void)
{
    ULONGLONG now=GetTickCount64();
    if(!queue_pid || now<lookup_after) return;
    lookup_after=now+100;
    HANDLE modules=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,queue_pid);
    if(modules==INVALID_HANDLE_VALUE) {
        printf("queue snapshot-error=%lu\n",GetLastError());
        return;
    }
    MODULEENTRY32W m={0};
    m.dwSize=sizeof m;
    BOOL found=Module32FirstW(modules,&m);
    while(found && _wcsicmp(m.szModule,L"ntvdm.exe")) found=Module32NextW(modules,&m);
    if(!found) printf("queue module-error=%lu\n",GetLastError());
    else {
        queue_base=m.modBaseAddr;
        queue_process=OpenProcess(PROCESS_VM_READ,FALSE,queue_pid);
        if(!queue_process) printf("queue open-error=%lu\n",GetLastError());
        else printf("queue pid=%lu ready=1\n",queue_pid);
        queue_pid=0;
    }
    CloseHandle(modules);
}
static void queue_open(DWORD pid)
{
    char spec[180];
    DWORD n=GetEnvironmentVariableA("NTVDM_TEST_PCM_RVAS",spec,sizeof spec);
    if(!n || n>=sizeof spec) return;
    if(sscanf_s(spec,"%x %x %x %x %x %x %x",&q_state,&q_addr,&q_pic,&q_irq,
                &q_src,&q_rate,&q_pause)!=7) return;
    queue_pid=pid;
    queue_attach();
}
static void queue_close(void)
{
    if(queue_process) CloseHandle(queue_process);
}
static BOOL queue_read(unsigned offset,void *dest,SIZE_T size)
{
    return ReadProcessMemory(queue_process,queue_base+offset,dest,size,NULL);
}
typedef struct {
    DWORD size,queued,headers,slots,head,count,pending,advanced,status;
} observed_pcm;
typedef struct { DWORD data,bytes,recorded,user,flags,loops,next,reserved; } observed_header;

static void queue_sample(void)
{
    static DWORD lastData;
    static WORD lastAddress;
    static LARGE_INTEGER last;
    static LONGLONG interval;
    if(queue_pid) queue_attach();
    if(!queue_process) return;
    LARGE_INTEGER tick;
    QueryPerformanceCounter(&tick);
    if(!interval) {
        LARGE_INTEGER hz;
        QueryPerformanceFrequency(&hz);
        interval=hz.QuadPart/1000;
    }
    if(tick.QuadPart-last.QuadPart<interval) return;
    last=tick;
    observed_pcm p;
    if(!queue_read(q_state,&p,sizeof p) || !p.headers || !p.slots ||
        p.head>=p.slots || p.count>p.slots || p.count>128) return;
    WORD address=0,irq=0;
    BYTE pic[3]={0};
    DWORD rate=0,paused=0,done=0;
    queue_read(q_addr,&address,sizeof address);
    queue_read(q_irq,&irq,sizeof irq);
    queue_read(q_pic+47,pic,sizeof pic);
    queue_read(q_rate+4,&rate,sizeof rate);
    queue_read(q_pause,&paused,sizeof paused);
    for(DWORD i=0;i<p.count;i++) {
        observed_header h;
        ULONG_PTR slot=p.headers+sizeof(h)*((p.head+i)%p.slots);
        if(!ReadProcessMemory(queue_process,(const void *)slot,&h,sizeof h,NULL)) {
            done=MAXDWORD;
            break;
        }
        if(!(h.flags&WHDR_DONE)) break;
        done+=h.bytes/2;
    }
    if(p.size && p.size<=4096) {
        BYTE src[4096];
        if(queue_read(q_src,src,p.size)) {
            DWORD sum=0,energy=0;
            for(DWORD i=0;i<p.size;i++) {
                int v=src[i]-128;
                sum=sum*31+src[i];
                energy+=(DWORD)(v*v);
            }
            if(lastData!=sum || lastAddress!=address)
                printf("block %lld %u %lu %lu %lu\n",tick.QuadPart,address,p.size,sum,energy);
            lastAddress=address;
            lastData=sum;
        }
    }
    printf("queue %lld %lu %u %lu %lu %lu %lu %lu %lu %lu %lu %lu %u %u %u %u\n",
        tick.QuadPart,rate,address,p.size,p.queued,p.head,p.count,p.pending,
        done,p.advanced,p.status,paused,irq,pic[0],pic[1],pic[2]);
}
