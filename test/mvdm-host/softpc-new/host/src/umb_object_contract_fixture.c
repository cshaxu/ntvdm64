/* Actual original nt_umb.obj; owned lists and recording SAS/XMS boundaries. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <insignia.h>
#include <host_def.h>
#include <xt.h>
#include <sas.h>
#include <umb.h>

#ifndef MVDM_UMB_EXPECT_NODE_BYTES
#define MVDM_UMB_EXPECT_NODE_BYTES 20
#endif
typedef char mvdm_host_host_test_node_abi[(sizeof(UMBNODE)==MVDM_UMB_EXPECT_NODE_BYTES)?1:-1];
typedef char mvdm_host_host_test_address_abi[(sizeof(sys_addr)==4 && sizeof(void *)==4)?1:-1];
extern PUMBNODE UMBList;
extern PUMBNODE SpliceUMB(PUMBNODE,DWORD,DWORD,WORD);
extern VOID UMBNotify(unsigned char);
static unsigned mvdm_host_host_test_checks,mvdm_host_host_test_failures,mvdm_host_host_test_callbacks,mvdm_host_host_test_notifies;
static sys_addr mvdm_host_host_test_last_low,mvdm_host_host_test_last_high;
static half_word mvdm_host_host_test_last_type;
static PVOID mvdm_host_host_test_notified_address;
static DWORD mvdm_host_host_test_notified_size;
#define MVDM_HOST_HOST_TEST_CHECK(x) do{++mvdm_host_host_test_checks;if(!(x)){if(mvdm_host_host_test_failures<8)fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);++mvdm_host_host_test_failures;}}while(0)

/* These seams record requests, not their successful mapping or guest effect. */
void c_sas_connect_memory(sys_addr low,sys_addr high,half_word type)
{++mvdm_host_host_test_callbacks;mvdm_host_host_test_last_low=low;mvdm_host_host_test_last_high=high;mvdm_host_host_test_last_type=type;}
VOID xmsReleaseUMBNotify(PVOID address,DWORD size)
{++mvdm_host_host_test_notifies;mvdm_host_host_test_notified_address=address;mvdm_host_host_test_notified_size=size;}
static void mvdm_host_host_test_dispose_list(void)
{PUMBNODE p=UMBList;while(p){PUMBNODE next=p->Next;free(p);p=next;}UMBList=NULL;}
static PUMBNODE mvdm_host_host_test_node(DWORD base,DWORD size,WORD owner)
{
    PUMBNODE p=(PUMBNODE)calloc(1,sizeof(*p));if(!p)exit(90);
    p->Base=base;p->Size=size;p->Owner=owner;return p;
}
static void mvdm_host_host_test_single(WORD owner)
{mvdm_host_host_test_dispose_list();UMBList=mvdm_host_host_test_node(0xc8000,0x10000,owner);}
static void mvdm_host_host_test_split_cases(void)
{
    DWORD offset,size;WORD owners[]={UMB_OWNER_EMM,UMB_OWNER_VDD,UMB_OWNER_ROM};unsigned o;
    for(o=0;o<3;++o)for(offset=0;offset<0x10000;offset+=0x1000)
        for(size=0x1000;size<=0x10000-offset;size+=0x1000){
            PUMBNODE selected,p;DWORD cursor=0xc8000,total=0;unsigned owned=0,count=0;
            mvdm_host_host_test_single(UMB_OWNER_NONE);selected=SpliceUMB(UMBList,0xc8000+offset,size,owners[o]);
            MVDM_HOST_HOST_TEST_CHECK(selected!=NULL);MVDM_HOST_HOST_TEST_CHECK(selected->Base==0xc8000+offset && selected->Size==size && selected->Owner==owners[o]);
            for(p=UMBList;p;p=p->Next){
                MVDM_HOST_HOST_TEST_CHECK(++count<=3);MVDM_HOST_HOST_TEST_CHECK(p->Base==cursor && p->Size>0);cursor+=p->Size;total+=p->Size;
                if(p==selected)++owned;else MVDM_HOST_HOST_TEST_CHECK(p->Owner==UMB_OWNER_NONE);
            }
            MVDM_HOST_HOST_TEST_CHECK(total==0x10000 && cursor==0xd8000 && owned==1);
        }
}
static void mvdm_host_host_test_reservation_cases(void)
{
    PVOID address;DWORD size;unsigned before;
    mvdm_host_host_test_single(UMB_OWNER_NONE);address=NULL;size=0x2000;
    MVDM_HOST_HOST_TEST_CHECK(ReserveUMB(UMB_OWNER_EMM,&address,&size));MVDM_HOST_HOST_TEST_CHECK(address==(PVOID)0xc8000 && size==0x2000);
    MVDM_HOST_HOST_TEST_CHECK(UMBList->Owner==UMB_OWNER_EMM && UMBList->Size==size);
    before=mvdm_host_host_test_callbacks;MVDM_HOST_HOST_TEST_CHECK(ReleaseUMB(UMB_OWNER_EMM,address,size));
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_callbacks==before+1 && mvdm_host_host_test_last_low==0xc8000 && mvdm_host_host_test_last_high==0xc9fff && mvdm_host_host_test_last_type==SAS_RAM);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_notifies==1 && mvdm_host_host_test_notified_address==address && mvdm_host_host_test_notified_size==size && UMBList->Owner==UMB_OWNER_RAM);
    address=NULL;size=0;MVDM_HOST_HOST_TEST_CHECK(ReserveUMB(UMB_OWNER_XMS,&address,&size));
    MVDM_HOST_HOST_TEST_CHECK(address==(PVOID)0xc8000 && size==0x2000 && UMBList->Owner==UMB_OWNER_XMS);
    SetLastError(0);MVDM_HOST_HOST_TEST_CHECK(!ReleaseUMB(UMB_OWNER_EMM,address,size) && GetLastError()==ERROR_INVALID_ADDRESS);
    mvdm_host_host_test_single(UMB_OWNER_NONE);address=(PVOID)0xca000;size=0x3000;before=mvdm_host_host_test_callbacks;
    MVDM_HOST_HOST_TEST_CHECK(ReserveUMB(UMB_OWNER_VDD,&address,&size));
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_callbacks==before+1 && mvdm_host_host_test_last_low==0xca000 && mvdm_host_host_test_last_high==0xccfff && mvdm_host_host_test_last_type==SAS_VDD);
    before=mvdm_host_host_test_callbacks;MVDM_HOST_HOST_TEST_CHECK(VDDCommitUMB(address,0x1000));MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_last_low==0xca000 && mvdm_host_host_test_last_high==0xcafff && mvdm_host_host_test_last_type==SAS_RAM);
    MVDM_HOST_HOST_TEST_CHECK(VDDDeCommitUMB((PVOID)0xcb000,0x2000));MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_last_low==0xcb000 && mvdm_host_host_test_last_high==0xccfff && mvdm_host_host_test_last_type==SAS_VDD);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_callbacks==before+2);MVDM_HOST_HOST_TEST_CHECK(ReleaseUMB(UMB_OWNER_VDD,address,size));
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_notifies==2 && mvdm_host_host_test_notified_address==address && mvdm_host_host_test_notified_size==size);
    mvdm_host_host_test_single(UMB_OWNER_NONE);before=mvdm_host_host_test_callbacks;address=NULL;size=0;
    MVDM_HOST_HOST_TEST_CHECK(ReserveUMB(UMB_OWNER_RAM,&address,&size));MVDM_HOST_HOST_TEST_CHECK(UMBList->Owner==UMB_OWNER_RAM && mvdm_host_host_test_callbacks==before+1);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_last_low==0xc8000 && mvdm_host_host_test_last_high==0xd7fff && mvdm_host_host_test_last_type==SAS_RAM);
    mvdm_host_host_test_single(UMB_OWNER_ROM);address=(PVOID)0xc8000;size=0x1000;before=mvdm_host_host_test_callbacks;
    MVDM_HOST_HOST_TEST_CHECK(!ReserveUMB(UMB_OWNER_NONE,&address,&size));MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_callbacks==before && UMBList->Owner==UMB_OWNER_ROM);
    SetLastError(0);MVDM_HOST_HOST_TEST_CHECK(!ReserveUMB(UMB_OWNER_EMM,&address,&size) && GetLastError()==ERROR_OUTOFMEMORY);
    SetLastError(0);MVDM_HOST_HOST_TEST_CHECK(!ReserveUMB(0,&address,&size) && GetLastError()==ERROR_INVALID_ADDRESS);
    mvdm_host_host_test_single(UMB_OWNER_VDD);before=mvdm_host_host_test_callbacks;SetLastError(0);
    MVDM_HOST_HOST_TEST_CHECK(!VDDCommitUMB((PVOID)0xd8000,0x1000) && GetLastError()==ERROR_INVALID_ADDRESS);
    SetLastError(0);MVDM_HOST_HOST_TEST_CHECK(!VDDDeCommitUMB((PVOID)0xc0000,0x1000) && GetLastError()==ERROR_INVALID_ADDRESS);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_callbacks==before);
}
static void mvdm_host_host_test_initialized_list(void)
{
    PUMBNODE p;DWORD cursor=UMB_BASE_ADDRESS,total=0;unsigned count=0;
    unsigned video_roms=0,before;PVOID address;DWORD size;
    mvdm_host_host_test_dispose_list();(void)InitUMBList(); /* original non-MONITOR success has no return statement */
    for(p=UMBList;p;p=p->Next){
        MVDM_HOST_HOST_TEST_CHECK(++count<=4);MVDM_HOST_HOST_TEST_CHECK(p->Base==cursor && p->Size>0);cursor+=p->Size;total+=p->Size;
        MVDM_HOST_HOST_TEST_CHECK(p->Owner==UMB_OWNER_NONE || p->Owner==UMB_OWNER_ROM);
        /* read_video_rom checksums at least 32 KiB, including the padding.
         * None of that declared ROM may become an allocatable DOS UMB. */
        if(p->Base==0xc0000){
            ++video_roms;
            MVDM_HOST_HOST_TEST_CHECK(p->Owner==UMB_OWNER_ROM && p->Size>=0x8000);
        }
    }
    MVDM_HOST_HOST_TEST_CHECK(count==3 && total==UMB_MAX_OFFSET && cursor==0x100000);
    MVDM_HOST_HOST_TEST_CHECK(video_roms==1);
    address=(PVOID)0xc5000;size=0x1000;before=mvdm_host_host_test_callbacks;
    MVDM_HOST_HOST_TEST_CHECK(!ReserveUMB(UMB_OWNER_VDD,&address,&size));
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_callbacks==before);
}
static void mvdm_host_host_test_strict_bounds(void)
{
    DWORD addresses[]={0xc7000,0xc6000,0xffff0000};DWORD sizes[]={0x2000,0x2000,0xe0000};unsigned i,kind;
    for(kind=0;kind<2;++kind)for(i=0;i<3;++i){
        unsigned before=mvdm_host_host_test_callbacks;BOOL accepted;
        mvdm_host_host_test_single(UMB_OWNER_VDD);SetLastError(0);
        accepted=kind?VDDDeCommitUMB((PVOID)addresses[i],sizes[i]):VDDCommitUMB((PVOID)addresses[i],sizes[i]);
        printf("UMB_BOUNDARY kind=%s address=%08lx size=%08lx accepted=%d calls=%u low=%08lx high=%08lx\n",
            kind?"decommit":"commit",addresses[i],sizes[i],accepted,mvdm_host_host_test_callbacks-before,(unsigned long)mvdm_host_host_test_last_low,(unsigned long)mvdm_host_host_test_last_high);
        MVDM_HOST_HOST_TEST_CHECK(!accepted);MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_callbacks==before);
    }
}
int main(int argc,char **argv)
{
    unsigned i,before;(void)argv;
    if(argc>1)mvdm_host_host_test_strict_bounds();else{
        mvdm_host_host_test_initialized_list();mvdm_host_host_test_split_cases();mvdm_host_host_test_reservation_cases();before=mvdm_host_host_test_callbacks;
        for(i=0;i<256;++i)UMBNotify((unsigned char)i);
        MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_callbacks==before);MVDM_HOST_HOST_TEST_CHECK(GetUMBForEMM());
    }
    mvdm_host_host_test_dispose_list();
    printf("UMB_OBJECT_CONTRACT checks=%u failures=%u callbacks=%u notifies=%u boundary=%d\n",mvdm_host_host_test_checks,mvdm_host_host_test_failures,mvdm_host_host_test_callbacks,mvdm_host_host_test_notifies,argc>1);
    return mvdm_host_host_test_failures?1:0;
}
