#include "precomp.h"
#include <stdio.h>
#include "wow_hook_callback.h"
__declspec(thread) HOOKPARAMS vHookParams;
__declspec(thread) INT viCurrentHookStateDataIndex;
__declspec(thread) BOOL fThunkDDEmsg;
#define CHECK(x) do { if (!(x)) { ++errors; fprintf(stderr, "FAIL line=%d\n", __LINE__); } } while (0)

static unsigned errors;
/* Ordering/unwind fixture only. The original hook algorithm and actual
 * scheduler are deliberately not replaced in the production DLL. */
BOOL W32GetHookStateData(LPHOOKSTATEDATA hook)
{
    if (hook->iIndex == 5) return FALSE;
    hook->InUse = hook->iIndex != 4;
    hook->iHook = hook->iIndex == 3 ? WH_CBT : WH_KEYBOARD;
    return TRUE;
}

#include "hook-owner.inc"
#include "hooks.inc"
LONG WINAPI WowOriginalStdHookProc(INT code,LONG p,LONG l,INT slot)
{
    vHookParams.lParam=l;
    viCurrentHookStateDataIndex=slot;
    fThunkDDEmsg=TRUE;
    if(code<0)RaiseException(0xe0003456,0,0,NULL);
    if(code>0){
        CHECK(WU32StdHookProc(0,9,19,3)==9);
        CHECK(vHookParams.lParam==l&&viCurrentHookStateDataIndex==slot&&fThunkDDEmsg);
    }
    return p;
}
int __cdecl main(void)
{
    INT kind=123;
    BOOL caught=FALSE;
    CHECK(!wow_hook_query_type(0,&kind)&&kind==123&&!wow_hook_query_type(256,&kind));
    CHECK(!wow_hook_query_type(4,&kind)&&!wow_hook_query_type(5,&kind));
    CHECK(wow_hook_query_type(3,&kind)&&kind==WH_CBT);
    CHECK(WU32StdHookProc(1,4,5,6)==4);
    CHECK(!vHookParams.lParam&&!viCurrentHookStateDataIndex&&!fThunkDDEmsg);
    __try{WU32StdHookProc(-1,7,8,9);}
    __except(GetExceptionCode()==0xe0003456?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){caught=TRUE;}
    CHECK(caught&&!vHookParams.lParam&&!viCurrentHookStateDataIndex&&!fThunkDDEmsg);
    printf("WOW_HOOK_CONTEXT errors=%u nested=1 exception=1\n",errors);
    return errors!=0;
}
