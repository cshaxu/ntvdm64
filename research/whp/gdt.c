#include <windows.h>
#include <WinHvPlatform.h>
#include <stdio.h>
#ifdef WHP_WORKER_ARENA
extern BYTE *Start_of_M_area;
BYTE *gdt;
extern BYTE *InitIntelMemory(ULONG);
extern void FreeIntelMemory(void);
#endif
extern ULONG VdmSize;
WHV_PARTITION_HANDLE whp_partition;
static BYTE *memory,*type;
static BYTE scratch[65536];
static BOOL wrap;
#include "lease.inc"
static void require(HRESULT h){
    if(FAILED(h)){fprintf(stderr,"WHP failed %08lx\n",h);abort();}
}
BYTE *whp_physical(ULONG a){
    if(wrap && a>=0x100000 && a<0x110000)a-=0x100000;
    return memory && a<VdmSize && type[a>>12]!=6?memory+a:NULL;
}
void sas_init(ULONG bytes){
    WHV_EXTENDED_VM_EXITS exits={0};
    UINT64 bitmap=1ull<<6;
    UINT32 count=1;
    if(bytes<0x110000 || (bytes&4095) || memory)abort();
    exits.ExceptionExit=1;
    require(WHvCreatePartition(&whp_partition));
    require(WHvSetPartitionProperty(whp_partition,WHvPartitionPropertyCodeProcessorCount,&count,sizeof count));
    require(WHvSetPartitionProperty(whp_partition,WHvPartitionPropertyCodeExtendedVmExits,&exits,sizeof exits));
    require(WHvSetPartitionProperty(whp_partition,WHvPartitionPropertyCodeExceptionExitBitmap,&bitmap,sizeof bitmap));
    require(WHvSetupPartition(whp_partition));
#ifdef WHP_WORKER_ARENA
    Start_of_M_area=memory=InitIntelMemory(bytes);
#else
    memory=VirtualAlloc(NULL,bytes,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
#endif
    type=calloc(bytes>>12,1);
    if(!memory||!type)abort();
    if(!compat_guest_memory_lease_begin(&leases))abort();
    VdmSize=bytes;
#ifdef WHP_WORKER_ARENA
    extern long mvdm_softpc_firmware_read_embedded_rom(const char *,void *,ULONG);
    if(!mvdm_softpc_firmware_read_embedded_rom("bios1.rom",memory+0xf0000,0xe000)||
       !mvdm_softpc_firmware_read_embedded_rom("bios4.rom",memory+0xfe000,0x2000)||
       !mvdm_softpc_firmware_read_embedded_rom("v7vga.rom",memory+0xc0000,0x8000))abort();
    // XP ega_video_init ROM vectors and VGA parameter table.
    *(DWORD*)(memory+0x108)=0xf000f065;
    *(DWORD*)(memory+0x40)=0xc0000898;
    *(DWORD*)(memory+0x4a8)=0xc0000150;
#endif
    require(WHvMapGpaRange(whp_partition,memory,0,bytes,7));
    require(WHvCreateVirtualProcessor(whp_partition,0,0));
#ifdef WHP_WORKER_ARENA
    gdt=VirtualAlloc(NULL,4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    if(!gdt)abort();
    *(UINT64*)(gdt+0x40)=0x0000f3000400ffffull;
    require(WHvMapGpaRange(whp_partition,gdt,bytes,4096,3));
    WHV_REGISTER_NAME gdtr=WHvX64RegisterGdtr;
    WHV_REGISTER_VALUE g={0};
    g.Table.Base=bytes;g.Table.Limit=0x47;
    require(WHvSetVirtualProcessorRegisters(whp_partition,0,&gdtr,1,&g));
#endif
}
void sas_term(void){
    if(!whp_partition)return;
    compat_guest_memory_lease_end(&leases);
    require(WHvDeleteVirtualProcessor(whp_partition,0));
    require(WHvDeletePartition(whp_partition));
#ifdef WHP_WORKER_ARENA
    VirtualFree(gdt,0,MEM_RELEASE);gdt=NULL;
    Start_of_M_area=NULL;
    FreeIntelMemory();
#else
    VirtualFree(memory,0,MEM_RELEASE);
#endif
    free(type);
    whp_partition=NULL;memory=type=NULL;VdmSize=0;wrap=FALSE;
}
static void hma(BOOL on){
    if(wrap==on)return;
    require(WHvUnmapGpaRange(whp_partition,0x100000,0x10000));
    require(WHvMapGpaRange(whp_partition,memory+(on?0:0x100000),0x100000,0x10000,7));
    wrap=on;
}
void sas_enable_20_bit_wrapping(void){hma(TRUE);}
void sas_disable_20_bit_wrapping(void){hma(FALSE);}
BOOL sas_twenty_bit_wrapping_enabled(void){return wrap;}
ULONG sas_memory_size(void){return VdmSize;}
BYTE *sas_scratch_address(ULONG n){return n<=sizeof scratch?scratch:NULL;}
void sas_connect_memory(ULONG a,ULONG b,BYTE t){
    // The monitor uses a flat VGA aperture, even during font plane selection.
    if(a>=0xa0000 && a<=b && b<0xc0000 && (t==1||t==6))return;
    if(b<a || b>=VdmSize || (a&4095) || (b&4095)!=4095 || (t!=0 && t!=2))abort();
    memset(type+(a>>12),t,1+((b-a)>>12));
    require(WHvUnmapGpaRange(whp_partition,a,b-a+1));
    require(WHvMapGpaRange(whp_partition,memory+a,a,b-a+1,t==2?5:7));
}
BYTE sas_hw_at(ULONG a){BYTE *p=whp_physical(a);return p?*p:0xfe;}
BYTE sas_hw_at_no_check(ULONG a){return sas_hw_at(a);}
WORD sas_w_at(ULONG a){return (WORD)(sas_hw_at(a)|(sas_hw_at(a+1)<<8));}
WORD sas_w_at_no_check(ULONG a){return sas_w_at(a);}
ULONG sas_dw_at(ULONG a){return sas_w_at(a)|((ULONG)sas_w_at(a+2)<<16);}
void sas_load(ULONG a,BYTE *p){*p=sas_hw_at(a);}
void sas_loadw(ULONG a,WORD *p){*p=sas_w_at(a);}
void sas_store(ULONG a,BYTE v){BYTE *p=whp_physical(a);if(p&&type[(p-memory)>>12]!=2)*p=v;}
void sas_store_no_check(ULONG a,BYTE v){sas_store(a,v);}
void sas_storew(ULONG a,WORD v){sas_store(a,(BYTE)v);sas_store(a+1,(BYTE)(v>>8));}
void sas_storew_no_check(ULONG a,WORD v){sas_storew(a,v);}
void sas_storedw(ULONG a,ULONG v){sas_storew(a,(WORD)v);sas_storew(a+2,(WORD)(v>>16));}
void sas_loads(ULONG a,BYTE *p,ULONG n){while(n--)*p++=sas_hw_at(a++);}
void sas_stores(ULONG a,const BYTE *p,ULONG n){while(n--)sas_store(a++,*p++);}
void sas_move_bytes_forward(ULONG a,ULONG b,ULONG n){while(n--)sas_store(b++,sas_hw_at(a++));}
void sas_move_words_forward(ULONG a,ULONG b,ULONG n){while(n--){sas_storew(b,sas_w_at(a));a+=2;b+=2;}}
void sas_fills(ULONG a,BYTE v,ULONG n){while(n--)sas_store(a++,v);}
void sas_fillsw(ULONG a,WORD v,ULONG n){while(n--){sas_storew(a,v);a+=2;}}
// XMS addresses are guest offsets, never host pointers.
BOOL sas_manage_xms(void *address,ULONG length,int action){
    ULONG_PTR a=(ULONG_PTR)address;
    if(a<0x110000 || a>=VdmSize || !length || length>VdmSize-a || (action!=1 && action!=2))return FALSE;
    ULONG first=(ULONG)a, end=first+length;
    if(action==1){
        first&=~4095u;
        end=(end+4095u)&~4095u;
    } else {
        first=(first+4095u)&~4095u;
        end&=~4095u;
    }
    for(ULONG page=first;page<end;page+=4096){
        BYTE *entry=type+(page>>12);
        if(action==2 && *entry==0){
            require(WHvUnmapGpaRange(whp_partition,page,4096));
#ifdef WHP_WORKER_ARENA
            ZeroMemory(memory+page,4096);
#else
            if(!VirtualFree(memory+page,4096,MEM_DECOMMIT))abort();
#endif
            *entry=6;
        }else if(action==1 && *entry==6){
#ifndef WHP_WORKER_ARENA
            if(!VirtualAlloc(memory+page,4096,MEM_COMMIT,PAGE_READWRITE))return FALSE;
#endif
            require(WHvMapGpaRange(whp_partition,memory+page,page,4096,7));
            *entry=0;
        }else if(*entry!=0 && *entry!=6)return FALSE;
    }
    return TRUE;
}
