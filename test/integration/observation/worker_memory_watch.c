/* Owned x86 diagnostic process only. Observe one native byte write; no guest patch. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

static BOOL watch_thread(DWORD pid,DWORD tid,DWORD address,BOOL enable)
{
    CONTEXT context={0};BOOL ok=FALSE;
    HANDLE thread=OpenThread(THREAD_GET_CONTEXT|THREAD_SET_CONTEXT|THREAD_QUERY_INFORMATION,FALSE,tid);
    if(!thread)return FALSE;
    context.ContextFlags=CONTEXT_DEBUG_REGISTERS;
    if(GetProcessIdOfThread(thread)==pid && GetThreadContext(thread,&context)) {
        if(!enable || (!context.Dr0 && !(context.Dr7&0xff))) {
            context.Dr0=enable?address:0;
            context.Dr6=0;
            context.Dr7=(context.Dr7&~0xf0003u)|(enable?0x10001u:0);
            ok=SetThreadContext(thread,&context);
        }
    }
    CloseHandle(thread);return ok;
}

int main(int argc,char **argv)
{
    DWORD pid,tid,address,result=2;BOOL armed=FALSE,attached=FALSE,initial=TRUE;
    ULONGLONG deadline;DEBUG_EVENT event;
    if(argc!=7 && argc!=8)return 64;
    pid=strtoul(argv[1],NULL,10);tid=strtoul(argv[2],NULL,10);
    address=strtoul(argv[3],NULL,16);
    if(!pid || !tid || !address)return 64;
    if(!DebugActiveProcess(pid)){printf("attach-error=%lu\n",GetLastError());return 65;}
    attached=TRUE;
    if(!DebugSetProcessKillOnExit(FALSE)){result=66;goto done;}
    deadline=GetTickCount64()+45000;
    printf("pid=%lu cpu-tid=%lu watch=%08lx timeout-ms=45000\n",pid,tid,address);fflush(stdout);
    while(GetTickCount64()<deadline) {
        DWORD continuation=DBG_CONTINUE;BOOL stop=FALSE;
        if(!WaitForDebugEvent(&event,250)) {
            if(GetLastError()==ERROR_SEM_TIMEOUT)continue;
            result=67;break;
        }
        if(event.dwDebugEventCode==CREATE_PROCESS_DEBUG_EVENT) {
            if(event.u.CreateProcessInfo.hFile)CloseHandle(event.u.CreateProcessInfo.hFile);
            CloseHandle(event.u.CreateProcessInfo.hProcess);CloseHandle(event.u.CreateProcessInfo.hThread);
        } else if(event.dwDebugEventCode==CREATE_THREAD_DEBUG_EVENT) {
            CloseHandle(event.u.CreateThread.hThread);
        } else if(event.dwDebugEventCode==LOAD_DLL_DEBUG_EVENT) {
            if(event.u.LoadDll.hFile)CloseHandle(event.u.LoadDll.hFile);
        } else if(event.dwDebugEventCode==EXIT_PROCESS_DEBUG_EVENT) {
            printf("target-exit=%lu\n",event.u.ExitProcess.dwExitCode);attached=FALSE;armed=FALSE;stop=TRUE;
        } else if(event.dwDebugEventCode==EXCEPTION_DEBUG_EVENT) {
            DWORD code=event.u.Exception.ExceptionRecord.ExceptionCode;
            printf("exception code=%08lx tid=%lu first=%lu host-pc=%p parameters=%lu access=%lx address=%lx\n",
                code,event.dwThreadId,event.u.Exception.dwFirstChance,
                event.u.Exception.ExceptionRecord.ExceptionAddress,
                event.u.Exception.ExceptionRecord.NumberParameters,
                (DWORD)event.u.Exception.ExceptionRecord.ExceptionInformation[0],
                (DWORD)event.u.Exception.ExceptionRecord.ExceptionInformation[1]);fflush(stdout);
            continuation=DBG_EXCEPTION_NOT_HANDLED;
            if(initial && code==EXCEPTION_BREAKPOINT) {
                initial=FALSE;armed=watch_thread(pid,tid,address,TRUE);
                printf("armed=%u error=%lu\n",armed,armed?0:GetLastError());fflush(stdout);
                continuation=DBG_CONTINUE;if(!armed){result=68;stop=TRUE;}
            } else if(armed && event.dwThreadId==tid && code==EXCEPTION_SINGLE_STEP) {
                STARTUPINFOA start={sizeof(start)};PROCESS_INFORMATION child={0};
                char command[32768];DWORD exit_code=69;
                BYTE value=0;SIZE_T got=0;
                HANDLE target=OpenProcess(PROCESS_VM_READ,FALSE,pid);
                BOOL read=target && ReadProcessMemory(target,(void *)(ULONG_PTR)address,&value,1,&got) && got==1;
                if(target)CloseHandle(target);
                if(read && !value) {
                    printf("ignored-zero-write\n");fflush(stdout);
                    ContinueDebugEvent(event.dwProcessId,event.dwThreadId,DBG_CONTINUE);
                    continue;
                }
                start.dwFlags=STARTF_USESTDHANDLES;
                start.hStdOutput=GetStdHandle(STD_OUTPUT_HANDLE);
                start.hStdError=GetStdHandle(STD_ERROR_HANDLE);
                start.hStdInput=GetStdHandle(STD_INPUT_HANDLE);
                printf("write-hit host-pc=%p value=%02x read=%u tick=%llu\n",event.u.Exception.ExceptionRecord.ExceptionAddress,value,read,GetTickCount64());fflush(stdout);
                if((argc==8 ? strcpy_s(command,sizeof(command),argv[7])==0 :
                    sprintf_s(command,sizeof(command),"\"%s\" %lu \"%s\"",argv[4],pid,argv[5])>0) &&
                    CreateProcessA(NULL,command,NULL,NULL,TRUE,CREATE_NO_WINDOW,NULL,NULL,&start,&child)) {
                    if(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0)GetExitCodeProcess(child.hProcess,&exit_code);
                    else {TerminateProcess(child.hProcess,70);WaitForSingleObject(child.hProcess,5000);}
                    CloseHandle(child.hThread);CloseHandle(child.hProcess);
                }
                printf("snapshot-exit=%lu label=%s\n",exit_code,argv[6]);
                if(watch_thread(pid,tid,address,FALSE)){armed=FALSE;result=exit_code?71:0;}
                else result=72;
                continuation=DBG_CONTINUE;stop=TRUE;
            }
        }
        ContinueDebugEvent(event.dwProcessId,event.dwThreadId,continuation);
        if(stop)break;
    }
done:
    /* Normal hit clears DR0 while stopped. For timeout, suspend only our CPU
     * thread long enough to remove our register, then detach and let it run. */
    if(armed) {
        HANDLE thread=OpenThread(THREAD_SUSPEND_RESUME,FALSE,tid);
        if(thread && SuspendThread(thread)!=(DWORD)-1) {
            if(watch_thread(pid,tid,address,FALSE))armed=FALSE;
            ResumeThread(thread);
        }
        if(thread)CloseHandle(thread);
    }
    if(attached && !DebugActiveProcessStop(pid)){printf("detach-error=%lu\n",GetLastError());result=73;}
    printf("result=%lu watch-cleared=%u\n",result,!armed);
    return (int)result;
}
