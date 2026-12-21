#include "compat/include/wow_registry_binding.h"
#include <stdlib.h>
#include <string.h>

/* Identity belongs to the provider. Only WOW-owned leases drain at DLL unload. */
typedef struct RegistryLease {
    struct RegistryLease *next;
    HKEY key;
    unsigned users;
} RegistryLease;
static RegistryLease *tokens[256];
static SRWLOCK token_lock=SRWLOCK_INIT;
static CONDITION_VARIABLE released=CONDITION_VARIABLE_INIT;
static RegistryLease **find_token(HKEY h)
{
    RegistryLease **p=&tokens[(ULONG_PTR)h%ARRAYSIZE(tokens)];
    while(*p&&(*p)->key!=h)p=&(*p)->next;
    return p;
}
static LONG retire_token(RegistryLease **p)
{
    RegistryLease *t=*p;
    if(t){
        *p=t->next;
        while(t->users)SleepConditionVariableSRW(&released,&token_lock,INFINITE,0);
    }
    ReleaseSRWLockExclusive(&token_lock);
    if(!t)return ERROR_INVALID_HANDLE;
    LONG error=ntvdm_shadow_reg_close_key(t->key);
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
static RegistryLease *borrow(HKEY key)
{
    AcquireSRWLockExclusive(&token_lock);
    RegistryLease *t=*find_token(key);
    if(t)t->users++;
    ReleaseSRWLockExclusive(&token_lock);
    return t;
}
static void release(RegistryLease *t)
{
    if(!t)return;
    AcquireSRWLockExclusive(&token_lock);
    if(!--t->users)WakeAllConditionVariable(&released);
    ReleaseSRWLockExclusive(&token_lock);
}
#define REQUEST(expr) do { \
    RegistryLease *t=borrow(key); \
    if(!t&&key!=HKEY_CLASSES_ROOT&&key!=HKEY_LOCAL_MACHINE)return ERROR_INVALID_HANDLE; \
    __try {return (expr);} __finally {release(t);} \
} while(0)

static LONG publish_key(LONG status,HKEY *opened,HKEY *out)
{
    if(status)return status;
    HKEY raw=*opened;
    RegistryLease *t=(ULONG_PTR)raw<0x80000000u && raw?calloc(1,sizeof(*t)):NULL;
    if(!t){
        ntvdm_shadow_reg_close_key(raw);
        return ERROR_NOT_ENOUGH_MEMORY;
    }
    t->key=raw;
    RegistryLease **slot=&tokens[(ULONG_PTR)raw%ARRAYSIZE(tokens)];
    AcquireSRWLockExclusive(&token_lock);
    t->next=*slot;*slot=t;
    ReleaseSRWLockExclusive(&token_lock);
    *out=raw;
    return 0;
}

#define OPEN(expr) do { \
    if(!out)return ERROR_INVALID_PARAMETER; \
    *out=NULL; \
    HKEY opened=NULL; \
    REQUEST(publish_key((expr),&opened,out)); \
} while(0)
LONG WINAPI RegOpenKey(HKEY key,PCSTR name,PHKEY out)
{OPEN(ntvdm_shadow_reg_open_key(key,name,&opened));}
LONG WINAPI RegCreateKey(HKEY key,PCSTR name,PHKEY out)
{OPEN(ntvdm_shadow_reg_create_key(key,name,&opened));}
LONG WINAPI RegOpenKeyEx(HKEY key,PCSTR name,DWORD options,REGSAM access,PHKEY out)
{OPEN(ntvdm_shadow_reg_open_key_ex(key,name,options,access,&opened));}
LONG WINAPI RegEnumKey(HKEY key,DWORD index,PSTR name,DWORD size)
{
    if(!size||key==HKEY_LOCAL_MACHINE)return ERROR_INVALID_HANDLE;
    REQUEST(ntvdm_shadow_reg_enum_key(key,index,name,size));
}
LONG WINAPI RegDeleteKey(HKEY key,PCSTR name)
{REQUEST(ntvdm_shadow_reg_delete_key(key,name));}
LONG WINAPI RegQueryValue(HKEY key,PCSTR name,PSTR buffer,PLONG size)
{REQUEST(ntvdm_shadow_reg_query_value(key,name,buffer,size));}
LONG WINAPI RegQueryValueEx(HKEY key,PCSTR name,PDWORD reserved,PDWORD type,PBYTE buffer,PDWORD size)
{REQUEST(ntvdm_shadow_reg_query_value_ex(key,name,reserved,type,buffer,size));}
LONG WINAPI RegSetValue(HKEY key,PCSTR name,DWORD type,PCSTR value,DWORD bytes)
{
    if(type==REG_SZ&&value)bytes=(DWORD)strlen(value)+1;
    REQUEST(ntvdm_shadow_reg_set_value(key,name,type,value,bytes));
}
LONG WINAPI RegSetValueEx(HKEY key,PCSTR name,DWORD reserved,DWORD type,const BYTE *value,DWORD bytes)
{REQUEST(ntvdm_shadow_reg_set_value_ex(key,name,reserved,type,value,bytes));}
LONG WINAPI RegQueryInfoKey(HKEY key,PSTR cls,PDWORD len,PDWORD reserved,PDWORD subs,PDWORD maxSub,
    PDWORD maxClass,PDWORD count,PDWORD maxName,PDWORD maxData,PDWORD descriptor,PFILETIME written)
{
    REQUEST(ntvdm_shadow_reg_query_info_key(key,cls,len,reserved,subs,maxSub,maxClass,count,maxName,maxData,descriptor,written));
}
