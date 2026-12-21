#include "compat/include/wow_registry_binding.h"
#include <stdlib.h>
#include <string.h>

/* WSHELL transfers DWORDs, never native process handles. */
typedef struct RegistryToken {
    struct RegistryToken *next;
    HKEY guest,raw;
    unsigned users;
} RegistryToken;
static DWORD wow_registry_next_token=0x10000;
static RegistryToken *tokens[256];
static SRWLOCK token_lock=SRWLOCK_INIT;
static CONDITION_VARIABLE released=CONDITION_VARIABLE_INIT;
static RegistryToken **find_token(HKEY h)
{
    RegistryToken **p=&tokens[(ULONG_PTR)h%ARRAYSIZE(tokens)];
    while(*p&&(*p)->guest!=h)p=&(*p)->next;
    return p;
}
static LONG publish_token(HKEY raw,PHKEY out)
{
    RegistryToken *t=calloc(1,sizeof(*t));
    AcquireSRWLockExclusive(&token_lock);
    if(t&&wow_registry_next_token&&wow_registry_next_token<0x80000000u){
        t->guest=(HKEY)(ULONG_PTR)wow_registry_next_token++;
        t->raw=raw;
        RegistryToken **slot=&tokens[(ULONG_PTR)t->guest%ARRAYSIZE(tokens)];
        t->next=*slot;*slot=t;
    }
    ReleaseSRWLockExclusive(&token_lock);
    if(t&&t->guest){*out=t->guest;return 0;}
    free(t);ntvdm_shadow_reg_close_key(raw);
    return ERROR_NOT_ENOUGH_MEMORY;
}
static LONG retire_token(RegistryToken **p)
{
    RegistryToken *t=*p;
    if(t){
        *p=t->next;
        while(t->users)SleepConditionVariableSRW(&released,&token_lock,INFINITE,0);
    }
    ReleaseSRWLockExclusive(&token_lock);
    if(!t)return ERROR_INVALID_HANDLE;
    LONG error=ntvdm_shadow_reg_close_key(t->raw);
    free(t);
    return error;
}
LONG WINAPI RegCloseKey(HKEY key)
{
    AcquireSRWLockExclusive(&token_lock);
    return retire_token(find_token(key));
}
void WINAPI wow_registry_binding_shutdown(void)
{
    for(unsigned i=0;i<ARRAYSIZE(tokens);++i){
        AcquireSRWLockExclusive(&token_lock);
        while(tokens[i]){
            retire_token(tokens+i);
            AcquireSRWLockExclusive(&token_lock);
        }
        ReleaseSRWLockExclusive(&token_lock);
    }
}
/* Do not hold the table lock across a provider call or an exception. */
static RegistryToken *borrow(HKEY *key)
{
    AcquireSRWLockExclusive(&token_lock);
    RegistryToken *t=*find_token(*key);
    if(t){t->users++;*key=t->raw;}
    ReleaseSRWLockExclusive(&token_lock);
    return t;
}
static void release(RegistryToken *t)
{
    if(!t)return;
    AcquireSRWLockExclusive(&token_lock);
    if(!--t->users)WakeAllConditionVariable(&released);
    ReleaseSRWLockExclusive(&token_lock);
}
#define REQUEST(expr) do { \
    RegistryToken *t=borrow(&key); \
    if(!t&&key!=HKEY_CLASSES_ROOT&&key!=HKEY_LOCAL_MACHINE)return ERROR_INVALID_HANDLE; \
    __try {status=(expr);} __finally {release(t);} \
} while(0)

static LONG open_child(HKEY key,PCSTR name,DWORD options,REGSAM access,PHKEY out,unsigned kind)
{
    LONG status=ERROR_GEN_FAILURE;
    if(!out)return ERROR_INVALID_PARAMETER;
    *out=NULL;
    HKEY h=NULL;
    REQUEST(kind==1?ntvdm_shadow_reg_create_key(key,name,&h):
        kind==2?ntvdm_shadow_reg_open_key_ex(key,name,options,access,&h):
            ntvdm_shadow_reg_open_key(key,name,&h));
    return status?status:publish_token(h,out);
}
LONG WINAPI RegOpenKey(HKEY key,PCSTR name,PHKEY out)
{return open_child(key,name,0,0,out,0);}
LONG WINAPI RegCreateKey(HKEY key,PCSTR name,PHKEY out)
{return open_child(key,name,0,0,out,1);}
LONG WINAPI RegOpenKeyEx(HKEY key,PCSTR name,DWORD options,REGSAM access,PHKEY out)
{return open_child(key,name,options,access,out,2);}
LONG WINAPI RegEnumKey(HKEY key,DWORD index,PSTR name,DWORD size)
{
    if(!size||key==HKEY_LOCAL_MACHINE)return ERROR_INVALID_HANDLE;
    LONG status=ERROR_GEN_FAILURE;REQUEST(ntvdm_shadow_reg_enum_key(key,index,name,size));return status;
}
LONG WINAPI RegDeleteKey(HKEY key,PCSTR name)
{LONG status=ERROR_GEN_FAILURE;REQUEST(ntvdm_shadow_reg_delete_key(key,name));return status;}
LONG WINAPI RegQueryValue(HKEY key,PCSTR name,PSTR buffer,PLONG size)
{LONG status=ERROR_GEN_FAILURE;REQUEST(ntvdm_shadow_reg_query_value(key,name,buffer,size));return status;}
LONG WINAPI RegQueryValueEx(HKEY key,PCSTR name,PDWORD reserved,PDWORD type,PBYTE buffer,PDWORD size)
{LONG status=ERROR_GEN_FAILURE;REQUEST(ntvdm_shadow_reg_query_value_ex(key,name,reserved,type,buffer,size));return status;}
LONG WINAPI RegSetValue(HKEY key,PCSTR name,DWORD type,PCSTR value,DWORD bytes)
{
    if(type==REG_SZ&&value)bytes=(DWORD)strlen(value)+1;
    LONG status=ERROR_GEN_FAILURE;REQUEST(ntvdm_shadow_reg_set_value(key,name,type,value,bytes));return status;
}
LONG WINAPI RegSetValueEx(HKEY key,PCSTR name,DWORD reserved,DWORD type,const BYTE *value,DWORD bytes)
{LONG status=ERROR_GEN_FAILURE;REQUEST(ntvdm_shadow_reg_set_value_ex(key,name,reserved,type,value,bytes));return status;}
LONG WINAPI RegQueryInfoKey(HKEY key,PSTR cls,PDWORD len,PDWORD reserved,PDWORD subs,PDWORD maxSub,
    PDWORD maxClass,PDWORD count,PDWORD maxName,PDWORD maxData,PDWORD descriptor,PFILETIME written)
{
    LONG status=ERROR_GEN_FAILURE;
    REQUEST(ntvdm_shadow_reg_query_info_key(key,cls,len,reserved,subs,maxSub,maxClass,count,maxName,maxData,descriptor,written));
    return status;
}
