#include <stdlib.h>
#include "compat/include/mvdm_shadow_registry.h"
#include "compat/include/wow_registry_binding.h"

typedef struct wow_registry_token {
    DWORD value;
    HKEY parent;
    ULONG users;
    BOOL closing;
} wow_registry_token;

static SRWLOCK wow_registry_lock=SRWLOCK_INIT;
static CONDITION_VARIABLE wow_registry_idle=CONDITION_VARIABLE_INIT;
static wow_registry_token **wow_registry_tokens;
static SIZE_T wow_registry_count, wow_registry_capacity;
/* Original WS32 registry thunks reserve token 1 for HKEY_CLASSES_ROOT. */
static DWORD wow_registry_next_token=2;

static BOOL wow_registry_predefined(HKEY key)
{
    return key==HKEY_CLASSES_ROOT || key==HKEY_LOCAL_MACHINE;
}

static int __cdecl compare_token(const void *key, const void *slot)
{
    DWORD id=(*(wow_registry_token *const *)slot)->value;
    DWORD wanted=*(const DWORD *)key;
    return wanted<id ? -1 : wanted>id;
}

static wow_registry_token **find_token(DWORD token)
{
    return wow_registry_count ? bsearch(&token,wow_registry_tokens,wow_registry_count,
        sizeof(*wow_registry_tokens),compare_token) : NULL;
}

/* Pin only this token across the provider call. The shadow registry owns
 * synchronization of its data, including predefined roots and native users. */
static HKEY wow_registry_parent_key(HKEY key, wow_registry_token **lease)
{
    wow_registry_token **slot;
    HKEY parent=NULL;

    *lease=NULL;
    if(wow_registry_predefined(key))return key;
    if(!key)return NULL;
    AcquireSRWLockExclusive(&wow_registry_lock);
    slot=find_token((DWORD)(ULONG_PTR)key);
    if(slot) {
        *lease=*slot;
        ++(*lease)->users;
        parent=(*lease)->parent;
    }
    ReleaseSRWLockExclusive(&wow_registry_lock);
    return parent;
}

static VOID wow_registry_parent_key_release(wow_registry_token *lease)
{
    if(!lease)return;
    AcquireSRWLockExclusive(&wow_registry_lock);
    if(!--lease->users && lease->closing)WakeAllConditionVariable(&wow_registry_idle);
    ReleaseSRWLockExclusive(&wow_registry_lock);
}

/* The token was unpublished under the lock. Close remains synchronous and
 * reports the real provider result after all admitted users have completed. */
static LONG wow_registry_close_token(wow_registry_token *entry)
{
    LONG status=ERROR_INVALID_STATE;
    AcquireSRWLockExclusive(&wow_registry_lock);
    entry->closing=TRUE;
    while(entry->users)
        SleepConditionVariableSRW(&wow_registry_idle,&wow_registry_lock,INFINITE,0);
    ReleaseSRWLockExclusive(&wow_registry_lock);
    status=ntvdm_shadow_reg_close_key(entry->parent);
    HeapFree(GetProcessHeap(),0,entry);
    return status;
}

static LONG wow_registry_publish(HKEY parent, PHKEY result)
{
    wow_registry_token *entry;
    DWORD token;

    if(!parent || !result)return ERROR_INVALID_PARAMETER;
    entry=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*entry));
    if(!entry)return ERROR_NOT_ENOUGH_MEMORY;
    AcquireSRWLockExclusive(&wow_registry_lock);
    /* Zero and the predefined HKEY range are not token identities. Never
     * reuse a value: a stale DWORD cannot acquire authority for a new key. */
    if(!wow_registry_next_token || wow_registry_next_token>=0x80000000u) {
        ReleaseSRWLockExclusive(&wow_registry_lock);
        HeapFree(GetProcessHeap(),0,entry);
        return ERROR_NOT_ENOUGH_MEMORY;
    }
    if(wow_registry_count==wow_registry_capacity) {
        SIZE_T capacity=wow_registry_capacity ? wow_registry_capacity*2 : 16;
        wow_registry_token **replacement=NULL;
        if(capacity>wow_registry_capacity && capacity<=((SIZE_T)-1)/sizeof(*replacement))
            replacement=wow_registry_tokens ?
                HeapReAlloc(GetProcessHeap(),0,wow_registry_tokens,capacity*sizeof(*replacement)) :
                HeapAlloc(GetProcessHeap(),0,capacity*sizeof(*replacement));
        if(!replacement) {
            ReleaseSRWLockExclusive(&wow_registry_lock);
            HeapFree(GetProcessHeap(),0,entry);
            return ERROR_NOT_ENOUGH_MEMORY;
        }
        wow_registry_tokens=replacement; wow_registry_capacity=capacity;
    }
    token=wow_registry_next_token++;
    /* Tokens are never reused in a worker. Wrap is terminal rather than
     * allowing a stale guest DWORD to regain authority. */
    entry->value=token;
    entry->parent=parent;
    wow_registry_tokens[wow_registry_count++]=entry;
    ReleaseSRWLockExclusive(&wow_registry_lock);
    *result=(HKEY)(ULONG_PTR)token;
    return ERROR_SUCCESS;
}

static LONG wow_registry_open(HKEY root, LPCSTR subkey, DWORD options,
    REGSAM access, PHKEY result, BOOL create)
{
    wow_registry_token *lease;
    HKEY parent_root,parent=NULL;
    LONG status=ERROR_INVALID_STATE;

    if(!result)return ERROR_INVALID_PARAMETER;
    *result=NULL;
    parent_root=wow_registry_parent_key(root,&lease);
    if(!parent_root)return ERROR_INVALID_HANDLE;
    __try {
        status=create ? ntvdm_shadow_reg_create_key(parent_root,subkey,&parent) :
            (options || access ? ntvdm_shadow_reg_open_key_ex(parent_root,subkey,
                options,access,&parent) : ntvdm_shadow_reg_open_key(parent_root,subkey,&parent));
    } __finally { wow_registry_parent_key_release(lease); }
    if(status!=ERROR_SUCCESS)return status;
    status=wow_registry_publish(parent,result);
    if(status!=ERROR_SUCCESS)(void)ntvdm_shadow_reg_close_key(parent);
    return status;
}

LONG WINAPI wow_registry_open_key(HKEY root, LPCSTR subkey, PHKEY result)
{
    return wow_registry_open(root,subkey,0,0,result,FALSE);
}

LONG WINAPI wow_registry_create_key(HKEY root, LPCSTR subkey, PHKEY result)
{
    return wow_registry_open(root,subkey,0,0,result,TRUE);
}

LONG WINAPI wow_registry_close_key(HKEY key)
{
    wow_registry_token *entry=NULL;
    wow_registry_token **slot;

    if(wow_registry_predefined(key)) return ERROR_SUCCESS;
    if(!key)
        return ERROR_INVALID_HANDLE;
    AcquireSRWLockExclusive(&wow_registry_lock);
    slot=find_token((DWORD)(ULONG_PTR)key);
    if(slot) {
        SIZE_T position=(SIZE_T)(slot-wow_registry_tokens);
        entry=*slot;
        --wow_registry_count;
        MoveMemory(wow_registry_tokens+position,wow_registry_tokens+position+1,
            (wow_registry_count-position)*sizeof(*wow_registry_tokens));
    }
    ReleaseSRWLockExclusive(&wow_registry_lock);
    if(!entry)return ERROR_INVALID_HANDLE;
    return wow_registry_close_token(entry);
}

LONG WINAPI wow_registry_delete_key(HKEY key, LPCSTR subkey)
{
    wow_registry_token *lease; HKEY parent=wow_registry_parent_key(key,&lease); LONG status=ERROR_INVALID_STATE;
    if(!parent)return ERROR_INVALID_HANDLE;
    __try {
        status=ntvdm_shadow_reg_delete_key(parent,subkey);
    } __finally { wow_registry_parent_key_release(lease); }
    return status;
}

LONG WINAPI wow_registry_set_value(HKEY key, LPCSTR subkey, DWORD type,
    LPCSTR data, DWORD data_size)
{
    wow_registry_token *lease; HKEY parent=wow_registry_parent_key(key,&lease); LONG status=ERROR_INVALID_STATE;
    if(!parent)return ERROR_INVALID_HANDLE;
    __try {
        status=ntvdm_shadow_reg_set_value(parent,subkey,type,data,data_size);
    } __finally { wow_registry_parent_key_release(lease); }
    return status;
}

LONG WINAPI wow_registry_set_value_ex(HKEY key, LPCSTR value, DWORD reserved,
    DWORD type, const BYTE *data, DWORD data_size)
{
    wow_registry_token *lease; HKEY parent=wow_registry_parent_key(key,&lease); LONG status=ERROR_INVALID_STATE;
    if(!parent)return ERROR_INVALID_HANDLE;
    __try {
        status=ntvdm_shadow_reg_set_value_ex(parent,value,reserved,type,data,data_size);
    } __finally { wow_registry_parent_key_release(lease); }
    return status;
}

LONG WINAPI wow_registry_query_value(HKEY key, LPCSTR subkey, LPSTR data,
    PLONG data_size)
{
    wow_registry_token *lease; HKEY parent=wow_registry_parent_key(key,&lease); LONG status=ERROR_INVALID_STATE;
    if(!parent)return ERROR_INVALID_HANDLE;
    __try {
        status=ntvdm_shadow_reg_query_value(parent,subkey,data,data_size);
    } __finally { wow_registry_parent_key_release(lease); }
    return status;
}

LONG WINAPI wow_registry_query_value_ex(HKEY key, LPCSTR value, LPDWORD reserved,
    LPDWORD type, LPBYTE data, LPDWORD data_size)
{
    wow_registry_token *lease; HKEY parent=wow_registry_parent_key(key,&lease); LONG status=ERROR_INVALID_STATE;
    if(!parent)return ERROR_INVALID_HANDLE;
    __try {
        status=ntvdm_shadow_reg_query_value_ex(parent,value,reserved,type,data,data_size);
    } __finally { wow_registry_parent_key_release(lease); }
    return status;
}

LONG WINAPI wow_registry_enum_key(HKEY key, DWORD index, LPSTR name,
    DWORD name_size)
{
    wow_registry_token *lease; HKEY parent=wow_registry_parent_key(key,&lease); LONG status=ERROR_INVALID_STATE;
    if(!parent)return ERROR_INVALID_HANDLE;
    __try {
        status=ntvdm_shadow_reg_enum_key(parent,index,name,name_size);
    } __finally { wow_registry_parent_key_release(lease); }
    return status;
}

LONG WINAPI wow_registry_open_key_ex(HKEY root, LPCSTR subkey, DWORD options,
    REGSAM access, PHKEY result)
{
    return wow_registry_open(root,subkey,options,access,result,FALSE);
}

LONG WINAPI wow_registry_query_info_key(HKEY key, LPTSTR class_name,
    LPDWORD class_length, LPDWORD reserved, LPDWORD subkeys,
    LPDWORD maximum_subkey_length, LPDWORD maximum_class_length,
    LPDWORD values, LPDWORD maximum_value_name_length,
    LPDWORD maximum_value_data_length, LPDWORD security_descriptor,
    PFILETIME last_write_time)
{
    wow_registry_token *lease; HKEY parent=wow_registry_parent_key(key,&lease); LONG status=ERROR_INVALID_STATE;
    if(!parent)return ERROR_INVALID_HANDLE;
    __try {
        status=ntvdm_shadow_reg_query_info_key(parent,class_name,class_length,reserved,subkeys,
            maximum_subkey_length,maximum_class_length,values,maximum_value_name_length,
            maximum_value_data_length,security_descriptor,last_write_time);
    } __finally { wow_registry_parent_key_release(lease); }
    return status;
}

VOID WINAPI wow_registry_binding_shutdown(VOID)
{
    wow_registry_token **retired;
    SIZE_T count, i;
    AcquireSRWLockExclusive(&wow_registry_lock);
    retired=wow_registry_tokens; count=wow_registry_count;
    wow_registry_tokens=NULL;
    wow_registry_count=wow_registry_capacity=0;
    ReleaseSRWLockExclusive(&wow_registry_lock);
    for(i=0;i<count;++i)(void)wow_registry_close_token(retired[i]);
    if(retired)HeapFree(GetProcessHeap(),0,retired);
}
