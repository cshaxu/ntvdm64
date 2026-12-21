#include <windows.h>
#include <stdlib.h>
#include "compat/include/host_context.h"
#include "compat/include/physical_mapping_host.h"
#include "compat/include/mvdm_cpu_access.h"
#pragma comment(lib,"OneCore.lib")

enum { page=4096,frame=4*page,low=1024*1024,slots=low/frame };
typedef struct guest_arena {
    BYTE *base, **external;
    HANDLE section;
    ULONG size,pool,length;
    ULONG alias[slots];
    BYTE mapped[slots];
} arena;
static arena *current(void)
{
    compat_host_context *h=compat_host_context_current();
    return h?h->physical_mapping:NULL;
}
static void dispose(void *opaque)
{
    compat_host_context *h=opaque;
    arena *a=h->physical_mapping;
    if(!a)return;
    h->physical_mapping=NULL;
    if(a->base) {
        for(ULONG offset=0;offset<a->size;) {
            MEMORY_BASIC_INFORMATION info;
            BYTE *p=a->base+offset;
            if(!VirtualQuery(p,&info,sizeof(info)))break;
            offset+=info.RegionSize;
            if(info.Type==MEM_MAPPED)UnmapViewOfFile(p);
            else if(info.State==MEM_RESERVE)VirtualFree(p,0,MEM_RELEASE);
        }
    }
    if(a->section)CloseHandle(a->section);
    free(a->external);
    free(a);
}
void mvdm_softpc_physical_mapping_release(void)
{
    if(current())dispose(compat_host_context_current());
}
static void *map(arena *a,ULONG where,ULONG from,ULONG size)
{
    return MapViewOfFile3(a->section,GetCurrentProcess(),a->base+where,from,size,
        MEM_REPLACE_PLACEHOLDER,PAGE_READWRITE,NULL,0);
}
void *mvdm_softpc_physical_arena_allocate(uint32_t size)
{
    compat_host_context *h=compat_host_context_current();
    if(!h || h->physical_mapping || size<0x110000 || size%page)return NULL;
    arena *a=calloc(1,sizeof(*a));
    if(!a)return NULL;
    h->physical_mapping=a;
    a->size=size;
    a->external=calloc(size/page,sizeof(BYTE *));
    if(!a->external)goto fail;
    a->section=CreateFileMappingW(INVALID_HANDLE_VALUE,NULL,PAGE_READWRITE,0,size,NULL);
    if(!a->section)goto fail;
    a->base=VirtualAlloc2(GetCurrentProcess(),NULL,size,MEM_RESERVE|MEM_RESERVE_PLACEHOLDER,PAGE_NOACCESS,NULL,0);
    if(!a->base)goto fail;
    for(unsigned i=0;i<slots;i++) {
        ULONG offset=i*frame;
        if(!VirtualFree(a->base+offset,frame,MEM_RELEASE|MEM_PRESERVE_PLACEHOLDER) ||
           !map(a,offset,offset,frame))goto fail;
        a->mapped[i]=1;
    }
    if(!map(a,low,low,size-low) || !compat_host_context_register(h,dispose,h))goto fail;
    return a->base;
fail:
    dispose(h);
    return NULL;
}
void *mvdm_softpc_physical_arena_initial_commit(void *p,uint32_t size)
{
    arena *a=current();
    return a && a->base==p && size<=a->size?p:NULL;
}
void VdmSetPhysRecStructs(ULONG host,ULONG guest,ULONG size)
{
    arena *a=current();
    if(!a || guest>=a->size || size>a->size-guest || guest%page)return;
    for(ULONG i=0;i<size;i+=page)
        a->external[(guest+i)/page]=host==(ULONG)(a->base+guest)?NULL:(BYTE *)(host+i);
}
int mvdm_softpc_physical_mapping_resolve(uint32_t addr,uint8_t **out)
{
    arena *a=current();
    BYTE *p=a && addr<a->size?a->external[addr/page]:NULL;
    *out=p?p+(addr%page):NULL;
    return p!=NULL;
}
static int replace(arena *a,unsigned i,ULONG from,int present)
{
    if(a->mapped[i]&&!UnmapViewOfFile2(GetCurrentProcess(),a->base+i*frame,MEM_PRESERVE_PLACEHOLDER))return 0;
    a->mapped[i]=0;
    if(present && !map(a,i*frame,from,frame)) {
        if(!map(a,i*frame,a->alias[i]?a->alias[i]:i*frame,frame))
            mvdm_cpu_access_current()->fatal_mapping_error(GetLastError());
        a->mapped[i]=1;
        return 0;
    }
    a->mapped[i]=(BYTE)present;
    a->alias[i]=from==i*frame?0:from;
    return 1;
}
#define bad ((LONG)0xc000000d)
LONG VdmMapDosMemory(ULONG dst,ULONG src,ULONG count)
{
    arena *a=current();
    if(!a || !a->length || count!=4 || dst>=low/page || dst%4 || src>=a->size/page ||
        src*page<a->pool || src*page-a->pool>=a->length || (src*page-a->pool)%frame)return bad;
    return replace(a,dst/4,src*page,1)?0:bad;
}
LONG VdmUnmapDosMemory(ULONG dst,ULONG count)
{
    arena *a=current();
    if(!a || count!=4 || dst>=low/page || dst%4)return bad;
    return replace(a,dst/4,dst*page,1)?0:bad;
}
int32_t mvdm_softpc_ems_pool_create(ULONG *out,uint32_t size)
{
    arena *a=current();
    if(!a || !out || !size || size%frame || a->length)return bad;
    LONG status=mvdm_cpu_access_current()->allocate_virtual_memory(out,size,FALSE);
    if(status<0)return status;
    a->pool=*out;
    a->length=size;
    ZeroMemory(a->base+a->pool,size);
    return 0;
}
void mvdm_softpc_ems_pool_destroy(uint32_t base)
{
    arena *a=current();
    if(!a || !a->length || base!=a->pool)return;
    a->length=0;
    mvdm_cpu_access_current()->free_virtual_memory(base);
}
static int change(void *p,uint32_t n,int commit)
{
    arena *a=current();
    if(!a || !n)return 0;
    ULONG off=(BYTE *)p-a->base;
    if(off>=a->size || n>a->size-off)return 0;
    if(!a->length || off+n<=a->pool || off>=a->pool+a->length)return 1;
    if(off<a->pool || off+n>a->pool+a->length || (off-a->pool)%frame || n%frame) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return 0;
    }
    for(unsigned i=0;i<slots;i++)if(a->alias[i]>=off && a->alias[i]<off+n &&
        !replace(a,i,a->alias[i],commit))return 0;
    if(!commit) ZeroMemory(p,n);
    return 1;
}
void *mvdm_softpc_physical_commit(void *p,uint32_t size) {return change(p,size,1)?p:NULL;}
int mvdm_softpc_physical_decommit(void *p,uint32_t size) {return change(p,size,0);}
#include "compat/include/nt_memory_win32.h"
static int in_heap(void *p)
{
    arena *a=current();
    return a && (uintptr_t)p-(uintptr_t)a->base<a->size;
}
static int page_span(void *p,SIZE_T size,int commit)
{
    ULONG addr=(ULONG)p, first=addr&~4095u;
    if(!size || addr>UINT32_MAX-size || addr+size>UINT32_MAX-4095u) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return 0;
    }
    return change((void *)first,(addr+size+4095u-first)&~4095u,commit);
}
LPVOID WINAPI mvdm_nt_memory_virtual_alloc(LPVOID p,SIZE_T n,DWORD type,DWORD prot)
{
    if(type==MEM_COMMIT && prot==PAGE_READWRITE && in_heap(p))
        return page_span(p,n,1)?(void *)((ULONG)p&~4095u):NULL;
    return VirtualAlloc(p,n,type,prot);
}
BOOL WINAPI mvdm_nt_memory_virtual_free(LPVOID p,SIZE_T n,DWORD type)
{
    if(type==MEM_DECOMMIT && in_heap(p))return page_span(p,n,0);
    return VirtualFree(p,n,type);
}
