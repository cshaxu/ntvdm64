/* Authored namespace witness: actual Win95 APIs, exact files checked outside. */
static void directory_paths(void)
{
 static DWORD r[32];
 static const char *first="C:\\DIRTST~1";
 static const char *middle="C:\\Temporary long directory";
 static const char *last="C:\\\xd6\xd0\xce\xc4 long directory";
 char child[260];
 char bytes[8],short_name[260],cwd[260],previous[260];
 WIN32_FIND_DATAA found;
 HANDLE file,search,log;
 DWORD n,i,got;
 lstrcpyA(child,"C:\\DIRTST~1\\data.tmp");
 r[0]=CreateDirectoryA(first,0);r[1]=r[0]?0:GetLastError();
 file=CreateFileA(child,GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_NEW,0,0);
 r[2]=file!=INVALID_HANDLE_VALUE;
 if(r[2]) {r[3]=WriteFile(file,payload,8,&n,0)&&n==8;CloseHandle(file);}
 r[4]=MoveFileA(first,middle);r[5]=r[4]?0:GetLastError();
 r[6]=MoveFileA(middle,last);r[7]=r[6]?0:GetLastError();
 r[18]=GetShortPathNameA(last,short_name,sizeof(short_name));r[28]=r[18]?0:GetLastError();
 if(r[18]&&r[18]<sizeof(short_name)) {
  r[19]=lstrcmpiA(short_name,first)!=0 && GetFileAttributesA(first)==INVALID_FILE_ATTRIBUTES;
  lstrcpyA(child,short_name);lstrcatA(child,"\\data.tmp");
 }
 file=CreateFileA(child,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,0,0);
 r[8]=file!=INVALID_HANDLE_VALUE;
 if(r[8]){
  r[9]=ReadFile(file,bytes,8,&n,0)&&n==8;
  if(r[9])for(i=0;i<8;i++)if(bytes[i]!=payload[i])r[9]=0;
  r[10]=CloseHandle(file);
 }
 r[11]=GetFileAttributesA(last);
 r[12]=SetFileAttributesA(last,FILE_ATTRIBUTE_HIDDEN);
 r[13]=GetFileAttributesA(last);
 r[14]=RemoveDirectoryA(last);r[15]=r[14]?0:GetLastError();
 search=FindFirstFileA(last,&found);
 r[16]=search!=INVALID_HANDLE_VALUE;r[27]=r[16]?0:GetLastError();
 if(r[16]){r[17]=!lstrcmpA(found.cFileName,last+3);FindClose(search);}

 n=GetCurrentDirectoryA(sizeof(previous),previous);
 if(n&&n<sizeof(previous)){
  r[20]=SetCurrentDirectoryA(last);r[21]=r[20]?0:GetLastError();
  if(r[20]){
   r[22]=GetCurrentDirectoryA(sizeof(cwd),cwd);
   if(r[22]&&r[22]<sizeof(cwd))r[23]=!lstrcmpiA(cwd,last);
   r[24]=CreateDirectoryA("Relative long child",0);
   r[25]=r[24]?0:GetLastError();
  }
  r[26]=SetCurrentDirectoryA(previous);
 }
 {
 char pattern[260];DWORD count=0,mask=0,error=0;
 lstrcpyA(pattern,last);lstrcatA(pattern,"\\*");
 search=FindFirstFileA(pattern,&found);
 if(search!=INVALID_HANDLE_VALUE){
  do{
   ++count;
   if(!lstrcmpA(found.cFileName,"data.tmp"))mask|=1;
   if(!lstrcmpA(found.cFileName,"Relative long child"))mask|=2;
   if(count==16){error=ERROR_MORE_DATA;break;}
  }while(FindNextFileA(search,&found));
  if(!error)error=GetLastError();
  r[31]=FindClose(search);
 }else error=GetLastError();
 r[29]=count|(error<<16);r[30]=mask;
 }
 /* Retain successful long directory and payload for independent exact-name
  * and byte verification, not only an API success report. */
 log=CreateFileA("C:\\LFNDIRSN.BIN",GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,0,0);
 if(log==INVALID_HANDLE_VALUE)ExitProcess(96);
 if(r[18]&&r[18]<sizeof(short_name))WriteFile(log,short_name,r[18],&got,0);
 CloseHandle(log);
 log=CreateFileA("C:\\LFNDIR.BIN",GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,0,0);
 if(log==INVALID_HANDLE_VALUE)ExitProcess(96);
 WriteFile(log,r,sizeof(r),&got,0);CloseHandle(log);
}
