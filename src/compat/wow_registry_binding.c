#include "compat/include/wow_registry_binding.h"
#include <stdlib.h>
#include <string.h>

typedef struct Ticket {
    struct Ticket *next;
    HKEY id;
    SRWLOCK live;
} Ticket;
static Ticket *owned[512];
static SRWLOCK directory = SRWLOCK_INIT;
static Ticket **locate(HKEY id) {
    Ticket **p = &owned[(ULONG_PTR)id % ARRAYSIZE(owned)];
    for (; *p && (*p)->id != id; p = &(*p)->next) {}
    return p;
}
/* Pin before dropping the directory lock. Removal waits outside that lock. */
static Ticket *pin(HKEY id) {
    AcquireSRWLockShared(&directory);
    Ticket *t = *locate(id);
    if (t) AcquireSRWLockShared(&t->live);
    ReleaseSRWLockShared(&directory);
    return t;
}
static LONG finish(Ticket *t) {
    if (!t) return ERROR_INVALID_HANDLE;
    AcquireSRWLockExclusive(&t->live);
    ReleaseSRWLockExclusive(&t->live);
    HKEY h = t->id;
    free(t);
    return ntvdm_shadow_reg_close_key(h);
}
LONG WINAPI RegCloseKey(HKEY h) {
    AcquireSRWLockExclusive(&directory);
    Ticket **p = locate(h), *item = *p;
    if (item) *p = item->next;
    ReleaseSRWLockExclusive(&directory);
    return finish(item);
}
void WINAPI wow_registry_binding_shutdown(void) {
    for (size_t i = 0; i < ARRAYSIZE(owned); ++i) {
        AcquireSRWLockExclusive(&directory);
        Ticket *head = owned[i];
        owned[i] = NULL;
        ReleaseSRWLockExclusive(&directory);
        while (head) {
            Ticket *item = head;
            head = head->next;
            finish(item);
        }
    }
}
#define BORROW(call) \
    Ticket *ticket = pin(h); \
    if (!ticket && h != HKEY_LOCAL_MACHINE && h != HKEY_CLASSES_ROOT) return ERROR_INVALID_HANDLE; \
    __try { return (call); } __finally { if (ticket) ReleaseSRWLockShared(&ticket->live); }

static LONG acquire_key(HKEY h,PCSTR path,PHKEY out,int mode,DWORD flags,REGSAM mask) {
    HKEY id = NULL;
    LONG e = mode == 1 ? ntvdm_shadow_reg_create_key(h,path,&id) :
             mode == 2 ? ntvdm_shadow_reg_open_key_ex(h,path,flags,mask,&id) :
                         ntvdm_shadow_reg_open_key(h,path,&id);
    if (e) return e;
    Ticket *t = id && (ULONG_PTR)id <= 0x7fffffffu ? calloc(1,sizeof *t) : NULL;
    if (!t) {
        ntvdm_shadow_reg_close_key(id);
        return ERROR_NOT_ENOUGH_MEMORY;
    }
    t->id = id;
    AcquireSRWLockExclusive(&directory);
    Ticket **bucket = &owned[(ULONG_PTR)id % ARRAYSIZE(owned)];
    t->next = *bucket;
    *bucket = t;
    ReleaseSRWLockExclusive(&directory);
    *out = id;
    return 0;
}
LONG WINAPI RegOpenKey(HKEY h,PCSTR path,PHKEY out) {
    if (!out) return ERROR_INVALID_PARAMETER;
    *out = NULL;
    BORROW(acquire_key(h,path,out,0,0,0))
}
LONG WINAPI RegCreateKey(HKEY h,PCSTR path,PHKEY out) {
    if (!out) return ERROR_INVALID_PARAMETER;
    *out = NULL;
    BORROW(acquire_key(h,path,out,1,0,0))
}
LONG WINAPI RegOpenKeyEx(HKEY h,PCSTR path,DWORD flags,REGSAM rights,PHKEY out) {
    if (!out) return ERROR_INVALID_PARAMETER;
    *out = NULL;
    BORROW(acquire_key(h,path,out,2,flags,rights))
}
LONG WINAPI RegEnumKey(HKEY h,DWORD i,PSTR dst,DWORD cap) {
    if (!cap || h == HKEY_LOCAL_MACHINE) return ERROR_INVALID_HANDLE;
    BORROW(ntvdm_shadow_reg_enum_key(h,i,dst,cap))
}
LONG WINAPI RegDeleteKey(HKEY h,PCSTR path) {
    BORROW(ntvdm_shadow_reg_delete_key(h,path))
}
LONG WINAPI RegQueryValue(HKEY h,PCSTR path,PSTR dst,PLONG size) {
    BORROW(ntvdm_shadow_reg_query_value(h,path,dst,size))
}
LONG WINAPI RegQueryValueEx(HKEY h,PCSTR field,PDWORD r,PDWORD kind,PBYTE dst,PDWORD size) {
    BORROW(ntvdm_shadow_reg_query_value_ex(h,field,r,kind,dst,size))
}
LONG WINAPI RegSetValue(HKEY h,PCSTR path,DWORD kind,PCSTR text,DWORD n) {
    BORROW(ntvdm_shadow_reg_set_value(h,path,kind,text,text && kind == REG_SZ ? (DWORD)strlen(text)+1 : n))
}
LONG WINAPI RegSetValueEx(HKEY h,PCSTR field,DWORD r,DWORD kind,const BYTE *data,DWORD n) {
    BORROW(ntvdm_shadow_reg_set_value_ex(h,field,r,kind,data,n))
}
LONG WINAPI RegQueryInfoKey(HKEY h,PSTR cls,PDWORD len,PDWORD r,PDWORD subs,PDWORD width,
    PDWORD maxcls,PDWORD count,PDWORD chars,PDWORD bytes,PDWORD security,PFILETIME stamp) {
    BORROW(ntvdm_shadow_reg_query_info_key(h,cls,len,r,subs,width,maxcls,count,chars,bytes,security,stamp))
}
#undef BORROW
