#include <windows.h>
#include "wowuserp.h"
#include "wow_page_domain.h"
#include "wow_user_object_bindings.h"
#include "wow_task_entry.h"
#include "wow_menu_parser_bindings.h"
#include "task_input.h"
#include "wow_startup_report.h"

struct wow_user_task_lifecycle {
    PFNWOWHANDLERSIN callbacks;
    Task *head;
    HANDLE idle;
};
typedef struct wow_user_task_lifecycle State;
static __declspec(thread) Task self;
static __declspec(thread) DWORD retry;
BOOL WINAPI wow_original_separate_launch(void);
static State *active(void) {
    wow_user_runtime_thread *thread = wow_user_runtime_current();
    return thread ? thread->runtime->lifecycle : NULL;
}
BOOL WINAPI restore_task_version(void) {
    if (!self.task) return TRUE;
    return mvdm_softpc_wow_page_domain_set_expected_windows_version(self.version);
}
static BOOL WINAPI unlink_task(wow_user_runtime_thread *owner) {
    if (!(owner->exclusive_held || wow_user_runtime_enter(owner))) return FALSE;
    BOOL detached = leave_input(&owner->runtime->lifecycle->head,owner->thread);
    return wow_user_runtime_leave(owner) && detached && wow_user_runtime_unbind(owner);
}
void WINAPI wow_user_retirement_trace(const char *,DWORD,DWORD);
static BOOL WINAPI leave(wow_user_runtime_thread *owner) {
    DWORD id = owner->thread->task;
    wow_user_retirement_trace("enter",id,0);
    BOOL removed = unlink_task(owner);
    DWORD error = removed ? 0 : GetLastError();
    wow_user_retirement_trace(removed ? "complete" : "failed",id,error);
    return removed;
}
static BOOL WINAPI dispose(State *state) {
    if (!state->head) return !LocalFree(state);
    SetLastError(ERROR_BUSY);
    return FALSE;
}
static BOOL WINAPI init(DWORD version,DWORD compat,DWORD flags,PCSTR mod,PCSTR path,DWORD handle,DWORD hot,
    DWORD request,DWORD x,DWORD y,DWORD width,DWORD height) {
    wow_user_runtime_thread *t = wow_user_runtime_current();
    State *s = active();
    if (!s || (t->thread && (request == MAXDWORD || retry != request+1 ||
        t->thread != &self || LOWORD(handle) != self.task))) {
        SetLastError(ERROR_INVALID_STATE);
        return FALSE;
    }
    if (!t->thread) {
        if (!IsGUIThread(TRUE) || !wow_user_runtime_enter(t)) return FALSE;
        BOOL ready = mvdm_softpc_wow_page_domain_client_desktop_ready() &&
            mvdm_softpc_wow_page_domain_set_expected_windows_version(version) &&
            wow_user_runtime_set_context(t,&self,NULL);
        if (ready) {
            self = (Task){GetCurrentThreadId(),LOWORD(handle),version,NULL};
            if (!join_input(&s->head,&self)) {
                DWORD error = GetLastError();
                wow_user_runtime_set_context(t,NULL,NULL);
                ZeroMemory(&self,sizeof self);
                SetLastError(error);
                ready = FALSE;
            }
        }
        if (!wow_user_runtime_leave(t) || !ready) return FALSE;
        retry = 0;
        if (request == MAXDWORD || (!request && !wow_original_separate_launch())) return wow_user_enter_task(t);
    }
    DWORD failure = ERROR_OPERATION_ABORTED;
    retry = 0;
    __try {
        failure = NtvdmReportWowStartup(request,0,FALSE);
        if (wow_user_runtime_current() != t || t->thread != &self) failure = ERROR_OPERATION_ABORTED;
        else if (request && !failure) NtvdmReportWowStartup(request,(USHORT)self.task,TRUE);
    } __finally {
        if (failure) retry = request+1;
    }
    if (!failure) return wow_user_enter_task(t);
    SetLastError(failure);
    return FALSE;
}
static void WINAPI give(DWORD target) {
    wow_user_runtime_thread *t = wow_user_runtime_current();
    State *state = active();
    if (!state || !t->exclusive_held) return;
    if (target && target != MAXDWORD) {
        for (Task *task = state->head; task; task = task->next) {
            if (task == &self || task->id != target) continue;
            PostThreadMessageW(target,WM_NULL,0,0);
            break;
        }
    }
    if (!wow_user_runtime_leave(t)) wow_user_native_call_failed("yield",GetLastError());
    SwitchToThread();
    if (!wow_user_enter_task(t)) wow_user_native_call_failed("resume",GetLastError());
}
static void WINAPI yield(void) { give(0); }
static BOOL WINAPI handlers(PFNW32ET callback,HANDLE idle) {
    State *state = active();
    DWORD info;
    if (state && callback && GetHandleInformation(idle,&info)) {
        state->idle = idle;
        return TRUE;
    }
    return FALSE;
}
static DWORD WINAPI wait_input(HANDLE h) {
    State *state = active();
    if (!state || h != state->idle) return FALSE;
    wow_user_native_call scope;
    if (!wow_user_native_call_begin(&scope)) return FALSE;
    DWORD result = MsgWaitForMultipleObjectsEx(1,&h,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
    if (!wow_user_native_call_end(&scope)) wow_user_native_call_failed("wait",GetLastError());
    if (result != WAIT_OBJECT_0) return FALSE;
    return (HIWORD(GetQueueStatus(QS_POSTMESSAGE)) & QS_POSTMESSAGE) == 0;
}
static void WINAPI cleanup(HINSTANCE module,DWORD task) { (void)task; wow_user_class_cleanup(module); }
static void WINAPI unload(HANDLE module) { cleanup((HINSTANCE)module,0); }
static int WINAPI menu_index(HMENU parent,HMENU child) {
    int count = GetMenuItemCount(parent);
    for (int i = 0; i < count; ++i)
        if (child == GetSubMenu(parent,i)) return i;
    return -1;
}
static HMENU WINAPI menu(HINSTANCE module,PSTR id,PVOID src,DWORD bytes,BOOL ansi) {
    if (!src) return ansi ? LoadMenuA(module,id) : LoadMenuW(module,(PCWSTR)id);
    return bytes < 4 ? NULL : wow_user_load_menu_indirect(src);
}
static HANDLE WINAPI picture(HINSTANCE instance,PSTR module,DWORD version,PCSTR id,DWORD bytes,PVOID bits,PSTR kind,DWORD flags) {
    (void)module; (void)version; (void)flags;
    UINT options = LR_DEFAULTSIZE | LR_SHARED;
    if (kind == (PSTR)RT_CURSOR) options |= LR_MONOCHROME;
    else if (kind != (PSTR)RT_ICON) return NULL;
    BOOL icon = kind == (PSTR)RT_ICON;
    if (bits) return bytes ? CreateIconFromResourceEx(bits,bytes,icon,0x30000,0,0,options) : NULL;
    return LoadImageW(instance,(PCWSTR)id,icon ? IMAGE_ICON : IMAGE_CURSOR,0,0,options);
}
static HBITMAP WINAPI bitmap(HINSTANCE module,PCSTR name,PVOID src,DWORD bytes) {
    if (!src) return LoadBitmapA(module,name);
    BITMAPCOREHEADER *core = src;
    BITMAPINFOHEADER *info = src;
    if (bytes < sizeof *core) return NULL;
    DWORD header = core->bcSize;
    if (LOWORD(header) == 1 || LOWORD(header) == 3) {
        WORD *words = src;
        DWORD cx = words[3], cy = words[4]*2;
        if (!cx || !cy || 14+2*((cx+15)/16)*cy > bytes) return NULL;
        return CreateBitmap(cx,cy,1,1,(PBYTE)src+14);
    }
    BOOL short_header = header == sizeof *core;
    if (!short_header && (header < sizeof *info || header > bytes)) return NULL;
    LONG width = short_header ? core->bcWidth : info->biWidth;
    LONG height = short_header ? core->bcHeight : info->biHeight;
    WORD bpp = short_header ? core->bcBitCount : info->biBitCount;
    if (!bpp || bpp > 32 || width < 1 || !height || height == LONG_MIN) return NULL;
    DWORD format = short_header ? BI_RGB : info->biCompression;
    DWORD colors = short_header ? 0 : info->biClrUsed;
    if (!colors && bpp <= 8) colors = 1u << bpp;
    if (format == BI_BITFIELDS && header == sizeof *info) {
        if (colors) return NULL;
        colors = 3;
    }
    DWORD step = short_header ? 3 : 4;
    if (colors > (bytes-header)/step) return NULL;
    DWORD offset = header+colors*step;
    ULONGLONG required = format == BI_RGB || format == BI_BITFIELDS ?
        (((ULONGLONG)width*bpp+31)>>5)*4*(height < 0 ? -height : height) : info->biSizeImage;
    if (!required || required > bytes-offset) return NULL;
    BOOL mono = FALSE;
    if (colors == 2) {
        DWORD first = 0, second = 0;
        memcpy(&first,(PBYTE)src+header,3);
        memcpy(&second,(PBYTE)src+header+step,3);
        mono = (first|second) == 0xffffff && !(first && second);
    }
    HDC dc = mono ? CreateCompatibleDC(NULL) : GetDC(NULL);
    if (!dc) return NULL;
    __try { return CreateDIBitmap(dc,info,CBM_INIT,(PBYTE)src+offset,src,DIB_RGB_COLORS); }
    __finally { if (mono) DeleteDC(dc); else ReleaseDC(NULL,dc); }
}
static void WINAPI drop(HANDLE packet,BOOL force,BOOL gdi) {
    DDEDATA *data = GlobalLock(packet);
    if (!data) return;
    SIZE_T n = GlobalSize(packet);
    BOOL dispose = force || (n >= 2 && data->fRelease);
    if (dispose && n >= FIELD_OFFSET(DDEDATA,Value)+sizeof(HANDLE)) {
        HANDLE value;
        memcpy(&value,data->Value,sizeof value);
        if (value) switch (data->cfFormat) {
        case CF_PALETTE: case CF_BITMAP: case CF_DSPBITMAP:
            if (gdi) DeleteObject(value);
            break;
        case CF_ENHMETAFILE: case CF_DSPENHMETAFILE: DeleteEnhMetaFile(value); break;
        case CF_DIB: GlobalFree(value); break;
        case CF_METAFILEPICT: case CF_DSPMETAFILEPICT: {
            METAFILEPICT *picture = GlobalLock(value);
            if (picture) {
                if (GlobalSize(value) >= sizeof *picture) DeleteMetaFile(picture->hMF);
                GlobalUnlock(value);
            }
            GlobalFree(value);
            break;
        }
        }
    }
    GlobalUnlock(packet);
    if (dispose) GlobalFree(packet);
}
static void WINAPI paint(HWND parent,HWND h,HDC dc,HBRUSH fill) {
    RECT area;
    (void)parent;
    if (GetClientRect(h,&area)) FillRect(dc,&area,fill);
}
static UINT WINAPI defaults(PVOID map,UINT size) {
    if (!map || !size) return 0;
    memset(map,0xff,size);
    return size*8-1;
}
static HWND publish(HWND hwnd) {
    if (hwnd) wow_user_window_public_guest_handle(hwnd);
    return hwnd;
}
HWND WINAPI wow_user_find_window(PCSTR name,PCSTR caption) {
    return publish(FindWindowA(name,caption));
}
#include <commctrl.h>
#include <winternl.h>
#include <string.h>
NTSYSAPI VOID NTAPI RtlRunEncodeUnicodeString(PUCHAR,PUNICODE_STRING);
NTSYSAPI VOID NTAPI RtlRunDecodeUnicodeString(UCHAR,PUNICODE_STRING);

enum { edit_extra = 32, edit_scratch = 128 };
typedef struct {
    HANDLE instance, text;
    UINT length, capacity;
    BOOL password;
    BYTE seed;
} wow_edit_storage;
typedef struct {
    HWND window;
    WNDPROC ansi;
    wow_edit_storage store;
    UINT depth, writes;
    DWORD word;
    BOOL multiline, importing, legacy;
} wow_native_edit;
static __declspec(thread) wow_native_edit *current_edit;
static int CALLBACK edit_word(PSTR src,int index,int n,int op) {
    DWORD proc = current_edit ? current_edit->word : 0;
    if (!proc || (UINT)n >= MAXWORD) return 0;
    PSTR terminated = HeapAlloc(GetProcessHeap(),0,n+1);
    if (!terminated) return 0;
    __try {
        memcpy(terminated,src,n);
        terminated[n] = 0;
        return active()->callbacks.pfnWowEditNextWord(terminated,index,n,op,proc);
    } __finally { HeapFree(GetProcessHeap(),0,terminated); }
}
BOOL wow_edit_storage_init(wow_edit_storage *s,HANDLE instance) {
    *s = (wow_edit_storage){.instance=instance,.capacity=edit_extra};
    s->text = active()->callbacks.pfnLocalAlloc(LHND,s->capacity,instance);
    return !!s->text;
}
void wow_edit_storage_free(wow_edit_storage *s) {
    HANDLE old = s->text;
    s->text = NULL;
    if (old) active()->callbacks.pfnLocalFree(old,s->instance);
}
static BOOL grow_block(wow_edit_storage *s,UINT bytes,UINT mode) {
    if (bytes > MAXWORD) return FALSE;
    HANDLE moved = active()->callbacks.pfnLocalReAlloc(s->text,bytes,mode,s->instance,NULL);
    if (!moved) return FALSE;
    s->text = moved;
    s->capacity = active()->callbacks.pfnLocalSize(moved,s->instance);
    return TRUE;
}
BOOL wow_edit_storage_adopt(wow_edit_storage *s,HANDLE block) {
    if (!block) return FALSE;
    UINT size = active()->callbacks.pfnLocalSize(block,s->instance), count = 0;
    if (size) {
        PCSTR p = active()->callbacks.pfnLocalLock(block,s->instance);
        if (!p) return FALSE;
        count = (UINT)strnlen(p,size);
        active()->callbacks.pfnLocalUnlock(block,s->instance);
    }
    s->length = count;
    s->capacity = size;
    s->seed = 0;
    s->text = block;
    grow_block(s,count+edit_extra,0);
    return TRUE;
}
static BOOL wow_edit_storage_read(wow_edit_storage *s,PSTR dst,UINT n,BOOL *equal) {
    if (!s->text || n > s->capacity || n != s->length) return FALSE;
    if (!n) { *dst = 0; return TRUE; }
    PCSTR data = active()->callbacks.pfnLocalLock(s->text,s->instance);
    if (!data) return FALSE;
    if (!s->seed && *equal) *equal = memcmp(data,dst,n) == 0;
    if (!*equal || s->seed) memcpy(dst,data,n);
    active()->callbacks.pfnLocalUnlock(s->text,s->instance);
    dst[n] = 0;
    if (s->seed) {
        UNICODE_STRING text = {(USHORT)n,(USHORT)n,(PWSTR)dst};
        RtlRunDecodeUnicodeString(s->seed,&text);
        if (*equal) *equal = memcmp(dst,dst+n+1,n) == 0;
    }
    return TRUE;
}
BOOL wow_edit_storage_write(wow_edit_storage *s,PCSTR src,UINT n) {
    if (!s->text) return FALSE;
    if (s->capacity <= n && (n > MAXWORD-edit_extra || !grow_block(s,n+edit_extra,LHND) || s->capacity <= n))
        return FALSE;
    PSTR data = active()->callbacks.pfnLocalLock(s->text,s->instance);
    if (!data) return FALSE;
    UINT old = s->length;
    s->length = n;
    if (n) memcpy(data,src,n);
    data[n] = 0;
    if (!n || !s->password) s->seed = 0;
    else {
        UNICODE_STRING text = {(USHORT)n,(USHORT)n,(PWSTR)data};
        RtlRunEncodeUnicodeString(&s->seed,&text);
    }
    active()->callbacks.pfnLocalUnlock(s->text,s->instance);
    if (old > n && s->capacity > old+edit_extra) grow_block(s,old+edit_extra/2,LHND);
    return TRUE;
}

#define edit_call(msg,a,b) CallWindowProcA(proc,w,msg,(WPARAM)(a),(LPARAM)(b))
/* Locate the previous replacement via native undo, keep the deleted span,
   then rebuild the single undo record around the guest's in-place edits. */
static BOOL rebuild(HWND w,WNDPROC proc,PCSTR text,UINT n) {
    if (!edit_call(EM_UNDO,0,0) || !IsWindow(w)) return FALSE;
    UINT cap = (UINT)edit_call(WM_GETTEXTLENGTH,0,0)+1;
    PSTR original = HeapAlloc(GetProcessHeap(),0,(SIZE_T)cap+n+1);
    if (!original) { edit_call(EM_UNDO,0,0); return FALSE; }
    __try {
        DWORD a,b;
        UINT old = (UINT)edit_call(WM_GETTEXT,cap,original);
        edit_call(EM_GETSEL,&a,&b);
        if (a == b) {
            if (!edit_call(EM_UNDO,0,0) || !IsWindow(w)) return FALSE;
            edit_call(EM_GETSEL,&a,&b);
            if (n < old || b-a != n-old) return FALSE;
            b = a;
        }
        if (b > old || a > b || old-b+a > n) {
            if (a != b) edit_call(EM_UNDO,0,0);
            return FALSE;
        }
        UINT suffix = old-b, added = n-suffix-a;
        PSTR delta = original+cap;
        memcpy(delta,text+a,added);
        delta[added] = 0;
        memcpy(original,text,a);
        memcpy(original+b,text+n-suffix,suffix+1);
        if (!edit_call(WM_SETTEXT,0,original) || !IsWindow(w)) return FALSE;
        edit_call(EM_SETSEL,a,b);
        if (!IsWindow(w)) return FALSE;
        edit_call(EM_REPLACESEL,TRUE,delta);
        return IsWindow(w) && edit_call(EM_CANUNDO,0,0);
    } __finally { HeapFree(GetProcessHeap(),0,original); }
}
BOOL WINAPI wow_edit_reconcile(HWND w,WNDPROC proc,PCSTR text,UINT n,BOOL multi) {
    LRESULT dirty = edit_call(EM_GETMODIFY,0,0);
    LRESULT line = multi ? edit_call(EM_GETFIRSTVISIBLELINE,0,0) : 0;
    DWORD a,b;
    edit_call(EM_GETSEL,&a,&b);
    BOOL changed = edit_call(EM_CANUNDO,0,0) ? rebuild(w,proc,text,n) : (BOOL)edit_call(WM_SETTEXT,0,text);
    if (!IsWindow(w)) return FALSE;
    edit_call(EM_SETSEL,a,b);
    edit_call(EM_SETMODIFY,dirty,0);
    if (multi) {
        line -= edit_call(EM_GETFIRSTVISIBLELINE,0,0);
        if (line) edit_call(EM_LINESCROLL,0,line);
    }
    return changed;
}
#undef edit_call

static char *native_bytes(wow_native_edit *e,UINT *count,PSTR scratch,UINT minimum,UINT skip) {
    UINT capacity = count ? 1+(UINT)CallWindowProcA(e->ansi,e->window,WM_GETTEXTLENGTH,0,0) : 0;
    SIZE_T size = max(minimum,(SIZE_T)capacity+skip);
    PSTR p = size > edit_scratch ? HeapAlloc(GetProcessHeap(),0,size) : scratch;
    if (count && p) *count = (UINT)CallWindowProcA(e->ansi,e->window,WM_GETTEXT,capacity,(LPARAM)(p+skip));
    return p;
}
static BOOL pull(wow_native_edit *e,BOOL reset) {
    wow_edit_storage *s = &e->store;
    UINT n = s->length, pad = s->seed ? n+1 : 0, native = 0;
    char local[edit_scratch], *text = NULL;
    BOOL ok = FALSE;
    e->importing = TRUE;
    __try {
        text = native_bytes(e,reset ? NULL : &native,local,n+1,pad);
        BOOL equal = !reset && native == n;
        if (text && !!pad == !!s->seed && wow_edit_storage_read(s,text,n,&equal)) {
            if (reset) ok = (BOOL)CallWindowProcA(e->ansi,e->window,WM_SETTEXT,0,(LPARAM)text);
            else ok = equal || wow_edit_reconcile(e->window,e->ansi,text,n,e->multiline);
        }
    } __finally {
        e->importing = FALSE;
        if (text && text != local) HeapFree(GetProcessHeap(),0,text);
    }
    return ok && s->text;
}
static BOOL push(wow_native_edit *e) {
    UINT n;
    char local[edit_scratch];
    PSTR text = native_bytes(e,&n,local,0,0);
    BOOL ok = text && wow_edit_storage_write(&e->store,text,n);
    if (text && text != local) HeapFree(GetProcessHeap(),0,text);
    ++e->writes;
    if (ok || !e->store.text) return ok;
    pull(e,TRUE);
    if (e->store.text) SendMessageW(GetParent(e->window),WM_COMMAND,
        MAKEWPARAM(GetDlgCtrlID(e->window),EN_ERRSPACE),(LPARAM)e->window);
    return FALSE;
}
BOOL wow_edit_notify(WPARAM wp,LPARAM lp) {
    wow_native_edit *e = current_edit;
    if (!e || !e->store.text || (HWND)lp != e->window) return FALSE;
    UINT code = HIWORD(wp);
    if (code == EN_CHANGE || code == EN_UPDATE) return e->importing || !push(e);
    return (code == EN_HSCROLL || code == EN_VSCROLL) && e->importing;
}
static BOOL needs_text(UINT msg) {
    switch (msg) {
    case WM_GETFONT: case WM_TIMER: case WM_DESTROY: case WM_SETTEXT:
    case WM_GETTEXTLENGTH: case WM_GETDLGCODE: case WM_NCHITTEST: case WM_SETCURSOR:
    case EM_GETMODIFY: case EM_GETPASSWORDCHAR: case EM_CANUNDO: return FALSE;
    default: return TRUE;
    }
}
static LRESULT CALLBACK edit_dispatch(HWND w,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR ref) {
    DWORD saved = GetLastError();
    wow_user_runtime_thread *t = wow_user_runtime_current();
    BOOL enter = t && !t->exclusive_held;
    if (!t || !t->thread || (msg != WM_NCDESTROY && t->terminal_exit) || (enter && !wow_user_enter_task(t))) {
        SetLastError(ERROR_INVALID_STATE);
        return 0;
    }
    wow_native_edit *e = (void *)ref, *outer = current_edit;
    current_edit = e;
    ++e->depth;
    SetLastError(saved);
    __try {
        switch (msg) {
        case WM_NCDESTROY: {
            RemoveWindowSubclass(w,edit_dispatch,id);
            LRESULT final = DefSubclassProc(w,msg,wp,lp);
            wow_edit_storage_free(&e->store);
            return final;
        }
        case EM_GETHANDLE: {
            wow_edit_storage *s = &e->store;
            if (!e->multiline) return 0;
            /* USER16 terminates the borrowed block at the committed length. */
            if (s->length < s->capacity) {
                PSTR data = active()->callbacks.pfnLocalLock(s->text,s->instance);
                if (!data) return 0;
                data[s->length] = 0;
                active()->callbacks.pfnLocalUnlock(s->text,s->instance);
            }
            return (LRESULT)s->text;
        }
        case EM_SETHANDLE:
            if (e->multiline && wow_edit_storage_adopt(&e->store,(HANDLE)wp)) pull(e,TRUE);
            return 0;
        case EM_GETWORDBREAKPROC: if (e->word) return e->word; break;
        case EM_SETWORDBREAKPROC:
            e->word = IsWOWProc(lp) ? lp : 0;
            if (e->word) lp = (LPARAM)edit_word;
            break;
        case EM_REPLACESEL: if (e->legacy) wp = FALSE; break;
        case WM_KEYDOWN:
            if (!e->multiline && (GetWindowLongW(w,GWL_STYLE) & 0x0200) &&
                (wp == VK_UP || wp == VK_DOWN || wp == VK_F4 || wp == VK_PRIOR || wp == VK_NEXT)) {
                HWND list = GetDlgItem(GetParent(w),1000);
                if (list) { SendMessageW(list,msg,wp,0); return 0; }
            }
            break;
        }
        if (e->depth == 1 && e->store.length && needs_text(msg) && !pull(e,FALSE)) return 0;
        UINT prior = e->writes;
        LRESULT value = DefSubclassProc(w,msg,wp,lp);
        /* A parent can replace multiline text during EN_CHANGE without a new notification. */
        if ((e->depth == 1 || msg == WM_SETTEXT) && prior == e->writes && !e->importing && e->store.text) {
            if (msg == EM_SETPASSWORDCHAR) e->store.password = wp != 0;
            switch (msg) {
            case EM_SETPASSWORDCHAR: case EM_REPLACESEL: case EM_FMTLINES: case EM_UNDO:
            case WM_SETTEXT: case WM_CHAR: case WM_KEYDOWN: case WM_CLEAR: case WM_CUT:
            case WM_PASTE: case WM_UNDO: case WM_IME_COMPOSITION: push(e); break;
            }
        }
        return value;
    } __finally {
        saved = GetLastError();
        current_edit = outer;
        if (enter && !wow_user_runtime_leave(t)) wow_user_native_call_failed("edit return",GetLastError());
        SetLastError(saved);
        if (!--e->depth && !e->store.text) free(e);
    }
}
BOOL WINAPI wow_bind_edit(HWND w,HINSTANCE module) {
    WNDCLASSA cls;
    if (!GetClassInfoA(NULL,"Edit",&cls)) return FALSE;
    wow_native_edit *e = calloc(1,sizeof *e);
    if (!e) return FALSE;
    e->ansi = cls.lpfnWndProc;
    e->window = w;
    e->legacy = active()->callbacks.pfnGetExpWinVer(module ? module : GetModuleHandleW(NULL)) < 0x400;
    LONG style = GetWindowLongW(w,GWL_STYLE);
    e->multiline = !!(style & ES_MULTILINE);
    if (wow_edit_storage_init(&e->store,(HANDLE)GetWindowLongW(w,GWL_HINSTANCE))) {
        e->store.password = !!(style & ES_PASSWORD);
        if (push(e) && SetWindowSubclass(w,edit_dispatch,1,(DWORD_PTR)e)) return TRUE;
        wow_edit_storage_free(&e->store);
    }
    free(e);
    return FALSE;
}
static HWND WINAPI create(DWORD ex,PCSTR cls,PCSTR caption,DWORD style,int x,int y,int w,int h,
    HWND parent,HMENU id,HINSTANCE module,PVOID data,DWORD flags) {
    BOOL edit = IS_INTRESOURCE(cls) ? LOWORD(cls) == 0x81 : !lstrcmpiA(cls,"Edit");
    HINSTANCE host = edit ? GetModuleHandleW(NULL) : module;
    HWND result = CreateWindowExA(ex,cls,caption,style,x,y,w,h,parent,id,host,data);
    if (!result) return NULL;
    SetLastError(0);
    BOOL ok = !edit || SetWindowLongW(result,GWL_HINSTANCE,(LONG)module) || !GetLastError();
    if (!ok || (wow_is_edit(result) && !wow_bind_edit(result,module))) {
        DWORD error = GetLastError();
        DestroyWindow(result);
        SetLastError(error);
        return NULL;
    }
    return publish(result);
}
static HWND WINAPI full(WORD index) {
    return (HWND)mvdm_softpc_wow_page_domain_window_handle(index);
}
ULONG_PTR WINAPI UserRegisterWowHandlers(APFNWOWHANDLERSIN in,APFNWOWHANDLERSOUT out) {
    static const wow_user_runtime_lifecycle_ops operations = {leave,dispose};
    static const PFNWOWHANDLERSOUT table = {
        wow_user_class_words, give, yield, init, cleanup, handlers, wait_input, menu_index,
        wow_user_register_class, picture, wow_user_create_dialog, drop, menu, paint, bitmap, unload,
        wow_user_find_window, defaults, create, full, 0x05010000,
        {WOWCLASS_SCROLLBAR,WOWCLASS_ICONTITLE,WOWCLASS_MENU,WOWCLASS_DESKTOP,
         WOWCLASS_WIN16,WOWCLASS_WIN16,WOWCLASS_SWITCHWND,WOWCLASS_BUTTON,
         WOWCLASS_COMBOBOX,WOWCLASS_COMBOLBOX,WOWCLASS_DIALOG,WOWCLASS_EDIT,
         WOWCLASS_LISTBOX,WOWCLASS_MDICLIENT,WOWCLASS_STATIC}};
    wow_user_runtime_thread *t=wow_user_runtime_current();
    if (!in || !out || !t) wow_user_native_call_failed("registration",ERROR_INVALID_STATE);
    wow_user_runtime *runtime = t->runtime;
    if (!runtime->lifecycle) {
        runtime->lifecycle = LocalAlloc(LPTR,sizeof(State));
        if (!runtime->lifecycle) wow_user_native_call_failed("registration",ERROR_NOT_ENOUGH_MEMORY);
        runtime->lifecycle_ops = &operations;
    }
    runtime->lifecycle->callbacks = *in;
    *out=table;
    return 0;
}
HMENU WINAPI wow_class_menu(HINSTANCE module,PCSTR name) {
    State *s = active();
    if (!s) return NULL;
    PFNWOWHANDLERSIN *api = &s->callbacks;
    HANDLE resource = api->pfnFindResourceEx(module,RT_MENU,name,0);
    HANDLE loaded = resource ? api->pfnLoadResource(module,resource) : NULL;
    if (!loaded) return NULL;
    PVOID data = api->pfnLockResource(loaded,module);
    HMENU result = NULL;
    if (data) {
        result = wow_user_load_menu_indirect(data);
        api->pfnUnlockResource(loaded,module);
    }
    api->pfnFreeResource(loaded,module);
    return result;
}
