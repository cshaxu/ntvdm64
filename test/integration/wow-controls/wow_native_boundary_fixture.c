/* Each former NT4 control owner is now a native USER/GDI boundary.
 * Project the real WOW entry points; supply only the guest heap and task. */
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef MOCK_DIALOG
static RECT client={3,7,131,47};
static unsigned fills;
static BOOL test_client(HWND w, RECT *r)
{
    *r=client;
    return w==(HWND)&client;
}
static int test_fill(HDC dc,const RECT *r,HBRUSH brush)
{
    if(dc!=(HDC)&client || brush!=(HBRUSH)&fills || memcmp(r,&client,sizeof(client))) exit(1);
    ++fills;
    return 1;
}
#define GetClientRect test_client
#define FillRect test_fill
#endif
#include "native.inc"
#define CHECK(c) do { if (!(c)) { fprintf(stderr,"%d: %s (error %lu)\n",__LINE__,#c,GetLastError());exit(1); } } while (0)
#define SCDLG_ANSI 2
#define SCDLG_NOREVALIDATE 4
typedef struct { BOOL exclusive_held; void *thread; } compat_wow_user_runtime_thread;
typedef struct { BOOL held; } compat_wow_user_native_call;
static compat_wow_user_runtime_thread task={TRUE,&task};
static compat_wow_user_runtime_thread *wow_user_runtime_current(void){return &task;}
static BOOL compat_wow_user_enter_task(compat_wow_user_runtime_thread *t){CHECK(!t->exclusive_held);return t->exclusive_held=TRUE;}
static BOOL wow_user_runtime_leave(compat_wow_user_runtime_thread *t){CHECK(t->exclusive_held);t->exclusive_held=FALSE;return TRUE;}
static BOOL compat_wow_user_native_call_begin(compat_wow_user_native_call *call){call->held=task.exclusive_held;return wow_user_runtime_leave(&task);}
static BOOL compat_wow_user_native_call_end(compat_wow_user_native_call *call){CHECK(call->held);return compat_wow_user_enter_task(&task);}
static void compat_wow_user_native_call_failed(const char *why,DWORD code){fprintf(stderr,"%s %lu\n",why,code);exit(2);}
static HWND published;
static UINT allocations,frees,bindings;
static BOOL deny;
static HWND wow_user_window_public_guest_handle(HWND w){return published=w;}
static HMENU compat_wow_class_menu(HINSTANCE h,LPCSTR name){return CreateMenu();}
#ifdef MOCK_DIALOG
static HWND create_dialog(BOOL, HINSTANCE, LPCDLGTEMPLATEW, HWND, DLGPROC, LPARAM);
#define CreateDialogIndirectParamA(...) create_dialog(TRUE,__VA_ARGS__)
#define CreateDialogIndirectParamW(...) create_dialog(FALSE,__VA_ARGS__)
#endif
#include "dialog.inc"
WORD WINAPI W32GlobalAlloc16(UINT flags,DWORD size)
{
    CHECK(flags==(GHND|GMEM_SHARE)&&size==256);
    if(deny)return 0;
    ++allocations;
    return 0x567b;
}
VOID WINAPI W32GlobalFree16(WORD seg){CHECK(seg==0x567b&&task.exclusive_held);++frees;}
BOOL WINAPI compat_wow_bind_edit(HWND w,HINSTANCE h){CHECK(w&&h);++bindings;return TRUE;}
enum { NORMAL, SELF_DESTRUCT, MODAL };
static INT_PTR CALLBACK dlg(HWND w,UINT m,WPARAM wp,LPARAM lp)
{
    if (m!=WM_INITDIALOG) return FALSE;
    if (!compat_wow_dialog_init(w)) return FALSE;
    CHECK(published==w);
    if(lp==SELF_DESTRUCT)CHECK(DestroyWindow(w));
    if(lp==MODAL){CHECK(!task.exclusive_held);CHECK(EndDialog(w,123));}
    return FALSE;
}
#ifdef MOCK_DIALOG
static HWND result;
static BOOL expected_ansi;
static HWND create_dialog(BOOL ansi, HINSTANCE module, LPCDLGTEMPLATEW d, HWND parent, DLGPROC proc, LPARAM arg)
{
    CHECK(ansi==expected_ansi && task.exclusive_held && compat_wow_creating);
    CHECK(module==compat_wow_creating->module && compat_wow_creating->local && !compat_wow_creating->modal);
    CHECK(d->cdit==2 && parent==(HWND)&task && proc==dlg && arg==123);
    return result;
}
static void wow_paint_fixture(void)
{
    compat_wow_paint(NULL,NULL,(HDC)&client,(HBRUSH)&fills);
    CHECK(fills==0);
    compat_wow_paint(NULL,(HWND)&client,(HDC)&client,(HBRUSH)&fills);
    CHECK(fills==1);
}
static void wow_dialog_dispatch_fixture(void)
{
    struct { DLGTEMPLATE d; WORD menu; } input={0};
    input.d.style=DS_LOCALEDIT;
    input.d.cdit=2;
    for(int i=0;i<4;i++) {
        expected_ansi=i&1;
        result=(i&2)?(HWND)&input:NULL;
        published=NULL;
        CHECK(compat_wow_user_create_dialog((HINSTANCE)&task,&input.d,sizeof(input),(HWND)&task,
            (WNDPROC)dlg,123,expected_ansi?SCDLG_ANSI:0)==result);
        CHECK(published==result && !compat_wow_creating && task.exclusive_held);
    }
}
#endif
static HWND dialog(BOOL local,UINT flags,int mode)
{
    DWORD data[80]={0};
    DLGTEMPLATE *d=(void *)data;
    WORD *next=(WORD *)(d+1)+3;
    d->style=WS_POPUP|DS_CONTROL|(local?DS_LOCALEDIT:0);
    d->cx=100;d->cy=50;d->cdit=3;
    for(WORD i=0;i<3;++i){
        DLGITEMTEMPLATE *item=(void *)(((ULONG_PTR)next+3)&~3u);
        item->style=WS_CHILD|WS_VISIBLE|(i<2?WS_TABSTOP:0);
        item->id=100+i;item->cx=50;item->cy=10;item->y=i*12;
        next=(WORD *)(item+1);*next++=0xffff;*next++=i<2?0x81:0x82;
        *next++=0;*next++=0;
    }
    published=NULL;
    if(mode==MODAL){
        CHECK(DialogBoxIndirectParamAorW(GetModuleHandle(NULL),d,NULL,(WNDPROC)dlg,mode,flags)==123);
        CHECK(task.exclusive_held&&!IsWindow(published));
        return NULL;
    }
    return compat_wow_user_create_dialog(GetModuleHandle(NULL),d,sizeof(data),NULL,(WNDPROC)dlg,mode,flags);
}
static void wow_dialog_creation_entry_fixture(void)
{
    for(UINT flags=0;flags<=SCDLG_ANSI;flags+=SCDLG_ANSI){
        CHECK(!dialog(TRUE,flags,SELF_DESTRUCT)&&published&&!IsWindow(published));
        HWND w=dialog(TRUE,flags|SCDLG_NOREVALIDATE,SELF_DESTRUCT);
        CHECK(w&&w==published&&!IsWindow(w));
        CHECK(!dialog(FALSE,flags,MODAL));
        deny=TRUE;CHECK(!dialog(FALSE,flags,NORMAL));deny=FALSE;
    }
    CHECK(!compat_wow_user_create_dialog(NULL,NULL,0,NULL,NULL,0,0)&&GetLastError()==ERROR_INVALID_DATA);
    CHECK(!compat_wow_creating&&allocations==2&&frees==allocations&&bindings==12);
    puts("dialog-creation-entry failures=0");
}
static void wow_dialog_native_owner_probe(void)
{
    for(BOOL local=FALSE;local<=TRUE;++local){
        HWND w=dialog(local,0,NORMAL);
        CHECK(w&&w==published);
        HWND label=GetDlgItem(w,102);
        CHECK(label&&GetWindowLongW(label,GWL_HINSTANCE)==(LONG)GetModuleHandle(NULL));
        for(int i=100;i<=101;++i){
            LONG ds=GetWindowLongW(GetDlgItem(w,i),GWL_HINSTANCE);
            CHECK(ds==(local?(LONG)GetModuleHandle(NULL):0x567b));
        }
        CHECK(DestroyWindow(w)&&!IsWindow(w));
    }
    CHECK(bindings==4&&allocations==1&&frees==1);
}
static void wow_dialog_getset_fixture(void)
{
    HWND w=dialog(FALSE,0,NORMAL);CHECK(w);
    LONG original=GetWindowLongA(w,DWLP_USER);
    LONG proc=GetWindowLongA(w,DWLP_DLGPROC);
    CHECK(proc&&(LONG)dlg==GetWindowLongW(w,DWLP_DLGPROC));
    CHECK(SetWindowLongA(w,DWLP_USER,0x12345678)==original&&GetWindowLongW(w,DWLP_USER)==0x12345678);
    CHECK(SetWindowLongW(w,DWLP_USER,original)==0x12345678);
    CHECK(SetWindowLongA(w,DWLP_MSGRESULT,92)==0&&GetWindowLongW(w,DWLP_MSGRESULT)==92);
    CHECK(DestroyWindow(w));
}
#include "focus_desktop.h"
static int focus_test(void)
{
    HWND w=dialog(TRUE,SCDLG_ANSI,NORMAL);CHECK(w);
    HWND a=GetDlgItem(w,100),b=GetDlgItem(w,101);
    CHECK(a&&b&&GetNextDlgTabItem(w,a,FALSE)==b&&GetNextDlgTabItem(w,a,TRUE)==b);
    SetFocus(a);CHECK(GetFocus()==a);
    MSG msg={a,WM_KEYDOWN,VK_TAB};
    CHECK(IsDialogMessageA(w,&msg)&&GetFocus()==b);
    msg.hwnd=b;CHECK(IsDialogMessageW(w,&msg)&&GetFocus()==a);
    CHECK(DestroyWindow(w)&&!IsWindow(w));
    puts("dialog-keyboard-entry failures=0");
    return 0;
}
static void wow_dialog_keyboard_entry_fixture(void)
{
    CHECK(on_focus_desktop()==0);
}

static void wow_def_window_bits_fixture(void)
{
    BYTE bits[514];
    CHECK(!compat_wow_defaults(NULL,5)&&!compat_wow_defaults(bits,0));
    for(UINT n=1;n<=512;++n){
        memset(bits,0,sizeof(bits));
        bits[0]=0xa5;
        bits[n+1]=0x5a;
        UINT last=compat_wow_defaults(bits+1,n);
        CHECK(last==n*8-1&&bits[0]==0xa5&&bits[n+1]==0x5a);
        for(UINT i=1;i<=n;++i)CHECK(bits[i]==255);
        if(n==128)CHECK(last==WM_USER-1&&(bits[1+WM_GETTEXT/8]&(1<<(WM_GETTEXT%8))));
    }
    puts("WOW_DEF_WINDOW_BITS_BOUNDARY_OK");
}
static void wow_default_messages_fixture(void)
{
    HWND w=CreateWindowA("STATIC","hello",WS_POPUP,0,0,20,20,NULL,NULL,NULL,NULL);
    CHECK(w);
    WCHAR text[6];
    CHECK(DefWindowProcW(w,WM_GETTEXT,6,(LPARAM)text)==5&&!wcscmp(text,L"hello"));
    CHECK(DefWindowProcA(w,WM_GETTEXTLENGTH,0,0)==5);
    CHECK(DefWindowProcA(w,WM_CLOSE,0,0)==0&&!IsWindow(w));
    puts("default_messages_failures=0");
}
static DWORD WINAPI conversion(LPVOID event)
{
    WCHAR wide[20];
    CHECK(MultiByteToWideChar(CP_ACP,0,"other",-1,wide,20)==6);
    if(event)CHECK(WaitForSingleObject(event,5000)==WAIT_OBJECT_0);
    return wcscmp(wide,L"other")!=0;
}
static void wow_user_capture_fixture(void)
{
    HANDLE done=CreateEventW(NULL,TRUE,FALSE,NULL);
    HANDLE other=CreateThread(NULL,0,conversion,done,0,NULL);
    WCHAR wide[1025];
    char bytes[1025];
    DWORD status;
    CHECK(done&&other);
    for(UINT n=0;n<=1024;n+=16){
        memset(bytes,'A',n);bytes[n]=0;
        CHECK(MultiByteToWideChar(CP_ACP,0,bytes,-1,NULL,0)==(int)n+1);
        CHECK(MultiByteToWideChar(CP_ACP,0,bytes,-1,wide,n+1)==(int)n+1);
        CHECK(wide[n]==0&&(!n||wide[n-1]==L'A'));
        if(n)CHECK(!MultiByteToWideChar(CP_ACP,0,bytes,-1,wide,n)&&GetLastError()==ERROR_INSUFFICIENT_BUFFER);
    }
    CHECK(SetEvent(done)&&WaitForSingleObject(other,5000)==WAIT_OBJECT_0);
    CHECK(GetExitCodeThread(other,&status)&&!status);
    CloseHandle(other);CloseHandle(done);
    puts("WOW_USER_CAPTURE errors=0 native_conversion=1 concurrent=1");
}
static const char *names[]={"BUTTON","EDIT","LISTBOX","COMBOBOX","SCROLLBAR","STATIC"};
static void wow_control_fnid_fixture(void)
{
    /* C2 GetStdClassNumber falls back to GCW_ATOM on missing private FNIDs. */
    CHECK(!GetClassLongA(NULL,GCW_ATOM));
    for(UINT i=0;i<ARRAYSIZE(names);++i){
        HWND w=CreateWindowA(names[i],"",WS_POPUP,0,0,20,20,NULL,NULL,NULL,NULL);
        CHECK(w);
        DWORD atom=GetClassLongA(w,GCW_ATOM);
        CHECK(atom&&atom==RegisterWindowMessageA(names[i]));
        CHECK(DestroyWindow(w)&&!GetClassLongA(w,GCW_ATOM));
    }
    puts("WOW_CONTROL_CLASS errors=0 native_atoms=1");
}
static void wow_native_resolution_fixture(void)
{
    for(UINT i=0;i<ARRAYSIZE(names);++i){
        WNDCLASSA a;
        WNDCLASSW w;
        WCHAR wide[16];
        CHECK(MultiByteToWideChar(CP_ACP,0,names[i],-1,wide,16));
        CHECK(GetClassInfoA(NULL,names[i],&a)&&GetClassInfoW(NULL,wide,&w));
        CHECK(a.lpfnWndProc&&w.lpfnWndProc&&a.cbWndExtra==w.cbWndExtra);
    }
}
static void wow_native_controls_fixture(void)
{
    wow_native_resolution_fixture();
    HWND root=CreateWindowA("STATIC","",WS_POPUP,0,0,24,24,NULL,NULL,NULL,NULL);
    CHECK(root);
    for(UINT i=0;i<ARRAYSIZE(names);++i){
        HWND w=CreateWindowA(names[i],"",WS_CHILD|WS_VISIBLE,0,0,12,12,root,(HMENU)(100+i),NULL,NULL);
        CHECK(w&&GetDlgItem(root,100+i)==w);
        if(i==0){SendMessageA(w,BM_SETSTYLE,BS_CHECKBOX,FALSE);SendMessageA(w,BM_SETCHECK,BST_CHECKED,0);CHECK(SendMessageA(w,BM_GETCHECK,0,0)==BST_CHECKED);}
        if(i==1){CHECK(SetWindowTextA(w,"edit"));CHECK(GetWindowTextLengthW(w)==4);}
        if(i==2)CHECK(SendMessageA(w,LB_ADDSTRING,0,(LPARAM)"list")==0&&SendMessageA(w,LB_GETCOUNT,0,0)==1);
        if(i==3)CHECK(SendMessageA(w,CB_ADDSTRING,0,(LPARAM)"combo")==0&&SendMessageA(w,CB_GETCOUNT,0,0)==1);
        if(i==4){SetScrollRange(w,SB_CTL,0,42,FALSE);SetScrollPos(w,SB_CTL,23,FALSE);CHECK(GetScrollPos(w,SB_CTL)==23);}
        CHECK(DestroyWindow(w));
    }
    CHECK(DestroyWindow(root));
}
static void wow_control_string_fixture(void)
{
    HWND w=CreateWindowW(L"Edit",L"",WS_POPUP,0,0,10,12,NULL,NULL,NULL,NULL);CHECK(w);
    WCHAR buf[64];
    CHECK(SetWindowTextW(w,L"\x4e2d\x6587"));
    CHECK(GetWindowTextW(w,buf,64)==2&&!wcscmp(buf,L"\x4e2d\x6587"));
    CHECK(SetWindowTextA(w,"hello")&&GetWindowTextW(w,buf,3)==2&&!wcscmp(buf,L"he"));
    CHECK(SetWindowTextA(w,NULL)&&!GetWindowTextLengthW(w));
    CHECK(DestroyWindow(w));
}
static void wow_text_measure_failure_fixture(void)
{
    HDC dc=CreateCompatibleDC(NULL);
    SIZE a,b;
    CHECK(dc&&!GetTextExtentPoint32W(NULL,L"X",1,&b));
    CHECK(GetTextExtentPoint32A(dc,"Form",4,&a)&&GetTextExtentPoint32W(dc,L"Form",4,&b));
    CHECK(a.cx>0&&a.cy>0&&a.cx==b.cx&&a.cy==b.cy);
    CHECK(DeleteDC(dc));
    CHECK(!GetTextExtentPoint32W(dc,L"X",1,&b));
}
static void drawing(BOOL state)
{
    HWND w=CreateWindowW(L"Static",NULL,WS_POPUP,0,0,128,40,NULL,NULL,NULL,NULL);
    HDC dc=CreateCompatibleDC(NULL);
    HBITMAP bm=CreateBitmap(128,40,1,1,NULL);
    CHECK(w&&dc&&bm);
    HGDIOBJ saved=SelectObject(dc,bm);
    CHECK(saved);
    compat_wow_paint(NULL,w,dc,GetStockObject(WHITE_BRUSH));
    CHECK(GetPixel(dc,0,0)==RGB(255,255,255));
    if(state){
        CHECK(DrawStateW(dc,NULL,NULL,(LPARAM)L"Test",4,0,0,90,25,DST_TEXT|DSS_NORMAL));
        CHECK(DrawStateA(dc,NULL,NULL,(LPARAM)"Test",4,0,20,90,20,DST_TEXT|DSS_DISABLED));
    }else{
        RECT r={0,0,128,40},u=r;
        CHECK(DrawTextW(dc,L"&Open",-1,&u,DT_CALCRECT|DT_SINGLELINE)>0);
        CHECK(DrawTextW(dc,L"&Open",-1,&r,DT_CALCRECT|DT_SINGLELINE|DT_NOPREFIX)>0&&u.right<r.right);
        CHECK(DrawTextA(dc,"&Open",-1,&u,DT_SINGLELINE)>0);
    }
    int ink=0;
    for(int y=0;y<40;++y)for(int x=0;x<128;++x)if(GetPixel(dc,x,y)==0)++ink;
    CHECK(ink>0&&ink<128*40);
    CHECK(SelectObject(dc,saved)==bm&&DeleteObject(bm)&&DeleteDC(dc)&&DestroyWindow(w));
}
static void wow_mnemonic_drawing_fixture(void){drawing(FALSE);}
static void wow_control_draw_state_fixture(void){drawing(TRUE);}
#define STR_(s) #s
#define STR(s) STR_(s)
int __cdecl main(void)
{
    CASE();
    printf("PASS %s\n",STR(CASE));
    return 0;
}
