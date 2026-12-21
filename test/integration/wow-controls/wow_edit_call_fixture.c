#include <windows.h>
#include <stdio.h>
#include <assert.h>
#include <string.h>
typedef struct {int exclusive_held,terminal_exit;void *thread;} wow_user_runtime_thread;
static wow_user_runtime_thread guest;
static unsigned enters,leaves;
static wow_user_runtime_thread *wow_user_runtime_current(void){return &guest;}
static BOOL wow_user_enter_task(wow_user_runtime_thread *t){enters++;t->exclusive_held=1;return TRUE;}
static BOOL wow_user_runtime_leave(wow_user_runtime_thread *t){leaves++;t->exclusive_held=0;return TRUE;}
static void wow_user_native_call_failed(const char *s,DWORD e){abort();}
#define IsWOWProc(x) (((DWORD)(x)&0xc0000000)==0xc0000000)
static int WINAPI probe(LPSTR,int,int,int,DWORD);

static DWORD version=0x30a;static DWORD expected(HANDLE h){return version;}
static HLOCAL alloc16(UINT flags,UINT n,HANDLE inst){return LocalAlloc(flags,n);}
static HLOCAL resize16(HLOCAL h,UINT n,UINT flags,HANDLE inst,void **p){return LocalReAlloc(h,n,flags);}
static char *lock16(HLOCAL h,HANDLE inst){return LocalLock(h);}
static BOOL unlock16(HLOCAL h,HANDLE inst){return LocalUnlock(h);}
static DWORD size16(HLOCAL h,HANDLE inst){return LocalSize(h);}
static HLOCAL free16(HLOCAL h,HANDLE inst){return LocalFree(h);}
typedef struct {int (WINAPI *pfnWowEditNextWord)(LPSTR,int,int,int,DWORD);
 HLOCAL (*pfnLocalAlloc)(UINT,UINT,HANDLE);
 HLOCAL (*pfnLocalReAlloc)(HLOCAL,UINT,UINT,HANDLE,void**);
 char *(*pfnLocalLock)(HLOCAL,HANDLE);
 BOOL (*pfnLocalUnlock)(HLOCAL,HANDLE);
 DWORD (*pfnLocalSize)(HLOCAL,HANDLE);
 HLOCAL (*pfnLocalFree)(HLOCAL,HANDLE); DWORD (*pfnGetExpWinVer)(HANDLE);
} callbacks;
static struct State {callbacks callbacks;} state={{probe,alloc16,resize16,lock16,unlock16,size16,free16,expected}};
static struct State *active(void){return &state;}

#include "edit.inc"
#define CHECK(c) do{if(!(c)){fprintf(stderr,"failure line=%d %s\n",__LINE__,#c);exit(1);}}while(0)
static int changes,destroy_on_change;
static LRESULT CALLBACK owner(HWND w,UINT m,WPARAM p,LPARAM l,UINT_PTR id,DWORD_PTR ref){
 if(m==WM_COMMAND){
  if(wow_edit_notify(p,l))return 0;
  if(HIWORD(p)==EN_CHANGE){++changes;if(destroy_on_change)DestroyWindow((HWND)l);}
 }
 return DefSubclassProc(w,m,p,l);
}
static void storage(HWND root,DWORD style){
 HWND w=CreateWindowExA(0,"EDIT","",style,0,0,200,50,root,NULL,GetModuleHandle(NULL),NULL);SetWindowLongW(w,GWL_HINSTANCE,0x1787);CHECK(w&&wow_bind_edit(w,GetModuleHandle(NULL)));
 DWORD_PTR value=0;CHECK(GetWindowSubclass(w,edit_dispatch,1,&value));
 wow_native_edit *e=(void*)value;
 SetWindowTextA(w,"KazPbY");SendMessageA(w,EM_SETSEL,6,6);SendMessageA(w,WM_CHAR,8,1);
 HLOCAL handle=e->store.text;
 CHECK(SendMessageA(w,EM_GETHANDLE,0,0)==(e->multiline?(DWORD)handle:0));
 char *buf=LocalLock(handle);CHECK(buf&&!strcmp(buf,"KazPb"));buf[0]='Z';LocalUnlock(handle);
 changes=0;char text[48];
 CHECK(GetWindowTextA(w,text,48)==5&&!strcmp(text,"ZazPb"));CHECK(changes==0);
 SendMessageA(w,EM_UNDO,0,0);CHECK(GetWindowTextA(w,text,48)==6&&!strcmp(text,"ZazPbY"));
 SendMessageA(w,EM_UNDO,0,0);CHECK(GetWindowTextA(w,text,48)==5&&!strcmp(text,"ZazPb"));
 if(e->multiline){
   CHECK(SetWindowSubclass(root,owner,2,0));buf=LocalLock(handle);buf[0]='Q';LocalUnlock(handle);
   changes=0;CHECK(SendMessageA(w,EM_GETSEL,0,0)==0x50005);CHECK(!changes);
   SendMessageA(w,WM_CHAR,'!',1);CHECK(changes==1);
   buf=LocalLock(handle);CHECK(!strcmp(buf,"QazPb!"));LocalUnlock(handle);
   char scratch[edit_scratch];
   UINT length;
   CHECK(native_bytes(e,&length,scratch,sizeof scratch,0)==scratch&&length==6);
   char *large=native_bytes(e,&length,scratch,sizeof scratch+1,0);
   CHECK(large&&large!=scratch&&length==6&&HeapFree(GetProcessHeap(),0,large));
   /* A parent can change the guest block between two native notifications. */
   current_edit=e;
   CHECK(!wow_edit_notify(MAKEWPARAM(0,EN_UPDATE),(LPARAM)w));
   buf=LocalLock(handle);CHECK(!strcmp(buf,"QazPb!"));buf[0]='Z';LocalUnlock(handle);
   CHECK(!wow_edit_notify(MAKEWPARAM(0,EN_CHANGE),(LPARAM)w));
   buf=LocalLock(handle);CHECK(!strcmp(buf,"QazPb!"));LocalUnlock(handle);
   current_edit=NULL;
   HLOCAL other=LocalAlloc(LHND,128);buf=LocalLock(other);strcpy(buf,"Hi");LocalUnlock(other);
   LocalFree(handle);SendMessageA(w,EM_SETHANDLE,(UINT)other,0);CHECK(GetWindowTextA(w,text,48)==2&&!strcmp(text,"Hi"));CHECK(!SendMessageA(w,EM_GETSEL,0,0));CHECK(!SendMessageA(w,EM_GETMODIFY,0,0));
   SendMessageA(w,EM_SETSEL,2,2);char longtext[257];memset(longtext,'Q',256);longtext[256]=0;
   SendMessageA(w,EM_REPLACESEL,TRUE,(LPARAM)longtext);CHECK(LocalSize(other)>=259);
   char out[259];CHECK(GetWindowTextA(w,out,sizeof out)==258&&!strcmp(out+2,longtext));
   buf=LocalLock(other);buf[257]='Z';LocalUnlock(other);
   CHECK(GetWindowTextA(w,out,sizeof out)==258&&out[257]=='Z');
 }
 DestroyWindow(w);
}

static void legacy(HWND root){
 for(version=0x30a;version<=0x400;version+=0xf6){
    HWND w=CreateWindowExA(0,"EDIT","",0x40810080,0,0,200,50,root,NULL,GetModuleHandle(NULL),NULL);
    CHECK(w&&wow_bind_edit(w,GetModuleHandle(NULL)));
    SendMessageA(w,EM_REPLACESEL,TRUE,(LPARAM)"hi");
    CHECK(!!SendMessageA(w,EM_CANUNDO,0,0)==(version>=0x400));
    guest.exclusive_held=1;unsigned n=enters;
    SendMessageA(w,EM_SETSEL,0,0);
    CHECK(enters==n&&guest.exclusive_held);guest.exclusive_held=0;
    destroy_on_change=1;
    SendMessageA(w,WM_CHAR,'a',1);
    CHECK(!IsWindow(w));destroy_on_change=0;
    CHECK(enters==leaves&&!guest.exclusive_held);
 }
 puts("PASS legacy & reentrant destroy");
}
#define A 0xd79900ba
#define B 0xd79900bc
static int calls,nested,fail;
static HWND child;
static int WINAPI probe(LPSTR str,int idx,int count,int act,DWORD proc)
{
    printf("word %08lx idx %d count %d act %d text %s\n",proc,idx,count,act,str);
    if(count!=7||strcmp(str,"newbeta")||!guest.exclusive_held)fail=1;
    if(proc==A){
        if(!calls++){
            SendMessageA(child,WM_LBUTTONDBLCLK,0,MAKELPARAM(1,1));
            SendMessageA(child,WM_LBUTTONUP,0,MAKELPARAM(1,1));
        }
        if(!current_edit||current_edit->word!=A)fail=2;
    }else if(proc==B)nested++;
    else fail=3;
    if(act==WB_LEFT)return 0;
    return act==WB_RIGHT?7:0;
}
static HWND create(HWND parent,DWORD proc)
{
    HWND w=CreateWindowExA(0,"EDIT","newbeta",0x40810080,0,0,200,20,parent,NULL,GetModuleHandle(NULL),NULL);
    if(!w||!wow_bind_edit(w,GetModuleHandle(NULL)))exit(4);
    SendMessageA(w,EM_SETWORDBREAKPROC,0,proc);
    if(SendMessageA(w,EM_GETWORDBREAKPROC,0,0)!=proc)exit(5);
    return w;
}
int __cdecl main(void)
{
    guest.thread=&guest; HWND root=CreateWindowExA(0,"BUTTON","hidden",WS_POPUP,0,0,300,80,NULL,NULL,GetModuleHandle(NULL),NULL);
    HWND w=create(root,A);child=create(root,B);
    SendMessageA(w,WM_LBUTTONDBLCLK,0,MAKELPARAM(1,1));
    SendMessageA(w,WM_LBUTTONUP,0,MAKELPARAM(1,1));
    DWORD sel=SendMessageA(w,EM_GETSEL,0,0);
    SendMessageA(w,EM_SETWORDBREAKPROC,0,0);
    if(SendMessageA(w,EM_GETWORDBREAKPROC,0,0)!=0)fail=6;
    printf("selection=%lx calls=%u nested=%u enters=%u leaves=%u failure=%d\n",sel,calls,nested,enters,leaves,fail);
    storage(root,0x40810080);storage(root,0x40a10044);puts("PASS storage");legacy(root);DestroyWindow(root);
    return fail||!calls||!nested||enters!=leaves||!enters||sel!=0x70000;
}
