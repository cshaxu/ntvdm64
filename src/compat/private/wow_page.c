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
    ULONG window,token,pid,tid,borrows;
    BOOL managed,retired,retained;
    mvdm_softpc_wow_window_words_view words;
    void *storage;
    mvdm_softpc_wow_host_window_dispose release;
} window_record;
static void destroy_record(window_record *w)
{
    if(w->release)w->release(w->storage);
    free(w);
}
static struct {
    SRWLOCK lock;
    window_record *windows;
    ULONG serial,callback[2];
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
static void dispose(void *arg)
{
    (void)arg;
    const mvdm_cpu_access *c=mvdm_cpu_access_current();
    mvdm_softpc_wow_page_domain_leave_protected();
    compat_wow_shared_clock_stop(&domain.clock);
    while(domain.windows){
        window_record *w=domain.windows;
        domain.windows=w->next;
        destroy_record(w);
    }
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

/* HWND generations are host-only. A callback owns one borrow until restored;
   switching tasks transfers the pair, not the borrow, and never maps a WND. */
static void withdraw(window_record *,ULONG *);
static window_record *current(USHORT index)
{
    for(window_record *w=domain.windows;w;w=w->next)
        if(!w->retired && LOWORD(w->window)==index){
            if(w->managed || IsWindow((HWND)w->window))return w;
            withdraw(w,NULL);break;
        }
    return NULL;
}
static window_record *lookup(ULONG token)
{
    for(window_record *w=domain.windows;w;w=w->next)
        if(w->token==token)return w;
    return NULL;
}
static void collect(window_record *w)
{
    if(!w->retired || w->retained || w->borrows)return;
    window_record **p=&domain.windows;
    while(*p!=w)p=&(*p)->next;
    *p=w->next;
    destroy_record(w);
}
static void withdraw(window_record *w,ULONG *retained)
{
    w->retired=TRUE;
    if(retained){*retained=w->token;w->retained=TRUE;}
    collect(w);
}
static int enter_windows(void)
{
    if(!domain.owner || domain.owner!=compat_host_context_current()){
        SetLastError(ERROR_INVALID_STATE);return 0;
    }
    AcquireSRWLockExclusive(&domain.lock);
    return 1;
}
static ULONG finish(ULONG result,DWORD saved)
{
    ReleaseSRWLockExclusive(&domain.lock);
    SetLastError(saved);
    return result;
}
static int observe(ULONG full,BOOL adopt,const mvdm_softpc_wow_window_words_view *words)
{
    DWORD saved=GetLastError(),pid=0;
    HWND h=(HWND)full;
    DWORD tid=GetWindowThreadProcessId(h,&pid);
    if(!tid || !pid || !LOWORD(full))return 0;
    mvdm_softpc_wow_window_words_view native={0};
    native.style=GetWindowLongW(h,GWL_STYLE);
    native.exstyle=GetWindowLongW(h,GWL_EXSTYLE);
    native.module=GetWindowLongW(h,GWL_HINSTANCE);
    if(!enter_windows())return 0;
    window_record *w=current(LOWORD(full));
    if(w && w->managed)return finish(!adopt && w->window==full,saved);
    if(!w || w->window!=full || w->pid!=pid || w->tid!=tid){
        window_record *fresh=calloc(1,sizeof(*fresh));
        if(!fresh)return finish(0,ERROR_OUTOFMEMORY);
        if(w)withdraw(w,NULL);
        w=fresh;
        w->window=full;w->pid=pid;w->tid=tid;
        do {++domain.serial;} while(!domain.serial || lookup(domain.serial));
        w->token=domain.serial;
        w->next=domain.windows;domain.windows=w;
    }
    w->managed=adopt;
    w->words=words?*words:native;
    return finish(1,saved);
}
int mvdm_softpc_wow_page_domain_publish_handle(ULONG full,const mvdm_softpc_wow_window_words_view *words)
{return observe(full,TRUE,words);}
int mvdm_softpc_wow_page_domain_refresh_window(ULONG full)
{
    if((HWND)full==GetDesktopWindow() && enter_windows()){
        DWORD saved=GetLastError();
        window_record *next;
        for(window_record *w=domain.windows;w;w=next){
            next=w->next;
            if(!w->retired && !w->managed && !IsWindow((HWND)w->window))withdraw(w,NULL);
        }
        finish(1,saved);
    }
    return observe(full,FALSE,NULL);
}
int mvdm_softpc_wow_page_domain_client_desktop_ready(void)
{
    return mvdm_softpc_wow_page_domain_active() && domain.selected &&
        mvdm_softpc_wow_page_domain_refresh_window((ULONG)GetDesktopWindow());
}
int mvdm_softpc_wow_page_domain_cancel_native_adoption(ULONG full,ULONG token)
{
    DWORD saved=GetLastError();
    if(!enter_windows())return 0;
    window_record *w=current(LOWORD(full));
    BOOL ok=w && w->window==full && w->token==token && w->managed;
    if(ok)w->managed=FALSE;
    return finish(ok,saved);
}
int mvdm_softpc_wow_page_domain_retire_handle(USHORT index,ULONG *retained)
{
    DWORD saved=GetLastError();
    if(!enter_windows())return 0;
    window_record *w=current(index);
    if(!w)return finish(0,ERROR_INVALID_WINDOW_HANDLE);
    withdraw(w,retained);
    return finish(1,saved);
}
ULONG mvdm_softpc_wow_page_domain_window_handle(USHORT index)
{
    DWORD saved=GetLastError();
    if(!enter_windows())return 0;
    window_record *w=current(index);
    return finish(w?w->window:0,saved);
}
ULONG mvdm_softpc_wow_page_domain_borrow_window(ULONG full)
{
    DWORD saved=GetLastError();
    if(!enter_windows())return 0;
    window_record *w=current(LOWORD(full));
    if(!w || w->window!=full)return finish(0,ERROR_INVALID_WINDOW_HANDLE);
    ++w->borrows;
    return finish(w->token,saved);
}
static int drop(ULONG token,BOOL retained)
{
    DWORD saved=GetLastError();
    if(!enter_windows())return 0;
    window_record *w=lookup(token);
    if(!w || !(retained?w->retained:w->borrows))return finish(0,ERROR_INVALID_STATE);
    if(retained)w->retained=FALSE;else --w->borrows;
    collect(w);
    return finish(1,saved);
}
int mvdm_softpc_wow_page_domain_release_window(ULONG token){return drop(token,FALSE);}
int mvdm_softpc_wow_page_domain_release_retained_window(ULONG token){return drop(token,TRUE);}
int mvdm_softpc_wow_page_domain_bind_window_host_storage(ULONG token,void *storage,mvdm_softpc_wow_host_window_dispose release)
{
    DWORD saved=GetLastError();
    if(!storage || !release || !enter_windows())return 0;
    window_record *w=lookup(token);
    if(!w || !w->borrows || w->retired || w->storage)return finish(0,ERROR_INVALID_STATE);
    w->storage=storage;w->release=release;
    return finish(1,saved);
}
void *mvdm_softpc_wow_page_domain_window_host_storage(ULONG token)
{
    DWORD saved=GetLastError();
    if(!enter_windows())return NULL;
    window_record *w=lookup(token);
    void *p=w && w->borrows?w->storage:NULL;
    finish(1,saved);
    return p;
}
int mvdm_softpc_wow_page_domain_retain_host_window(ULONG token,void *storage)
{
    DWORD saved=GetLastError();
    if(!storage || !enter_windows())return 0;
    window_record *w=lookup(token);
    if(!w || w->storage!=storage)return finish(0,ERROR_INVALID_STATE);
    ++w->borrows;
    return finish(1,saved);
}
int mvdm_softpc_wow_page_domain_read_window_words_view(ULONG token,mvdm_softpc_wow_window_words_view *words)
{
    DWORD saved=GetLastError();
    if(!words || !enter_windows())return 0;
    window_record *w=lookup(token);
    if(!w || !w->borrows)return finish(0,ERROR_INVALID_STATE);
    *words=w->words;
    return finish(1,saved);
}
int mvdm_softpc_wow_page_domain_read_window_identity(ULONG token,ULONG *pid,ULONG *tid)
{
    DWORD saved=GetLastError();
    if(!pid || !tid || !enter_windows())return 0;
    window_record *w=lookup(token);
    if(!w || !w->borrows)return finish(0,ERROR_INVALID_STATE);
    *pid=w->pid;*tid=w->tid;
    return finish(1,saved);
}
static BOOL valid_pair(const ULONG *pair)
{
    if(!pair || (!pair[0] && !pair[1]))return TRUE;
    window_record *w=lookup(pair[1]);
    return w && w->borrows && w->window==pair[0];
}
int mvdm_softpc_wow_page_domain_callback_window(ULONG full,ULONG *saved_pair)
{
    DWORD saved=GetLastError();
    if(!saved_pair || !enter_windows())return 0;
    window_record *w=current(LOWORD(full));
    if(!w || w->window!=full)return finish(0,ERROR_INVALID_WINDOW_HANDLE);
    ++w->borrows;
    memcpy(saved_pair,domain.callback,sizeof domain.callback);
    domain.callback[0]=full;domain.callback[1]=w->token;
    return finish(1,saved);
}
int mvdm_softpc_wow_page_domain_restore_callback(const ULONG *pair)
{
    DWORD saved=GetLastError();
    if(!pair || !enter_windows())return 0;
    window_record *w=lookup(domain.callback[1]);
    if(!w || !w->borrows || !valid_pair(pair))return finish(0,ERROR_INVALID_STATE);
    memcpy(domain.callback,pair,sizeof domain.callback);
    --w->borrows;collect(w);
    return finish(1,saved);
}
int mvdm_softpc_wow_page_domain_borrow_callback_window(ULONG full,ULONG *token)
{
    DWORD saved=GetLastError();
    if(!token || !enter_windows())return 0;
    if(!valid_pair(domain.callback))return finish(0,ERROR_INVALID_STATE);
    *token=full==domain.callback[0]?domain.callback[1]:0;
    if(*token)++lookup(*token)->borrows;
    return finish(1,saved);
}
int mvdm_softpc_wow_page_domain_exchange_client_context(ULONG *previous,ULONG version,const ULONG *next)
{
    DWORD saved=GetLastError();
    ULONG pair[2]={0};
    if(next)memcpy(pair,next,sizeof pair);
    if(!enter_windows())return 0;
    const mvdm_cpu_access *c=mvdm_cpu_access_current();
    if(!domain.active || !c || !c->paging() || c->cr3()!=domain.directory || !valid_pair(pair))
        return finish(0,ERROR_INVALID_STATE);
    c->store_dword(domain.guest_teb+0x50,version);
    if(previous)memcpy(previous,domain.callback,sizeof pair);
    memcpy(domain.callback,pair,sizeof pair);
    return finish(1,saved);
}
