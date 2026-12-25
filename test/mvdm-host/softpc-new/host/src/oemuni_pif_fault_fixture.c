/* Execute the tracked original TU; substitute only faultable test boundaries. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../../../../src/compat/worker/mvdm_softpc_firmware_interface.h"
static HFILE WINAPI mvdm_host_host_test_fault_open(LPCSTR,int);
static UINT WINAPI mvdm_host_host_test_fault_read(HFILE,LPVOID,UINT);
static LONG WINAPI mvdm_host_host_test_fault_seek(HFILE,LONG,int);
static HFILE WINAPI mvdm_host_host_test_fault_close(HFILE);
static void *mvdm_host_host_test_fault_malloc(size_t);
static void mvdm_host_host_test_fault_free(void *);
#define _lopen mvdm_host_host_test_fault_open
#define _lread mvdm_host_host_test_fault_read
#define _llseek mvdm_host_host_test_fault_seek
#define _lclose mvdm_host_host_test_fault_close
#define malloc mvdm_host_host_test_fault_malloc
#define free mvdm_host_host_test_fault_free
#include "mvdm-host/softpc.new/host/src/nt_pif.c"
#undef _lopen
#undef _lread
#undef _llseek
#undef _lclose
#undef malloc
#undef free
ULONG DosSessionId;
BOOL bPifFastPaste;
PIF_DATA pfdata;
static unsigned char mvdm_host_host_test_image[4096];
static UINT mvdm_host_host_test_length,mvdm_host_host_test_position,mvdm_host_host_test_reads,mvdm_host_host_test_seeks,mvdm_host_host_test_closes,mvdm_host_host_test_fail_read,mvdm_host_host_test_fail_seek,mvdm_host_host_test_alloc_fails,mvdm_host_host_test_alloc_calls,mvdm_host_host_test_dialogs;
static int mvdm_host_host_test_reply,mvdm_host_host_test_active;
static unsigned mvdm_host_host_test_live_allocations;
static int mvdm_host_host_test_directory_failure;
static HFILE WINAPI mvdm_host_host_test_fault_open(LPCSTR path,int flags)
{if(strcmp(path,"owned.pif")||flags!=OF_READ||mvdm_host_host_test_active)ExitProcess(98);mvdm_host_host_test_active=1;mvdm_host_host_test_position=0;return 7;}
static UINT WINAPI mvdm_host_host_test_fault_read(HFILE file,LPVOID buffer,UINT bytes)
{if(file!=7||!mvdm_host_host_test_active)ExitProcess(98);if(++mvdm_host_host_test_reads==mvdm_host_host_test_fail_read)return (UINT)-1;
 if(mvdm_host_host_test_position+bytes>mvdm_host_host_test_length)ExitProcess(98);memcpy(buffer,mvdm_host_host_test_image+mvdm_host_host_test_position,bytes);mvdm_host_host_test_position+=bytes;return bytes;}
static LONG WINAPI mvdm_host_host_test_fault_seek(HFILE file,LONG offset,int origin)
{if(file!=7||!mvdm_host_host_test_active||origin||offset<0||(UINT)offset>mvdm_host_host_test_length)ExitProcess(98);
 if(++mvdm_host_host_test_seeks==mvdm_host_host_test_fail_seek)return -1;mvdm_host_host_test_position=(UINT)offset;return offset;}
static HFILE WINAPI mvdm_host_host_test_fault_close(HFILE file)
{if(file!=7||!mvdm_host_host_test_active)ExitProcess(98);mvdm_host_host_test_active=0;++mvdm_host_host_test_closes;return 0;}
static void *mvdm_host_host_test_fault_malloc(size_t bytes)
{void *p;++mvdm_host_host_test_alloc_calls;if(mvdm_host_host_test_alloc_fails){--mvdm_host_host_test_alloc_fails;return NULL;}p=malloc(bytes);if(p)++mvdm_host_host_test_live_allocations;return p;}
static void mvdm_host_host_test_fault_free(void *p)
{if(p){if(!mvdm_host_host_test_live_allocations)ExitProcess(98);--mvdm_host_host_test_live_allocations;free(p);}}
int RcMessageBox(UINT id,CHAR *a,CHAR *b,ULONG flags)
{if(id!=EG_MALLOC_FAILURE||!a||!b||flags!=(RMB_ABORT|RMB_RETRY|RMB_IGNORE|RMB_ICON_STOP))ExitProcess(98);++mvdm_host_host_test_dialogs;return mvdm_host_host_test_reply;}
uint32_t NtvdmGetSystemDirectoryA(char *path,uint32_t bytes)
{if(!mvdm_host_host_test_directory_failure||!path||bytes!=MAX_PATH)ExitProcess(99);path[0]=0;return 0;}
uint32_t NtvdmGetWindowsDirectoryA(char *path,uint32_t bytes)
{(void)path;(void)bytes;ExitProcess(99);return 0;}
int mvdm_softpc_config_path_to_ansi(char *path,uint32_t bytes)
{return path && bytes==MAX_PATH+12;}
#define MVDM_HOST_HOST_TEST_CHECK(x) do{if(!(x)){printf("PIF_FAULT_FAIL line=%d\n",__LINE__);return 1;}}while(0)
int main(void)
{
 PIFEXTHEADER first,extension,tail;PIF386EXT body;PIF_DATA data;unsigned row;void *p;
 memset(&first,0,sizeof(first));memset(&extension,0,sizeof(extension));memset(&tail,0,sizeof(tail));memset(&body,0,sizeof(body));
 strcpy(first.extsig,STDHDRSIG);first.extnxthdrfloff=sizeof(PIFOLD286STR)+sizeof(first);
 strcpy(extension.extsig,W386HDRSIG);extension.extfileoffset=first.extnxthdrfloff+sizeof(extension);
 extension.extsizebytes=sizeof(body);extension.extnxthdrfloff=extension.extfileoffset+sizeof(body);
 tail.extnxthdrfloff=LASTHEADER;body.PfMaxXmsK=386;body.PfFPriority=70;body.PfBPriority=20;
 memcpy(mvdm_host_host_test_image+sizeof(PIFOLD286STR),&first,sizeof(first));memcpy(mvdm_host_host_test_image+first.extnxthdrfloff,&extension,sizeof(extension));
 memcpy(mvdm_host_host_test_image+extension.extfileoffset,&body,sizeof(body));memcpy(mvdm_host_host_test_image+extension.extnxthdrfloff,&tail,sizeof(tail));mvdm_host_host_test_length=extension.extnxthdrfloff+sizeof(tail);
 for(row=0;row<9;++row){
  mvdm_host_host_test_reads=mvdm_host_host_test_seeks=mvdm_host_host_test_closes=0;mvdm_host_host_test_fail_read=row<5?row+1:0;mvdm_host_host_test_fail_seek=row>=5?row-4:0;
  memset(&data,0,sizeof(data));data.IgnoreConfigAutoexec=1;
  MVDM_HOST_HOST_TEST_CHECK(!GetPIFData(&data,"owned.pif"));MVDM_HOST_HOST_TEST_CHECK(!mvdm_host_host_test_active&&mvdm_host_host_test_closes==1);
  /* Read5/seek4 occur after the386 record has already changed state. */
  MVDM_HOST_HOST_TEST_CHECK(data.xmsdes==((row==4||row==8)?386:DEFAULTXMSLMT));
 }
 mvdm_host_host_test_fail_read=mvdm_host_host_test_fail_seek=mvdm_host_host_test_reads=mvdm_host_host_test_seeks=mvdm_host_host_test_closes=0;memset(&data,0,sizeof(data));
 MVDM_HOST_HOST_TEST_CHECK(GetPIFData(&data,"owned.pif")&&!mvdm_host_host_test_active&&mvdm_host_host_test_closes==1&&data.xmsdes==386);
 mvdm_host_host_test_alloc_fails=1;mvdm_host_host_test_alloc_calls=mvdm_host_host_test_dialogs=0;mvdm_host_host_test_reply=RMB_RETRY;p=ch_malloc(16);
 MVDM_HOST_HOST_TEST_CHECK(p&&mvdm_host_host_test_alloc_calls==2&&mvdm_host_host_test_dialogs==1);mvdm_host_host_test_fault_free(p);
 mvdm_host_host_test_alloc_fails=1;mvdm_host_host_test_alloc_calls=mvdm_host_host_test_dialogs=0;mvdm_host_host_test_reply=RMB_IGNORE;p=ch_malloc(16);
 MVDM_HOST_HOST_TEST_CHECK(!p&&mvdm_host_host_test_alloc_calls==1&&mvdm_host_host_test_dialogs==1);
 puts("PIF_ORIGINAL_9_IO_FAILURES_CLOSE_PARTIAL_STATE_RETRY_IGNORE_OK");
 /* Two WNT records in one valid extension chain replace unconsumed paths. */
 {
  PIFWNTEXT nt;char path[MAX_PATH+12];WORD next;
  memset(mvdm_host_host_test_image,0,sizeof(mvdm_host_host_test_image));memset(&nt,0,sizeof(nt));
  memcpy(mvdm_host_host_test_image+sizeof(PIFOLD286STR),&first,sizeof(first));
  strcpy(extension.extsig,WNTEXTSIG);extension.extsizebytes=sizeof(nt);
  extension.extfileoffset=first.extnxthdrfloff+sizeof(extension);
  next=extension.extfileoffset+sizeof(nt);extension.extnxthdrfloff=next;
  strcpy(nt.achConfigFile,"FIRST.NT");strcpy(nt.achAutoexecFile,"FIRST.AUT");
  memcpy(mvdm_host_host_test_image+first.extnxthdrfloff,&extension,sizeof(extension));
  memcpy(mvdm_host_host_test_image+extension.extfileoffset,&nt,sizeof(nt));
  extension.extfileoffset=next+sizeof(extension);extension.extnxthdrfloff=LASTHEADER;
  strcpy(nt.achConfigFile,"SECOND.NT");strcpy(nt.achAutoexecFile,"SECOND.AUT");
  memcpy(mvdm_host_host_test_image+next,&extension,sizeof(extension));memcpy(mvdm_host_host_test_image+extension.extfileoffset,&nt,sizeof(nt));
  mvdm_host_host_test_length=extension.extfileoffset+sizeof(nt);mvdm_host_host_test_reads=mvdm_host_host_test_seeks=mvdm_host_host_test_closes=mvdm_host_host_test_alloc_calls=0;
  memset(&data,0,sizeof(data));MVDM_HOST_HOST_TEST_CHECK(GetPIFData(&data,"owned.pif"));
  MVDM_HOST_HOST_TEST_CHECK(!mvdm_host_host_test_active&&mvdm_host_host_test_closes==1&&mvdm_host_host_test_alloc_calls==4&&mvdm_host_host_test_live_allocations==2);
  GetPIFConfigFiles(TRUE,path);MVDM_HOST_HOST_TEST_CHECK(!strcmp(path,"SECOND.NT")&&mvdm_host_host_test_live_allocations==1);
  GetPIFConfigFiles(FALSE,path);MVDM_HOST_HOST_TEST_CHECK(!strcmp(path,"SECOND.AUT")&&mvdm_host_host_test_live_allocations==0);
  mvdm_host_host_test_directory_failure=1;strcpy(path,"stale");GetPIFConfigFiles(TRUE,path);
  MVDM_HOST_HOST_TEST_CHECK(!path[0]);
 }
 puts("PIF_DUPLICATE_WNT_REPLACEMENT_CONSUMPTION_DIRECTORY_FAILURE_OK");return 0;
}
