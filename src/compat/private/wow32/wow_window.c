#include "../../wow32/owner.h"
#include "wowuserp.h"
#include "wow_window_procedure_entry.h"
#include <stdlib.h>
#include "wow_user_object_bindings.h"

/* The native window owns styles and procedures. Only the active user dispatch
   borrows copies, which must survive nested DestroyWindow calls. */
typedef wow_window_borrow Borrow;
static __declspec(thread) Borrow *top;
static __declspec(thread) unsigned scopes;
PVOID WINAPI wow_borrow_mark(void){++scopes;return top;}
static void unwind(Borrow *mark)
{
    while(top!=mark){Borrow *b=top;top=b->previous;free(b);}
}
VOID WINAPI wow_borrow_pop(PVOID mark){unwind(mark);--scopes;}
static PVOID refresh(Borrow *b)
{
    HWND w=b->window;
    b->view.style=GetWindowLongA(w,GWL_STYLE);
    b->view.ExStyle=GetWindowLongA(w,GWL_EXSTYLE);
    b->view.hModule=(KHANDLE)GetWindowLongA(w,GWL_HINSTANCE);
    b->view.state=GetClassLongA(w,GCW_ATOM)==32770?WF_DIALOG_WINDOW:0;
    return &b->view;
}
PVOID WINAPI wow_window_words(HWND w,Borrow *b)
{
    if(!IsWindow(w))return NULL;
    if(!b && !(b=calloc(1,sizeof(*b))))return NULL;
    b->window=w;b->previous=top;top=b;
    return refresh(b);
}
VOID WINAPI wow_window_words_release(Borrow *local)
{
    unwind(local); /* Only additional views above this frame own heap storage. */
    top=local->previous;
}
PVOID WINAPI wow_user_borrow_window(HWND w)
{
    if(!scopes&&!top){SetLastError(ERROR_INVALID_STATE);return NULL;}
    for(Borrow *b=top;b;b=b->previous)if(b->window==w){
        if(!IsWindow(w)){SetLastError(ERROR_INVALID_WINDOW_HANDLE);return NULL;}
        return refresh(b);
    }
    return wow_window_words(w,NULL);
}

/* Class lookup is only needed for private Win16 metadata. A class change
   applies to future windows. Existing native WNDPROCs remain installed. */
typedef struct Class {
    struct Class *next;
    HINSTANCE module;
    ATOM atom;
    WC words;
    WNDPROC entry;
} Class;
static Class *classes;
static SRWLOCK lock=SRWLOCK_INIT;
static WNDPROC class_entry(HINSTANCE h,ATOM a,WNDPROC replacement,DWORD *menu,WC *copy)
{
    BOOL write=replacement || menu;
    WNDPROC old=NULL;
    if(write)AcquireSRWLockExclusive(&lock);else AcquireSRWLockShared(&lock);
    for(Class *c=classes;c;c=c->next){
        if(c->atom!=a || c->module!=h)continue;
        old=c->entry;
        if(replacement)c->entry=replacement;
        if(copy)*copy=c->words;
        if(menu)c->words.vpszMenu=*menu;
        break;
    }
    if(write)ReleaseSRWLockExclusive(&lock);else ReleaseSRWLockShared(&lock);
    return old;
}
static WNDPROC redirect(HWND w,WNDPROC replacement,DWORD *menu,WC *copy)
{
    HINSTANCE h=(HINSTANCE)GetClassLongA(w,GCL_HMODULE);
    return class_entry(h,(ATOM)GetClassLongA(w,GCW_ATOM),replacement,menu,copy);
}
extern LONG WINAPI W32Win16WndProcEx(HWND,UINT,UINT,LONG,DWORD,PWW);
static WNDPROC guest_proc(DWORD procedure)
{
    wow_window_dispatch_target t={procedure,(wow_window_callback)W32Win16WndProcEx,TRUE};
    return wow_window_entry_for_guest(&t);
}
ATOM WINAPI wow_user_register_class(const WNDCLASSA *wc,DWORD *words)
{
    WNDCLASSA native=*wc;
    Class *c=calloc(1,sizeof(*c));
    if(!c)return 0;
    c->module=wc->hInstance;
    memcpy(&c->words,words,sizeof(c->words));
    c->entry=guest_proc((DWORD)wc->lpfnWndProc);
    native.lpfnWndProc=wow_window_class_creation_proc;
    if(!c->entry||!(c->atom=RegisterClassA(&native))){free(c);return 0;}
    AcquireSRWLockExclusive(&lock);c->next=classes;classes=c;ReleaseSRWLockExclusive(&lock);
    return c->atom;
}
VOID WINAPI wow_user_class_cleanup(HINSTANCE module)
{
    AcquireSRWLockExclusive(&lock);
    Class **p=&classes;
    while(*p){
        Class *c=*p;
        if(c->module==module&&UnregisterClassA(MAKEINTATOM(c->atom),module)){*p=c->next;free(c);}
        else p=&c->next;
    }
    ReleaseSRWLockExclusive(&lock);
}
static __declspec(thread) WC class_copy;
static WNDPROC class_info(HINSTANCE h,LPCSTR name)
{
    ATOM a=IS_INTRESOURCE(name)?(ATOM)(ULONG_PTR)name:RegisterWindowMessageA(name);
    return class_entry(h,a,NULL,NULL,&class_copy);
}
PWC WINAPI wow_user_class_words(HINSTANCE h,LPCSTR name)
{return class_info(h,name)?&class_copy:NULL;}
BOOL WINAPI wow_get_class_info(HINSTANCE h,LPCSTR name,LPWNDCLASSA wc)
{
    if(!GetClassInfoA(h,name,wc))return FALSE;
    if(wc->lpfnWndProc==wow_window_class_creation_proc){
        WNDPROC proc=class_info(wc->hInstance,name);
        if(!proc){SetLastError(ERROR_CLASS_DOES_NOT_EXIST);return FALSE;}
        BOOL guest;
        wc->lpfnWndProc=(WNDPROC)wow_user_decode_procedure((DWORD)proc,&guest);
    }
    return TRUE;
}
extern HMENU WINAPI wow_class_menu(HINSTANCE,LPCSTR);
LRESULT CALLBACK wow_window_class_creation_proc(HWND w,UINT m,WPARAM p,LPARAM l)
{
    WC meta;
    WNDPROC current=redirect(w,NULL,NULL,&meta);
    if(!current)return DefWindowProcA(w,m,p,l);
    if(meta.vpszMenu && (m==WM_NCCREATE||m==WM_CREATE)){
        CREATESTRUCTA *cs=(CREATESTRUCTA *)l;
        if((cs->style&(WS_CHILD|WS_POPUP))!=WS_CHILD&&!cs->hMenu){
            if(m==WM_NCCREATE&&!GetMenu(w)){
                LPCSTR name=IS_INTRESOURCE(meta.vpszMenu)?(LPCSTR)meta.vpszMenu:(LPCSTR)GetClassLongA(w,GCL_MENUNAME);
                HMENU menu=name?wow_class_menu((HINSTANCE)GetClassLongA(w,GCL_HMODULE),name):NULL;
                if(menu){SetWindowLongPtrA(w,GWLP_ID,(LONG_PTR)menu);if(GetMenu(w)!=menu)DestroyMenu(menu);}
            }
            cs->hMenu=GetMenu(w);
        }
    }
    if((!meta.vpszMenu||m==WM_CREATE)&&(WNDPROC)GetWindowLongA(w,GWL_WNDPROC)==wow_window_class_creation_proc)
        SetWindowLongA(w,GWL_WNDPROC,(LONG)current);
    return CallWindowProcA(current,w,m,p,l);
}
DWORD WINAPI wow_user_decode_procedure(DWORD proc,BOOL *guest)
{
    wow_window_dispatch_target target;
    *guest=wow_window_entry_guest_target((WNDPROC)proc,&target);
    return *guest?target.procedure:proc;
}
DWORD WINAPI wow_user_get_procedure(HWND w,BOOL cls,BOOL *guest)
{
    DWORD proc=cls?GetClassLongA(w,GCL_WNDPROC):(DWORD)GetWindowLongA(w,GWL_WNDPROC);
    if(cls&&proc==(DWORD)wow_window_class_creation_proc)proc=(DWORD)redirect(w,NULL,NULL,NULL);
    return wow_user_decode_procedure(proc,guest);
}
DWORD WINAPI wow_user_set_procedure(HWND w,BOOL cls,DWORD value,BOOL encoded,BOOL *guest)
{
    WNDPROC proc=encoded?guest_proc(value):(WNDPROC)value;
    *guest=FALSE;
    if(!proc||proc==wow_window_class_creation_proc){SetLastError(ERROR_INVALID_PARAMETER);return 0;}
    DWORD old;
    if(cls&&GetClassLongA(w,GCL_WNDPROC)==(DWORD)wow_window_class_creation_proc)
        old=(DWORD)redirect(w,proc,NULL,NULL);
    else if(cls&&encoded){SetLastError(ERROR_INVALID_STATE);return 0;}
    else old=cls?SetClassLongA(w,GCL_WNDPROC,(LONG)proc):(DWORD)SetWindowLongA(w,GWL_WNDPROC,(LONG)proc);
    return wow_user_decode_procedure(old,guest);
}
LONG WINAPI wow_user_get_window_longA(HWND w,int i)
{
    BOOL guest;
    if(i==GWL_WOWWORDS)return (LONG)wow_user_borrow_window(w);
    if(i==GWL_WNDPROC)return wow_user_get_procedure(w,FALSE,&guest);
    return GetWindowLongA(w,i);
}
DWORD WINAPI wow_user_get_class_longA(HWND w,int i)
{
    BOOL guest;
    if(i==GCL_WOWWORDS)return redirect(w,NULL,NULL,&class_copy)?(DWORD)&class_copy:0;
    if(i==GCL_WNDPROC)return wow_user_get_procedure(w,TRUE,&guest);
    return GetClassLongA(w,i);
}
DWORD WINAPI wow_user_set_class_longA(HWND w,int i,LONG v)
{
    BOOL guest;
    if(i==GCL_WOWMENUNAME)return redirect(w,NULL,(DWORD*)&v,&class_copy)?class_copy.vpszMenu:0;
    if(i==GCL_WNDPROC)return wow_user_set_procedure(w,TRUE,v,FALSE,&guest);
    return SetClassLongA(w,i,v);
}
#include "wow_task_entry.h"
#include <commctrl.h>
WORD WINAPI W32GlobalAlloc16(UINT,DWORD);
VOID WINAPI W32GlobalFree16(WORD);
typedef struct Dialog { HWND initial; HMENU menu; BOOL local,modal,failed; HINSTANCE module; } Dialog;
static __declspec(thread) Dialog *creating;
static LRESULT CALLBACK release_ds(HWND w,UINT m,WPARAM p,LPARAM l,UINT_PTR id,DWORD_PTR seg)
{
    if(m==WM_NCDESTROY){
        RemoveWindowSubclass(w,release_ds,id);
        wow_user_runtime_thread *t=wow_user_runtime_current();
        BOOL entered=t&&!t->exclusive_held;
        if(t&&t->thread&&(!entered||wow_user_enter_task(t))){
            W32GlobalFree16((WORD)seg);
            if(entered&&!wow_user_runtime_leave(t))wow_user_native_call_failed("dialog cleanup",GetLastError());
        }
    }
    return DefSubclassProc(w,m,p,l);
}
BOOL WINAPI wow_bind_edit(HWND,HINSTANCE);
BOOL WINAPI wow_is_edit(HWND w)
{
    WCHAR cls[16];
    return GetClassNameW(w,cls,ARRAYSIZE(cls))&&!_wcsicmp(cls,L"Edit");
}
static BOOL bind_edits(HWND w,const Dialog *q)
{
    WORD ds=0;
    for(HWND e=GetWindow(w,GW_CHILD);e;e=GetWindow(e,GW_HWNDNEXT)){
        if(!wow_is_edit(e))continue;
        if(!q->local){
            if(!ds){
                ds=W32GlobalAlloc16(GHND|GMEM_SHARE,256);
                if(!ds)return FALSE;
                if(!SetWindowSubclass(w,release_ds,1,ds)){W32GlobalFree16(ds);return FALSE;}
                if(!wow_is_edit(e))return FALSE; /* GlobalAlloc16 can reenter the guest. */
            }
            SetLastError(0);
            if(!SetWindowLongW(e,GWL_HINSTANCE,ds)&&GetLastError())return FALSE;
        }
        if(!wow_bind_edit(e,q->module))return FALSE;
    }
    return TRUE;
}
BOOL WINAPI wow_dialog_init(HWND w)
{
    Dialog *q=creating;
    wow_user_window_public_guest_handle(w);
    if(!q||q->initial)return TRUE;
    q->initial=w;
    if(q->menu){
        if(!SetMenu(w,q->menu))goto failed;
        q->menu=NULL;
    }
    if(bind_edits(w,q))return TRUE;
failed:
    q->failed=TRUE;
    if(q->modal)EndDialog(w,-1);else DestroyWindow(w);
    return FALSE;
}
static const WORD *after_field(const WORD *field)
{
    return *field == 0xffff ? field + 2 : field + wcslen(field) + 1;
}

static const DLGITEMTEMPLATE *first_item(const WORD *after)
{
    return (const DLGITEMTEMPLATE *)(((ULONG_PTR)after + 3) & ~(ULONG_PTR)3);
}

/* ConvertDialog16 emits standard templates. Only a guest menu requires a
 * copy: USER32 cannot load NE resources from the process's PE module. */
static DLGTEMPLATE *without_menu(LPCDLGTEMPLATE source, const WORD *class_field)
{
    const WORD *tail = after_field(after_field(class_field));
    const DLGITEMTEMPLATE *first, *item;
    const BYTE *end;
    DLGTEMPLATE *copy;
    WORD *fields;
    UINT i;
    if (source->style & DS_SETFONT) tail = after_field(tail + 1);
    first = item = first_item(tail);
    end = (const BYTE *)tail;
    for (i = 0; i < source->cdit; ++i) {
        const WORD *extra = after_field(after_field((const WORD *)(item + 1)));
        end = (const BYTE *)(extra + 1) + *extra;
        item = first_item((const WORD *)end);
    }
    copy = HeapAlloc(GetProcessHeap(), 0, end - (const BYTE *)source);
    if (!copy) return NULL;
    *copy = *source;
    fields = (WORD *)(copy + 1) + 1;
    fields[-1] = 0;
    memcpy(fields, class_field, (tail - class_field) * sizeof(WORD));
    if (source->cdit)
        memcpy((BYTE *)first_item(fields + (tail - class_field)), first, end - (const BYTE *)first);
    return copy;
}

static INT_PTR make_dialog(HINSTANCE h,LPCDLGTEMPLATEW d,HWND owner,WNDPROC proc,LPARAM p,DWORD flags,BOOL modal)
{
    Dialog q={.module=h,.local=(d->style&DS_LOCALEDIT)!=0,.modal=modal},*prior=creating;
    INT_PTR result=modal?-1:0;
    DLGTEMPLATE *copy=NULL;
    const WORD *menu=(const WORD *)(d+1);
    if(LOWORD(h)&&HIWORD(d->style)!=0xffff&&*menu){
        char name[MAX_PATH];
        if(*menu!=0xffff&&!WideCharToMultiByte(CP_ACP,0,menu,-1,name,sizeof(name),NULL,NULL))return result;
        q.menu=wow_class_menu(h,*menu==0xffff?MAKEINTRESOURCEA(menu[1]):name);
        if(!q.menu)return result;
        copy=without_menu(d,after_field(menu));
        if(!copy){DestroyMenu(q.menu);return result;}
        d=copy;
    }
    creating=&q;
    __try {
        if(modal){
            wow_user_native_call call;
            if(!wow_user_native_call_begin(&call))__leave;
            __try {
                result=flags&SCDLG_ANSI?DialogBoxIndirectParamA(h,d,owner,(DLGPROC)proc,p):
                                       DialogBoxIndirectParamW(h,d,owner,(DLGPROC)proc,p);
            } __finally {
                DWORD error=GetLastError();
                if(!wow_user_native_call_end(&call))wow_user_native_call_failed("modal-return",GetLastError());
                SetLastError(error);
            }
        }else{
            HWND window=flags&SCDLG_ANSI?CreateDialogIndirectParamA(h,d,owner,(DLGPROC)proc,p):
                                        CreateDialogIndirectParamW(h,d,owner,(DLGPROC)proc,p);
            if(window&&!q.initial)wow_user_window_public_guest_handle(window);
            result=(INT_PTR)(!window&&(flags&SCDLG_NOREVALIDATE)?q.initial:window);
        }
    } __finally {
        DWORD error=GetLastError();
        creating=prior;
        if(q.menu)DestroyMenu(q.menu);
        if(copy)HeapFree(GetProcessHeap(),0,copy);
        SetLastError(error);
    }
    return q.failed?(modal?-1:0):result;
}
HWND WINAPI wow_user_create_dialog(HINSTANCE h,LPDLGTEMPLATE d,DWORD n,HWND owner,WNDPROC proc,LPARAM p,DWORD flags)
{
    if(!d||n<sizeof(*d)){SetLastError(ERROR_INVALID_DATA);return NULL;}
    return (HWND)make_dialog(h,d,owner,proc,p,flags,FALSE);
}
int WINAPI DialogBoxIndirectParamAorW(HINSTANCE h,LPCDLGTEMPLATEW d,HWND owner,WNDPROC proc,LPARAM p,DWORD flags)
{
    return d?(int)make_dialog(h,d,owner,proc,p,flags,TRUE):-1;
}
