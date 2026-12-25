/* Exercise the selected original nt_pif.obj with owned, valid PIF records.
 * No malformed-file tolerance or replacement parser is supplied. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <pif.h>
#include "nt_pif.h"
#include "../../../../../src/compat/worker/mvdm_softpc_firmware_interface.h"
/* Explicit PIF names avoid discovery; consumed configuration paths use defaults. */
static unsigned mvdm_host_host_test_config_conversions;
uint32_t NtvdmGetSystemDirectoryA(char *path,uint32_t bytes)
{if(bytes<sizeof("C:\\PIFTEST"))ExitProcess(99);strcpy(path,"C:\\PIFTEST");return (uint32_t)strlen(path);}
uint32_t NtvdmGetWindowsDirectoryA(char *path,uint32_t bytes)
{(void)path;(void)bytes;ExitProcess(99);return 0;}
int mvdm_softpc_config_path_to_ansi(char *path,uint32_t bytes)
{
    /* ASCII identity substitute: verifies the caller boundary, not conversion. */
    if (!path || bytes != MAX_PATH+12) ExitProcess(99);
    ++mvdm_host_host_test_config_conversions; return 1;
}
extern VOID GetPIFConfigFiles(BOOL config, char *path);
extern DWORD dwWNTPifFlags;
ULONG DosSessionId;
BOOL bPifFastPaste;
PIF_DATA pfdata;
extern UCHAR WNTPifFgPr, WNTPifBgPr;
int RcMessageBox(UINT id, CHAR *a, CHAR *b, DWORD flags)
{ (void)id;(void)a;(void)b;(void)flags;ExitProcess(99);return 0; }
#define MVDM_HOST_HOST_TEST_CHECK(x) do { if(!(x)){printf("PIF_PARSER_FAIL line=%d error=%lu\n",__LINE__,GetLastError());return 1;} } while(0)
static unsigned char mvdm_host_host_test_image[8192];
static DWORD mvdm_host_host_test_used;
static WORD mvdm_host_host_test_previous;
static void mvdm_host_host_test_add(const char *signature, const void *body, WORD bytes)
{
    PIFEXTHEADER header;
    WORD offset=(WORD)mvdm_host_host_test_used;
    ((PIFEXTHEADER *)(mvdm_host_host_test_image+mvdm_host_host_test_previous))->extnxthdrfloff=offset;
    memset(&header,0,sizeof(header));strcpy(header.extsig,signature);
    header.extnxthdrfloff=LASTHEADER;
    header.extfileoffset=offset+sizeof(header);header.extsizebytes=bytes;
    memcpy(mvdm_host_host_test_image+mvdm_host_host_test_used,&header,sizeof(header));mvdm_host_host_test_used+=sizeof(header);
    memcpy(mvdm_host_host_test_image+mvdm_host_host_test_used,body,bytes);mvdm_host_host_test_used+=bytes;mvdm_host_host_test_previous=offset;
}
int main(void)
{
    char temp[MAX_PATH],path[MAX_PATH],configPath[MAX_PATH+12],autoPath[MAX_PATH+12];DWORD written;HANDLE file;
    PIF286EXT30 a;PIF386EXT b;WENHPIF40 w;PIFWNTEXT nt;
    PIFEXTHEADER header;PIF_DATA data;unsigned row;
    MVDM_HOST_HOST_TEST_CHECK(GetTempPathA(MAX_PATH,temp));MVDM_HOST_HOST_TEST_CHECK(GetTempFileNameA(temp,"pif",0,path));
    memset(&a,0,sizeof(a));memset(&b,0,sizeof(b));memset(&w,0,sizeof(w));memset(&nt,0,sizeof(nt));
    a.PfMaxXmsK=286;a.PfMinXmsK=28;
    b.PfMaxXmsK=386;b.PfMinXmsK=38;b.PfMaxEMMK=512;b.PfMinEMMK=64;
    b.PfFPriority=70;b.PfBPriority=20;b.PfW386Flags=1u<<12;
    w.tskProp.wIdleSensitivity=75;
    nt.dwWNTFlags=SUBSYS_DOS;
    for(row=0;row<8;++row){
        memset(mvdm_host_host_test_image,0,sizeof(mvdm_host_host_test_image));memset(&header,0,sizeof(header));
        strcpy(header.extsig,STDHDRSIG);header.extnxthdrfloff=LASTHEADER;
        mvdm_host_host_test_previous=sizeof(PIFOLD286STR);memcpy(mvdm_host_host_test_image+mvdm_host_host_test_previous,&header,sizeof(header));mvdm_host_host_test_used=mvdm_host_host_test_previous+sizeof(header);
        if(row==1)mvdm_host_host_test_add(W286HDRSIG,&a,sizeof(a));
        if(row==2){mvdm_host_host_test_add(W286HDRSIG,&a,sizeof(a));mvdm_host_host_test_add(W386HDRSIG,&b,sizeof(b));}
        if(row==3){mvdm_host_host_test_add(W386HDRSIG,&b,sizeof(b));mvdm_host_host_test_add(W286HDRSIG,&a,sizeof(a));}
        if(row==4){mvdm_host_host_test_add(W386HDRSIG,&b,sizeof(b));mvdm_host_host_test_add(WENHHDRSIG40,&w,sizeof(w));}
        if(row==5){mvdm_host_host_test_add(WENHHDRSIG40,&w,sizeof(w));mvdm_host_host_test_add(W386HDRSIG,&b,sizeof(b));}
        if(row==6)mvdm_host_host_test_add(WNTEXTSIG,&nt,sizeof(nt));
        /* Row7 proves defaults do not reset the process priority globals. */
        WNTPifFgPr=73;WNTPifBgPr=27;
        memset(&data,0,sizeof(data));data.IgnoreConfigAutoexec=1;
        file=CreateFileA(path,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_TEMPORARY,NULL);
        MVDM_HOST_HOST_TEST_CHECK(file!=INVALID_HANDLE_VALUE);MVDM_HOST_HOST_TEST_CHECK(WriteFile(file,mvdm_host_host_test_image,mvdm_host_host_test_used,&written,NULL)&&written==mvdm_host_host_test_used);MVDM_HOST_HOST_TEST_CHECK(CloseHandle(file));
        MVDM_HOST_HOST_TEST_CHECK(GetPIFData(&data,path));
        MVDM_HOST_HOST_TEST_CHECK(!data.WinTitle&&!data.CmdLine&&!data.StartFile&&!data.StartDir);
        if(row==0||row==6||row==7){MVDM_HOST_HOST_TEST_CHECK(data.xmsdes==DEFAULTXMSLMT&&data.emsdes==DEFAULTEMSLMT);MVDM_HOST_HOST_TEST_CHECK(WNTPifFgPr==73&&WNTPifBgPr==27);}
        if(row==1)MVDM_HOST_HOST_TEST_CHECK(data.xmsdes==286&&data.xmsreq==28);
        if(row>=2&&row<=5)MVDM_HOST_HOST_TEST_CHECK(data.xmsdes==386&&data.xmsreq==38&&data.emsdes==512&&data.emsreq==64);
        if(row==2||row==3)MVDM_HOST_HOST_TEST_CHECK(WNTPifFgPr==70&&WNTPifBgPr==40);
        if(row==4||row==5)MVDM_HOST_HOST_TEST_CHECK(WNTPifFgPr==50&&WNTPifBgPr==50);
        if(row==6)MVDM_HOST_HOST_TEST_CHECK(data.SubSysId==SUBSYS_DOS);
    }
    puts("PIF_ORIGINAL_PARSER_8_ROWS_OK");
    /* The first call sets fast paste. Later WNT and failed-open calls keep it. */
    memset(mvdm_host_host_test_image,0,sizeof(mvdm_host_host_test_image));
    mvdm_host_host_test_previous=sizeof(PIFOLD286STR);memcpy(mvdm_host_host_test_image+mvdm_host_host_test_previous,&header,sizeof(header));mvdm_host_host_test_used=mvdm_host_host_test_previous+sizeof(header);
    b.PfW386Flags |= fINT16Paste;mvdm_host_host_test_add(W386HDRSIG,&b,sizeof(b));
    file=CreateFileA(path,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_TEMPORARY,NULL);
    MVDM_HOST_HOST_TEST_CHECK(file!=INVALID_HANDLE_VALUE);MVDM_HOST_HOST_TEST_CHECK(WriteFile(file,mvdm_host_host_test_image,mvdm_host_host_test_used,&written,NULL)&&written==mvdm_host_host_test_used);MVDM_HOST_HOST_TEST_CHECK(CloseHandle(file));
    MVDM_HOST_HOST_TEST_CHECK(GetPIFData(&data,path)&&bPifFastPaste);
    /* XP consumes each WNT path once. The second selection is ignored and
     * therefore uses defaults; the third supplies a new pair of paths. */
    for(row=0;row<3;++row){
        strcpy(nt.achConfigFile,row ? "SECOND.NT" : "FIRST.NT");
        strcpy(nt.achAutoexecFile,row ? "SECOND.AUT" : "FIRST.AUT");
        memset(mvdm_host_host_test_image,0,sizeof(mvdm_host_host_test_image));mvdm_host_host_test_previous=sizeof(PIFOLD286STR);
        memcpy(mvdm_host_host_test_image+mvdm_host_host_test_previous,&header,sizeof(header));mvdm_host_host_test_used=mvdm_host_host_test_previous+sizeof(header);
        mvdm_host_host_test_add(WNTEXTSIG,&nt,sizeof(nt));
        file=CreateFileA(path,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_TEMPORARY,NULL);
        MVDM_HOST_HOST_TEST_CHECK(file!=INVALID_HANDLE_VALUE);MVDM_HOST_HOST_TEST_CHECK(WriteFile(file,mvdm_host_host_test_image,mvdm_host_host_test_used,&written,NULL)&&written==mvdm_host_host_test_used);MVDM_HOST_HOST_TEST_CHECK(CloseHandle(file));
        memset(&data,0,sizeof(data));data.IgnoreConfigAutoexec=(row==1);
        MVDM_HOST_HOST_TEST_CHECK(GetPIFData(&data,path));
        MVDM_HOST_HOST_TEST_CHECK(bPifFastPaste&&WNTPifFgPr==70&&WNTPifBgPr==40);
        GetPIFConfigFiles(TRUE,configPath);GetPIFConfigFiles(FALSE,autoPath);
        MVDM_HOST_HOST_TEST_CHECK(!strcmp(configPath,row==1 ? "C:\\PIFTEST\\config.nt" : row==2 ? "SECOND.NT" : "FIRST.NT"));
        MVDM_HOST_HOST_TEST_CHECK(!strcmp(autoPath,row==1 ? "C:\\PIFTEST\\autoexec.nt" : row==2 ? "SECOND.AUT" : "FIRST.AUT"));
        GetPIFConfigFiles(TRUE,configPath);
        MVDM_HOST_HOST_TEST_CHECK(!strcmp(configPath,"C:\\PIFTEST\\config.nt"));
    }
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_config_conversions==4);
    /* Denied and missing opens reset PIF_DATA defaults/flags but not history. */
    file=CreateFileA(path,GENERIC_READ,0,NULL,OPEN_EXISTING,0,NULL);
    MVDM_HOST_HOST_TEST_CHECK(file!=INVALID_HANDLE_VALUE);
    data.xmsdes=123;dwWNTPifFlags=0xffffffff;
    MVDM_HOST_HOST_TEST_CHECK(!GetPIFData(&data,path));MVDM_HOST_HOST_TEST_CHECK(CloseHandle(file));
    MVDM_HOST_HOST_TEST_CHECK(data.xmsdes==DEFAULTXMSLMT&&dwWNTPifFlags==0&&bPifFastPaste);
    MVDM_HOST_HOST_TEST_CHECK(DeleteFileA(path));data.xmsdes=123;dwWNTPifFlags=0xffffffff;
    MVDM_HOST_HOST_TEST_CHECK(!GetPIFData(&data,path));
    MVDM_HOST_HOST_TEST_CHECK(data.xmsdes==DEFAULTXMSLMT&&dwWNTPifFlags==0);
    MVDM_HOST_HOST_TEST_CHECK(bPifFastPaste&&WNTPifFgPr==70&&WNTPifBgPr==40);
    GetPIFConfigFiles(TRUE,configPath);MVDM_HOST_HOST_TEST_CHECK(!strcmp(configPath,"C:\\PIFTEST\\config.nt"));
    puts("PIF_ORIGINAL_REPEAT_IGNORE_REPLACE_OPEN_FAILURE_OK");return 0;
}
