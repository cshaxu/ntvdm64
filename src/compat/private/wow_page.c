#include "compat/include/wow_shared_clock.h"
#include "compat/include/mvdm_cpu_access.h"
#include "compat/include/host_context.h"
#include "compat/include/mvdm_softpc_wow_page_domain.h"

enum { PAGE_BYTES=4096, CLOCK_GUEST=0x7ffe0000 };
#define PG 0x80000000u
/* One CCPU and one WOW page directory per worker. DOSX remains authoritative
   for every GDT slot except the WOW user flat selector and guest TEB. */
typedef struct window_record {
    struct window_record *next;
    ULONG window;
} window_record;
static struct {
    SRWLOCK lock;
    window_record *windows[256];
    compat_host_context *owner;
    ULONG directory,original_cr3,original_gdt,gdt,guest_teb;
    USHORT limit;
    BOOL selected,active;
    compat_wow_shared_clock clock;
    ULONG clock_address;
} domain;
#include "compat/include/mvdm_softpc_observation.h"
static void report(const char *stage)
{
    const mvdm_cpu_access *c=mvdm_cpu_access_current();
    mvdm_softpc_report_dpmi_mode_state(stage,c->cr0(),c->cr3(),0,0,0,0);
}
static void prune_windows(BOOL all)
{
    for(unsigned i=0;i<ARRAYSIZE(domain.windows);++i){
        window_record **p=&domain.windows[i];
        while(*p){
            window_record *w=*p;
            if(!all && IsWindow((HWND)w->window)){p=&w->next;continue;}
            *p=w->next;
            free(w);
        }
    }
}
static void dispose(void *arg)
{
    (void)arg;
    const mvdm_cpu_access *c=mvdm_cpu_access_current();
    mvdm_softpc_wow_page_domain_leave_protected();
    compat_wow_shared_clock_stop(&domain.clock);
    prune_windows(TRUE);
    if(domain.clock_address)c->remove_virtual_memory(domain.clock_address);
    compat_wow_shared_clock_dispose(&domain.clock);
    if(domain.directory)c->free_virtual_memory(domain.directory);
    ZeroMemory(&domain,sizeof domain);
}
int mvdm_softpc_wow_page_domain_active(void)
{
    return domain.active && domain.owner==compat_host_context_current();
}
int mvdm_softpc_wow_page_domain_owns_gdt(ULONG base)
{
    return mvdm_softpc_wow_page_domain_active() && domain.selected &&
        domain.original_gdt==base && mvdm_cpu_access_current()->gdt_base()==domain.gdt;
}
static void select_gdt(const mvdm_cpu_access *cpu)
{
    ULONG *table=(ULONG*)cpu->physical_pointer(domain.gdt),teb=domain.guest_teb;
    memcpy(table,cpu->physical_pointer(domain.original_gdt),domain.limit+1u);
    table[8]=0xffff;table[9]=0xcff200;
    table[14]=(teb<<16)|0xfff;
    table[15]=(teb&0xff000000)|0xf200|((teb>>16)&0xff);
    cpu->set_gdt(domain.gdt,domain.limit);
}
int mvdm_softpc_wow_page_domain_activate_wow_context(void)
{
    if(!mvdm_softpc_wow_page_domain_active())return 0;
    select_gdt(mvdm_cpu_access_current());
    domain.selected=TRUE;
    report("wow-domain-wow-gdt-active");
    return 1;
}
int mvdm_softpc_wow_page_domain_set_expected_windows_version(ULONG version)
{
    if(!mvdm_softpc_wow_page_domain_active())return 0;
    mvdm_cpu_access_current()->store_dword(domain.guest_teb+0x50,version);
    return 1;
}
void mvdm_softpc_wow_page_domain_leave_protected(void)
{
    if(!mvdm_softpc_wow_page_domain_active())return;
    const mvdm_cpu_access *c=mvdm_cpu_access_current();
    if(domain.selected)c->set_gdt(domain.original_gdt,domain.limit);
    c->set_cr0(c->cr0()&~PG);
    c->set_cr3(domain.original_cr3);
    domain.active=FALSE;
    report("wow-domain-left");
}
int mvdm_softpc_wow_page_domain_reenter_protected(void)
{
    if(!domain.owner)return 1; /* DOS-only mode switch, no WOW allocation. */
    const mvdm_cpu_access *c=mvdm_cpu_access_current();
    if(domain.owner!=compat_host_context_current() || !compat_host_context_active(domain.owner) ||
       !(c->cr0()&1) || c->twenty_bit_wrapping())return 0;
    if(domain.active)return c->cr3()==domain.directory && (c->cr0()&PG)!=0;
    if(c->paging() || c->gdt_base()!=domain.original_gdt)return 0;
    c->set_cr3(domain.directory);
    c->set_cr0(c->cr0()|PG);
    if(domain.selected)select_gdt(c);
    domain.active=TRUE;
    report("wow-domain-reentered");
    return 1;
}
int mvdm_softpc_wow_page_domain_enter(void)
{
    compat_host_context *owner=compat_host_context_current();
    const mvdm_cpu_access *c=mvdm_cpu_access_current();
    if(!compat_host_context_active(owner) || !c)return 0;
    if(domain.owner)return mvdm_softpc_wow_page_domain_reenter_protected();
    if(!(c->cr0()&1) || c->paging() || c->twenty_bit_wrapping())return 0;
    ULONG bytes=c->memory_size(),tables=((bytes-1)>>22)+1;
    USHORT limit=c->gdt_limit();
    if(tables>CLOCK_GUEST>>22 || limit<63 || c->gdt_base()>=bytes-limit)return 0;
    ULONG size=(tables+3)*PAGE_BYTES+limit+1;
    report("wow-domain-create-begin");
    domain.owner=owner;
    domain.original_cr3=c->cr3();domain.original_gdt=c->gdt_base();domain.limit=limit;
    if(!compat_wow_shared_clock_allocate(&domain.clock) ||
       c->allocate_virtual_memory(&domain.directory,size,TRUE)<0 ||
       c->add_virtual_memory((ULONG)domain.clock.page,PAGE_BYTES,&domain.clock_address)<0 ||
       !compat_wow_shared_clock_start(&domain.clock) ||
       !compat_host_context_register(owner,dispose,NULL)) {
        report("wow-domain-create-failed");
        dispose(NULL);
        return 0;
    }
    ULONG *p=(ULONG*)c->physical_pointer(domain.directory);
    memset(p,0,size);
    for(ULONG i=0;i<tables;i++)p[i]=(domain.directory+(i+1)*PAGE_BYTES)|7;
    for(ULONG i=0;i<bytes/PAGE_BYTES;i++)p[1024+i]=i*PAGE_BYTES|7;
    p[CLOCK_GUEST>>22]=(domain.directory+(tables+1)*PAGE_BYTES)|7;
    p[(tables+1)*1024+((CLOCK_GUEST>>12)&1023)]=domain.clock_address|5;
    domain.guest_teb=domain.directory+(tables+2)*PAGE_BYTES;
    domain.gdt=domain.guest_teb+PAGE_BYTES;
    *(ULONG*)c->physical_pointer(domain.guest_teb+0x18)=domain.guest_teb;
    if(!mvdm_softpc_wow_page_domain_reenter_protected())return 0;
    report("wow-domain-entered");
    return 1;
}

/* Only a native HWND is needed to widen a guest handle. Callback WW
   copies belong to WOW32 and never borrow an entry from this table. */
static window_record **slot(USHORT index)
{
    window_record **p=&domain.windows[LOBYTE(index)^HIBYTE(index)];
    while(*p && LOWORD((*p)->window)!=index)p=&(*p)->next;
    return p;
}
static int enter_windows(void)
{
    if(!domain.owner || domain.owner!=compat_host_context_current()){
        SetLastError(ERROR_INVALID_STATE);return 0;
    }
    AcquireSRWLockExclusive(&domain.lock);
    return 1;
}
int mvdm_softpc_wow_page_domain_refresh_window(ULONG full)
{
    DWORD saved=GetLastError();
    if(!LOWORD(full)||!enter_windows())return 0;
    if(!IsWindow((HWND)full)){
        ReleaseSRWLockExclusive(&domain.lock);
        SetLastError(ERROR_INVALID_WINDOW_HANDLE);
        return 0;
    }
    if((HWND)full==GetDesktopWindow())prune_windows(FALSE);
    window_record **p=slot(LOWORD(full));
    if(!*p)*p=calloc(1,sizeof(**p));
    BOOL ok=*p!=NULL;
    if(ok)(*p)->window=full;
    ReleaseSRWLockExclusive(&domain.lock);
    SetLastError(ok?saved:ERROR_OUTOFMEMORY);
    return ok;
}
int mvdm_softpc_wow_page_domain_client_desktop_ready(void)
{
    return mvdm_softpc_wow_page_domain_active() && domain.selected &&
        mvdm_softpc_wow_page_domain_refresh_window((ULONG)GetDesktopWindow());
}
ULONG mvdm_softpc_wow_page_domain_window_handle(USHORT index)
{
    DWORD saved=GetLastError();
    if(!enter_windows())return 0;
    window_record **p=slot(index),*w=*p;
    ULONG full=w?w->window:0;
    if(w&&!IsWindow((HWND)full)){
        *p=w->next;
        free(w);
        full=0;
    }
    ReleaseSRWLockExclusive(&domain.lock);
    SetLastError(saved);
    return full;
}
