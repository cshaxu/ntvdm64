#include "compat/include/physical_mapping_host.h"
#include "compat/include/host_context.h"
#include "compat/guest-memory/mvdm_cpu_access_interface.h"
#include "compat/runtime/nt_memory_win32_interface.h"
#include <stdlib.h>
#pragma comment(lib,"OneCore.lib")

enum {COMPAT_GUEST_MEMORY_PAGE_BYTES=4096,COMPAT_GUEST_MEMORY_EMS_BYTES=16384,COMPAT_GUEST_MEMORY_CONVENTIONAL=1<<20,COMPAT_GUEST_MEMORY_FRAMES=COMPAT_GUEST_MEMORY_CONVENTIONAL/COMPAT_GUEST_MEMORY_EMS_BYTES};
#define COMPAT_GUEST_MEMORY_INVALID_RANGE ((LONG)0xc000000d)
typedef struct compat_guest_memory_guest_arena {
    HANDLE section;
    BYTE *start;
    ULONG bytes,ems,capacity;
    struct {ULONG offset; BOOL live;} view[COMPAT_GUEST_MEMORY_FRAMES];
    BYTE **external;
} compat_guest_memory_space;

static compat_guest_memory_space *compat_guest_memory_space_fn(void)
{
    compat_host_context *ctx=compat_host_context_current();
    return ctx?ctx->physical_mapping:NULL;
}
static void compat_guest_memory_release_space(void *owner)
{
    compat_host_context *ctx=owner;
    compat_guest_memory_space *s=ctx->physical_mapping;
    if(!s)return;
    ctx->physical_mapping=NULL;
    if(s->start){
        BYTE *p=s->start;
        MEMORY_BASIC_INFORMATION region;
        while(p<s->start+s->bytes && VirtualQuery(p,&region,sizeof region)){
            if(region.Type==MEM_MAPPED)UnmapViewOfFile(p);
            else if(region.State==MEM_RESERVE)VirtualFree(p,0,MEM_RELEASE);
            p+=region.RegionSize;
        }
    }
    if(s->section)CloseHandle(s->section);
    free(s->external);
    free(s);
}
void mvdm_softpc_physical_mapping_release(void)
{
    if(compat_guest_memory_space_fn())compat_guest_memory_release_space(compat_host_context_current());
}
static BOOL compat_guest_memory_attach(compat_guest_memory_space *s,ULONG at,ULONG offset,ULONG bytes)
{
    return MapViewOfFile3(s->section,GetCurrentProcess(),s->start+at,offset,bytes,
        MEM_REPLACE_PLACEHOLDER,PAGE_READWRITE,NULL,0)!=NULL;
}
void *mvdm_softpc_physical_arena_allocate(uint32_t bytes)
{
    compat_host_context *ctx=compat_host_context_current();
    if(!ctx || ctx->physical_mapping || bytes%COMPAT_GUEST_MEMORY_PAGE_BYTES || bytes<0x110000)return NULL;
    compat_guest_memory_space *s=calloc(1,sizeof *s);
    if(!s)return NULL;
    ctx->physical_mapping=s;
    s->bytes=bytes;
    s->external=calloc(bytes/COMPAT_GUEST_MEMORY_PAGE_BYTES,sizeof *s->external);
    if(!s->external)goto failed;
    s->section=CreateFileMappingW(INVALID_HANDLE_VALUE,NULL,PAGE_READWRITE,0,bytes,NULL);
    if(!s->section)goto failed;
    s->start=VirtualAlloc2(GetCurrentProcess(),NULL,bytes,MEM_RESERVE_PLACEHOLDER|MEM_RESERVE,PAGE_NOACCESS,NULL,0);
    if(!s->start)goto failed;
    for(unsigned i=0;i<COMPAT_GUEST_MEMORY_FRAMES;i++){
        ULONG at=i*COMPAT_GUEST_MEMORY_EMS_BYTES;
        if(!VirtualFree(s->start+at,COMPAT_GUEST_MEMORY_EMS_BYTES,MEM_PRESERVE_PLACEHOLDER|MEM_RELEASE))goto failed;
        if(!compat_guest_memory_attach(s,at,at,COMPAT_GUEST_MEMORY_EMS_BYTES))goto failed;
        s->view[i].offset=at;
        s->view[i].live=TRUE;
    }
    if(compat_guest_memory_attach(s,COMPAT_GUEST_MEMORY_CONVENTIONAL,COMPAT_GUEST_MEMORY_CONVENTIONAL,bytes-COMPAT_GUEST_MEMORY_CONVENTIONAL) &&
       compat_worker_host_context_register(ctx,compat_guest_memory_release_space,ctx))return s->start;
failed:
    compat_guest_memory_release_space(ctx);
    return NULL;
}
void *mvdm_softpc_physical_arena_initial_commit(void *base,uint32_t bytes)
{
    compat_guest_memory_space *s=compat_guest_memory_space_fn();
    return s && bytes<=s->bytes && base==s->start?base:NULL;
}
void VdmSetPhysRecStructs(ULONG host,ULONG guest,ULONG bytes)
{
    compat_guest_memory_space *s=compat_guest_memory_space_fn();
    if(!s || guest%COMPAT_GUEST_MEMORY_PAGE_BYTES || guest>=s->bytes || s->bytes-guest<bytes)return;
    BYTE **pages=s->external+guest/COMPAT_GUEST_MEMORY_PAGE_BYTES;
    BOOL native=(ULONG_PTR)(s->start+guest)==host;
    for(ULONG pos=0;pos<bytes;pos+=COMPAT_GUEST_MEMORY_PAGE_BYTES)
        *pages++=native?NULL:(BYTE *)(ULONG_PTR)(host+pos);
}
int mvdm_softpc_physical_mapping_resolve(uint32_t addr,uint8_t **out)
{
    compat_guest_memory_space *s=compat_guest_memory_space_fn();
    *out=NULL;
    if(!s || addr>=s->bytes)return 0;
    BYTE *page=s->external[addr/COMPAT_GUEST_MEMORY_PAGE_BYTES];
    if(page)*out=page+addr%COMPAT_GUEST_MEMORY_PAGE_BYTES;
    return page!=NULL;
}
/* A decommitted frame keeps its source so that recommit restores the alias. */
static LONG compat_guest_memory_remap(compat_guest_memory_space *s,ULONG i,ULONG offset,BOOL live)
{
    ULONG dest=i*COMPAT_GUEST_MEMORY_EMS_BYTES;
    if(s->view[i].live && !UnmapViewOfFile2(GetCurrentProcess(),s->start+dest,MEM_PRESERVE_PLACEHOLDER))
        return COMPAT_GUEST_MEMORY_INVALID_RANGE;
    if(live && !compat_guest_memory_attach(s,dest,offset,COMPAT_GUEST_MEMORY_EMS_BYTES)){
        s->view[i].live=compat_guest_memory_attach(s,dest,s->view[i].offset,COMPAT_GUEST_MEMORY_EMS_BYTES);
        if(!s->view[i].live)compat_guest_memory_cpu_access_current()->fatal_mapping_error(GetLastError());
        return COMPAT_GUEST_MEMORY_INVALID_RANGE;
    }
    s->view[i].offset=offset;
    s->view[i].live=live;
    return 0;
}
LONG VdmMapDosMemory(ULONG dest,ULONG src,ULONG pages)
{
    compat_guest_memory_space *s=compat_guest_memory_space_fn();
    if(!s || pages!=4 || dest%4 || dest/4>=COMPAT_GUEST_MEMORY_FRAMES || src>=s->bytes/COMPAT_GUEST_MEMORY_PAGE_BYTES)return COMPAT_GUEST_MEMORY_INVALID_RANGE;
    ULONG delta=src*COMPAT_GUEST_MEMORY_PAGE_BYTES-s->ems;
    if(delta>=s->capacity || delta%COMPAT_GUEST_MEMORY_EMS_BYTES)return COMPAT_GUEST_MEMORY_INVALID_RANGE;
    return compat_guest_memory_remap(s,dest/4,src*COMPAT_GUEST_MEMORY_PAGE_BYTES,TRUE);
}
LONG VdmUnmapDosMemory(ULONG dest,ULONG pages)
{
    compat_guest_memory_space *s=compat_guest_memory_space_fn();
    if(!s || dest%4 || dest/4>=COMPAT_GUEST_MEMORY_FRAMES || pages!=4)return COMPAT_GUEST_MEMORY_INVALID_RANGE;
    return compat_guest_memory_remap(s,dest/4,dest*COMPAT_GUEST_MEMORY_PAGE_BYTES,TRUE);
}
int32_t mvdm_softpc_ems_pool_create(ULONG *base,uint32_t bytes)
{
    compat_guest_memory_space *s=compat_guest_memory_space_fn();
    if(!s || s->capacity || !base || !bytes || bytes%COMPAT_GUEST_MEMORY_EMS_BYTES)return COMPAT_GUEST_MEMORY_INVALID_RANGE;
    LONG rc=compat_guest_memory_cpu_access_current()->allocate_virtual_memory(base,bytes,FALSE);
    if(rc<0)return rc;
    s->ems=*base;
    s->capacity=bytes;
    ZeroMemory(s->start+s->ems,bytes);
    return 0;
}
void mvdm_softpc_ems_pool_destroy(uint32_t base)
{
    compat_guest_memory_space *s=compat_guest_memory_space_fn();
    if(s && s->capacity && s->ems==base){
        s->capacity=0;
        compat_guest_memory_cpu_access_current()->free_virtual_memory(base);
    }
}
static BOOL compat_guest_memory_owns(compat_guest_memory_space *s,void *p){return s && (uintptr_t)p-(uintptr_t)s->start<s->bytes;}
static void *compat_guest_memory_pages_in(compat_guest_memory_space *s,void *p,SIZE_T bytes,BOOL commit)
{
    uintptr_t mask=COMPAT_GUEST_MEMORY_PAGE_BYTES-1,ptr=(uintptr_t)p;
    if(bytes && bytes<=UINTPTR_MAX-ptr && ptr+bytes<=UINTPTR_MAX-mask){
        ULONG first=(ULONG)((ptr&~mask)-(uintptr_t)s->start);
        SIZE_T end=((ptr+bytes+mask)&~mask)-(uintptr_t)s->start;
        if(end>s->bytes)return NULL;
        if(!s->capacity || end<=s->ems || first>=s->ems+s->capacity)return s->start+first;
        if(first>=s->ems && end<=s->ems+s->capacity && !((first-s->ems)%COMPAT_GUEST_MEMORY_EMS_BYTES) && !((end-first)%COMPAT_GUEST_MEMORY_EMS_BYTES)){
            for(unsigned i=0;i<COMPAT_GUEST_MEMORY_FRAMES;i++){
                ULONG src=s->view[i].offset;
                if(src>=first && src<end && compat_guest_memory_remap(s,i,src,commit))return NULL;
            }
            if(!commit)ZeroMemory(s->start+first,end-first);
            return s->start+first;
        }
    }
    SetLastError(ERROR_INVALID_PARAMETER);
    return NULL;
}
LPVOID WINAPI compat_runtime_nt_memory_virtual_alloc(LPVOID p,SIZE_T bytes,DWORD type,DWORD protection)
{
    compat_guest_memory_space *s=compat_guest_memory_space_fn();
    if(type==MEM_COMMIT && protection==PAGE_READWRITE && compat_guest_memory_owns(s,p))return compat_guest_memory_pages_in(s,p,bytes,TRUE);
    return VirtualAlloc(p,bytes,type,protection);
}
BOOL WINAPI compat_runtime_nt_memory_virtual_free(LPVOID p,SIZE_T bytes,DWORD type)
{
    compat_guest_memory_space *s=compat_guest_memory_space_fn();
    if(type==MEM_DECOMMIT && compat_guest_memory_owns(s,p))return compat_guest_memory_pages_in(s,p,bytes,FALSE)!=NULL;
    return VirtualFree(p,bytes,type);
}
