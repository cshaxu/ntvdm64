/* Guest test witness, not an original guest replacement. Observes real CALC. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
static char text[256];
void entry(void)
{
 char root[MAX_PATH],path[MAX_PATH]; HANDLE log,state; DWORD n,begin,row[10];
 HWND calc=0;POINT pos;RECT bounds;
 GetModuleFileNameA(0,root,sizeof(root));root[3]=0;
 lstrcpyA(path,root);lstrcatA(path,"CALCLOG.TXT");
 log=CreateFileA(path,GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,0,CREATE_ALWAYS,0,0);
 if(log==INVALID_HANDLE_VALUE)ExitProcess(1);
 GetWindowsDirectoryA(path,sizeof(path));lstrcatA(path,"\\CALC.EXE");
 if(WinExec(path,SW_SHOWNORMAL)<=31)ExitProcess(2);
 begin=GetTickCount();
 while(GetTickCount()-begin<30000 && !calc){calc=FindWindowA("SciCalc",0);Sleep(100);}
 if(!calc)ExitProcess(3);
 /* Fix test geometry so the normalized input targets the actual digit7. */
 SetWindowPos(calc,HWND_TOPMOST,42,13,0,0,SWP_NOSIZE|SWP_SHOWWINDOW);
 SetForegroundWindow(calc);
 lstrcpyA(path,root);lstrcatA(path,"CALCST.BIN");begin=GetTickCount();
 while(GetTickCount()-begin<180000){
  /* Keep this input-order test on CALC despite unrelated startup windows. */
  if(GetForegroundWindow()!=calc){
   SetWindowPos(calc,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE);
   SetForegroundWindow(calc);
  }
  GetCursorPos(&pos);
  row[0]=0x43414c43;row[1]=GetTickCount();
  row[2]=(GetAsyncKeyState(VK_LBUTTON)&0x8000)!=0;row[3]=(GetForegroundWindow()==calc);
  GetWindowRect(calc,&bounds);
  row[4]=pos.x;row[5]=pos.y;row[6]=bounds.left+85;row[7]=bounds.top+134;
  row[8]=GetSystemMetrics(SM_CXSCREEN);row[9]=GetSystemMetrics(SM_CYSCREEN);
  state=CreateFileA(path,GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,0,CREATE_ALWAYS,0,0);
  if(state!=INVALID_HANDLE_VALUE){WriteFile(state,row,sizeof(row),&n,0);CloseHandle(state);}
  GetDlgItemTextA(calc,414,text,sizeof(text));
  WriteFile(log,"display=",8,&n,0);WriteFile(log,text,lstrlenA(text),&n,0);WriteFile(log,"\r\n",2,&n,0);
  Sleep(100);
 }
 CloseHandle(log);ExitProcess(0);
}