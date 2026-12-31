#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include <imm.h>
#pragma comment(lib,"imm32.lib")
#include <commctrl.h>
#include "ntvdm-exe/session/session.h"
extern void *setup_global_data_ptr(void);
extern void setup_vga_globals(void);
#include "ntvdm-exe/softpc/mvdm_softpc_guest_memory.h"
#include "compat/include/physical_mapping_host.h"
#include "compat/include/mvdm_softpc_wow_page_domain.h"
ULONG fixture_page_guest_teb(void);
int fixture_page_is_observed(ULONG);
extern BOOL ntvdm_exe_dpmi_initialize(void);
extern void sas_init(uint32_t size);
extern void sas_term(void);
extern void c_sas_enable_20_bit_wrapping(void);
extern void c_sas_disable_20_bit_wrapping(void);
extern uint32_t c_sas_memory_size(void);
extern uint8_t *c_GetPhyAdd(uint32_t address);
extern void c_cpu_init(void);
extern uint32_t c_getCR0(void);
extern uint32_t c_getCR3(void);
extern void c_setCR3(uint32_t value);
extern void c_setCR0(uint32_t value);
extern uint16_t c_getMSW(void);
extern void c_setMSW(uint16_t value);
extern void c_setCPL(uint32_t value);
extern int32_t c_getCPL(void);
extern int xtrn2phy(uint32_t linear, uint32_t access, uint32_t *physical);
extern uint32_t c_sas_dw_at(uint32_t address);
extern void c_sas_storedw(uint32_t address, uint32_t value);
extern void c_sas_fills(uint32_t address, uint8_t value, uint32_t byte_count);
extern void c_sas_loads(uint32_t source, uint8_t *destination, uint32_t byte_count);
extern void c_sas_stores(uint32_t destination, uint8_t *source, uint32_t byte_count);
extern void phy_w32(uint32_t address, uint32_t value);
extern uint32_t c_getGDT_BASE(void);
extern uint16_t c_getGDT_LIMIT(void);
extern void c_setGDT_BASE_LIMIT(uint32_t base, uint16_t limit);
extern uint32_t c_getLDT_BASE(void);
extern uint16_t c_getLDT_LIMIT(void);
extern void c_setLDT_BASE_LIMIT(uint32_t base, uint16_t limit);
extern LONG VdmAllocateVirtualMemory(ULONG *address, ULONG size, BOOL commit);
extern LONG VdmFreeVirtualMemory(ULONG address);
extern LONG VdmQueryFreeVirtualMemory(ULONG *bytes, ULONG *largest);

/* CCPU's access request bits are not x86 page-table bits. */
#define PG_R 0x00u
#define PG_W 0x01u
#define PG_U 0x02u
#define CR0_PE 0x00000001u
#define CR0_PG 0x80000000u
#define SHARED_CLOCK_LINEAR 0x7ffe0000u


#define DOMAIN(name) mvdm_softpc_wow_page_domain_##name
#define CHECK(c) do { if(!(c)){fprintf(stderr,"window-borrow:%u: %s error=%lu\n",__LINE__,#c,GetLastError());return FALSE;} } while(0)
#include "wow_window_procedure_entry.h"
#include "compat/wow/wow_user_session_binding_interface.h"
#include "../../../src/compat/xp-abi/wow_user_object_bindings.h"
#include "wowuserp.h"
#include "wow_user_thunk_scope.h"
#include "../../../src/compat/wow/wow_user_native_call_interface.h"
BOOL WINAPI compat_wow_get_class_info(HINSTANCE,LPCSTR,LPWNDCLASSA);
PVOID WINAPI compat_wow_user_borrow_window(HWND);
PVOID WINAPI compat_wow_borrow_mark(void);
VOID WINAPI compat_wow_borrow_pop(PVOID);
static unsigned depth,callbacks;
static DWORD WINAPI observe_callback(HWND w,UINT m,UINT p,LONG l,DWORD procedure,PVOID words)
{
    CHECK(procedure==0xd00800aa&&words&&compat_wow_user_borrow_window(w)==words);
    NT_TIB *stack=(NT_TIB *)NtCurrentTeb();
    CHECK((ULONG_PTR)words>=(ULONG_PTR)stack->StackLimit&&(ULONG_PTR)words<(ULONG_PTR)stack->StackBase);
    PWW view=words;
    CHECK(!view->hMod16);
    ++callbacks;
    if(!depth++){
        view->hMod16=42;
        CHECK(SendMessageA(w,m,p+1,l)==18);
        CHECK(compat_wow_user_borrow_window(w)==words&&view->hMod16==42);
    }else CHECK(compat_wow_user_borrow_window(GetDesktopWindow()));
    --depth;
    return p;
}
static BOOL verify_dispatch(HWND w)
{
    wow_window_dispatch_target target={0xd00800aa,observe_callback,TRUE},out={0};
    WNDPROC proc=wow_window_entry_for_guest(&target);
    CHECK(proc&&wow_window_entry_for_guest(&target)==proc);
    CHECK(compat_wow_window_entry_guest_target(proc,&out)&&out.callback==observe_callback&&out.procedure==target.procedure);
    CHECK(!compat_wow_window_entry_guest_target((WNDPROC)((BYTE *)proc+1),&out));
    WNDPROC old=(WNDPROC)SetWindowLongA(w,GWL_WNDPROC,(LONG)proc);
    CHECK(old&&SendMessageA(w,WM_APP+1,17,0)==17&&callbacks==2);
    CHECK(SetWindowLongA(w,GWL_WNDPROC,(LONG)old)==(LONG)proc);
    CHECK(!compat_wow_user_borrow_window(w)&&GetLastError()==ERROR_INVALID_STATE);
    PVOID scope=compat_wow_borrow_mark();
    PVOID words=compat_wow_user_borrow_window(w);
    CHECK(words&&compat_wow_user_borrow_window(w)==words);
    compat_wow_borrow_pop(scope);
    CHECK(!compat_wow_user_borrow_window(w));
    HWND guest=wow_user_window_public_guest_handle(w);
    CHECK((ULONG)guest==LOWORD(w)&&wow_user_window_public_handle(guest)==w);
    return TRUE;
}
static LRESULT CALLBACK standard_proc(HWND w,UINT m,WPARAM p,LPARAM l)
{
    return DefWindowProcA(w,m,p,l);
}
/* Use the existing class instance to select a test callback instead of
   entering a 16-bit binary. The new window goes through USER32 and the
   real WOW class creation procedure without the fixture's CBT hook. */
static unsigned phase;
static HWND refused;
static DWORD WINAPI lifetime(HWND w,UINT m,UINT p,LONG l,DWORD code,PVOID words)
{
    switch(m){
    case WM_NCCREATE:
        CHECK(phase==0&&wow_user_window_public_handle((HWND)(ULONG)LOWORD(w))==w);
        CHECK(words&&compat_wow_user_borrow_window(w)==words);
        if(!((CREATESTRUCTA*)l)->lpCreateParams){
            refused=w;
            return FALSE;
        }
        phase=1;
        break;
    case WM_CREATE:
        CHECK(phase==1&&((CREATESTRUCTA*)l)->lpCreateParams==&phase);
        phase=2;
        break;
    case WM_APP+8:
        CHECK(phase==2&&words&&compat_wow_user_borrow_window(w)==words);
        CHECK(DestroyWindow(w)&&phase==4);
        CHECK(!compat_wow_user_borrow_window(w)&&GetLastError()==ERROR_INVALID_WINDOW_HANDLE);
        return 37;
    case WM_DESTROY:
        CHECK(phase==2);
        phase=3;
        break;
    case WM_NCDESTROY:
        if(w==refused)break;
        CHECK(phase==3);
        phase=4;
        break;
    }
    return DefWindowProcA(w,m,p,l);
}

BOOL __cdecl verify_class_dispatch(HWND first,const WNDCLASSA *wc)
{
    BOOL guest;
    wow_window_dispatch_target target={0xd00800ab,lifetime,TRUE};
    WNDPROC entry=wow_window_entry_for_guest(&target);
    CHECK(entry&&wow_user_set_procedure(first,TRUE,(DWORD)entry,FALSE,&guest)==(DWORD)wc->lpfnWndProc&&guest);
    CHECK(!CreateWindowA(wc->lpszClassName,"",WS_POPUP,0,0,20,20,NULL,NULL,wc->hInstance,NULL));
    CHECK(refused&&!IsWindow(refused)&&!DOMAIN(window_handle)(LOWORD(refused)));
    HWND w=CreateWindowA(wc->lpszClassName,"",WS_POPUP,0,0,20,20,NULL,NULL,wc->hInstance,&phase);
    CHECK(w&&phase==2&&GetWindowLongA(w,GWL_WNDPROC)==(LONG)entry);
    CHECK(wow_user_set_procedure(w,FALSE,(DWORD)standard_proc,FALSE,&guest)==target.procedure&&guest);
    CHECK(!SendMessageA(w,WM_APP+8,0,0)&&IsWindow(w));
    CHECK(wow_user_set_procedure(w,FALSE,(DWORD)entry,FALSE,&guest)==(DWORD)standard_proc&&!guest);
    CHECK(SendMessageA(w,WM_APP+8,0,0)==37&&!IsWindow(w));
    CHECK(!DOMAIN(window_handle)(LOWORD(w))&&!compat_wow_user_borrow_window(first));
    CHECK(wow_user_set_procedure(first,TRUE,(DWORD)wc->lpfnWndProc,TRUE,&guest)==target.procedure&&guest);
    fprintf(stderr,"WOW_CLASS_DISPATCH_OK\n");
    return TRUE;
}

static BOOL verify_reuse(HWND owner)
{
    /* Exercise a real USER32 generation change. No particular slot or
       allocation order is assumed. Leave retired handles in the domain. */
    static HWND retired[MAXWORD+1];
    for(unsigned i=0;i<=MAXWORD;++i){
        HWND w=CreateWindowA("STATIC","",WS_CHILD,0,0,8,8,owner,NULL,GetModuleHandle(NULL),NULL);
        CHECK(w);
        WORD id=LOWORD(w);
        HWND previous=retired[id];
        if(previous&&previous!=w){
            CHECK(!IsWindow(previous)&&fixture_page_is_observed((ULONG)previous));
            CHECK(!DOMAIN(window_handle)(id));
            HWND alias=wow_user_window_public_guest_handle(w);
            CHECK((ULONG)alias==id&&!DOMAIN(refresh_window)((ULONG)previous));
            CHECK(wow_user_window_public_handle(alias)==w);
            CHECK(DestroyWindow(w)&&!wow_user_window_public_handle(alias));
            fprintf(stderr,"WOW_REUSED_SLOT old=%p new=%p\n",previous,w);
            fprintf(stderr,"WOW_HWND_REUSE_OK\n");
            return TRUE;
        }
        retired[id]=w;
        CHECK(DOMAIN(refresh_window)((ULONG)w)&&DestroyWindow(w));
    }
    return FALSE;
}

static BOOL verify_classes(HWND owner)
{
    WNDCLASSA wc={0},native={0},copy={0};
    const char *classes[]={"BUTTON","COMBOBOX","EDIT","LISTBOX","MDICLIENT","SCROLLBAR","STATIC","#32770"};
    for(unsigned i=0;i<ARRAYSIZE(classes);++i){
        CHECK(GetClassInfoA(NULL,classes[i],&native)&&compat_wow_get_class_info(NULL,classes[i],&copy));
        CHECK(native.lpfnWndProc==copy.lpfnWndProc&&native.cbWndExtra==copy.cbWndExtra);
    }
    wc.hInstance=GetModuleHandleA(NULL);wc.lpfnWndProc=(WNDPROC)0xd00821ef;
    wc.lpszClassName="PrivateWOWBorrow";
    WC words={0,7,0x44};
    ATOM a=compat_wow_user_register_class(&wc,(DWORD*)&words);
    CHECK(a&&!compat_wow_user_register_class(&wc,(DWORD*)&words));
    CHECK(compat_wow_get_class_info(wc.hInstance,wc.lpszClassName,&copy)&&copy.lpfnWndProc==wc.lpfnWndProc);
    PWC state=compat_wow_user_class_words(wc.hInstance,MAKEINTATOM(a));
    CHECK(state&&state->iClsExtra==7&&state->hMod16==0x44);
    CHECK(!compat_wow_user_class_words(NULL,wc.lpszClassName));
    compat_wow_user_class_cleanup(wc.hInstance);
    CHECK(!compat_wow_user_class_words(wc.hInstance,wc.lpszClassName)&&!GetClassInfoA(wc.hInstance,wc.lpszClassName,&copy));
    wc.lpfnWndProc=standard_proc;
    CHECK(RegisterClassA(&wc));
    HWND a1=CreateWindowA(wc.lpszClassName,"",WS_CHILD,0,0,20,20,owner,NULL,wc.hInstance,NULL);
    CHECK(a1&&!UnregisterClassA(wc.lpszClassName,wc.hInstance));
    BOOL guest;
    DWORD old=wow_user_get_procedure(a1,TRUE,&guest);
    CHECK(old&&!guest&&!wow_user_set_procedure(a1,TRUE,0xd0081436,TRUE,&guest));
    CHECK(GetLastError()==ERROR_INVALID_STATE&&wow_user_get_procedure(a1,TRUE,&guest)==old&&!guest);
    CHECK(wow_user_get_procedure(a1,FALSE,&guest)==old&&!guest);
    CHECK(DestroyWindow(a1)&&UnregisterClassA(wc.lpszClassName,wc.hInstance));
    fprintf(stderr,"WOW_NATIVE_CLASS_OK\n");
    return TRUE;
}

static HWND initial;
static BOOL dialog_failed;
static DWORD WINAPI dialog_cb(HWND w,UINT m,UINT p,LONG l,DWORD proc,PVOID words)
{
    if(m!=WM_INITDIALOG)return 0;
    initial=w;
    compat_wow_user_runtime_thread *t=wow_user_runtime_current();
    if(!t||!t->exclusive_held||!!t->call!=(l==2)||!words||!(((PWW)words)->state&WF_DIALOG_WINDOW)||
        wow_user_window_public_handle((HWND)(ULONG)LOWORD(w))!=w)dialog_failed=TRUE;
    if(l==2)EndDialog(w,47);
    else if(l==1)DestroyWindow(w);
    return TRUE;
}
static BOOL verify_dialogs(HWND owner)
{
    struct {DLGTEMPLATE d; WORD menu,cls,title;} data={{WS_POPUP,0,0,0,0,50,50}};
    HINSTANCE module=GetModuleHandle(NULL);
    wow_window_dispatch_target t={0xd00800ee,dialog_cb,TRUE};
    WNDPROC entry=wow_window_entry_for_guest(&t);
    CHECK(entry&&!compat_wow_user_create_dialog(module,&data.d,1,owner,entry,0,0)&&GetLastError()==ERROR_INVALID_DATA);
    HWND w=compat_wow_user_create_dialog(module,&data.d,sizeof data,owner,entry,0,SCDLG_ANSI);
    CHECK(w&&w==initial&&IsWindow(w)&&DestroyWindow(w));
    for(DWORD flags=0;flags<=SCDLG_NOREVALIDATE;flags+=SCDLG_NOREVALIDATE){
        initial=NULL;
        w=compat_wow_user_create_dialog(module,&data.d,sizeof data,owner,entry,1,flags);
        CHECK(initial&&!IsWindow(initial)&&w==(flags?initial:NULL));
    }
    for(int f=0;f<=SCDLG_ANSI;f+=SCDLG_ANSI){
        CHECK(DialogBoxIndirectParamAorW(module,&data.d,owner,entry,2,f)==47);
        CHECK(!IsWindow(initial)&&wow_user_runtime_current()->exclusive_held&&!wow_user_runtime_current()->call);
    }
    CHECK(!dialog_failed);
    fprintf(stderr,"WOW_NATIVE_DIALOG_OK\n");
    return TRUE;
}
static HWND parent,child;
static PWW parent_words;
static int overlaps;
static LRESULT CALLBACK observe_hook(int code,WPARAM wp,LPARAM lp)
{
    CWPSTRUCT *send=(CWPSTRUCT*)lp;
    if(code==HC_ACTION&&send->hwnd==child&&send->message==WM_APP+4){
        PVOID mark=compat_wow_borrow_mark();
        if(compat_wow_user_borrow_window(parent)==parent_words&&compat_wow_user_borrow_window(child))++overlaps;
        compat_wow_borrow_pop(mark);
    }
    return CallNextHookEx(NULL,code,wp,lp);
}
static ULONG WINAPI fault_thunk(struct _VDMFRAME *frame)
{
    if(compat_wow_user_borrow_window(parent))RaiseException(0xe0111234,0,0,NULL);
    return 0;
}
static ULONG WINAPI inner_thunk(struct _VDMFRAME *frame)
{
    CHECK(compat_wow_user_borrow_window(parent)==parent_words);
    CHECK(compat_wow_user_borrow_window(child));
    HHOOK hook=SetWindowsHookExA(WH_CALLWNDPROC,observe_hook,NULL,GetCurrentThreadId());
    CHECK(hook);
    SendMessageA(child,WM_APP+4,0,0);
    CHECK(UnhookWindowsHookEx(hook)&&overlaps==1&&DestroyWindow(child));
    CHECK(!compat_wow_user_borrow_window(child)&&GetLastError()==ERROR_INVALID_WINDOW_HANDLE);
    SetLastError(ERROR_IO_PENDING);
    return 5;
}
static ULONG WINAPI outer_thunk(struct _VDMFRAME *frame)
{
    parent_words=compat_wow_user_borrow_window(parent);
    CHECK(parent_words&&wow_user_invoke_thunk(inner_thunk,frame)==5&&GetLastError()==ERROR_IO_PENDING);
    CHECK(compat_wow_user_borrow_window(parent)==parent_words);
    return 3;
}
static BOOL verify_graph(HWND w)
{
    DWORD frame[32]={0};
    parent=w;
    child=CreateWindowA("STATIC","nested",WS_CHILD,0,0,10,10,w,(HMENU)17,GetModuleHandleA(NULL),NULL);
    CHECK(child&&GetParent(child)==w&&GetDlgItem(w,17)==child&&IsChild(w,child));
    CHECK(SetPropA(child,"owner",w)&&GetPropA(child,"owner")==w&&RemovePropA(child,"owner")==w);
    CHECK(wow_user_invoke_thunk(outer_thunk,(struct _VDMFRAME*)frame)==3);
    CHECK(!compat_wow_user_borrow_window(w)&&!GetDlgItem(w,17));
    BOOL caught=FALSE;
    __try {wow_user_invoke_thunk(fault_thunk,(struct _VDMFRAME*)frame);}
    __except(GetExceptionCode()==0xe0111234?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){caught=TRUE;}
    CHECK(caught&&!compat_wow_user_borrow_window(w)&&GetLastError()==ERROR_INVALID_STATE);
    compat_wow_user_native_call a,b;
    compat_wow_user_runtime_thread *thread=wow_user_runtime_current();
    CHECK(compat_wow_user_native_call_begin(&a)&&!thread->exclusive_held);
    CHECK(compat_wow_user_native_call_begin(&b)&&thread->call==&b&&!compat_wow_user_native_call_end(&a));
    CHECK(compat_wow_user_native_call_end(&b)&&compat_wow_user_native_call_end(&a)&&thread->exclusive_held);
    thread->terminal_exit=TRUE;
    CHECK(!compat_wow_user_native_call_begin(&a)&&!thread->call&&thread->exclusive_held);
    thread->terminal_exit=FALSE;
    fprintf(stderr,"WOW_NATIVE_GRAPH_OK\n");
    return TRUE;
}

static BOOL verify_borrows(HWND *shutdown)
{
    HWND hwnd=CreateWindowA("STATIC","Owner",WS_POPUP,0,0,90,90,NULL,NULL,GetModuleHandle(NULL),NULL);
    ULONG h=(ULONG)hwnd;
    CHECK(hwnd&&DOMAIN(client_desktop_ready)());
    CHECK(verify_dispatch(hwnd)&&verify_reuse(hwnd));
    CHECK(verify_classes(hwnd)&&verify_dialogs(hwnd)&&verify_graph(hwnd));
    CHECK(DOMAIN(refresh_window)(h)&&fixture_page_is_observed(h));
    CHECK(DOMAIN(window_handle)(LOWORD(h))==h);
    SetLastError(ERROR_IO_PENDING);
    CHECK(DOMAIN(refresh_window)(h)&&GetLastError()==ERROR_IO_PENDING);
    CHECK(!DOMAIN(refresh_window)(MAKELONG(LOWORD(h),HIWORD(h)==1?2:1))&&DOMAIN(window_handle)(LOWORD(h))==h);
    CHECK(DestroyWindow(hwnd)&&!DOMAIN(window_handle)(LOWORD(h)));
    CHECK(!fixture_page_is_observed(h)&&!DOMAIN(refresh_window)(h));

    /* Interleave destroyed windows with live ones without doing a lookup.
       Desktop refresh must unlink stale records and keep live identities. */
    ULONG handles[16];
    for(unsigned i=0;i<ARRAYSIZE(handles);++i){
        handles[i]=(ULONG)CreateWindowA("STATIC","",WS_POPUP,0,0,20,20,NULL,NULL,GetModuleHandle(NULL),NULL);
        CHECK(handles[i]&&DOMAIN(refresh_window)(handles[i]));
    }
    for(unsigned i=0;i<ARRAYSIZE(handles);i+=2)CHECK(DestroyWindow((HWND)handles[i]));
    CHECK(DOMAIN(client_desktop_ready)());
    for(unsigned i=0;i<ARRAYSIZE(handles);++i){
        CHECK(fixture_page_is_observed(handles[i])==(int)(i&1));
        if(i&1){
            CHECK(DOMAIN(window_handle)(LOWORD(handles[i]))==handles[i]);
            CHECK(DestroyWindow((HWND)handles[i]));
        }
    }
    fprintf(stderr,"WOW_CALLBACK_BORROWS_OK\n");
    *shutdown=CreateWindowA("STATIC","Shutdown",WS_POPUP,0,0,90,90,NULL,NULL,GetModuleHandle(NULL),NULL);
    h=(ULONG)*shutdown;CHECK(h&&DOMAIN(refresh_window)(h));
    return TRUE;
}

static int run_fixture(void)
{
    ntvdm_exe_session owner;
    uint32_t first_physical = 0u;
    uint32_t second_physical = 0u;
    uint32_t first_tick;
    uint32_t original_gdt = 0u;
    uint16_t original_gdt_limit = 0u;
    ULONG dosx_gdt = 0u;
    uint32_t wow_gdt;
    uint32_t low, high, teb;
    HWND shutdown_window=NULL;
    int sas_started=0, guest_memory_started=0, passed=0;
    const char *stage="initial";
    /* A worker domain is never a process-global fallback: without a bound
     * session or protected mode, admission must leave no published view. */
    stage = "provider-binding";
    if (!ntvdm_exe_dpmi_initialize()) goto done;
    stage = "unbound-rejection";
    if (mvdm_softpc_wow_page_domain_enter() ||
        compat_wow_softpc_wow_page_domain_active() ||
        fixture_page_guest_teb() != 0u) goto done;
    stage = "session";
    ntvdm_exe_session_initialize(&owner, 41u);
    if (!ntvdm_exe_session_activate(&owner) || !ntvdm_exe_session_thread_bind(&owner)) goto done;
    sas_init(0x00800000u);
    sas_started = 1;
    c_cpu_init();
    stage = "guest-memory";
    if (!ntvdm_exe_session_guest_memory_begin(&owner)) goto done;
    guest_memory_started = 1;
    if (!setup_global_data_ptr()) goto done;
    setup_vga_globals();
    /* sas_init owns the native arena; sas_term retires it once. */
    stage = "real-mode-rejection";
    if (mvdm_softpc_wow_page_domain_enter() ||
        compat_wow_softpc_wow_page_domain_active()) goto done;
    original_gdt = c_getGDT_BASE();
    original_gdt_limit = c_getGDT_LIMIT();
    stage = "dosx-gdt";
    if (VdmAllocateVirtualMemory(&dosx_gdt, 4096u, TRUE) < 0) goto done;
    c_sas_fills(dosx_gdt, 0u, 4096u);
    c_setGDT_BASE_LIMIT(dosx_gdt, 0xfffu);
    c_setMSW((uint16_t)(c_getMSW() | CR0_PE));
    c_setCR0(CR0_PE);
    c_setCPL(3u);
    /* The page domain must reject the real-mode A20 view rather than silently
     * wrap its high clock page. DOSX owns the subsequent A20 transition. */
    c_sas_enable_20_bit_wrapping();
    stage = "a20-rejection";
    if (mvdm_softpc_wow_page_domain_enter() ||
        compat_wow_softpc_wow_page_domain_active()) goto done;
    c_sas_disable_20_bit_wrapping();
    /* A20 toggling changes the high-memory alias. Seed the source view only
     * after DOSX's A20 state is established, as in the real startup path. */
    phy_w32(dosx_gdt + 0x20u, 0x11112222u);
    phy_w32(dosx_gdt + 0x24u, 0x33334444u);
    phy_w32(dosx_gdt + 0x38u, 0x55556666u);
    phy_w32(dosx_gdt + 0x3cu, 0x77778888u);
    phy_w32(dosx_gdt + 0x18u, 0x0000ffffu);
    phy_w32(dosx_gdt + 0x1cu, 0x0000fa00u);
    /* Deliberately retain DOSX's conflicting selectors. The product must
     * copy, not overwrite them, before it activates the WOW descriptor view. */
    if (c_sas_dw_at(dosx_gdt + 0x20u) != 0x11112222u ||
        c_sas_dw_at(dosx_gdt + 0x38u) != 0x55556666u) goto done;
    /* The inner domain uses the existing host resource owner, not product
     * session layout. Closed registration must roll back before publication. */
    stage = "domain-registration-closed";
    owner.host_context.state = COMPAT_WORKER_HOST_CONTEXT_COMPLETED;
    {
        int rejected = !mvdm_softpc_wow_page_domain_enter() &&
            !compat_wow_softpc_wow_page_domain_active();
        owner.host_context.state = COMPAT_WORKER_HOST_CONTEXT_ACTIVE;
        if (!rejected) goto done;
    }
    stage = "domain-admission";
    {
        int entered = mvdm_softpc_wow_page_domain_enter();
        int readable = xtrn2phy(SHARED_CLOCK_LINEAR, PG_U | PG_R,
            &first_physical);
        int writable = xtrn2phy(SHARED_CLOCK_LINEAR, PG_U | PG_W,
            &second_physical);

        if (!entered ||
            (c_getCR0() & (CR0_PE | CR0_PG)) != (CR0_PE | CR0_PG) ||
            c_getCR3() == 0u || !readable || writable) {
            fprintf(stderr, "WOW_PAGE_DOMAIN_ADMISSION entered=%d cr0=%08lx cr3=%08lx read=%d write=%d read_phy=%08lx write_phy=%08lx\n",
                entered, (unsigned long)c_getCR0(),
                (unsigned long)c_getCR3(), readable, writable,
                (unsigned long)first_physical, (unsigned long)second_physical);
            goto done;
        }
    }
    stage = "domain-foreign-context";
    {
        compat_host_context foreign = {0};
        int rejected;
        if (!COMPAT_WORKER_HOST_CONTEXT_UNBIND(&owner.host_context)) goto done;
        if (!COMPAT_WORKER_HOST_CONTEXT_BIND(&foreign)) {
            (void)COMPAT_WORKER_HOST_CONTEXT_BIND(&owner.host_context);
            goto done;
        }
        rejected = !mvdm_softpc_wow_page_domain_enter();
        (void)COMPAT_WORKER_HOST_CONTEXT_UNBIND(&foreign);
        if (!COMPAT_WORKER_HOST_CONTEXT_BIND(&owner.host_context) || !rejected) goto done;
    }
    stage = "client-view";
    teb = fixture_page_guest_teb();
    if (!teb ||
        c_getGDT_BASE() != dosx_gdt) {
        goto done;
    }
    stage = "unselected-reentry";
    mvdm_softpc_wow_page_domain_leave_protected();
    if (!mvdm_softpc_wow_page_domain_reenter_protected() ||
        c_getGDT_BASE() != dosx_gdt ||
        teb != fixture_page_guest_teb()) goto done;
    stage = "wow-gdt";
    if (!mvdm_softpc_wow_page_domain_activate_wow_context() ||
        (wow_gdt = c_getGDT_BASE()) == dosx_gdt) goto done;
    low = c_sas_dw_at(wow_gdt + 0x20u);
    high = c_sas_dw_at(wow_gdt + 0x24u);
    if (low != 0x0000ffffu || high != 0x00cff200u) goto done;
    low = c_sas_dw_at(wow_gdt + 0x38u);
    high = c_sas_dw_at(wow_gdt + 0x3cu);
    teb = (low >> 16) | ((high & 0xffu) << 16) | (high & 0xff000000u);
    if (teb != (uint32_t)fixture_page_guest_teb() ||
        (low & 0xffffu) != 0x0fffu ||
        (high & 0x00ffff00u) != 0x0000f200u ||
        c_sas_dw_at(teb + 0x18u) != teb ||
        c_sas_dw_at(teb + 0x44u) != 0u || c_sas_dw_at(teb + 0x50u) != 0u ||
        c_sas_dw_at(teb + 0x5cu) || c_sas_dw_at(teb + 0x60u)) goto done;
    stage = "expected-windows-version";
    if (!mvdm_softpc_wow_page_domain_set_expected_windows_version(0x0000030au) ||
        c_sas_dw_at(teb + 0x50u) != 0x0000030au ||
        !mvdm_softpc_wow_page_domain_set_expected_windows_version(0u) ||
        c_sas_dw_at(teb + 0x50u) != 0u) goto done;
    stage = "clock-instruction";
    first_tick = c_sas_dw_at(SHARED_CLOCK_LINEAR);
    /* The mapped clock ticks every 16 ms. Keep the full failure budget
     * but continue as soon as the guest actually observes the update. */
    {
        DWORD started = GetTickCount();
        while (c_sas_dw_at(SHARED_CLOCK_LINEAR) == first_tick &&
               GetTickCount() - started < 100u) Sleep(1);
    }
    stage = "clock-update";
    if (!xtrn2phy(SHARED_CLOCK_LINEAR, PG_U | PG_R, &second_physical) ||
        second_physical != first_physical ||
        c_sas_dw_at(SHARED_CLOCK_LINEAR) == first_tick) {
        goto done;
    }
    stage = "withdrawal";
    mvdm_softpc_wow_page_domain_leave_protected();
    if ((c_getCR0() & CR0_PG) != 0u || c_getGDT_BASE() != dosx_gdt) goto done;
    stage = "reentry";
    if (!mvdm_softpc_wow_page_domain_reenter_protected() ||
        (c_getCR0() & (CR0_PE | CR0_PG)) != (CR0_PE | CR0_PG) ||
        !xtrn2phy(SHARED_CLOCK_LINEAR, PG_U | PG_R, &second_physical) ||
        c_getGDT_BASE() != wow_gdt ||
        c_sas_dw_at(wow_gdt + 0x20u) != 0x0000ffffu ||
        c_sas_dw_at(wow_gdt + 0x24u) != 0x00cff200u ||
        c_sas_dw_at(dosx_gdt + 0x20u) != 0x11112222u ||
        c_sas_dw_at(dosx_gdt + 0x24u) != 0x33334444u) {
        fprintf(stderr, "WOW_PAGE_DOMAIN_REENTRY cr0=%08lx gdt=%08lx expected=%08lx flat=%08lx:%08lx dosx=%08lx:%08lx\n",
            (unsigned long)c_getCR0(), (unsigned long)c_getGDT_BASE(),
            (unsigned long)wow_gdt,
            (unsigned long)c_sas_dw_at(wow_gdt + 0x24u),
            (unsigned long)c_sas_dw_at(wow_gdt + 0x20u),
            (unsigned long)c_sas_dw_at(dosx_gdt + 0x24u),
            (unsigned long)c_sas_dw_at(dosx_gdt + 0x20u));
        goto done;
    }
    stage = "selected-entry";
    mvdm_softpc_wow_page_domain_leave_protected();
    if (!mvdm_softpc_wow_page_domain_enter() ||
        c_getGDT_BASE() != wow_gdt) goto done;
    stage = "repeated-withdrawal";
    mvdm_softpc_wow_page_domain_leave_protected();
    mvdm_softpc_wow_page_domain_leave_protected();
    if (c_getGDT_BASE() != dosx_gdt ||
        !mvdm_softpc_wow_page_domain_reenter_protected() ||
        c_getGDT_BASE() != wow_gdt) goto done;
    stage="native-window-identity";
    compat_wow_user_runtime runtime={0};
    compat_wow_user_runtime_thread local={0},*slot=wow_user_runtime_current();
    if(!slot){
        if(!compat_wow_user_runtime_bind(&local,&runtime,NULL,NULL))goto done;
        slot=&local;
    }
    if(!wow_user_runtime_enter(slot))goto done;
    extern int __cdecl wow_menu_tree_tests(void);
    if(wow_menu_tree_tests())goto done;
    extern int __cdecl wow_typed_run(void);
    BOOL result=!wow_typed_run()&&verify_borrows(&shutdown_window);
    if(!wow_user_runtime_leave(slot)||(slot==&local&&!wow_user_runtime_unbind(slot))||!result)goto done;
    stage="cleanup";
    passed=1;
done:
    mvdm_softpc_wow_page_domain_leave_protected();
    if (original_gdt != 0u) c_setGDT_BASE_LIMIT(original_gdt, original_gdt_limit);
    if(dosx_gdt){
        LONG status=VdmFreeVirtualMemory(dosx_gdt);
        if(status<0){fprintf(stderr,"free gdt=%08lx code=%08lx\n",dosx_gdt,status);stage="free-gdt";passed=0;}
    }
    if (guest_memory_started) ntvdm_exe_session_guest_memory_end(&owner);
    if (session_thread_current() == &owner) (void)session_thread_unbind(&owner);
    if (ntvdm_exe_session_valid(&owner) && !ntvdm_exe_session_dispose_with_reason(&owner,NULL,NULL)) {stage="session-dispose"; passed = 0;}
    if(shutdown_window&&(fixture_page_is_observed((ULONG)shutdown_window)||!DestroyWindow(shutdown_window))){stage="destroy-window";passed=0;}
    if (compat_wow_softpc_wow_page_domain_active() ||
        fixture_page_guest_teb()) passed = 0;
    if (sas_started) sas_term();
    if (!passed) {
        fprintf(stderr, "WOW_PAGE_DOMAIN_LIFECYCLE_FAILED stage=%s teb=%lu error=%lu\n", stage, fixture_page_guest_teb(),GetLastError());
        return 1;
    }
    /* Original fprt.c intentionally discards puts in PROD; keep this fixture
     * marker on the CRT stderr route already used for failure evidence. */
    fprintf(stderr, "WOW_PAGE_DOMAIN_LIFECYCLE_OK\n");
    return 0;
}


int main(void)
{
    HDESK old=GetThreadDesktop(GetCurrentThreadId());
    HDESK desk=CreateDesktopW(L"WowBorrow",NULL,NULL,0,GENERIC_ALL,NULL);
    if(!desk||!SetThreadDesktop(desk))return 2;
    if(!ImmDisableIME(0))return 2;
    int ret=run_fixture();
    if(!SetThreadDesktop(old)||!CloseDesktop(desk))return 3;
    return ret;
}
