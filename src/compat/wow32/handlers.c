#include <windows.h>
#include "wowuserp.h"
#include "wow_page_domain.h"
#include "wow_user_object_bindings.h"
#include "wow_task_entry.h"
#include "wow_menu_parser_bindings.h"
#include "task_input.h"
struct wow_user_task_lifecycle {
    PFNWOWHANDLERSIN callbacks;
    Task *head;
    HANDLE idle;
};
typedef struct wow_user_task_lifecycle State;
static __declspec(thread) Task self;
BOOL WINAPI restore_task_version(void)
{return !self.task||mvdm_softpc_wow_page_domain_set_expected_windows_version(self.version);}
static State *active(void)
{
    wow_user_runtime_thread *t=wow_user_runtime_current();
    return t?t->runtime->lifecycle:NULL;
}
static BOOL WINAPI unlink_task(wow_user_runtime_thread *t)
{
    if(!t->exclusive_held&&!wow_user_runtime_enter(t))return FALSE;
    if(!leave_input(&t->runtime->lifecycle->head,t->thread)){
        wow_user_runtime_leave(t);return FALSE;
    }
    return wow_user_runtime_leave(t)&&wow_user_runtime_unbind(t);
}
void WINAPI wow_user_retirement_trace(const char *,DWORD,DWORD);
static BOOL WINAPI leave(wow_user_runtime_thread *t)
{
    DWORD task=t->thread->task;
    wow_user_retirement_trace("enter",task,0);
    BOOL ok=unlink_task(t);
    wow_user_retirement_trace(ok?"complete":"failed",task,ok?0:GetLastError());
    return ok;
}
static BOOL WINAPI dispose(State *s)
{
    if(s->head){SetLastError(ERROR_BUSY);return FALSE;}
    return LocalFree(s)==NULL;
}
#include "wow_startup_report.h"
BOOL WINAPI wow_original_separate_launch(void);
static __declspec(thread) DWORD retry_request;

static BOOL WINAPI init(DWORD ver,DWORD compat,DWORD flags,PCSTR mod,PCSTR path,DWORD handle,DWORD hot,
    DWORD taskid,DWORD x,DWORD y,DWORD width,DWORD height)
{
    wow_user_runtime_thread *t=wow_user_runtime_current();
    State *s=active();
    if(!s || (t->thread && (t->thread!=&self || self.task!=LOWORD(handle) ||
        taskid==MAXDWORD || retry_request!=taskid+1))){
        SetLastError(ERROR_INVALID_STATE);return FALSE;
    }
    if(!t->thread){
        if(!IsGUIThread(TRUE)||!wow_user_runtime_enter(t))return FALSE;
        if(!mvdm_softpc_wow_page_domain_client_desktop_ready()||
            !mvdm_softpc_wow_page_domain_set_expected_windows_version(ver)||
            !wow_user_runtime_set_context(t,&self,NULL)){
            wow_user_runtime_leave(t);return FALSE;
        }
        self=(Task){GetCurrentThreadId(),LOWORD(handle),ver,NULL};
        if(!join_input(&s->head,&self)){
            DWORD error=GetLastError();
            wow_user_runtime_set_context(t,NULL,NULL);
            self=(Task){0};
            wow_user_runtime_leave(t);
            SetLastError(error);return FALSE;
        }
        if(!wow_user_runtime_leave(t))return FALSE;
        retry_request=0;
        if(taskid==MAXDWORD || (!taskid && !wow_original_separate_launch()))return wow_user_enter_task(t);
    }
    /* W32Thread retries notification only. Zero denotes no retry, including re-entry. */
    retry_request=0;
    DWORD error=ERROR_OPERATION_ABORTED;
    __try {
        error=NtvdmReportWowStartup(taskid,0,FALSE);
        if(t!=wow_user_runtime_current() || t->thread!=&self)error=ERROR_OPERATION_ABORTED;
        if(!error && taskid)(void)NtvdmReportWowStartup(taskid,LOWORD(handle),TRUE);
    } __finally {
        if(error)retry_request=taskid+1;
    }
    if(error)SetLastError(error);
    return !error && wow_user_enter_task(t);
}
static void WINAPI give(DWORD id)
{
    State *s=active();
    if(!s)return;
    wow_user_runtime_thread *t=wow_user_runtime_current();
    if(!t->exclusive_held)return;
    if(id && id!=MAXDWORD) /* Yield and DY_OLDYIELD have no target. */
        for(Task *p=s->head;p;p=p->next)if(p->id==id&&p!=&self){PostThreadMessageW(id,WM_NULL,0,0);break;}
    if(!wow_user_runtime_leave(t))wow_user_native_call_failed("yield",GetLastError());
    SwitchToThread();
    if(!wow_user_enter_task(t))wow_user_native_call_failed("resume",GetLastError());
}
static void WINAPI yield(void){give(0);}
static BOOL WINAPI handlers(PFNW32ET cb,HANDLE event)
{
    State *s=active();
    DWORD flags;
    if(!s||!cb||!GetHandleInformation(event,&flags))return FALSE;
    s->idle=event;
    return TRUE;
}
static DWORD WINAPI wait_input(HANDLE event)
{
    State *s=active();
    wow_user_native_call call;
    if(!s||event!=s->idle||!wow_user_native_call_begin(&call))return FALSE;
    DWORD v=MsgWaitForMultipleObjectsEx(1,&event,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
    if(!wow_user_native_call_end(&call))wow_user_native_call_failed("wait",GetLastError());
    /* WOWEXEC skips PeekMessage on an IRQ-only wake. Never starve a posted command. */
    return v==WAIT_OBJECT_0 && !(HIWORD(GetQueueStatus(QS_POSTMESSAGE))&QS_POSTMESSAGE);
}
static void WINAPI cleanup(HINSTANCE h,DWORD task){wow_user_class_cleanup(h);}
static void WINAPI unload(HANDLE h){wow_user_class_cleanup((HINSTANCE)h);}
static int WINAPI menu_index(HMENU menu,HMENU sub)
{
    int n=GetMenuItemCount(menu);
    for(int i=0;i<n;i++)if(GetSubMenu(menu,i)==sub)return i;
    return -1;
}
static HMENU WINAPI menu(HINSTANCE h,LPSTR name,PVOID bytes,DWORD size,BOOL ansi)
{
    if(bytes)return size>=4?wow_user_load_menu_indirect(bytes):NULL;
    return ansi?LoadMenuA(h,name):LoadMenuW(h,(PCWSTR)name);
}
static HANDLE WINAPI picture(HINSTANCE h,LPSTR module,DWORD ver,PCSTR name,DWORD size,PVOID data,LPSTR kind,DWORD flags)
{
    (void)module;(void)ver;(void)flags;
    BOOL icon=kind==(LPSTR)RT_ICON;
    if(!icon&&kind!=(LPSTR)RT_CURSOR)return NULL;
    UINT mode=LR_SHARED|LR_DEFAULTSIZE|(icon?0:LR_MONOCHROME);
    if(!data)return LoadImageW(h,(PCWSTR)name,icon?IMAGE_ICON:IMAGE_CURSOR,0,0,mode);
    /* ver describes the application. WU32 passes Windows 3.x resources. */
    return size?CreateIconFromResourceEx(data,size,icon,0x30000,0,0,mode):NULL;
}
static HBITMAP WINAPI bitmap(HINSTANCE h,PCSTR name,PVOID data,DWORD size)
{
    if(!data)return LoadBitmapA(h,name);
    if(size<sizeof(BITMAPCOREHEADER))return NULL;
    BITMAPINFOHEADER *hdr=data;
    DWORD header=hdr->biSize;
    /* OS/2-era OLDICON/OLDCURSOR contain two word-aligned monochrome planes. */
    if((header&0xffff)==1||(header&0xffff)==3){
        WORD *old=data;
        DWORD width=old[3],height=old[4]*2;
        if(!width||!height||size<14+((width+15)/16)*2*height)return NULL;
        return CreateBitmap(width,height,1,1,(BYTE*)data+14);
    }
    BOOL core=header==sizeof(BITMAPCOREHEADER);
    if(!core&&(header<sizeof(*hdr)||header>size))return NULL;
    WORD depth=core?((BITMAPCOREHEADER*)data)->bcBitCount:hdr->biBitCount;
    DWORD palette=core?0:hdr->biClrUsed;
    if(!palette&&depth<=8)palette=1u<<depth;
    if(!core&&header==sizeof(*hdr)&&hdr->biCompression==BI_BITFIELDS){
        if(palette)return NULL;
        palette=3;
    }
    SIZE_T entry=core?3:4;
    if(palette>(size-header)/entry)return NULL;
    DWORD offset=header+palette*entry;
    LONG x=core?((BITMAPCOREHEADER*)data)->bcWidth:hdr->biWidth;
    LONG y=core?((BITMAPCOREHEADER*)data)->bcHeight:hdr->biHeight;
    if(offset>=size||x<=0||!y||y==LONG_MIN||!depth||depth>32)return NULL;
    DWORD available=size-offset;
    if(core||hdr->biCompression==BI_RGB||hdr->biCompression==BI_BITFIELDS){
        ULONGLONG stride=(((ULONGLONG)x*depth+31)/32)*4;
        if(stride*(y<0?-y:y)>available)return NULL;
    }else if(!hdr->biSizeImage||hdr->biSizeImage>available)return NULL;
    BOOL mono=FALSE;
    if(palette==2){
        BYTE *colors=(BYTE*)data+header;
        DWORD a=0,b=0;
        CopyMemory(&a,colors,3);
        CopyMemory(&b,colors+entry,3);
        mono=(a==0&&b==0xffffff)||(b==0&&a==0xffffff);
    }
    HDC dc=mono?CreateCompatibleDC(NULL):GetDC(NULL);
    if(!dc)return NULL;
    HBITMAP image;
    __try {image=CreateDIBitmap(dc,hdr,CBM_INIT,(BYTE*)data+offset,data,DIB_RGB_COLORS);}
    __finally {if(mono)DeleteDC(dc);else ReleaseDC(NULL,dc);}
    return image;
}
static void WINAPI drop(HANDLE block,BOOL force,BOOL object)
{
    DDEDATA *d=GlobalLock(block);
    if(!d)return;
    SIZE_T bytes=GlobalSize(block);
    BOOL release=force||(bytes>=sizeof(WORD)&&d->fRelease);
    if(release&&bytes>=FIELD_OFFSET(DDEDATA,Value)+sizeof(HANDLE)){
        HANDLE h;CopyMemory(&h,d->Value,sizeof(h));
        if(h)switch(d->cfFormat){
        case CF_BITMAP:case CF_DSPBITMAP:case CF_PALETTE:if(object)DeleteObject(h);break;
        case CF_DIB:GlobalFree(h);break;
        case CF_ENHMETAFILE:case CF_DSPENHMETAFILE:DeleteEnhMetaFile(h);break;
        case CF_METAFILEPICT:case CF_DSPMETAFILEPICT:{
            METAFILEPICT *p=GlobalLock(h);
            if(p){if(GlobalSize(h)>=sizeof(*p))DeleteMetaFile(p->hMF);GlobalUnlock(h);}
            GlobalFree(h);break;
        }}
    }
    GlobalUnlock(block);
    if(release)GlobalFree(block);
}
static void WINAPI paint(HWND parent,HWND w,HDC dc,HBRUSH brush)
{
    RECT r;
    if(GetClientRect(w,&r))FillRect(dc,&r,brush);
}
static UINT WINAPI defaults(PVOID bits,UINT n)
{
    if(!n||!bits)return 0;
    /* Forward every covered message to the native default procedure. */
    FillMemory(bits,n,0xff);
    return 8*n-1;
}
static HWND publish(HWND w)
{
    if(w)wow_user_window_public_guest_handle(w);
    return w;
}
HWND WINAPI wow_user_find_window(LPCSTR cls,LPCSTR title)
{
    return publish(FindWindowA(cls,title));
}
#include <commctrl.h>
#include <winternl.h>
typedef struct {
    HANDLE instance,text;
    UINT capacity,length;
    BYTE seed;
    BOOL password;
} wow_edit_storage;
typedef struct wow_native_edit {
    HWND window;
    WNDPROC ansi;
    wow_edit_storage store;
    DWORD word;
    BOOL multiline,importing,legacy;
    UINT depth,published;
} wow_native_edit;
static __declspec(thread) wow_native_edit *current_edit;
/* Nested word breaks follow the innermost EDIT dispatch. */
static int CALLBACK edit_word(LPSTR text,int start,int count,int action)
{
    if(!current_edit||!current_edit->word||count<0||count>=MAXWORD)return 0;
    /* W32EditNextWord takes a terminated string, not a counted span. */
    LPSTR copy=HeapAlloc(GetProcessHeap(),0,count+1);
    if(!copy)return 0;
    int result;
    __try{
        memcpy(copy,text,count);
        copy[count]=0;
        result=active()->callbacks.pfnWowEditNextWord(copy,start,count,action,current_edit->word);
    }__finally{
        HeapFree(GetProcessHeap(),0,copy);
    }
    return result;
}
NTSYSAPI VOID NTAPI RtlRunEncodeUnicodeString(PUCHAR, PUNICODE_STRING);
NTSYSAPI VOID NTAPI RtlRunDecodeUnicodeString(UCHAR, PUNICODE_STRING);

enum { edit_scratch = 128, edit_extra = 32 }; /* XP CCHALLOCEXTRA for ANSI edits */

BOOL wow_edit_storage_init(wow_edit_storage *store, HANDLE instance)
{
    ZeroMemory(store, sizeof(*store));
    store->instance = instance;
    store->capacity = edit_extra;
    store->text = active()->callbacks.pfnLocalAlloc(LHND, edit_extra, instance);
    return store->text != NULL;
}

void wow_edit_storage_free(wow_edit_storage *store)
{
    HLOCAL text = store->text;
    store->text = NULL;
    if (text)
        active()->callbacks.pfnLocalFree(text, store->instance);
}

static BOOL resize_text(wow_edit_storage *store, UINT bytes, UINT flags)
{
    HLOCAL text = active()->callbacks.pfnLocalReAlloc(store->text, bytes, flags, store->instance, NULL);
    if (!text)
        return FALSE;
    store->text = text;
    store->capacity = active()->callbacks.pfnLocalSize(text, store->instance);
    return TRUE;
}

BOOL wow_edit_storage_adopt(wow_edit_storage *store, HANDLE text)
{
    UINT capacity, length = 0;
    if (!text)
        return FALSE;
    capacity = active()->callbacks.pfnLocalSize(text, store->instance);
    if (capacity) {
        const char *bytes = active()->callbacks.pfnLocalLock(text, store->instance);
        if (!bytes)
            return FALSE;
        length = (UINT)strnlen(bytes, capacity);
        active()->callbacks.pfnLocalUnlock(text, store->instance);
    }
    /* MLSetHandle hands the old block back to the application. A discarded
     * block is a legal empty edit. Extending the new block is optional. */
    store->text = text;
    store->capacity = capacity;
    store->length = length;
    store->seed = 0;
    if (length <= MAXWORD - edit_extra)
        resize_text(store, length + edit_extra, 0);
    return TRUE;
}

/* With matching byte counts, compare the native snapshot in place.
 * Only encrypted text needs a separate decoded span. */
static BOOL wow_edit_storage_read(wow_edit_storage *store, char *copy, UINT length, BOOL *same)
{
    if (!store->text || length != store->length || length > store->capacity)
        return FALSE;
    if (length) {
        const char *bytes = active()->callbacks.pfnLocalLock(store->text, store->instance);
        if (!bytes)
            return FALSE;
        if (!store->seed)
            *same = *same && !memcmp(copy, bytes, length);
        if (store->seed || !*same) memcpy(copy, bytes, length);
        active()->callbacks.pfnLocalUnlock(store->text, store->instance);
        if (store->seed) {
            UNICODE_STRING span = { (USHORT)length, (USHORT)length, (PWSTR)copy };
            RtlRunDecodeUnicodeString(store->seed, &span);
            *same = *same && !memcmp(copy + length + 1, copy, length);
        }
    }
    copy[length] = 0;
    return TRUE;
}

BOOL wow_edit_storage_write(wow_edit_storage *store, const char *bytes, UINT length)
{
    char *dest;
    UINT previous = store->length;
    if (!store->text) return FALSE;
    /* LocalReAlloc16 takes a WORD. Leave room for the terminating NUL. */
    if (length >= store->capacity && (length > MAXWORD - edit_extra ||
        !resize_text(store, length + edit_extra, LHND) || length >= store->capacity))
        return FALSE;
    dest = active()->callbacks.pfnLocalLock(store->text, store->instance);
    if (!dest)
        return FALSE;
    if (length)
        memcpy(dest, bytes, length);
    dest[length] = 0;
    store->length = length;
    /* XP encodes the ANSI byte count, including odd lengths. Only the
     * temporary host copy needs decoding when USER32 reads the text. */
    if (store->password && length) {
        UNICODE_STRING span = { (USHORT)length, (USHORT)length, (PWSTR)dest };
        RtlRunEncodeUnicodeString(&store->seed, &span);
    } else {
        store->seed = 0;
    }
    active()->callbacks.pfnLocalUnlock(store->text, store->instance);
    if (length < previous && store->capacity - previous > edit_extra)
        resize_text(store, previous + edit_extra / 2, LHND);
    return TRUE;
}
#include <string.h>

/* Call the original ANSI class directly, bypassing the guest subclass. */
#define edit(msg, w, l) CallWindowProcA(native_a, window, msg, (WPARAM)(w), (LPARAM)(l))

/* WM_SETTEXT clears USER's single undo record. Recover its deleted span,
 * overlay the guest's unchanged-length write outside that span, then replay
 * just the insertion. USER retains ownership of subsequent undo and redo. */
static BOOL replay(HWND window, WNDPROC native_a, LPCSTR guest, UINT bytes)
{
    DWORD start, end;
    UINT capacity, previous, inserted;
    char *base, *replacement;
    BOOL ok = FALSE;

    if (!edit(EM_UNDO, 0, 0) || !IsWindow(window)) return FALSE;
    capacity = (UINT)edit(WM_GETTEXTLENGTH, 0, 0) + 1;
    base = HeapAlloc(GetProcessHeap(), 0, (SIZE_T)capacity + bytes + 1);
    if (!base) {
        edit(EM_UNDO, 0, 0);
        return FALSE;
    }
    previous = (UINT)edit(WM_GETTEXT, capacity, base);
    edit(EM_GETSEL, &start, &end);
    /* Single-line EDIT can leave 0..0 after undoing a pure insertion.
     * Redo selects the inserted range and identifies its actual offset. */
    if (start == end) {
        if (!edit(EM_UNDO, 0, 0) || !IsWindow(window)) goto done;
        edit(EM_GETSEL, &start, &end);
        if (previous > bytes || end - start != bytes - previous) goto done;
        end = start;
    }
    if (start > end || end > previous || previous - (end - start) > bytes) {
        if (start != end) edit(EM_UNDO, 0, 0);
        goto done;
    }
    inserted = bytes - (previous - (end - start));
    memcpy(base, guest, start);
    memcpy(base + end, guest + start + inserted, previous - end + 1);
    replacement = base + capacity;
    memcpy(replacement, guest + start, inserted);
    replacement[inserted] = 0;
    if (!edit(WM_SETTEXT, 0, base) || !IsWindow(window)) goto done;
    edit(EM_SETSEL, start, end);
    if (!IsWindow(window)) goto done;
    edit(EM_REPLACESEL, TRUE, replacement);
    ok = IsWindow(window) && edit(EM_CANUNDO, 0, 0);
done:
    HeapFree(GetProcessHeap(), 0, base);
    return ok;
}

BOOL WINAPI wow_edit_reconcile(HWND window, WNDPROC native_a, LPCSTR guest,
                                UINT bytes, BOOL multiline)
{
    DWORD start, end;
    LRESULT modified = edit(EM_GETMODIFY, 0, 0);
    LRESULT first = multiline ? edit(EM_GETFIRSTVISIBLELINE, 0, 0) : 0;
    BOOL ok;

    edit(EM_GETSEL, &start, &end);
    ok = edit(EM_CANUNDO, 0, 0) ? replay(window, native_a, guest, bytes)
                               : (BOOL)edit(WM_SETTEXT, 0, guest);
    if (!IsWindow(window)) return FALSE;
    edit(EM_SETSEL, start, end);
    edit(EM_SETMODIFY, modified, 0);
    if (multiline) {
        LRESULT delta = first - edit(EM_GETFIRSTVISIBLELINE, 0, 0);
        if (delta) edit(EM_LINESCROLL, 0, delta);
    }
    return ok;
}

#undef edit
static char *native_bytes(wow_native_edit *edit, UINT *length, char *scratch, UINT minimum, UINT extra)
{
    UINT size = length ? (UINT)CallWindowProcA(edit->ansi, edit->window, WM_GETTEXTLENGTH, 0, 0) + 1 : 0;
    SIZE_T required = (SIZE_T)size + extra;
    if (required < minimum) required = minimum;
    char *text = required <= edit_scratch ? scratch : HeapAlloc(GetProcessHeap(), 0, required);
    if (text && length) *length = (UINT)CallWindowProcA(edit->ansi, edit->window, WM_GETTEXT, size, (LPARAM)(text + extra));
    return text;
}

static BOOL import_text(wow_native_edit *, BOOL);

static BOOL publish_edit(wow_native_edit *edit)
{
    UINT length;
    char scratch[edit_scratch];
    char *bytes = native_bytes(edit, &length, scratch, 0, 0);
    BOOL ok = bytes && wow_edit_storage_write(&edit->store, bytes, length);
    if (bytes && bytes != scratch) HeapFree(GetProcessHeap(), 0, bytes);
    ++edit->published;
    if (!ok && edit->store.text) {
        /* A native allocation may succeed after the Win16 heap is full.
         * Restore the last committed block before invoking the parent. */
        import_text(edit, TRUE);
        if (edit->store.text)
            SendMessageW(GetParent(edit->window), WM_COMMAND,
                MAKEWPARAM(GetDlgCtrlID(edit->window), EN_ERRSPACE), (LPARAM)edit->window);
    }
    return ok;
}

/* A parent reading the movable block in EN_UPDATE must see the new
 * characters. Internal undo reconstruction is invisible to that parent. */
BOOL wow_edit_notify(WPARAM wp, LPARAM lp)
{
    wow_native_edit *edit = current_edit;
    if (!edit || edit->window != (HWND)lp || !edit->store.text) return FALSE;
    switch (HIWORD(wp)) {
    case EN_CHANGE: case EN_UPDATE:
        return edit->importing || !publish_edit(edit);
    case EN_HSCROLL: case EN_VSCROLL:
        return edit->importing;
    }
    return FALSE;
}

static BOOL import_text(wow_native_edit *edit, BOOL adopted)
{
    UINT bytes = edit->store.length, length = 0;
    BOOL ok = FALSE;
    edit->importing = TRUE;
    char scratch[edit_scratch], *guest = NULL;
    UINT extra = edit->store.seed ? bytes + 1 : 0;
    __try {
        /* Never lock Local16 across USER calls. Recheck the snapshot layout on return. */
        guest = native_bytes(edit, adopted ? NULL : &length, scratch, bytes + 1, extra);
        BOOL same = !adopted && length == bytes;
        if (!guest || !!extra != !!edit->store.seed ||
            !wow_edit_storage_read(&edit->store, guest, bytes, &same)) __leave;
        if (adopted)
            ok = (BOOL)CallWindowProcA(edit->ansi, edit->window, WM_SETTEXT, 0, (LPARAM)guest);
        else
            ok = same ||
                 wow_edit_reconcile(edit->window, edit->ansi, guest, bytes, edit->multiline);
    } __finally {
        edit->importing = FALSE;
        if (guest && guest != scratch) HeapFree(GetProcessHeap(), 0, guest);
    }
    return ok && edit->store.text;
}

static LRESULT CALLBACK edit_dispatch(HWND w,UINT m,WPARAM p,LPARAM l,UINT_PTR id,DWORD_PTR data)
{
    wow_native_edit *e=(void *)data,*prior=current_edit;
    DWORD error=GetLastError();
    wow_user_runtime_thread *t=wow_user_runtime_current();
    BOOL entered=t&&!t->exclusive_held;
    if(!t||!t->thread||(t->terminal_exit&&m!=WM_NCDESTROY)||(entered&&!wow_user_enter_task(t))){
        SetLastError(ERROR_INVALID_STATE);
        return 0;
    }
    SetLastError(error);
    LRESULT result=0;
    current_edit=e;
    ++e->depth;
    __try{
        if(m==WM_NCDESTROY){
            RemoveWindowSubclass(w,edit_dispatch,id);
            result=DefSubclassProc(w,m,p,l);
            wow_edit_storage_free(&e->store);
            __leave;
        }
        if(m==EM_GETWORDBREAKPROC&&e->word){result=e->word;__leave;}
        if(m==EM_SETWORDBREAKPROC){
            e->word=IsWOWProc(l)?l:0;
            if(e->word)l=(LPARAM)edit_word;
        }
        if(m==EM_SETHANDLE){
            if(e->multiline&&wow_edit_storage_adopt(&e->store,(HANDLE)p))import_text(e,TRUE);
            __leave;
        }
        if(m==EM_GETHANDLE){
            if(e->multiline)result=(LRESULT)e->store.text;
            __leave;
        }
        if(m==WM_KEYDOWN&&!e->multiline&&(GetWindowLongW(w,GWL_STYLE)&0x0200)&&
           (p==VK_UP||p==VK_DOWN||p==VK_F4||p==VK_PRIOR||p==VK_NEXT)){
            HWND list=GetDlgItem(GetParent(w),1000);
            if(list){SendMessageW(list,WM_KEYDOWN,p,0);__leave;}
        }
        if(m==EM_REPLACESEL&&e->legacy)p=FALSE;
        if(e->depth==1&&e->store.length){
            switch(m){
            case WM_DESTROY:case WM_SETTEXT:case WM_GETTEXTLENGTH:case WM_GETDLGCODE:
            case WM_NCHITTEST:case WM_SETCURSOR:case WM_GETFONT:case WM_TIMER:
            case EM_GETMODIFY:case EM_GETPASSWORDCHAR:case EM_CANUNDO:break;
            default:if(!import_text(e,FALSE))__leave;
            }
        }
        UINT published=e->published;
        result=DefSubclassProc(w,m,p,l);
        if(e->store.text&&!e->importing&&e->depth==1&&published==e->published){
            switch(m){
            case EM_SETPASSWORDCHAR:e->store.password=p!=0;
            case WM_SETTEXT:case WM_CHAR:case WM_KEYDOWN:case EM_REPLACESEL:case WM_CLEAR:
            case WM_CUT:case WM_PASTE:case EM_UNDO:case WM_UNDO:case WM_IME_COMPOSITION:case EM_FMTLINES:
                publish_edit(e);break;
            }
        }
    }__finally{
        error=GetLastError();
        current_edit=prior;
        if(entered&&!wow_user_runtime_leave(t))wow_user_native_call_failed("edit return",GetLastError());
        SetLastError(error);
        if(!--e->depth&&!e->store.text)free(e);
    }
    return result;
}
BOOL WINAPI wow_bind_edit(HWND w,HINSTANCE module)
{
    WNDCLASSA wc;
    if(!GetClassInfoA(NULL,"Edit",&wc))return FALSE;
    wow_native_edit *e=calloc(1,sizeof(*e));
    if(!e)return FALSE;
    e->window=w;e->ansi=wc.lpfnWndProc;
    e->legacy=active()->callbacks.pfnGetExpWinVer(module?module:GetModuleHandleW(NULL))<0x0400;
    LONG style=GetWindowLongW(w,GWL_STYLE);
    e->multiline=(style&ES_MULTILINE)!=0;
    if(!wow_edit_storage_init(&e->store,(HANDLE)GetWindowLongW(w,GWL_HINSTANCE)))goto failed;
    e->store.password=(style&ES_PASSWORD)!=0;
    if(!publish_edit(e)||!SetWindowSubclass(w,edit_dispatch,1,(DWORD_PTR)e))goto failed;
    return TRUE;
failed:
    wow_edit_storage_free(&e->store);free(e);return FALSE;
}

static HWND WINAPI create(DWORD ex,PCSTR cls,PCSTR title,DWORD style,int x,int y,int w,int h,
    HWND owner,HMENU menu,HINSTANCE module,PVOID data,DWORD flags)
{
    /* USER picks EDIT undo semantics from the creating module. A packed
     * Local16 instance is valid only for the guest and the WOW binding. */
    BOOL edit=IS_INTRESOURCE(cls)?(ULONG_PTR)cls==0x81:!lstrcmpiA(cls,"Edit");
    HWND result=CreateWindowExA(ex,cls,title,style,x,y,w,h,owner,menu,edit?GetModuleHandleW(NULL):module,data);
    if(result){
        SetLastError(0);
        if((edit&&!SetWindowLongW(result,GWL_HINSTANCE,(LONG)module)&&GetLastError())||
           (wow_is_edit(result)&&!wow_bind_edit(result,module))){
            DWORD error=GetLastError();
            DestroyWindow(result);
            SetLastError(error);
            return NULL;
        }
    }
    return publish(result);
}
static HWND WINAPI full(WORD index)
{
    return (HWND)mvdm_softpc_wow_page_domain_window_handle(index);
}
ULONG_PTR WINAPI UserRegisterWowHandlers(APFNWOWHANDLERSIN in,APFNWOWHANDLERSOUT out)
{
    static const wow_user_runtime_lifecycle_ops ops={leave,dispose};
    static const PFNWOWHANDLERSOUT table={
        wow_user_class_words,give,yield,init,cleanup,handlers,wait_input,menu_index,
        wow_user_register_class,picture,wow_user_create_dialog,drop,menu,paint,bitmap,unload,wow_user_find_window,
        defaults,create,full,0x05010000,
        {WOWCLASS_SCROLLBAR,WOWCLASS_ICONTITLE,WOWCLASS_MENU,WOWCLASS_DESKTOP,WOWCLASS_WIN16,
        WOWCLASS_WIN16,WOWCLASS_SWITCHWND,WOWCLASS_BUTTON,WOWCLASS_COMBOBOX,WOWCLASS_COMBOLBOX,
        WOWCLASS_DIALOG,WOWCLASS_EDIT,WOWCLASS_LISTBOX,WOWCLASS_MDICLIENT,WOWCLASS_STATIC}};
    wow_user_runtime_thread *t=wow_user_runtime_current();
    if(!t||!in||!out)wow_user_native_call_failed("registration",ERROR_INVALID_STATE);
    if(!t->runtime->lifecycle){
        State *s=LocalAlloc(LPTR,sizeof(*s));
        if(!s)wow_user_native_call_failed("registration",ERROR_NOT_ENOUGH_MEMORY);
        t->runtime->lifecycle_ops=&ops;t->runtime->lifecycle=s;
    }
    t->runtime->lifecycle->callbacks=*in;
    *out=table;
    return 0; /* no shared gpsi pointer */
}

HMENU WINAPI wow_class_menu(HINSTANCE module,LPCSTR name)
{
    State *s=active();
    if(!s)return NULL;
    PFNWOWHANDLERSIN *api=&s->callbacks;
    HANDLE info=api->pfnFindResourceEx(module,RT_MENU,name,0);
    if(!info)return NULL;
    HANDLE data=api->pfnLoadResource(module,info);
    if(!data)return NULL;
    LPSTR bytes=api->pfnLockResource(data,module);
    HMENU result=bytes?wow_user_load_menu_indirect((const MENUTEMPLATE *)bytes):NULL;
    if(bytes)api->pfnUnlockResource(data,module);
    api->pfnFreeResource(data,module);
    return result;
}
