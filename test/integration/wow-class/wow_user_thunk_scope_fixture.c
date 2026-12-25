#include "precomp.h"
#include "../../../src/compat/wow/wow_user_borrow_scope_interface.h"
#include "wow_user_thunk_scope.h"
#include <stdlib.h>
#include <string.h>
VOID WINAPI wow_original_thunk_capture(wow_thunk_mode *);
VOID WINAPI wow_original_thunk_restore(const wow_thunk_mode *);
VOID WINAPI wow_original_thunk_frame(struct _VDMFRAME *,wow_thunk_frame *);
static const compat_wow_thunk_provider thunk_provider = {
    wow_original_thunk_capture, wow_original_thunk_restore, wow_original_thunk_frame };

static unsigned errors, calls;
static HWND window;
static BOOL raising;
static char trace_path[MAX_PATH];
static BOOL trace_raise, trace_switch_path;
/* Mode assertions use the linked original TLS owners, not fixture globals. */
#define CHECK(x) do { if (!(x)) { ++errors; fprintf(stderr,"FAIL line=%d\n", __LINE__); } } while (0)
static ULONG FASTCALL error_thunk(PVDMFRAME frame)
{
    CHECK(GetLastError() == 0x1234);
    SetLastError(0x5678);
    return frame->wAX;
}
static ULONG FASTCALL nested_thunk(PVDMFRAME frame)
{
    PWW words = compat_wow_user_borrow_window(window);
    ++calls;
    CHECK(fWhoCalled && !fThunkDDEmsg);
    fWhoCalled = FALSE; fThunkDDEmsg = TRUE;
    CHECK(frame->wAX == 0x2468 && words != NULL);
    CHECK(words && words->hModule == (KHANDLE)GetModuleHandleA(NULL));
    CHECK(DestroyWindow(window));
    CHECK(words && words->hModule == (KHANDLE)GetModuleHandleA(NULL));
    if (raising) RaiseException(0xE0420041, 0, 0, NULL);
    return 0x76543210;
}
static ULONG FASTCALL outer_thunk(PVDMFRAME frame)
{
    PWW words = compat_wow_user_borrow_window(window);
    ULONG result;
    ++calls;
    CHECK(words != NULL);
    CHECK(words && words->style == (DWORD)GetWindowLongA(window, GWL_STYLE));
    CHECK(words && words->ExStyle == (DWORD)GetWindowLongA(window, GWL_EXSTYLE));
    CHECK(words && words->hModule == (KHANDLE)GetWindowLongA(window, GWL_HINSTANCE));
    /* No WOW window callback occurs between native mutation and this getter.
     * Original control message conversion must see live style bits anyway. */
    SetWindowLongA(window, GWL_STYLE, GetWindowLongA(window, GWL_STYLE) | WS_DISABLED);
    SetWindowLongA(window, GWL_EXSTYLE,
        GetWindowLongA(window, GWL_EXSTYLE) | WS_EX_TOOLWINDOW);
    CHECK(compat_wow_user_borrow_window(window) == words);
    CHECK(words && (words->style & WS_DISABLED));
    CHECK(words && (words->ExStyle & WS_EX_TOOLWINDOW));
    CHECK(words && words->hModule == (KHANDLE)GetModuleHandleA(NULL));
    result = wow_user_invoke_thunk(nested_thunk, frame);
    CHECK(fWhoCalled && !fThunkDDEmsg);
    CHECK(words && words->hModule == (KHANDLE)GetModuleHandleA(NULL));
    return result;
}
static void create_window(void)
{
    window = CreateWindowExA(0, "STATIC", "", 0, 0, 0, 16, 16,
        NULL, NULL, GetModuleHandleA(NULL), NULL);
    CHECK(window != NULL);
}
/* PostMessage's compatibility path directly calls SendMessage, then returns.
 * The common invocation owner must restore mode even without inner scopes. */
static ULONG FASTCALL mode_leaf(PVDMFRAME frame)
{
    fWhoCalled = FALSE;
    if (frame->wAX) RaiseException(0xE0420042, 0, 0, NULL);
    return 42;
}
static ULONG FASTCALL mode_tail(PVDMFRAME frame)
{
    fWhoCalled = TRUE;
    return mode_leaf(frame);
}

static ULONG FASTCALL trace_nested(PVDMFRAME frame)
{
    ULONG call=frame->wCallID;
    if(frame->wAX) {
        VDMFRAME child=*frame;
        --child.wAX; ++child.wCallID;
        wow_user_invoke_thunk(trace_nested,&child);
    } else {
        if(trace_switch_path) CHECK(SetEnvironmentVariableA("MVDM_WOW_DISPATCH_TRACE_PATH",trace_path));
        if(trace_raise) RaiseException(0xE0420043,0,0,NULL);
    }
    /* Return diagnostics must use entry identity, not this changed frame. */
    frame->wCallID=0xdead; frame->wTDB=0xeeee;
    return call;
}

static int trace_contract(const char *kind)
{
    VDMFRAME frame={0};
    unsigned i,entries=0,returns=0,top=0,maxdepth=0,stack[128];
    unsigned expected=1,expected_returns=1;
    BOOL caught=FALSE;
    FILE *file;
    char line[256],long_path[MAX_PATH+32];
    DWORD length=GetEnvironmentVariableA("MVDM_WOW_TRACE_FIXTURE_PATH",trace_path,sizeof(trace_path));
    CHECK(length && length<sizeof(trace_path));
    CHECK(GetFileAttributesA(trace_path)==INVALID_FILE_ATTRIBUTES);
    if(errors)return 3;
    frame.wCallID=0x100; frame.wTDB=0x1234;
    if(!strcmp(kind,"disabled")) {
        CHECK(SetEnvironmentVariableA("MVDM_WOW_DISPATCH_TRACE_PATH",NULL));
        for(i=0;i<2100;++i) { VDMFRAME copy=frame; wow_user_invoke_thunk(trace_nested,&copy); }
        CHECK(GetFileAttributesA(trace_path)==INVALID_FILE_ATTRIBUTES);
    } else if(!strcmp(kind,"output-failure")) {
        trace_switch_path=TRUE;
        CHECK(SetEnvironmentVariableA("MVDM_WOW_DISPATCH_TRACE_PATH","NUL\\trace.log"));
        { VDMFRAME copy=frame; wow_user_invoke_thunk(trace_nested,&copy); }
        CHECK(GetFileAttributesA(trace_path)==INVALID_FILE_ATTRIBUTES);
        memset(long_path,'x',sizeof(long_path)-1);long_path[sizeof(long_path)-1]=0;
        CHECK(SetEnvironmentVariableA("MVDM_WOW_DISPATCH_TRACE_PATH",long_path));
        { VDMFRAME copy=frame; wow_user_invoke_thunk(trace_nested,&copy); }
        CHECK(GetFileAttributesA(trace_path)==INVALID_FILE_ATTRIBUTES);
        trace_switch_path=FALSE;
    }
    CHECK(SetEnvironmentVariableA("MVDM_WOW_DISPATCH_TRACE_PATH",trace_path));
    if(!strcmp(kind,"depth") || !strcmp(kind,"exception")) {
        frame.wAX=65; /* 66 actual native invocations, crossing both 64 and65. */
        trace_raise=!strcmp(kind,"exception");
        __try { wow_user_invoke_thunk(trace_nested,&frame); }
        __except(GetExceptionCode()==0xE0420043?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH) {caught=TRUE;}
        CHECK(caught==trace_raise);
        expected=66;expected_returns=trace_raise?0:66;
        if(trace_raise) {
            frame.wAX=0;frame.wCallID=0x200;trace_raise=FALSE;
            wow_user_invoke_thunk(trace_nested,&frame);
            ++expected;++expected_returns;
        }
    } else if(!strcmp(kind,"limit")) {
        for(i=0;i<2100;++i) {VDMFRAME copy=frame;wow_user_invoke_thunk(trace_nested,&copy);}
        expected=expected_returns=2048;
    } else {
        SetLastError(0x1234);
        CHECK(wow_user_invoke_thunk(error_thunk,&frame)==0);
        CHECK(GetLastError()==0x5678);
    }
    CHECK(SetEnvironmentVariableA("MVDM_WOW_DISPATCH_TRACE_PATH",NULL));
    file=fopen(trace_path,"rb");CHECK(file!=NULL);if(!file)return 3;
    while(fgets(line,sizeof(line),file)) {
        char *call=strstr(line,"call="),*depth=strstr(line,"depth="),*task=strstr(line,"task=");
        unsigned id,d;
        CHECK(call&&depth&&task);if(!call||!depth||!task)break;
        id=strtoul(call+5,NULL,16);d=strtoul(depth+6,NULL,10);
        CHECK(strtoul(task+5,NULL,16)==0x1234);
        if(strstr(line,"W32Dispatch")) {
            ++entries;if(d>maxdepth)maxdepth=d;
            if(caught && d==1 && entries>1) {CHECK(top==66);top=0;}
            CHECK(d==top+1 && top<128);if(top>=128)break;
            stack[top++]=id;
        } else {
            ++returns;CHECK(top && d==top && stack[top-1]==id);
            if(top)--top;
        }
    }
    CHECK(!ferror(file));CHECK(fclose(file)==0);
    CHECK(entries==expected && returns==expected_returns && top==0);
    if(!strcmp(kind,"depth")||caught)CHECK(maxdepth==66);
    CHECK(DeleteFileA(trace_path)); /* no leaked entry handle, including unwind */
    fprintf(stderr,"WOW_THUNK_TRACE case=%s errors=%u entries=%u returns=%u maxdepth=%u\n",kind,errors,entries,returns,maxdepth);
    return errors?3:0;
}
int __cdecl wow_thunk_scope_test(void)
{
    VDMFRAME frame = {0};
    BOOL caught = FALSE;
    wow_thunk_frame view;
    compat_wow_thunk_provider other = thunk_provider;
    char trace_case[32];
    CHECK(!compat_wow_thunk_bind(NULL) && GetLastError() == ERROR_INVALID_PARAMETER);
    CHECK(compat_wow_thunk_bind(&thunk_provider) && compat_wow_thunk_bind(&thunk_provider));
    CHECK(!compat_wow_thunk_bind(&other) && GetLastError() == ERROR_ALREADY_INITIALIZED);
    if(GetEnvironmentVariableA("MVDM_WOW_TRACE_CASE",trace_case,sizeof(trace_case)))
        return trace_contract(trace_case);
    frame.wCallID = 0xf1234567; frame.wTDB = 0xabc7;
    frame.wAX = 0xdef0; frame.cbArgs = 0x1234; frame.vpCSIP = 0xa123b456;
    thunk_provider.frame(&frame, &view);
    CHECK(view.call == frame.wCallID && view.task == frame.wTDB &&
        view.ax == frame.wAX && view.args == frame.cbArgs && view.return_ip == frame.vpCSIP);

    frame.wAX = 0x2468;
    CHECK(SetEnvironmentVariableA("MVDM_WOW_DISPATCH_TRACE_PATH", NULL));
    SetLastError(0x1234);
    CHECK(wow_user_invoke_thunk(error_thunk, &frame) == 0x2468);
    CHECK(GetLastError() == 0x5678);
    CHECK(SetEnvironmentVariableA("MVDM_WOW_DISPATCH_TRACE_PATH", "NUL\\trace.log"));
    SetLastError(0x1234);
    CHECK(wow_user_invoke_thunk(error_thunk, &frame) == 0x2468);
    CHECK(GetLastError() == 0x5678);
    CHECK(SetEnvironmentVariableA("MVDM_WOW_DISPATCH_TRACE_PATH", NULL));
    create_window();
    fWhoCalled = TRUE; fThunkDDEmsg = FALSE;
    CHECK(wow_user_invoke_thunk(outer_thunk, &frame) == 0x76543210);
    CHECK(frame.wAX == 0x2468);
    CHECK(compat_wow_user_borrow_window(NULL) == NULL && GetLastError() == ERROR_INVALID_STATE);
    create_window(); raising = TRUE;
    __try { wow_user_invoke_thunk(outer_thunk, &frame); }
    __except (GetExceptionCode() == 0xE0420041 ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        caught = TRUE;
    }
    CHECK(caught && !IsWindow(window));
    CHECK(fWhoCalled && !fThunkDDEmsg);
    CHECK(compat_wow_user_borrow_window(NULL) == NULL && GetLastError() == ERROR_INVALID_STATE);
    CHECK(calls == 4);
    for (unsigned entering = 0; entering < 2; ++entering) {
        for (unsigned failure = 0; failure < 2; ++failure) {
            BOOL mode_caught = FALSE;
            frame.wAX = (WORD)failure;
            fWhoCalled = (BOOL)entering;
            __try { CHECK(wow_user_invoke_thunk(mode_tail, &frame) == 42); }
            __except (GetExceptionCode() == 0xE0420042 ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
                mode_caught = TRUE;
            }
            CHECK(mode_caught == (BOOL)failure && fWhoCalled == (BOOL)entering);
        }
    }
    fprintf(stderr, "WOW_USER_THUNK_SCOPE errors=%u calls=%u exception=%u\n", errors, calls, caught);
    return errors ? 3 : 0;
}
