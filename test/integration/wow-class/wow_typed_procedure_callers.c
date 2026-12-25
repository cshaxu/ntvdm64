/* Link actual WU32 bodies and actual alias/page-domain services, not extracted
 * function copies. The low offsets exercise guest procedure values, while a
 * fixture-owned TWPLIST record exercises the original native thunk. */
#include "precomp.h"
#include "wow_user_thunk_scope.h"
#include "../../../src/compat/xp-abi/wow_user_private_access.h"

#define CHECK(x) do { if (!(x)) { ++errors; fprintf(stderr,"TYPED CALLER FAIL line=%d error=%lu\n",__LINE__,GetLastError()); } } while (0)

C_ASSERT(sizeof(GETWINDOWLONG16)==sizeof(GETCLASSLONG16));
C_ASSERT(FIELD_OFFSET(GETWINDOWLONG16,f1)==FIELD_OFFSET(GETCLASSLONG16,f1));
C_ASSERT(FIELD_OFFSET(GETWINDOWLONG16,f2)==FIELD_OFFSET(GETCLASSLONG16,f2));
C_ASSERT(sizeof(SETWINDOWLONG16)==sizeof(SETCLASSLONG16));
C_ASSERT(FIELD_OFFSET(SETWINDOWLONG16,f1)==FIELD_OFFSET(SETCLASSLONG16,f1));
C_ASSERT(FIELD_OFFSET(SETWINDOWLONG16,f2)==FIELD_OFFSET(SETCLASSLONG16,f2));
C_ASSERT(FIELD_OFFSET(SETWINDOWLONG16,f3)==FIELD_OFFSET(SETCLASSLONG16,f3));

static ULONG query_index(HWND window, BOOL is_class, SHORT index)
{
    BYTE storage[sizeof(VDMFRAME)+sizeof(GETWINDOWLONG16)]={0};
    PVDMFRAME frame=(PVDMFRAME)storage;
    PGETWINDOWLONG16 args=(PGETWINDOWLONG16)&frame->bArgs;
    args->f1=GETHWND16(window);
    args->f2=index;
    return wow_user_invoke_thunk(is_class ? WU32GetClassLong : WU32GetWindowLong,frame);
}
static ULONG query(HWND window, BOOL is_class)
{
    return query_index(window, is_class, (SHORT)(is_class ? GCL_WNDPROC : GWL_WNDPROC));
}
static ULONG update_index(HWND window, BOOL is_class, SHORT index, DWORD value)
{
    BYTE storage[sizeof(VDMFRAME)+sizeof(SETWINDOWLONG16)]={0};
    PVDMFRAME frame=(PVDMFRAME)storage;
    PSETWINDOWLONG16 args=(PSETWINDOWLONG16)&frame->bArgs;
    args->f1=GETHWND16(window);
    args->f2=index;
    args->f3=value;
    return wow_user_invoke_thunk(is_class ? WU32SetClassLong : WU32SetWindowLong,frame);
}
static ULONG update(HWND window, BOOL is_class, DWORD value)
{
    return update_index(window, is_class, (SHORT)(is_class ? GCL_WNDPROC : GWL_WNDPROC), value);
}
extern DECLSPEC_IMPORT ULONG *ExpLdt;
extern VPVOID vptwpFirst;

static LRESULT CALLBACK callback(HWND w,UINT m,WPARAM p,LPARAM l);
static unsigned check_native_predecessor(HWND window, BOOL is_class, DWORD guest_value)
{
    /* The linked worker fixture may expose only FlatAddress[0]. A nonzero
     * selector with index zero is sufficient for the original WOW lookup. */
    const VPVOID record_address = 0x00070000u;
    ULONG descriptor[2] = {0, 0x8000u}; /* LDT present bit in its high DWORD. */
    TWPLIST record = {0};
    ULONG *old_ldt = ExpLdt;
    DWORD old_flat = FlatAddress[0];
    VPVOID old_list = vptwpFirst;
    unsigned errors = 0;
    BOOL is_guest;
    DWORD original = wow_user_get_procedure(window, is_class, &is_guest);

    CHECK(original && is_guest);
    if (errors) return errors;
    record.vpfn16 = record_address + FIELD_OFFSET(TWPLIST, Code);
    record.dwMagic = SUBCLASS_MAGIC;
    record.iClass = WOWCLASS_WIN16;
    record.lpfn32 = (DWORD)callback;
    ExpLdt = descriptor;
    FlatAddress[0] = (DWORD)&record;
    vptwpFirst = record_address;
    __try {
        DWORD current;
        CHECK(update(window, is_class, record.vpfn16) == guest_value);
        current = wow_user_get_procedure(window, is_class, &is_guest);
        CHECK(current == record.lpfn32 && !is_guest);
        if (current == record.lpfn32 && !is_guest) {
            CHECK(query(window, is_class) == record.vpfn16);
            CHECK(update(window, is_class, guest_value) == record.vpfn16);
            CHECK(wow_user_get_procedure(window, is_class, &is_guest) == original && is_guest);
        }
    } __finally {
        vptwpFirst = old_list;
        FlatAddress[0] = old_flat;
        ExpLdt = old_ldt;
        if (wow_user_get_procedure(window, is_class, &is_guest) != original || !is_guest)
            wow_user_set_procedure(window, is_class, original, TRUE, &is_guest);
    }
    return errors;
}

int __cdecl wow_typed_procedure_callers(HWND window, HWND sibling)
{
    unsigned errors=0,kind;
    BOOL previous_guest;
    DWORD original,encoded,encoded_test;
    MarkWOWProc(0x7fff0004u, encoded_test);
    for(kind=0;kind<2;++kind) {
        original=wow_user_set_procedure(window,(BOOL)kind,encoded_test,TRUE,&previous_guest);
        CHECK(original && previous_guest);
        CHECK(query(window,(BOOL)kind)==0x7fff0004);
        CHECK(update(window,(BOOL)kind,0x7fff0008)==0x7fff0004);
        CHECK(query(window,(BOOL)kind)==0x7fff0008);
        CHECK(update(window,(BOOL)kind,0x7fff0004)==0x7fff0008);
        /* A guest selector can retain FFFF even after MarkWOWProc. */
        CHECK(update(window,(BOOL)kind,0xffff0004u)==0x7fff0004u);
        CHECK(query(window,(BOOL)kind)==0xffff0004u);
        CHECK(update(window,(BOOL)kind,0x7fff0004u)==0xffff0004u);
        errors+=check_native_predecessor(window,(BOOL)kind,0x7fff0004u);
        encoded=wow_user_set_procedure(window,(BOOL)kind,original,TRUE,&previous_guest);
        CHECK(encoded==encoded_test && previous_guest);
    }
    /* Failed class replacement must keep its zero result through the original
     * FindPWW/GetThunkWindowProc return path. An unowned native class cannot
     * accept a guest procedure; neither failure may change the native slot. */
    CHECK(update(NULL, TRUE, 0x7fff0004)==0);
    /* The original thunk supplies the low WORD and delegates ownership of
     * the class metadata to native USER, including a host refusal. */
    {
        const SHORT index = GCL_CBCLSEXTRA;
        DWORD expected, observed, native_error, thunk_error, extra;
        CHECK(query_index(window, TRUE, index) == 16);
        CHECK(query_index(sibling, TRUE, index) == 16);
        SetLastError(ERROR_SUCCESS);
        expected = SetClassLongA(window, index, 5);
        native_error = GetLastError();
        extra = GetClassLongA(sibling, index);
        if (expected) CHECK(SetClassLongA(window, index, 16) == extra);
        CHECK(query_index(sibling, TRUE, index) == 16);
        SetLastError(ERROR_SUCCESS);
        observed = update_index(window, TRUE, index, 0xabcd0005u);
        thunk_error = GetLastError();
        CHECK(observed == expected && thunk_error == native_error);
        CHECK(query_index(sibling, TRUE, index) == extra);
        if (observed) CHECK(update_index(window, TRUE, index, 16) == extra);
        CHECK(query_index(sibling, TRUE, index) == 16);
        fprintf(stderr, "WOW_TYPED_CLASS_EXTRA_NATIVE previous=%lu error=%lu size=%lu\n",
            expected, native_error, extra);
    }
    {
        HWND native=CreateWindowExA(0,"STATIC","",0,0,0,0,0,HWND_MESSAGE,
            NULL,GetModuleHandleA(NULL),NULL);
        CHECK(native!=NULL);
        if(native) {
            DWORD before=GetClassLongA(native,GCL_WNDPROC);
            DWORD extra=GetClassLongA(native,GCL_CBCLSEXTRA);
            CHECK(update(native,TRUE,0x7fff0004)==0);
            CHECK(GetClassLongA(native,GCL_WNDPROC)==before);
            CHECK(update_index(native,TRUE,GCL_CBCLSEXTRA,extra+1)==0);
            CHECK(GetClassLongA(native,GCL_CBCLSEXTRA)==extra);
            CHECK(DestroyWindow(native));
        }
    }
    fprintf(stderr,"WOW_TYPED_CLASS_EXTRA_AND_PREDECESSOR errors=%u\n",errors);
    fprintf(stderr,"WOW_TYPED_PROCEDURE_CALLERS errors=%u actual_wu32=4 guest_ffff=1 setters=4 getters=4\n",errors);
    return errors!=0;
}

#include "../../../src/compat/xp-abi/wow_user_object_bindings.h"
extern int __cdecl wow_thunk_scope_test(void);
static LRESULT CALLBACK callback(HWND w,UINT m,WPARAM p,LPARAM l)
{
    return DefWindowProcA(w,m,p,l);
}
/* The class entry is a guest procedure. Keep creation native here; this
 * fixture exercises the four WU32 thunks, not a guest application. */
static ATOM selected;
static LRESULT CALLBACK cbt(int code,WPARAM wp,LPARAM lp)
{
    if(code==HCBT_CREATEWND&&GetClassLongA((HWND)wp,GCW_ATOM)==selected)
        SetWindowLongA((HWND)wp,GWL_WNDPROC,(LONG)callback);
    return CallNextHookEx(NULL,code,wp,lp);
}
extern BOOL __cdecl verify_class_dispatch(HWND,const WNDCLASSA *);
int __cdecl wow_typed_run(void)
{
    unsigned errors=wow_thunk_scope_test();
    if(errors||GetEnvironmentVariableA("MVDM_WOW_TRACE_CASE",NULL,0))return errors;
    WNDCLASSA wc={0};
    wc.hInstance=GetModuleHandleA(NULL);wc.lpszClassName="WowTyped";
    wc.lpfnWndProc=(WNDPROC)0xd0000004;wc.cbClsExtra=16;
    WC metadata={0,16,0};
    selected=compat_wow_user_register_class(&wc,(DWORD*)&metadata);
    CHECK(selected);
    HHOOK hook=SetWindowsHookExA(WH_CBT,cbt,NULL,GetCurrentThreadId());
    if(!selected||!hook)return 1;
    HWND w=CreateWindowA(wc.lpszClassName,NULL,WS_POPUP,0,0,0,0,NULL,NULL,wc.hInstance,NULL);
    HWND sibling=CreateWindowA(wc.lpszClassName,NULL,WS_POPUP,0,0,0,0,NULL,NULL,wc.hInstance,NULL);
    CHECK(UnhookWindowsHookEx(hook));
    CHECK(w&&sibling&&wow_user_window_public_guest_handle(w)&&wow_user_window_public_guest_handle(sibling));
    BOOL guest;
    if(!errors){
        CHECK(wow_user_set_procedure(w,FALSE,0xd0000004,TRUE,&guest)==(DWORD)callback&&!guest);
        CHECK(wow_user_get_procedure(w,TRUE,&guest)==0xd0000004&&guest);
        errors+=wow_typed_procedure_callers(w,sibling);
        CHECK(verify_class_dispatch(w,&wc));
        CHECK(wow_user_set_procedure(w,FALSE,(DWORD)callback,FALSE,&guest)==0xd0000004&&guest);
    }
    CHECK(DestroyWindow(w)&&DestroyWindow(sibling));
    compat_wow_user_class_cleanup(wc.hInstance);
    CHECK(!compat_wow_user_class_words(wc.hInstance,wc.lpszClassName));
    return errors;
}
