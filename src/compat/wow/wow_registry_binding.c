#include "compat/wow/wow_registry_binding_interface.h"
#include <stdlib.h>
#include <string.h>

typedef struct compat_wow_ticket {
    struct compat_wow_ticket *next;
    HKEY id;
    SRWLOCK live;
} compat_wow_ticket;
static compat_wow_ticket *compat_wow_owned[512];
static SRWLOCK compat_wow_directory = SRWLOCK_INIT;
static compat_wow_ticket **compat_wow_locate(HKEY id) {
    compat_wow_ticket **p = &compat_wow_owned[(ULONG_PTR)id % ARRAYSIZE(compat_wow_owned)];
    for (; *p && (*p)->id != id; p = &(*p)->next) {}
    return p;
}
/* Pin before dropping the directory lock. Removal waits outside that lock. */
static compat_wow_ticket *compat_wow_pin(HKEY id) {
    AcquireSRWLockShared(&compat_wow_directory);
    compat_wow_ticket *t = *compat_wow_locate(id);
    if (t) AcquireSRWLockShared(&t->live);
    ReleaseSRWLockShared(&compat_wow_directory);
    return t;
}
static LONG compat_wow_finish(compat_wow_ticket *t) {
    if (!t) return ERROR_INVALID_HANDLE;
    AcquireSRWLockExclusive(&t->live);
    ReleaseSRWLockExclusive(&t->live);
    HKEY h = t->id;
    free(t);
    return ntvdm_shadow_reg_close_key(h);
}
LONG WINAPI RegCloseKey(HKEY h) {
    AcquireSRWLockExclusive(&compat_wow_directory);
    compat_wow_ticket **p = compat_wow_locate(h), *item = *p;
    if (item) *p = item->next;
    ReleaseSRWLockExclusive(&compat_wow_directory);
    return compat_wow_finish(item);
}
void WINAPI compat_wow_registry_binding_shutdown(void) {
    for (size_t i = 0; i < ARRAYSIZE(compat_wow_owned); ++i) {
        AcquireSRWLockExclusive(&compat_wow_directory);
        compat_wow_ticket *head = compat_wow_owned[i];
        compat_wow_owned[i] = NULL;
        ReleaseSRWLockExclusive(&compat_wow_directory);
        while (head) {
            compat_wow_ticket *item = head;
            head = head->next;
            compat_wow_finish(item);
        }
    }
}
#define COMPAT_WOW_BORROW(call) \
    compat_wow_ticket *ticket = compat_wow_pin(h); \
    if (!ticket && h != HKEY_LOCAL_MACHINE && h != HKEY_CLASSES_ROOT) return ERROR_INVALID_HANDLE; \
    __try { return (call); } __finally { if (ticket) ReleaseSRWLockShared(&ticket->live); }

static LONG compat_wow_acquire_key(HKEY h,PCSTR path,PHKEY out,int mode,DWORD flags,REGSAM mask) {
    HKEY id = NULL;
    LONG e = mode == 1 ? ntvdm_shadow_reg_create_key(h,path,&id) :
             mode == 2 ? ntvdm_shadow_reg_open_key_ex(h,path,flags,mask,&id) :
                         ntvdm_shadow_reg_open_key(h,path,&id);
    if (e) return e;
    compat_wow_ticket *t = id && (ULONG_PTR)id <= 0x7fffffffu ? calloc(1,sizeof *t) : NULL;
    if (!t) {
        ntvdm_shadow_reg_close_key(id);
        return ERROR_NOT_ENOUGH_MEMORY;
    }
    t->id = id;
    AcquireSRWLockExclusive(&compat_wow_directory);
    compat_wow_ticket **bucket = &compat_wow_owned[(ULONG_PTR)id % ARRAYSIZE(compat_wow_owned)];
    t->next = *bucket;
    *bucket = t;
    ReleaseSRWLockExclusive(&compat_wow_directory);
    *out = id;
    return 0;
}
LONG WINAPI RegOpenKey(HKEY h,PCSTR path,PHKEY out) {
    if (!out) return ERROR_INVALID_PARAMETER;
    *out = NULL;
    COMPAT_WOW_BORROW(compat_wow_acquire_key(h,path,out,0,0,0))
}
LONG WINAPI RegCreateKey(HKEY h,PCSTR path,PHKEY out) {
    if (!out) return ERROR_INVALID_PARAMETER;
    *out = NULL;
    COMPAT_WOW_BORROW(compat_wow_acquire_key(h,path,out,1,0,0))
}
LONG WINAPI RegOpenKeyEx(HKEY h,PCSTR path,DWORD flags,REGSAM rights,PHKEY out) {
    if (!out) return ERROR_INVALID_PARAMETER;
    *out = NULL;
    COMPAT_WOW_BORROW(compat_wow_acquire_key(h,path,out,2,flags,rights))
}
LONG WINAPI RegEnumKey(HKEY h,DWORD i,PSTR dst,DWORD cap) {
    if (!cap || h == HKEY_LOCAL_MACHINE) return ERROR_INVALID_HANDLE;
    COMPAT_WOW_BORROW(ntvdm_shadow_reg_enum_key(h,i,dst,cap))
}
LONG WINAPI RegDeleteKey(HKEY h,PCSTR path) {
    COMPAT_WOW_BORROW(ntvdm_shadow_reg_delete_key(h,path))
}
LONG WINAPI RegQueryValue(HKEY h,PCSTR path,PSTR dst,PLONG size) {
    COMPAT_WOW_BORROW(ntvdm_shadow_reg_query_value(h,path,dst,size))
}
LONG WINAPI RegQueryValueEx(HKEY h,PCSTR field,PDWORD r,PDWORD kind,PBYTE dst,PDWORD size) {
    COMPAT_WOW_BORROW(ntvdm_shadow_reg_query_value_ex(h,field,r,kind,dst,size))
}
LONG WINAPI RegSetValue(HKEY h,PCSTR path,DWORD kind,PCSTR text,DWORD n) {
    COMPAT_WOW_BORROW(ntvdm_shadow_reg_set_value(h,path,kind,text,text && kind == REG_SZ ? (DWORD)strlen(text)+1 : n))
}
LONG WINAPI RegSetValueEx(HKEY h,PCSTR field,DWORD r,DWORD kind,const BYTE *data,DWORD n) {
    COMPAT_WOW_BORROW(ntvdm_shadow_reg_set_value_ex(h,field,r,kind,data,n))
}
LONG WINAPI RegQueryInfoKey(HKEY h,PSTR cls,PDWORD len,PDWORD r,PDWORD subs,PDWORD width,
    PDWORD maxcls,PDWORD count,PDWORD chars,PDWORD bytes,PDWORD security,PFILETIME stamp) {
    COMPAT_WOW_BORROW(ntvdm_shadow_reg_query_info_key(h,cls,len,r,subs,width,maxcls,count,chars,bytes,security,stamp))
}
#undef COMPAT_WOW_BORROW
