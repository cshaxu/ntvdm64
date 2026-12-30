/* Test double for the Win32 file calls made by the guest path provider.
 * Real path resolution, locks, ANSI/OEM conversion and drive state remain
 * in production. Only the host namespace and handle contents are virtual. */
#include "mock_fs.h"
#include <wchar.h>
#include <stdlib.h>
#undef CloseHandle

typedef struct {
    WCHAR name[MAX_PATH];
    DWORD attributes, size;
    BYTE data[4096];
} item;
typedef struct {item *entry; DWORD access, share, flags;} stream;
static item entries[32];
static stream streams[16];
static SRWLOCK lock=SRWLOCK_INIT;

static item *lookup(PCWSTR path)
{
    for(size_t i=0;i<ARRAYSIZE(entries);i++)
        if(*entries[i].name && !_wcsicmp(path,entries[i].name))return &entries[i];
    return NULL;
}

static item *add(PCWSTR path,DWORD attributes)
{
    for(size_t i=0;i<ARRAYSIZE(entries);i++)if(!*entries[i].name){
        item *e=&entries[i];
        wcscpy_s(e->name,MAX_PATH,path);
        e->attributes=attributes;
        e->size=0;
        return e;
    }
    abort();
}

BOOL unit_directory(PCWSTR path,LPSECURITY_ATTRIBUTES sa)
{
    if(sa || lookup(path))return FALSE;
    add(path,FILE_ATTRIBUTE_DIRECTORY);
    return TRUE;
}

DWORD unit_attributes(PCWSTR path)
{
    AcquireSRWLockShared(&lock);
    item *e=lookup(path);
    DWORD attributes=e?e->attributes:INVALID_FILE_ATTRIBUTES;
    ReleaseSRWLockShared(&lock);
    if(!e)SetLastError(ERROR_PATH_NOT_FOUND);
    return attributes;
}

/* The unmapped provider sees the same external file that a mapped
 * search must exclude, even if the mapped root has disappeared. */
void unit_witness(PCWSTR path)
{
    add(path,FILE_ATTRIBUTE_NORMAL);
}
DWORD unit_search(PCWSTR dir,PCWSTR name,PCWSTR ext,DWORD cap,PWSTR out,PWSTR *part)
{
    if(!dir || ext || part || !lookup(name))return 0;
    return unit_short(name,out,cap);
}

BOOL unit_set(PCWSTR path,DWORD bits)
{
    item *e=lookup(path);
    if(e)e->attributes=bits;
    return e!=NULL;
}

HANDLE WINAPI unit_open(PCWSTR path,DWORD access,DWORD share,LPSECURITY_ATTRIBUTES sa,
    DWORD mode,DWORD flags,HANDLE tmpl)
{
    (void)flags;
    if(tmpl)abort();
    HANDLE result=INVALID_HANDLE_VALUE;
    AcquireSRWLockExclusive(&lock);
    item *e=lookup(path);
    if(e && mode==CREATE_NEW)SetLastError(ERROR_FILE_EXISTS);
    else if(!e && mode==OPEN_EXISTING)SetLastError(ERROR_FILE_NOT_FOUND);
    else {
        if(!e)e=add(path,FILE_ATTRIBUTE_NORMAL);
        if(mode==CREATE_ALWAYS)e->size=0;
        stream *free_slot=NULL;
        for(size_t i=0;i<ARRAYSIZE(streams);i++){
            stream *s=&streams[i];
            if(!s->entry)free_slot=s;
            if(s->entry==e && (((s->access&GENERIC_WRITE) && !(share&FILE_SHARE_WRITE)) ||
               ((access&GENERIC_READ) && !(s->share&FILE_SHARE_READ)))){
                SetLastError(ERROR_SHARING_VIOLATION);
                goto done;
            }
        }
        if(!free_slot)abort();
        *free_slot=(stream){e,access,share,sa && sa->bInheritHandle?HANDLE_FLAG_INHERIT:0};
        result=free_slot;
    }
done:
    ReleaseSRWLockExclusive(&lock);
    return result;
}

BOOL unit_close(HANDLE h)
{
    if((UINT_PTR)h<(UINT_PTR)streams || (UINT_PTR)h>=(UINT_PTR)(streams+ARRAYSIZE(streams)))
        return CloseHandle(h); /* Thread and event handles remain real. */
    AcquireSRWLockExclusive(&lock);
    stream *s=h;
    if(!s->entry)abort();
    s->entry=NULL;
    ReleaseSRWLockExclusive(&lock);
    return TRUE;
}
BOOL unit_inherit(HANDLE h,PDWORD flags)
{
    *flags=((stream *)h)->flags;
    return TRUE;
}
BOOL unit_read(HANDLE h,void *data,DWORD n,PDWORD got,LPOVERLAPPED ov)
{
    stream *s=h;
    if(ov || !(s->access&GENERIC_READ))return FALSE;
    *got=n<s->entry->size?n:s->entry->size;
    memcpy(data,s->entry->data,*got);
    return TRUE;
}
BOOL unit_write(HANDLE h,const void *data,DWORD n,PDWORD sent,LPOVERLAPPED ov)
{
    stream *s=h;
    if(ov || !(s->access&GENERIC_WRITE) || n>sizeof(s->entry->data))return FALSE;
    memcpy(s->entry->data,data,n);
    *sent=s->entry->size=n;
    return TRUE;
}

BOOL unit_remove(PCWSTR path)
{
    AcquireSRWLockExclusive(&lock);
    item *e=lookup(path);
    if(e && !(e->attributes&FILE_ATTRIBUTE_READONLY))*e->name=0;
    else {SetLastError(ERROR_ACCESS_DENIED);e=NULL;}
    ReleaseSRWLockExclusive(&lock);
    return e!=NULL;
}

BOOL unit_move(PCWSTR from,PCWSTR to,DWORD flags)
{
    AcquireSRWLockExclusive(&lock);
    BOOL ok=!flags && lookup(from) && !lookup(to);
    if(ok){
        size_t n=wcslen(from);
        for(size_t i=0;i<ARRAYSIZE(entries);i++){
            PWSTR name=entries[i].name;
            if(!_wcsnicmp(name,from,n) && (!name[n] || name[n]==L'\\')){
                WCHAR suffix[MAX_PATH];
                wcscpy_s(suffix,MAX_PATH,name+n);
                swprintf_s(name,MAX_PATH,L"%ls%ls",to,suffix);
            }
        }
    }
    ReleaseSRWLockExclusive(&lock);
    return ok;
}

DWORD unit_short(PCWSTR path,PWSTR result,DWORD cap)
{
    if(!lookup(path))return 0;
    DWORD n=(DWORD)wcslen(path);
    if(n>=cap)return n+1;
    wcscpy_s(result,cap,path);
    return n;
}

UINT unit_temp(PCWSTR path,PCWSTR prefix,UINT id,PWSTR result)
{
    static UINT nonce;
    if(unit_attributes(path)!=FILE_ATTRIBUTE_DIRECTORY)return 0;
    UINT value=id?id:++nonce;
    swprintf_s(result,MAX_PATH,L"%ls\\%.3ls%04x.tmp",path,prefix,value);
    if(!id)add(result,FILE_ATTRIBUTE_NORMAL);
    return value;
}

HANDLE unit_find(PCWSTR pattern,WIN32_FIND_DATAW *data)
{
    PCWSTR star=wcschr(pattern,L'*');
    if(!star)return INVALID_HANDLE_VALUE;
    size_t n=(size_t)(star-pattern);
    for(size_t i=0;i<ARRAYSIZE(entries);i++){
        PCWSTR path=entries[i].name;
        if(!_wcsnicmp(path,pattern,n) && wcsstr(path+n,star+1)){
            wcscpy_s(data->cFileName,MAX_PATH,path+n);
            return unit_open(path,GENERIC_READ,0,NULL,OPEN_EXISTING,0,NULL);
        }
    }
    return INVALID_HANDLE_VALUE;
}

/* Profile calls only need the Drives section. Preserve the signature
 * read and the exact multi-string boundary supplied to the parser. */
BOOL unit_profile(PCWSTR section,PCWSTR key,PCWSTR value,PCWSTR path)
{
    item *e=lookup(path);
    if(!e)e=add(path,FILE_ATTRIBUTE_NORMAL);
    if(wcscmp(section,L"Drives"))return FALSE;
    PWSTR data=(PWSTR)e->data;
    size_t offset=e->size/sizeof(WCHAR);
    int added=swprintf_s(data+offset,sizeof(e->data)/sizeof(WCHAR)-offset,L"%ls=%ls\r\n",key,value);
    if(added<0)return FALSE;
    e->size+=(DWORD)(added*sizeof(WCHAR));
    return TRUE;
}
DWORD unit_section(PCWSTR section,PWSTR result,DWORD cap,PCWSTR path)
{
    item *e=lookup(path);
    if(!e || wcscmp(section,L"Drives"))return 0;
    PCWSTR start=(PCWSTR)e->data,end=start+e->size/sizeof(WCHAR);
    DWORD used=0;
    while(start<end){
        PCWSTR next=start;
        while(next<end && *next!=L'\r')++next;
        if(next-start>1 && start[1]==L'='){
            DWORD n=(DWORD)(next-start);
            if(used+n+2>cap)abort();
            wmemcpy(result+used,start,n);
            used+=n;
            result[used++]=0;
        }
        start=next;
        while(start<end && (*start==L'\r'||*start==L'\n'))++start;
    }
    result[used]=0;
    return used;
}
BOOL unit_volume(PCWSTR path,PWSTR result,DWORD cap)
{
    return lookup(path) && !wcsncpy_s(result,cap,path,3);
}
BOOL unit_info(PCWSTR path,PWSTR volume,DWORD capacity,PDWORD serial,PDWORD max_len,PDWORD flags,PWSTR fs,DWORD len)
{
    if(volume || capacity || max_len || flags || fs || len || !serial || wcslen(path)!=3)return FALSE;
    *serial=123;
    return TRUE;
}
