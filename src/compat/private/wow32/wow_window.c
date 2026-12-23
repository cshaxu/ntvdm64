#include "../../wow32/owner.h"
#include "wowuserp.h"
#include "wow_window_procedure_entry.h"
#include "wow_user_object_bindings.h"
#include "wow_task_entry.h"
#include <stdlib.h>
#include <commctrl.h>

static __declspec(thread) wow_window_borrow *stack;
static __declspec(thread) unsigned nesting;
PVOID WINAPI wow_borrow_mark(void) { ++nesting; return stack; }
static void trim(wow_window_borrow *stop) {
    while (stack != stop) {
        wow_window_borrow *extra = stack;
        stack = extra->previous;
        free(extra);
    }
}
VOID WINAPI wow_borrow_pop(PVOID stop) { trim(stop); --nesting; }
VOID WINAPI wow_window_words_release(wow_window_borrow *frame) {
    trim(frame);
    stack = frame->previous;
}
static PVOID snapshot(wow_window_borrow *frame) {
    HWND h = frame->window;
    WW *v = &frame->view;
    v->style = GetWindowLongA(h,GWL_STYLE);
    v->ExStyle = GetWindowLongA(h,GWL_EXSTYLE);
    v->hModule = (KHANDLE)GetWindowLongA(h,GWL_HINSTANCE);
    v->state = GetClassLongA(h,GCW_ATOM) == 32770 ? WF_DIALOG_WINDOW : 0;
    return v;
}
PVOID WINAPI wow_window_words(HWND h,wow_window_borrow *frame) {
    if (!IsWindow(h)) return NULL;
    if (!frame) frame = calloc(1,sizeof *frame);
    if (!frame) return NULL;
    frame->previous = stack;
    frame->window = h;
    stack = frame;
    return snapshot(frame);
}
PVOID WINAPI wow_user_borrow_window(HWND h) {
    if (!stack && !nesting) { SetLastError(ERROR_INVALID_STATE); return NULL; }
    for (wow_window_borrow *v = stack; v; v = v->previous) {
        if (v->window != h) continue;
        if (IsWindow(h)) return snapshot(v);
        SetLastError(ERROR_INVALID_WINDOW_HANDLE);
        return NULL;
    }
    return wow_window_words(h,NULL);
}
typedef struct Class {
    struct Class *next;
    ATOM atom;
    HINSTANCE module;
    WNDPROC proc;
    WC guest;
} Class;
static SRWLOCK class_lock = SRWLOCK_INIT;
static Class *classes;
static __declspec(thread) WC metadata;
extern LONG WINAPI W32Win16WndProcEx(HWND,UINT,UINT,LONG,DWORD,PWW);
extern HMENU WINAPI wow_class_menu(HINSTANCE,LPCSTR);
static WNDPROC entry_for(DWORD proc) {
    wow_window_dispatch_target target = {proc,(wow_window_callback)W32Win16WndProcEx,TRUE};
    return wow_window_entry_for_guest(&target);
}
ATOM WINAPI wow_user_register_class(const WNDCLASSA *wc,DWORD *words) {
    Class *item = calloc(1,sizeof *item);
    if (!item) return 0;
    item->module = wc->hInstance;
    memcpy(&item->guest,words,sizeof item->guest);
    WNDCLASSA registration = *wc;
    registration.lpfnWndProc = wow_window_class_creation_proc;
    item->proc = entry_for((DWORD)wc->lpfnWndProc);
    ATOM atom = item->proc ? RegisterClassA(&registration) : 0;
    if (!atom) { free(item); return 0; }
    item->atom = atom;
    AcquireSRWLockExclusive(&class_lock);
    item->next = classes;
    classes = item;
    ReleaseSRWLockExclusive(&class_lock);
    return atom;
}
VOID WINAPI wow_user_class_cleanup(HINSTANCE module) {
    AcquireSRWLockExclusive(&class_lock);
    Class **p=&classes;
    while (*p) {
        Class *c = *p;
        if(c->module==module&&UnregisterClassA(MAKEINTATOM(c->atom),module)){*p=c->next;free(c);}
        else p=&c->next;
    }
    ReleaseSRWLockExclusive(&class_lock);
}
static WNDPROC access_class(HINSTANCE module,ATOM atom,WC *out,WNDPROC proc,const DWORD *menu) {
    WNDPROC before = NULL;
    if (proc || menu) AcquireSRWLockExclusive(&class_lock);
    else AcquireSRWLockShared(&class_lock);
    for (Class *item = classes; item; item = item->next) {
        if (module != item->module || atom != item->atom) continue;
        before = item->proc;
        if (out) *out = item->guest;
        if (menu) item->guest.vpszMenu = *menu;
        if (proc) item->proc = proc;
        break;
    }
    if (proc || menu) ReleaseSRWLockExclusive(&class_lock);
    else ReleaseSRWLockShared(&class_lock);
    return before;
}
static WNDPROC for_window(HWND h,WC *out,WNDPROC proc,const DWORD *menu) {
    return access_class((HINSTANCE)GetClassLongA(h,GCL_HMODULE),(ATOM)GetClassLongA(h,GCW_ATOM),out,proc,menu);
}
static WNDPROC by_name(HINSTANCE module,PCSTR name) {
    ATOM atom = IS_INTRESOURCE(name) ? LOWORD(name) : (ATOM)RegisterWindowMessageA(name);
    return access_class(module,atom,&metadata,NULL,NULL);
}
PWC WINAPI wow_user_class_words(HINSTANCE module,PCSTR name) {
    return by_name(module,name) ? &metadata : NULL;
}
DWORD WINAPI wow_user_decode_procedure(DWORD code,BOOL *guest) {
    wow_window_dispatch_target route;
    *guest = wow_window_entry_guest_target((WNDPROC)code,&route);
    return *guest ? route.procedure : code;
}
BOOL WINAPI wow_get_class_info(HINSTANCE module,PCSTR name,LPWNDCLASSA out) {
    if (!GetClassInfoA(module,name,out)) return FALSE;
    if (out->lpfnWndProc != wow_window_class_creation_proc) return TRUE;
    WNDPROC entry = by_name(out->hInstance,name);
    if (!entry) { SetLastError(ERROR_CLASS_DOES_NOT_EXIST); return FALSE; }
    BOOL guest;
    out->lpfnWndProc = (WNDPROC)wow_user_decode_procedure((DWORD)entry,&guest);
    return TRUE;
}
static void attach_menu(HWND h,UINT msg,CREATESTRUCTA *cs,DWORD resource) {
    if (cs->hMenu || (cs->style & (WS_CHILD|WS_POPUP)) == WS_CHILD) return;
    if (msg == WM_NCCREATE && !GetMenu(h)) {
        PCSTR name = IS_INTRESOURCE(resource) ? (PCSTR)resource : (PCSTR)GetClassLongA(h,GCL_MENUNAME);
        HMENU menu = name ? wow_class_menu((HINSTANCE)GetClassLongA(h,GCL_HMODULE),name) : NULL;
        if (menu) {
            SetWindowLongPtrA(h,GWLP_ID,(LONG_PTR)menu);
            if (menu != GetMenu(h)) DestroyMenu(menu);
        }
    }
    cs->hMenu = GetMenu(h);
}
LRESULT CALLBACK wow_window_class_creation_proc(HWND h,UINT msg,WPARAM wp,LPARAM lp) {
    WC info;
    WNDPROC proc = for_window(h,&info,NULL,NULL);
    if (!proc) return DefWindowProcA(h,msg,wp,lp);
    if (info.vpszMenu && (msg == WM_CREATE || msg == WM_NCCREATE))
        attach_menu(h,msg,(CREATESTRUCTA *)lp,info.vpszMenu);
    if ((msg == WM_CREATE || !info.vpszMenu) && GetWindowLongA(h,GWL_WNDPROC) == (LONG)wow_window_class_creation_proc)
        SetWindowLongA(h,GWL_WNDPROC,(LONG)proc);
    return CallWindowProcA(proc,h,msg,wp,lp);
}
DWORD WINAPI wow_user_get_procedure(HWND h,BOOL cls,BOOL *guest) {
    DWORD address = cls ? GetClassLongA(h,GCL_WNDPROC) : (DWORD)GetWindowLongA(h,GWL_WNDPROC);
    if (cls && address == (DWORD)wow_window_class_creation_proc) address = (DWORD)for_window(h,NULL,NULL,NULL);
    return wow_user_decode_procedure(address,guest);
}
DWORD WINAPI wow_user_set_procedure(HWND h,BOOL cls,DWORD code,BOOL encoded,BOOL *guest) {
    WNDPROC proc = encoded ? entry_for(code) : (WNDPROC)code;
    *guest = FALSE;
    if (!proc || proc == wow_window_class_creation_proc) { SetLastError(ERROR_INVALID_PARAMETER); return 0; }
    DWORD before;
    if (!cls) before = SetWindowLongA(h,GWL_WNDPROC,(LONG)proc);
    else if (GetClassLongA(h,GCL_WNDPROC) == (DWORD)wow_window_class_creation_proc)
        before = (DWORD)for_window(h,NULL,proc,NULL);
    else if (!encoded) before = SetClassLongA(h,GCL_WNDPROC,(LONG)proc);
    else { SetLastError(ERROR_INVALID_STATE); return 0; }
    return wow_user_decode_procedure(before,guest);
}
LONG WINAPI wow_user_get_window_longA(HWND h,int index) {
    BOOL guest;
    if (index == GWL_WNDPROC) return wow_user_get_procedure(h,FALSE,&guest);
    return index == GWL_WOWWORDS ? (LONG)wow_user_borrow_window(h) : GetWindowLongA(h,index);
}
DWORD WINAPI wow_user_get_class_longA(HWND h,int index) {
    BOOL guest;
    if (index == GCL_WNDPROC) return wow_user_get_procedure(h,TRUE,&guest);
    if (index == GCL_WOWWORDS) return for_window(h,&metadata,NULL,NULL) ? (DWORD)&metadata : 0;
    return GetClassLongA(h,index);
}
DWORD WINAPI wow_user_set_class_longA(HWND h,int index,LONG value) {
    BOOL guest;
    if (index == GCL_WNDPROC) return wow_user_set_procedure(h,TRUE,value,FALSE,&guest);
    if (index == GCL_WOWMENUNAME) return for_window(h,&metadata,NULL,(DWORD *)&value) ? metadata.vpszMenu : 0;
    return SetClassLongA(h,index,value);
}

WORD WINAPI W32GlobalAlloc16(UINT,DWORD);
VOID WINAPI W32GlobalFree16(WORD);
BOOL WINAPI wow_bind_edit(HWND,HINSTANCE);
typedef struct { HWND first; HINSTANCE module; HMENU menu; BOOL modal,local,failed; } PendingDialog;
static __declspec(thread) PendingDialog *creating;
BOOL WINAPI wow_is_edit(HWND h) {
    WCHAR name[16];
    return GetClassNameW(h,name,ARRAYSIZE(name)) && !_wcsicmp(name,L"Edit");
}
static LRESULT CALLBACK release_segment(HWND h,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR segment) {
    if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(h,release_segment,id);
        wow_user_runtime_thread *t = wow_user_runtime_current();
        if (t && t->thread) {
            BOOL take = !t->exclusive_held;
            if (!take || wow_user_enter_task(t)) {
                W32GlobalFree16((WORD)segment);
                if (take && !wow_user_runtime_leave(t)) wow_user_native_call_failed("dialog cleanup",GetLastError());
            }
        }
    }
    return DefSubclassProc(h,msg,wp,lp);
}
static BOOL setup_controls(HWND dialog,PendingDialog *state) {
    if (state->menu && !SetMenu(dialog,state->menu)) return FALSE;
    state->menu = NULL;
    WORD shared = 0;
    for (HWND h = GetWindow(dialog,GW_CHILD); h; h = GetWindow(h,GW_HWNDNEXT)) {
        if (!wow_is_edit(h)) continue;
        if (!state->local && !shared) {
            shared = W32GlobalAlloc16(GMEM_SHARE|GHND,256);
            if (!shared) return FALSE;
            if (!SetWindowSubclass(dialog,release_segment,1,shared)) {
                W32GlobalFree16(shared);
                return FALSE;
            }
            if (!wow_is_edit(h)) return FALSE;
        }
        if (shared) {
            SetLastError(0);
            if (!SetWindowLongW(h,GWL_HINSTANCE,shared) && GetLastError()) return FALSE;
        }
        if (!wow_bind_edit(h,state->module)) return FALSE;
    }
    return TRUE;
}
BOOL WINAPI wow_dialog_init(HWND h) {
    PendingDialog *state = creating;
    wow_user_window_public_guest_handle(h);
    if (!state || state->first) return TRUE;
    state->first = h;
    if (setup_controls(h,state)) return TRUE;
    state->failed = TRUE;
    if (state->modal) EndDialog(h,-1);
    else DestroyWindow(h);
    return FALSE;
}
static const WORD *skip(const WORD *p) { return p + (*p == 0xffff ? 2 : wcslen(p)+1); }
static PBYTE aligned(const void *p) { return (PBYTE)(((ULONG_PTR)p+3) & ~(ULONG_PTR)3); }
static DLGTEMPLATE *strip_menu(LPCDLGTEMPLATEW d,const WORD *cls) {
    const WORD *end = skip(skip(cls));
    if (d->style & DS_SETFONT) end = skip(end+1);
    PBYTE first = aligned(end), cursor = first, tail = (PBYTE)end;
    for (UINT i = 0; i < d->cdit; ++i) {
        const WORD *extra = skip(skip((const WORD *)((DLGITEMTEMPLATE *)cursor+1)));
        tail = (PBYTE)(extra+1)+*extra;
        cursor = aligned(tail);
    }
    DLGTEMPLATE *copy = HeapAlloc(GetProcessHeap(),0,tail-(PBYTE)d);
    if (!copy) return NULL;
    *copy = *d;
    WORD *dest = (WORD *)(copy+1);
    *dest++ = 0;
    memcpy(dest,cls,(end-cls)*sizeof *cls);
    if (d->cdit) memcpy(aligned(dest+(end-cls)),first,tail-first);
    return copy;
}
static INT_PTR open_dialog(HINSTANCE module,LPCDLGTEMPLATEW d,HWND parent,WNDPROC proc,LPARAM arg,DWORD flags,BOOL modal) {
    PendingDialog state = {NULL,module,NULL,modal,(d->style & DS_LOCALEDIT) != 0,FALSE}, *outer = creating;
    const WORD *menu = (const WORD *)(d+1);
    DLGTEMPLATE *copy = NULL;
    BOOL ansi = (flags & SCDLG_ANSI) != 0;
    INT_PTR failure = modal ? -1 : 0;
    if (LOWORD(module) && HIWORD(d->style) != 0xffff && *menu) {
        char text[MAX_PATH];
        if (*menu != 0xffff && !WideCharToMultiByte(CP_ACP,0,menu,-1,text,sizeof text,NULL,NULL)) return failure;
        state.menu = wow_class_menu(module,*menu == 0xffff ? MAKEINTRESOURCEA(menu[1]) : text);
        if (!state.menu) return failure;
        copy = strip_menu(d,skip(menu));
        if (!copy) { DestroyMenu(state.menu); return failure; }
        d = copy;
    }
    creating = &state;
    __try {
        INT_PTR value;
        if (!modal) {
            HWND h = ansi ? CreateDialogIndirectParamA(module,d,parent,(DLGPROC)proc,arg)
                          : CreateDialogIndirectParamW(module,d,parent,(DLGPROC)proc,arg);
            if (h && !state.first) wow_user_window_public_guest_handle(h);
            if (!h && (flags & SCDLG_NOREVALIDATE)) h = state.first;
            value = (INT_PTR)h;
        } else {
            wow_user_native_call scope;
            if (!wow_user_native_call_begin(&scope)) return failure;
            __try {
                value = ansi ? DialogBoxIndirectParamA(module,d,parent,(DLGPROC)proc,arg)
                             : DialogBoxIndirectParamW(module,d,parent,(DLGPROC)proc,arg);
            } __finally {
                DWORD saved = GetLastError();
                if (!wow_user_native_call_end(&scope)) wow_user_native_call_failed("modal-return",GetLastError());
                SetLastError(saved);
            }
        }
        return state.failed ? failure : value;
    } __finally {
        DWORD saved = GetLastError();
        creating = outer;
        if (copy) HeapFree(GetProcessHeap(),0,copy);
        if (state.menu) DestroyMenu(state.menu);
        SetLastError(saved);
    }
}
HWND WINAPI wow_user_create_dialog(HINSTANCE h,LPDLGTEMPLATE d,DWORD size,HWND parent,WNDPROC proc,LPARAM p,DWORD flags) {
    if (d && size >= sizeof *d) return (HWND)open_dialog(h,d,parent,proc,p,flags,FALSE);
    SetLastError(ERROR_INVALID_DATA);
    return NULL;
}
int WINAPI DialogBoxIndirectParamAorW(HINSTANCE h,LPCDLGTEMPLATEW d,HWND parent,WNDPROC proc,LPARAM p,DWORD flags) {
    return d ? (int)open_dialog(h,d,parent,proc,p,flags,TRUE) : -1;
}
