/* Original guest process exit/termination, with an intentionally open file. */
static const char lifetime_path[]="C:\\WINDOWS\\Exit cleanup long.tmp";
static void lifetime_child(void)
{
 HANDLE ready_event,go_event,file,search; DWORD n,i;
 WIN32_FIND_DATAA found;
 ready_event=OpenEventA(EVENT_MODIFY_STATE,FALSE,"LFNCMP95.Ready");
 go_event=OpenEventA(SYNCHRONIZE,FALSE,"LFNCMP95.Go");
 if(!ready_event || !go_event)ExitProcess(91);
 file=CreateFileA(lifetime_path,GENERIC_READ|GENERIC_WRITE,0,0,CREATE_ALWAYS,0,0);
 if(file==INVALID_HANDLE_VALUE)ExitProcess(92);
 if(!WriteFile(file,payload,8,&n,0) || n!=8)ExitProcess(93);
 for(i=0;i<8;i++){
  search=FindFirstFileA("C:\\WINDOWS\\*",&found);
  if(search==INVALID_HANDLE_VALUE)ExitProcess(98);
  /* Guest process cleanup must release these without explicit FindClose. */
 }
 if(!SetEvent(ready_event))ExitProcess(94);
 if(WaitForSingleObject(go_event,30000)!=WAIT_OBJECT_0)ExitProcess(95);
 CloseHandle(ready_event);CloseHandle(go_event);
 ExitProcess(36); /* Deliberately do not close file. */
}
static void lifetime_progress(DWORD phase,DWORD iteration)
{
 DWORD record[2],n;
 HANDLE log=CreateFileA("C:\\LFNLIFE.BIN",GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,0,0);
 if(log==INVALID_HANDLE_VALUE)return;
 record[0]=phase;record[1]=iteration;
 WriteFile(log,record,sizeof(record),&n,0);CloseHandle(log);
}
static void lifetime_cases(void)
{
 static DWORD rows[20]; static STARTUPINFOA startup;
 static PROCESS_INFORMATION process;
 char image[260],command[300],bytes[8]; DWORD i,j,n,*r,length;
 HANDLE ready_event,go_event,file,log;
 ready_event=CreateEventA(0,TRUE,FALSE,"LFNCMP95.Ready");
 go_event=CreateEventA(0,TRUE,FALSE,"LFNCMP95.Go");
 length=GetModuleFileNameA(0,image,sizeof(image));
 if(ready_event && go_event && length && length<sizeof(image)) {
  lstrcpyA(command,"\"");lstrcatA(command,image);lstrcatA(command,"\" /lfn-child");
  startup.cb=sizeof(startup);
  for(i=0;i<2;i++) {
   r=rows+i*10;ResetEvent(ready_event);ResetEvent(go_event);
   lifetime_progress(1,i);
   r[0]=CreateProcessA(image,command,0,0,FALSE,0,0,0,&startup,&process);
   if(!r[0])r[2]=GetLastError();
   lifetime_progress(2,i);
   if(!r[0])continue;
   r[1]=WaitForSingleObject(ready_event,10000);
   lifetime_progress(3,i);
   file=CreateFileA(lifetime_path,GENERIC_READ,0,0,OPEN_EXISTING,0,0);
   r[9]=file==INVALID_HANDLE_VALUE;r[2]=r[9]?GetLastError():0;
   if(!r[9])CloseHandle(file);
   lifetime_progress(4,i);
   r[3]=i?TerminateProcess(process.hProcess,99):SetEvent(go_event);
   r[4]=WaitForSingleObject(process.hProcess,10000);
   lifetime_progress(5,i);
   if(r[4]!=WAIT_OBJECT_0) {
    TerminateProcess(process.hProcess,100);
    WaitForSingleObject(process.hProcess,10000);
   }
   GetExitCodeProcess(process.hProcess,r+5);
   CloseHandle(process.hThread);CloseHandle(process.hProcess);
   file=CreateFileA(lifetime_path,GENERIC_READ,0,0,OPEN_EXISTING,0,0);
   r[6]=file!=INVALID_HANDLE_VALUE;
   if(!r[6])continue;
   r[7]=ReadFile(file,bytes,8,&n,0) && n==8;
   if(r[7])for(j=0;j<8;j++)if(bytes[j]!=payload[j])r[7]=0;
   r[8]=CloseHandle(file);
  }
 }
 lifetime_progress(6,2);
 if(ready_event)CloseHandle(ready_event);
 if(go_event)CloseHandle(go_event);
 log=CreateFileA("C:\\LFNEXIT.BIN",GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,0,0);
 if(log==INVALID_HANDLE_VALUE)ExitProcess(96);
 WriteFile(log,rows,sizeof(rows),&n,0);CloseHandle(log);
}
