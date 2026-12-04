/* Diagnostic image only. Use original VDD process notifications on CPU thread. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
extern BOOL VDDInstallUserHook(HANDLE,void (*)(USHORT),void (*)(USHORT),void (*)(void),void (*)(void));
extern USHORT c_getCS(void),c_getIP(void),c_getSS(void),c_getSP(void);
extern int c_getPE(void),c_getVM(void);
extern void c_sas_loads(ULONG,BYTE *,ULONG);

static void worker_pdb_trace_record(USHORT pdb,const char *event)
{
    DWORD saved=GetLastError(),written,size;
    char path[32768],line[4096];
    BYTE code[96],arena[80],stack[32];
    USHORT cs=c_getCS(),ip=c_getIP(),ss=c_getSS(),sp=c_getSP();
    unsigned i; int used;
    HANDLE file;
    HMODULE native_debug=GetModuleHandleW(L"NTVDMD.DLL");
    BOOL quiet=FALSE;DWORD quiet_error=0;
    size=GetEnvironmentVariableA("NTVDM_TEST_PDB_TRACE",path,sizeof(path));
    if(!size || size>=sizeof(path))return;
    if(!strcmp(event,"create") && GetEnvironmentVariableA("NTVDM_TEST_QUIET_DEBUG_DLL",NULL,0)) {
        quiet=native_debug && DisableThreadLibraryCalls(native_debug);
        quiet_error=quiet?0:GetLastError();
    }
    used=sprintf_s(line,sizeof(line),"event=%s pdb=%04x pid=%lu tid=%lu tick=%llu pe=%d vm=%d csip=%04x:%04x sssp=%04x:%04x\n",
        event,pdb,GetCurrentProcessId(),GetCurrentThreadId(),GetTickCount64(),
        c_getPE(),c_getVM(),cs,ip,ss,sp);
    /* Keep the record's existing code/arena lines contiguous for the watcher. */
    if((!c_getPE() || c_getVM()) && ip>=80 && ip<=0xffef && sp<=0xffdf && pdb) {
        c_sas_loads((ULONG)cs*16+ip-80,code,sizeof(code));
        c_sas_loads((ULONG)(pdb-1)*16,arena,sizeof(arena));
        c_sas_loads((ULONG)ss*16+sp,stack,sizeof(stack));
        used+=sprintf_s(line+used,sizeof(line)-used,"code-before80=");
        for(i=0;i<sizeof(code);++i)used+=sprintf_s(line+used,sizeof(line)-used,"%02x",code[i]);
        used+=sprintf_s(line+used,sizeof(line)-used,"\narena-and-psp=");
        for(i=0;i<sizeof(arena);++i)used+=sprintf_s(line+used,sizeof(line)-used,"%02x",arena[i]);
        used+=sprintf_s(line+used,sizeof(line)-used,"\nstack=");
        for(i=0;i<sizeof(stack);++i)used+=sprintf_s(line+used,sizeof(line)-used,"%02x",stack[i]);
        used+=sprintf_s(line+used,sizeof(line)-used,"\n");
        if(!strcmp(event,"terminate")) {
            /* WIN386 MZ header size=0x200, load segment=PDB+0x10. Its original
             * DOS exit path reads status at CS:1c and error text at CS:1d. */
            if(!c_getPE() && !memcmp(arena+8,"win386",6)) {
                BYTE image[288];unsigned j;
                c_sas_loads((ULONG)(pdb+0x10)*16,image,sizeof(image));
                used+=sprintf_s(line+used,sizeof(line)-used,"win386-exit-data=");
                for(j=0;j<sizeof(image);++j)used+=sprintf_s(line+used,sizeof(line)-used,"%02x",image[j]);
                used+=sprintf_s(line+used,sizeof(line)-used,"\n");
            }
            /* Match the observed SS:cmp exit_type,3 immediately before SVC. */
            for(i=0;i+10<=sizeof(code);++i) {
                if(code[i]==0x36 && code[i+1]==0x80 && code[i+2]==0x3e &&
                    code[i+5]==3 && code[i+6]==0x74 && code[i+8]==0xc4 && code[i+9]==0xc4) {
                    WORD offset;BYTE state[8];unsigned j;
                    memcpy(&offset,code+i+3,2);
                    if(offset>=2 && offset<=0xfffa) {
                        c_sas_loads((ULONG)ss*16+offset-2,state,sizeof(state));
                        used+=sprintf_s(line+used,sizeof(line)-used,"exit-type-neighborhood=%04x:%04x bytes=",ss,offset-2);
                        for(j=0;j<sizeof(state);++j)used+=sprintf_s(line+used,sizeof(line)-used,"%02x",state[j]);
                        used+=sprintf_s(line+used,sizeof(line)-used,"\n");
                    }
                }
            }
            /* Original pdb.inc +2e, dossym.inc user_environ; retain raw bytes. */
            WORD user_sp,user_ss;
            BYTE user[24];
            memcpy(&user_sp,arena+16+0x2e,2);
            memcpy(&user_ss,arena+16+0x30,2);
            if(user_ss && user_sp<=0xffe7) {
                c_sas_loads((ULONG)user_ss*16+user_sp,user,sizeof(user));
                used+=sprintf_s(line+used,sizeof(line)-used,"pdb-user-stack=%04x:%04x bytes=",user_ss,user_sp);
                for(i=0;i<sizeof(user);++i)used+=sprintf_s(line+used,sizeof(line)-used,"%02x",user[i]);
                used+=sprintf_s(line+used,sizeof(line)-used,"\n");
            }
        }
    }
    used+=sprintf_s(line+used,sizeof(line)-used,"native-debug-dll=%p quiet=%u quiet-error=%lu\n",native_debug,quiet,quiet_error);
    file=CreateFileA(path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_ALWAYS,0,NULL);
    if(file!=INVALID_HANDLE_VALUE){WriteFile(file,line,(DWORD)used,&written,NULL);CloseHandle(file);}
    SetLastError(saved);
}
static void worker_pdb_trace_create(USHORT pdb){worker_pdb_trace_record(pdb,"create");}
static void worker_pdb_trace_terminate(USHORT pdb){worker_pdb_trace_record(pdb,"terminate");}
static BOOL worker_pdb_trace_install(void)
{
    if(!GetEnvironmentVariableA("NTVDM_TEST_PDB_TRACE",NULL,0))return TRUE;
    return VDDInstallUserHook(GetModuleHandleW(NULL),worker_pdb_trace_create,
        worker_pdb_trace_terminate,NULL,NULL);
}
