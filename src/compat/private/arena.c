#include "compat/include/physical_mapping_host.h"
#include "compat/include/host_context.h"
#include "compat/include/mvdm_cpu_access.h"
#include "compat/include/nt_memory_win32.h"
#include <stdlib.h>
#pragma comment(lib,"OneCore.lib")

enum {PAGE_BYTES=4096,EMS_BYTES=16384,CONVENTIONAL=1<<20,FRAMES=CONVENTIONAL/EMS_BYTES};
#define INVALID_RANGE ((LONG)0xc000000d)
typedef struct guest_arena {
    HANDLE section;
    BYTE *start;
    ULONG bytes,ems,capacity;
    struct {ULONG offset; BOOL live;} view[FRAMES];
    BYTE **external;
} Space;

static Space *space(void)
{
    compat_host_context *ctx=compat_host_context_current();
    return ctx?ctx->physical_mapping:NULL;
}
static void release_space(void *owner)
{
    compat_host_context *ctx=owner;
    Space *s=ctx->physical_mapping;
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
    if(space())release_space(compat_host_context_current());
}
static BOOL attach(Space *s,ULONG at,ULONG offset,ULONG bytes)
{
    return MapViewOfFile3(s->section,GetCurrentProcess(),s->start+at,offset,bytes,
        MEM_REPLACE_PLACEHOLDER,PAGE_READWRITE,NULL,0)!=NULL;
}
void *mvdm_softpc_physical_arena_allocate(uint32_t bytes)
{
    compat_host_context *ctx=compat_host_context_current();
    if(!ctx || ctx->physical_mapping || bytes%PAGE_BYTES || bytes<0x110000)return NULL;
    Space *s=calloc(1,sizeof *s);
    if(!s)return NULL;
    ctx->physical_mapping=s;
    s->bytes=bytes;
    s->external=calloc(bytes/PAGE_BYTES,sizeof *s->external);
    if(!s->external)goto failed;
    s->section=CreateFileMappingW(INVALID_HANDLE_VALUE,NULL,PAGE_READWRITE,0,bytes,NULL);
    if(!s->section)goto failed;
    s->start=VirtualAlloc2(GetCurrentProcess(),NULL,bytes,MEM_RESERVE_PLACEHOLDER|MEM_RESERVE,PAGE_NOACCESS,NULL,0);
    if(!s->start)goto failed;
    for(unsigned i=0;i<FRAMES;i++){
        ULONG at=i*EMS_BYTES;
        if(!VirtualFree(s->start+at,EMS_BYTES,MEM_PRESERVE_PLACEHOLDER|MEM_RELEASE))goto failed;
        if(!attach(s,at,at,EMS_BYTES))goto failed;
        s->view[i].offset=at;
        s->view[i].live=TRUE;
    }
    if(attach(s,CONVENTIONAL,CONVENTIONAL,bytes-CONVENTIONAL) &&
       compat_host_context_register(ctx,release_space,ctx))return s->start;
failed:
    release_space(ctx);
    return NULL;
}
void *mvdm_softpc_physical_arena_initial_commit(void *base,uint32_t bytes)
{
    Space *s=space();
    return s && bytes<=s->bytes && base==s->start?base:NULL;
}
void VdmSetPhysRecStructs(ULONG host,ULONG guest,ULONG bytes)
{
    Space *s=space();
    if(!s || guest%PAGE_BYTES || guest>=s->bytes || s->bytes-guest<bytes)return;
    BYTE **pages=s->external+guest/PAGE_BYTES;
    BOOL native=(ULONG_PTR)(s->start+guest)==host;
    for(ULONG pos=0;pos<bytes;pos+=PAGE_BYTES)
        *pages++=native?NULL:(BYTE *)(ULONG_PTR)(host+pos);
}
int mvdm_softpc_physical_mapping_resolve(uint32_t addr,uint8_t **out)
{
    Space *s=space();
    *out=NULL;
    if(!s || addr>=s->bytes)return 0;
    BYTE *page=s->external[addr/PAGE_BYTES];
    if(page)*out=page+addr%PAGE_BYTES;
    return page!=NULL;
}
/* A decommitted frame keeps its source so that recommit restores the alias. */
static LONG remap(Space *s,ULONG i,ULONG offset,BOOL live)
{
    ULONG dest=i*EMS_BYTES;
    if(s->view[i].live && !UnmapViewOfFile2(GetCurrentProcess(),s->start+dest,MEM_PRESERVE_PLACEHOLDER))
        return INVALID_RANGE;
    if(live && !attach(s,dest,offset,EMS_BYTES)){
        s->view[i].live=attach(s,dest,s->view[i].offset,EMS_BYTES);
        if(!s->view[i].live)mvdm_cpu_access_current()->fatal_mapping_error(GetLastError());
        return INVALID_RANGE;
    }
    s->view[i].offset=offset;
    s->view[i].live=live;
    return 0;
}
LONG VdmMapDosMemory(ULONG dest,ULONG src,ULONG pages)
{
    Space *s=space();
    if(!s || pages!=4 || dest%4 || dest/4>=FRAMES || src>=s->bytes/PAGE_BYTES)return INVALID_RANGE;
    ULONG delta=src*PAGE_BYTES-s->ems;
    if(delta>=s->capacity || delta%EMS_BYTES)return INVALID_RANGE;
    return remap(s,dest/4,src*PAGE_BYTES,TRUE);
}
LONG VdmUnmapDosMemory(ULONG dest,ULONG pages)
{
    Space *s=space();
    if(!s || dest%4 || dest/4>=FRAMES || pages!=4)return INVALID_RANGE;
    return remap(s,dest/4,dest*PAGE_BYTES,TRUE);
}
int32_t mvdm_softpc_ems_pool_create(ULONG *base,uint32_t bytes)
{
    Space *s=space();
    if(!s || s->capacity || !base || !bytes || bytes%EMS_BYTES)return INVALID_RANGE;
    LONG rc=mvdm_cpu_access_current()->allocate_virtual_memory(base,bytes,FALSE);
    if(rc<0)return rc;
    s->ems=*base;
    s->capacity=bytes;
    ZeroMemory(s->start+s->ems,bytes);
    return 0;
}
void mvdm_softpc_ems_pool_destroy(uint32_t base)
{
    Space *s=space();
    if(s && s->capacity && s->ems==base){
        s->capacity=0;
        mvdm_cpu_access_current()->free_virtual_memory(base);
    }
}
static BOOL owns(Space *s,void *p){return s && (uintptr_t)p-(uintptr_t)s->start<s->bytes;}
static void *pages_in(Space *s,void *p,SIZE_T bytes,BOOL commit)
{
    uintptr_t mask=PAGE_BYTES-1,ptr=(uintptr_t)p;
    if(bytes && bytes<=UINTPTR_MAX-ptr && ptr+bytes<=UINTPTR_MAX-mask){
        ULONG first=(ULONG)((ptr&~mask)-(uintptr_t)s->start);
        SIZE_T end=((ptr+bytes+mask)&~mask)-(uintptr_t)s->start;
        if(end>s->bytes)return NULL;
        if(!s->capacity || end<=s->ems || first>=s->ems+s->capacity)return s->start+first;
        if(first>=s->ems && end<=s->ems+s->capacity && !((first-s->ems)%EMS_BYTES) && !((end-first)%EMS_BYTES)){
            for(unsigned i=0;i<FRAMES;i++){
                ULONG src=s->view[i].offset;
                if(src>=first && src<end && remap(s,i,src,commit))return NULL;
            }
            if(!commit)ZeroMemory(s->start+first,end-first);
            return s->start+first;
        }
    }
    SetLastError(ERROR_INVALID_PARAMETER);
    return NULL;
}
LPVOID WINAPI mvdm_nt_memory_virtual_alloc(LPVOID p,SIZE_T bytes,DWORD type,DWORD protection)
{
    Space *s=space();
    if(type==MEM_COMMIT && protection==PAGE_READWRITE && owns(s,p))return pages_in(s,p,bytes,TRUE);
    return VirtualAlloc(p,bytes,type,protection);
}
BOOL WINAPI mvdm_nt_memory_virtual_free(LPVOID p,SIZE_T bytes,DWORD type)
{
    Space *s=space();
    if(type==MEM_DECOMMIT && owns(s,p))return pages_in(s,p,bytes,FALSE)!=NULL;
    return VirtualFree(p,bytes,type);
}
