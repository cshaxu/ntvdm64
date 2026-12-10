/* Original EMS section mechanism bound to native placeholder views. */
#include "include/physical_mapping_host.h"
#include "include/nt_memory_win32.h"
#include "include/host_context.h"
#include "compat/include/mvdm_cpu_access.h"
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#ifndef MEM_RESERVE_PLACEHOLDER
#define MEM_RESERVE_PLACEHOLDER 0x40000
#define MEM_REPLACE_PLACEHOLDER 0x4000
#define MEM_PRESERVE_PLACEHOLDER 2
#define MEM_COALESCE_PLACEHOLDERS 1
#endif
#define EMS_WINDOW 16384u
#define LOW_MEMORY 1048576u
typedef PVOID (WINAPI *reserve_api)(HANDLE,PVOID,SIZE_T,ULONG,ULONG,PVOID,ULONG);
typedef PVOID (WINAPI *map_api)(HANDLE,HANDLE,PVOID,ULONG64,SIZE_T,ULONG,ULONG,PVOID,ULONG);
typedef BOOL (WINAPI *unmap_api)(HANDLE,PVOID,ULONG);
typedef struct physical_mapping_record {
    uintptr_t normal_base;
    uint32_t page_count, remapped_count;
    uint32_t *pages;
    HANDLE low_section, pool_section;
    HANDLE *page_handles;
    uint16_t frame_page[64];
    uint8_t *pool_view;
    uint32_t pool_guest, pool_bytes;
    map_api map;
    unmap_api unmap;
} physical_mapping_record;
static physical_mapping_record *owner_mapping(compat_host_context *owner) { return owner?owner->physical_mapping:NULL; }
__declspec(noreturn) static void mapping_error(DWORD error) {
    mvdm_cpu_access_current()->fatal_mapping_error(error);
    __assume(0); /* Immutable provider contract: composition does not return. */
}
/* Terminal cleanup follows the original best-effort release contract.
 * No retry/retirement state is retained. Unexpected errors remain observable. */
static void release_checked(BOOL success) {
    if(!success) OutputDebugStringA("EMS native resource release failed\n");
}
static void *commit_regions(void *address,uint32_t size) {
    void *native=VirtualAlloc(address,size,MEM_COMMIT,PAGE_READWRITE);
    if(native||GetLastError()!=ERROR_INVALID_ADDRESS)return native;
    uintptr_t first=(uintptr_t)address&~(uintptr_t)4095u;
    uintptr_t limit=((uintptr_t)address+size+4095u)&~(uintptr_t)4095u;
    uint8_t *at=(uint8_t *)first,*end=(uint8_t *)limit;
    if(limit<=first){SetLastError(ERROR_INVALID_ADDRESS);return 0;}
    while(at<end) { MEMORY_BASIC_INFORMATION q;uint8_t *next;
        if(!VirtualQuery(at,&q,sizeof q))return NULL;
        next=(uint8_t *)q.BaseAddress+q.RegionSize;if(next>end)next=end;
        if(q.State==MEM_FREE||next<=at||VirtualAlloc(at,next-at,MEM_COMMIT,PAGE_READWRITE)!=at)return NULL;
        at=next;
    }return (void *)first;
}
static int decommit_regions(void *address,uint32_t size) {
    if(VirtualFree(address,size,MEM_DECOMMIT))return 1;
    if(GetLastError()!=ERROR_INVALID_PARAMETER)return 0;
    uintptr_t first=(uintptr_t)address&~(uintptr_t)4095u;
    uintptr_t limit=((uintptr_t)address+size+4095u)&~(uintptr_t)4095u;
    uint8_t *at=(uint8_t *)first,*end=(uint8_t *)limit;
    if(limit<=first){SetLastError(ERROR_INVALID_ADDRESS);return 0;}
    while(at<end) { MEMORY_BASIC_INFORMATION q;uint8_t *next;
        if(!VirtualQuery(at,&q,sizeof q))return 0;
        next=(uint8_t *)q.BaseAddress+q.RegionSize;if(next>end)next=end;
        if(q.State==MEM_FREE||next<=at||!VirtualFree(at,next-at,MEM_DECOMMIT))return 0;
        at=next;
    }return 1;
}
static void restore_private(uint8_t *view,uint32_t size,uint32_t parts) {
    reserve_api reserve=(reserve_api)GetProcAddress(GetModuleHandleW(L"kernelbase.dll"),"VirtualAlloc2");
    if(parts>1&&!VirtualFree(view,size,MEM_RELEASE|MEM_COALESCE_PLACEHOLDERS))mapping_error(GetLastError());
    if(reserve(GetCurrentProcess(),view,size,MEM_RESERVE|MEM_REPLACE_PLACEHOLDER,PAGE_READWRITE,NULL,0)!=view)mapping_error(GetLastError());
}
static void release_pool(physical_mapping_record *record);
static void release_owner(void *context) {
    compat_host_context *owner=(compat_host_context *)context;
    physical_mapping_record *record=owner->physical_mapping;
    uint32_t i;uint8_t *base;
    owner->physical_mapping=NULL;
    if(!record)return;
    base=(uint8_t *)record->normal_base;
    if(record->pool_view)release_pool(record);
    for(i=0;i<LOW_MEMORY;i+=EMS_WINDOW) {
        uint8_t *window=base+i;
        if(!record->unmap(GetCurrentProcess(),window,MEM_PRESERVE_PLACEHOLDER)) {
            MEMORY_BASIC_INFORMATION info;
            release_checked(VirtualQuery(window,&info,sizeof info)!=0 &&
                info.State==MEM_RESERVE && info.AllocationBase==window && info.RegionSize==EMS_WINDOW);
        }
    }
    release_checked(CloseHandle(record->low_section));
    {uint8_t *at=base+LOW_MEMORY,*end=base+((size_t)record->page_count<<12);
      while(at<end){MEMORY_BASIC_INFORMATION q;uint8_t *next;
        if(!VirtualQuery(at,&q,sizeof q))break;
        next=(uint8_t *)q.BaseAddress+q.RegionSize;if(next<=at)break;
        if(q.State!=MEM_FREE)release_checked(VirtualFree(q.AllocationBase,0,MEM_RELEASE));at=next;
      }}
    release_checked(VirtualFree(base,LOW_MEMORY,MEM_RELEASE|MEM_COALESCE_PLACEHOLDERS));
    release_checked(VirtualFree(base,0,MEM_RELEASE));
    free(record->pages);free(record);
}
void mvdm_softpc_physical_mapping_release(void) {
    compat_host_context *owner=compat_host_context_current();
    if(owner)release_owner(owner);
}
void *mvdm_softpc_physical_arena_allocate(uint32_t size) {
    compat_host_context *owner=compat_host_context_current();
    physical_mapping_record *record=NULL;
    HMODULE kernel=GetModuleHandleW(L"kernelbase.dll");
    reserve_api reserve;map_api map;unmap_api unmap;
    uint8_t *base=NULL;HANDLE section=NULL;uint32_t i,mapped=0,parts=1;
    int split=0;DWORD error;
    if(!compat_host_context_valid(owner)||owner->physical_mapping||size<=LOW_MEMORY||(size&4095u))return NULL;
    reserve=(reserve_api)GetProcAddress(kernel,"VirtualAlloc2");
    map=(map_api)GetProcAddress(kernel,"MapViewOfFile3");
    unmap=(unmap_api)GetProcAddress(kernel,"UnmapViewOfFile2");
    if(!reserve||!map||!unmap){SetLastError(ERROR_CALL_NOT_IMPLEMENTED);return NULL;}
    record=(physical_mapping_record *)calloc(1,sizeof *record);
    if(!record)return NULL;
    record->pages=(uint32_t *)calloc(size>>12,sizeof(uint32_t));
    if(!record->pages)goto failed;
    base=(uint8_t *)reserve(GetCurrentProcess(),NULL,size,MEM_RESERVE|MEM_RESERVE_PLACEHOLDER,PAGE_NOACCESS,NULL,0);
    if(!base)goto failed;
    if(!VirtualFree(base,LOW_MEMORY,MEM_RELEASE|MEM_PRESERVE_PLACEHOLDER))goto failed;
    split=1;
    if(reserve(GetCurrentProcess(),base+LOW_MEMORY,size-LOW_MEMORY,MEM_RESERVE|MEM_REPLACE_PLACEHOLDER,PAGE_READWRITE,NULL,0)!=base+LOW_MEMORY)goto failed;
    section=CreateFileMappingW(INVALID_HANDLE_VALUE,NULL,PAGE_READWRITE,0,LOW_MEMORY,NULL);
    if(!section)goto failed;
    for(i=0;i<LOW_MEMORY;i+=EMS_WINDOW) {
        if(i+EMS_WINDOW<LOW_MEMORY){if(!VirtualFree(base+i,EMS_WINDOW,MEM_RELEASE|MEM_PRESERVE_PLACEHOLDER))goto failed;++parts;}
        if(map(section,GetCurrentProcess(),base+i,i,EMS_WINDOW,MEM_REPLACE_PLACEHOLDER,PAGE_READWRITE,NULL,0)!=base+i)goto failed;
        ++mapped;
    }
    record->normal_base=(uintptr_t)base;record->page_count=size>>12;
    record->low_section=section;record->map=map;record->unmap=unmap;
    memset(record->frame_page,0xff,sizeof record->frame_page);
    if(!compat_host_context_register(owner,release_owner,owner))goto failed;
    owner->physical_mapping=record;return base;
failed:
    error=GetLastError();
    for(i=0;i<mapped;i++)release_checked(unmap(GetCurrentProcess(),base+i*EMS_WINDOW,MEM_PRESERVE_PLACEHOLDER));
    if(section)release_checked(CloseHandle(section));
    if(base){if(split){for(i=0;i<parts;i++)release_checked(VirtualFree(base+i*EMS_WINDOW,0,MEM_RELEASE));release_checked(VirtualFree(base+LOW_MEMORY,0,MEM_RELEASE));}else release_checked(VirtualFree(base,0,MEM_RELEASE));}
    free(record->pages);free(record);SetLastError(error);return NULL;
}
void *mvdm_softpc_physical_arena_initial_commit(void *base,uint32_t size) {
    physical_mapping_record *record=owner_mapping(compat_host_context_current());
    if(!record || record->normal_base!=(uintptr_t)base || size<LOW_MEMORY || size>((uint64_t)record->page_count<<12))return NULL;
    /* Installed RAM outlives logical XMS allocations and guest OS handoffs. */
    size=record->page_count*4096u;
    return VirtualAlloc((uint8_t *)base+LOW_MEMORY,size-LOW_MEMORY,MEM_COMMIT,PAGE_READWRITE)?base:NULL;
}

/* Resource existence is the only committed-page state. */
static void release_pool(physical_mapping_record *r) {
    uint32_t p, count=r->pool_bytes/EMS_WINDOW;
    for(p=0;p<count;p++) if(r->page_handles[p]) {
        release_checked(r->unmap(GetCurrentProcess(),r->pool_view+p*EMS_WINDOW,MEM_PRESERVE_PLACEHOLDER));
        release_checked(CloseHandle(r->page_handles[p]));
    }
    restore_private(r->pool_view,r->pool_bytes,count);
    release_checked(CloseHandle(r->pool_section));free(r->page_handles);
    r->page_handles=NULL;r->pool_view=NULL;r->pool_section=NULL;r->pool_bytes=0;r->pool_guest=0;
}
int32_t mvdm_softpc_ems_pool_create(unsigned long *guest_address,uint32_t size) {
    physical_mapping_record *r=owner_mapping(compat_host_context_current());
    uint8_t *view,*at,*end;HANDLE holder,*pages;ULONG guest=0;uint32_t p,parts=0,converted=0;LONG status;
    if(!r||!guest_address||!size||size>32u*LOW_MEMORY||(size&(EMS_WINDOW-1))||r->pool_view)return (int32_t)0xc000000du;
    pages=(HANDLE *)calloc(size/EMS_WINDOW,sizeof(HANDLE));if(!pages)return (int32_t)0xc0000017u;
    holder=CreateFileMappingW(INVALID_HANDLE_VALUE,NULL,PAGE_READWRITE,0,EMS_WINDOW,NULL);
    if(!holder){free(pages);return (int32_t)0xc0000017u;}
    status=mvdm_cpu_access_current()->allocate_virtual_memory(&guest,size,FALSE);
    if(status<0){CloseHandle(holder);free(pages);return status;}
    view=(uint8_t *)r->normal_base+guest;at=view;end=view+size;
    if(!decommit_regions(view,size))goto failed;
    while(at<end) { MEMORY_BASIC_INFORMATION q;uint8_t *next;
        if(!VirtualQuery(at,&q,sizeof q))goto failed;
        next=(uint8_t *)q.BaseAddress+q.RegionSize;if(next>end)next=end;
        if(q.State!=MEM_RESERVE||next<=at||!VirtualFree(at,next-at,MEM_RELEASE|MEM_PRESERVE_PLACEHOLDER))goto failed;
        ++parts;converted+=(uint32_t)(next-at);at=next;
    }
    if(parts>1&&!VirtualFree(view,size,MEM_RELEASE|MEM_COALESCE_PLACEHOLDERS))goto failed;
    parts=1;
    for(p=0;p+EMS_WINDOW<size;p+=EMS_WINDOW){
        if(!VirtualFree(view+p,EMS_WINDOW,MEM_RELEASE|MEM_PRESERVE_PLACEHOLDER))goto failed;
        ++parts;
    }
    r->pool_view=view;r->pool_bytes=size;r->pool_guest=guest;r->pool_section=holder;r->page_handles=pages;
    *guest_address=guest;return 0;
failed:
    if(converted)restore_private(view,converted,parts);
    if(!commit_regions(view,size))mapping_error(GetLastError());
    if(mvdm_cpu_access_current()->free_virtual_memory(guest)<0)mapping_error(ERROR_INVALID_ADDRESS);
    CloseHandle(holder);free(pages);return (int32_t)0xc0000017u;
}
static void map_page(physical_mapping_record *r,HANDLE section,uint8_t *target,uint32_t offset) {
    if(r->map(section,GetCurrentProcess(),target,offset,EMS_WINDOW,MEM_REPLACE_PLACEHOLDER,PAGE_READWRITE,NULL,0)!=target)mapping_error(GetLastError());
}
void *mvdm_softpc_physical_commit(void *address,uint32_t size) {
    physical_mapping_record *r=owner_mapping(compat_host_context_current());
    uintptr_t start=r?r->normal_base+r->pool_guest:0, at=(uintptr_t)address;uint32_t p,f;HANDLE h;
    if(!r||!r->pool_view||at<start||at-start>=r->pool_bytes)return commit_regions(address,size);
    if(size!=EMS_WINDOW||((at-start)&(EMS_WINDOW-1))){SetLastError(ERROR_INVALID_PARAMETER);return NULL;}
    p=(uint32_t)(at-start)/EMS_WINDOW;if(r->page_handles[p])return address;
    h=CreateFileMappingW(INVALID_HANDLE_VALUE,NULL,PAGE_READWRITE,0,EMS_WINDOW,NULL);if(!h)return NULL;
    map_page(r,h,r->pool_view+p*EMS_WINDOW,0);
    r->page_handles[p]=h;
    for(f=0;f<64;f++)if(r->frame_page[f]==p)map_page(r,h,(uint8_t *)r->normal_base+f*EMS_WINDOW,0);
    return address;
}
int mvdm_softpc_physical_decommit(void *address,uint32_t size) {
    physical_mapping_record *r=owner_mapping(compat_host_context_current());
    uintptr_t start=r?r->normal_base+r->pool_guest:0,at=(uintptr_t)address;uint32_t p,f;
    if(!r||!r->pool_view||at<start||at-start>=r->pool_bytes) {
        if(r && size && at>=r->normal_base &&
           (uint64_t)(at-r->normal_base)+size<=((uint64_t)r->page_count<<12)) {
            if(r->pool_view && at<start && (uint64_t)at+size>start) {
                SetLastError(ERROR_INVALID_PARAMETER);return 0;
            }
            /* Release the manager's allocation, not the machine's RAM. */
            return 1;
        }
        return decommit_regions(address,size);
    }
    if(size!=EMS_WINDOW||((at-start)&(EMS_WINDOW-1))){SetLastError(ERROR_INVALID_PARAMETER);return 0;}
    p=(uint32_t)(at-start)/EMS_WINDOW;if(!r->page_handles[p])return 1;
    for(f=0;f<64;f++)if(r->frame_page[f]==p)if(!r->unmap(GetCurrentProcess(),(uint8_t *)r->normal_base+f*EMS_WINDOW,MEM_PRESERVE_PLACEHOLDER))mapping_error(GetLastError());
    if(!r->unmap(GetCurrentProcess(),r->pool_view+p*EMS_WINDOW,MEM_PRESERVE_PLACEHOLDER))mapping_error(GetLastError());
    release_checked(CloseHandle(r->page_handles[p]));r->page_handles[p]=NULL;return 1;
}
static int32_t bind_window(physical_mapping_record *r,uint32_t f,uint16_t p) {
    uint16_t old=r->frame_page[f];uint8_t *target=(uint8_t *)r->normal_base+f*EMS_WINDOW;
    if(old==65535||r->page_handles[old])if(!r->unmap(GetCurrentProcess(),target,MEM_PRESERVE_PLACEHOLDER))mapping_error(GetLastError());
    if(p==65535){map_page(r,f<40?r->low_section:r->pool_section,target,f<40?f*EMS_WINDOW:0);}
    else if(r->page_handles[p])map_page(r,r->page_handles[p],target,0);
    r->frame_page[f]=p;return 0;
}
int32_t VdmMapDosMemory(uint32_t destination,uint32_t source,uint32_t count) {
    physical_mapping_record *r=owner_mapping(compat_host_context_current());uint32_t offset;
    if(!r||!r->pool_view||count!=4||(destination&3)||destination>252||source<r->pool_guest/4096)return (int32_t)0xc000000du;
    offset=source-r->pool_guest/4096;
    if((offset&3)||offset>=r->pool_bytes/4096)return (int32_t)0xc000000du;
    return bind_window(r,destination/4,(uint16_t)(offset/4));
}
int32_t VdmUnmapDosMemory(uint32_t destination,uint32_t count) {
    physical_mapping_record *r=owner_mapping(compat_host_context_current());
    if(!r||!r->pool_view||count!=4||(destination&3)||destination>252)return (int32_t)0xc000000du;
    return bind_window(r,destination/4,65535);
}
void mvdm_softpc_ems_pool_destroy(uint32_t guest_address) {
    physical_mapping_record *r=owner_mapping(compat_host_context_current());uint32_t f,bytes;
    if(!r||!r->pool_view)return;
    if(guest_address!=r->pool_guest)mapping_error(ERROR_INVALID_ADDRESS);
    /* Preserve existing live views; fill absent retired views before dropping associations. */
    for(f=0;f<64;f++)if(r->frame_page[f]!=65535&&!r->page_handles[r->frame_page[f]])map_page(r,r->pool_section,(uint8_t *)r->normal_base+f*EMS_WINDOW,0);
    bytes=r->pool_bytes; memset(r->frame_page,0xff,sizeof r->frame_page);release_pool(r);
    if(!commit_regions((uint8_t *)r->normal_base+guest_address,bytes))mapping_error(GetLastError());
    if(mvdm_cpu_access_current()->free_virtual_memory(guest_address)<0)mapping_error(ERROR_INVALID_ADDRESS);
}

static int resolve_for_owner(compat_host_context *owner, uint32_t intel_address,
    uint8_t **host_byte_out)
{
    physical_mapping_record *record = owner_mapping(owner);
    uint8_t *result = NULL;
    if (host_byte_out == NULL) return 0;
    if (record != NULL && record->remapped_count != 0 &&
        (intel_address >> 12) < record->page_count) {
        uint32_t host = record->pages[intel_address >> 12];
        if (host != 0)
            result = (uint8_t *)((uintptr_t)host + (intel_address & 4095u));
    }
    *host_byte_out = result;
    return result != NULL;
}

int mvdm_softpc_physical_mapping_resolve(uint32_t address,uint8_t **host) {
    return resolve_for_owner(compat_host_context_current(),address,host);
}
void VdmSetPhysRecStructs(uint32_t host_address, uint32_t intel_address,
    uint32_t byte_count)
{
    physical_mapping_record *record = owner_mapping(compat_host_context_current());
    uint32_t first = intel_address >> 12, count = byte_count >> 12, i;
    int normal;
    uint32_t remapped;

    if (record == NULL || host_address == 0 || (intel_address & 4095u) ||
        (byte_count & 4095u) || count == 0 || first >= record->page_count ||
        count > record->page_count - first ||
        byte_count - 1u > UINT32_MAX - host_address) return;
    normal = (uintptr_t)host_address == record->normal_base + intel_address;
    remapped = record->remapped_count;
    for (i = 0; i < count; ++i) {
        uint32_t replacement = normal ? 0 : host_address + (i << 12);
        remapped -= record->pages[first + i] != 0;
        remapped += replacement != 0;
        record->pages[first + i] = replacement;
    }
    record->remapped_count = remapped;
}

/* nt_mem-only Win32 binding. Header storage retains native allocation. */
static int owned_guest_range(physical_mapping_record *r,void *address,SIZE_T size) {
    uintptr_t at=(uintptr_t)address;uint64_t offset;
    if(!r||!size||at<r->normal_base)return 0;
    offset=at-r->normal_base;return offset<((uint64_t)r->page_count<<12)&&size<=((uint64_t)r->page_count<<12)-offset;
}
LPVOID WINAPI mvdm_nt_memory_virtual_alloc(LPVOID address,SIZE_T size,DWORD type,DWORD protection) {
    if(type==MEM_COMMIT&&protection==PAGE_READWRITE&&owned_guest_range(owner_mapping(compat_host_context_current()),address,size))
        return mvdm_softpc_physical_commit(address,(uint32_t)size);
    return VirtualAlloc(address,size,type,protection);
}
BOOL WINAPI mvdm_nt_memory_virtual_free(LPVOID address,SIZE_T size,DWORD type) {
    if(type==MEM_DECOMMIT&&owned_guest_range(owner_mapping(compat_host_context_current()),address,size))
        return mvdm_softpc_physical_decommit(address,(uint32_t)size);
    return VirtualFree(address,size,type);
}
