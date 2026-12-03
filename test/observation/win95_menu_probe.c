/* Independent original-Win95 shell link/menu witness; no input synthesis.
 * Original IShellLink resolves the canary targets before launching them.
 */
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#define CINTERFACE
#include <windows.h>
#include <shellapi.h>
#include <objbase.h>
#include <shlobj.h>
static HRESULT (WINAPI *shell_factory)(REFCLSID,REFIID,LPVOID*);
static LONG (WINAPI *reg_open)(HKEY,LPCSTR,DWORD,REGSAM,PHKEY);
static LONG (WINAPI *reg_query)(HKEY,LPCSTR,LPDWORD,LPDWORD,LPBYTE,LPDWORD);
static LONG (WINAPI *reg_close)(HKEY);
static BOOL (WINAPI *shell_execute)(SHELLEXECUTEINFOA*);
#define RegOpenKeyExA reg_open
#define RegQueryValueExA reg_query
#define RegCloseKey reg_close
#define ShellExecuteExA shell_execute
static HANDLE output;
static char line[2048],module[MAX_PATH],programs[MAX_PATH];
static unsigned links,missing,enum_errors;
static BOOL launchCanaries=TRUE;
static BOOL appsOnly=FALSE;
static unsigned add(unsigned n,const char *s){while(*s&&n<2000)line[n++]=*s++;return n;}
static unsigned hex(unsigned n,DWORD x){int i;static const char d[]="0123456789ABCDEF";for(i=7;i>=0;i--)line[n++]=d[(x>>(i*4))&15];return n;}
static void write(unsigned n){DWORD done;line[n++]='\r';line[n++]='\n';WriteFile(output,line,n,&done,0);}
static void value(const char *name,DWORD x){unsigned n=add(0,name);n=add(n,"=");write(hex(n,x));}
static void text(const char *name,const char *x){unsigned n=add(0,name);n=add(n,"=");write(add(n,x));}
static FARPROC bind(const char *dll,const char *name){HMODULE m;FARPROC p;text("BIND_BEGIN",name);m=LoadLibraryA(dll);value("BIND_MODULE",(DWORD)m);if(!m){value("BIND_ERROR",GetLastError());return 0;}p=GetProcAddress(m,name);value("BIND_RESULT",(DWORD)p);return p;}
static char lastTarget[MAX_PATH];
static BOOL inspect(const char *file){
 IShellLinkA *link=0;IPersistFile *persist=0;IClassFactory *factory=0;HRESULT hr;WCHAR wide[MAX_PATH];char target[MAX_PATH];BOOL ok=FALSE;
 text("LINK",file);value("LINK_ATTR",GetFileAttributesA(file));if(!MultiByteToWideChar(CP_ACP,0,file,-1,wide,MAX_PATH))return FALSE;
 /* Use the original shell's in-process object factory, with no marshaling
  * or substituted parser. This does not require a separate OLE32 service. */
 hr=shell_factory(&CLSID_ShellLink,&IID_IClassFactory,(void**)&factory);
 if(SUCCEEDED(hr)){hr=IClassFactory_CreateInstance(factory,0,&IID_IShellLinkA,(void**)&link);IClassFactory_Release(factory);}
 value("CREATE",hr);if(FAILED(hr))return FALSE;
 hr=IShellLinkA_QueryInterface(link,&IID_IPersistFile,(void**)&persist);
 if(SUCCEEDED(hr)){
  hr=IPersistFile_Load(persist,wide,STGM_READ);value("LOAD",hr);
  if(SUCCEEDED(hr)){
   target[0]=0;hr=IShellLinkA_GetPath(link,target,MAX_PATH,0,0);value("GETPATH",hr);
   if(!target[0]){hr=IShellLinkA_Resolve(link,0,SLR_NO_UI);value("RESOLVE",hr);hr=IShellLinkA_GetPath(link,target,MAX_PATH,0,0);value("RESOLVED_GETPATH",hr);}
   text("TARGET",target);lstrcpyA(lastTarget,target);
   value("ATTR",GetFileAttributesA(target));ok=SUCCEEDED(hr)&&target[0]&&GetFileAttributesA(target)!=INVALID_FILE_ATTRIBUTES;
  }
  IPersistFile_Release(persist);
 }
 IShellLinkA_Release(link);return ok;
}
static void enum_error(DWORD error){enum_errors++;value("ENUM_ERROR",error);}
static void enumerate(const char *root){
 static struct {char path[MAX_PATH];unsigned depth;} directories[64];
 static char files[128][MAX_PATH];
 unsigned directory_count=1,dir,index;
 lstrcpyA(directories[0].path,root);

 /* Complete each DOS directory search before opening a child search or
  * invoking SHELL32, which can perform its own filesystem work. */
 for(dir=0;dir<directory_count;dir++){
  const char *parent=directories[dir].path;
  char pattern[MAX_PATH],path[MAX_PATH];WIN32_FIND_DATAA data;HANDLE search;
  DWORD result;unsigned parent_len=(unsigned)lstrlenA(parent),n,entries=0;
  if(parent_len+5>MAX_PATH){enum_error(ERROR_FILENAME_EXCED_RANGE);continue;}
  lstrcpyA(pattern,parent);lstrcatA(pattern,"\\*.*");
  text("SEARCH_BEGIN",pattern);
  search=FindFirstFileA(pattern,&data);
  if(search==INVALID_HANDLE_VALUE){
   result=GetLastError();value("SEARCH_FIRST_ERROR",result);
   if(result!=ERROR_FILE_NOT_FOUND || dir==0)enum_error(result);
   continue;
  }
  value("SEARCH_HANDLE",(DWORD)search);
  do {
   entries++;
   if(!lstrcmpA(data.cFileName,".") || !lstrcmpA(data.cFileName,".."))continue;
   n=parent_len+1+(unsigned)lstrlenA(data.cFileName);
   if(n>=MAX_PATH){enum_error(ERROR_FILENAME_EXCED_RANGE);continue;}
   lstrcpyA(path,parent);lstrcatA(path,"\\");lstrcatA(path,data.cFileName);
   text("ENTRY",path);
   if(data.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY){
    if(directories[dir].depth==5)continue;
    if(directory_count==ARRAYSIZE(directories)){enum_error(ERROR_INSUFFICIENT_BUFFER);continue;}
    lstrcpyA(directories[directory_count].path,path);
    directories[directory_count++].depth=directories[dir].depth+1;
   }else if(n>=4&&!lstrcmpiA(path+n-4,".lnk")){
    if(links==ARRAYSIZE(files)){enum_error(ERROR_INSUFFICIENT_BUFFER);continue;}
    lstrcpyA(files[links++],path);
   }
  }while(FindNextFileA(search,&data));
  result=GetLastError();
  value("SEARCH_ENTRIES",entries);value("SEARCH_NEXT_ERROR",result);
  if(result!=ERROR_NO_MORE_FILES)enum_error(result);
  if(!FindClose(search)){result=GetLastError();value("SEARCH_CLOSE_ERROR",result);enum_error(result);}
 }
 for(index=0;index<links;index++)if(!inspect(files[index]))missing++;
}
static BOOL CALLBACK childText(HWND window,LPARAM unused){char label[256];(void)unused;GetClassNameA(window,label,sizeof(label));text("CHILD_CLASS",label);GetWindowTextA(window,label,sizeof(label));text("CHILD_TEXT",label);return TRUE;}
static BOOL CALLBACK processWindow(HWND window,LPARAM processId){DWORD owner;char label[256];GetWindowThreadProcessId(window,&owner);if(owner==(DWORD)processId){GetClassNameA(window,label,sizeof(label));text("PROCESS_WINDOW_CLASS",label);GetWindowTextA(window,label,sizeof(label));text("PROCESS_WINDOW_TEXT",label);EnumChildWindows(window,childText,0);}return TRUE;}
struct CanaryWindow { DWORD pid; const char *name; HWND window; };
static BOOL CALLBACK canaryWindow(HWND window,LPARAM parameter){
 struct CanaryWindow *search=(struct CanaryWindow*)parameter;DWORD owner;char name[64];
 GetWindowThreadProcessId(window,&owner);
 if(owner==search->pid&&IsWindowVisible(window)&&GetClassNameA(window,name,sizeof(name))&&!lstrcmpiA(name,search->name)){
  search->window=window;return FALSE;
 }
 return TRUE;
}
static void canary(const char *name,const char *file,const char *className){
 static STARTUPINFOA startup;static PROCESS_INFORMATION process;char path[MAX_PATH];DWORD start,code=0;BOOL loaded;
 struct CanaryWindow search;
 lstrcpyA(path,module);lstrcatA(path,file);text("CANARY",name);loaded=inspect(path);value("CANARY_TARGET_OK",loaded);
 if(!loaded||!launchCanaries)return;
 startup.cb=sizeof(startup);process.hProcess=0;process.hThread=0;
 value("CREATEPROCESS",CreateProcessA(lastTarget,0,0,0,FALSE,0,0,0,&startup,&process));value("CREATE_ERROR",GetLastError());
 search.pid=process.dwProcessId;search.name=className;search.window=0;start=GetTickCount();
 if(process.hProcess)do{
  EnumWindows(canaryWindow,(LPARAM)&search);
  if(search.window||WaitForSingleObject(process.hProcess,25)!=WAIT_TIMEOUT)break;
 }while(GetTickCount()-start<5000);
 text("CANARY_CLASS",className);value("CANARY_WINDOW",!!search.window);
 if(!search.window&&process.hProcess)EnumWindows(processWindow,(LPARAM)process.dwProcessId);
 if(process.hProcess){GetExitCodeProcess(process.hProcess,&code);value("CANARY_PROCESS",code);}
 if(search.window)PostMessageA(search.window,WM_CLOSE,0,0);
 if(process.hThread)CloseHandle(process.hThread);
 if(process.hProcess){value("CANARY_CLOSE_WAIT",WaitForSingleObject(process.hProcess,5000));CloseHandle(process.hProcess);}
}
__declspec(noreturn) void entry(void){
 HRESULT hr;HKEY key=0;DWORD size=MAX_PATH,type=0,i,start,version=GetVersion();MEMORYSTATUS memory;char path[MAX_PATH];
 GetModuleFileNameA(0,module,MAX_PATH);
 for(i=(DWORD)lstrlenA(module);i;i--)if(module[i-1]=='\\'){module[i]=0;break;}
 lstrcpyA(path,module);lstrcatA(path,"MENU95.LOG");
 output=CreateFileA(path,GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,0,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,0);
 if(output==INVALID_HANDLE_VALUE)ExitProcess(91);
 start=GetTickCount();
 while(!FindWindowA("Shell_TrayWnd",0)||!FindWindowA("Progman",0)){
  if(GetTickCount()-start>=20000){text("DESKTOP","TIMEOUT");CloseHandle(output);ExitProcess(93);}
  Sleep(100);
 }
 text("DESKTOP","READY");
 value("GUEST_VERSION",version);value("ACP",GetACP());
 memory.dwLength=sizeof(memory);GlobalMemoryStatus(&memory);value("TOTAL_PHYS",memory.dwTotalPhys);value("AVAIL_PHYS",memory.dwAvailPhys);value("AVAIL_VIRTUAL",memory.dwAvailVirtual);
 if(!(version&0x80000000u)||(version&0xffffu)!=4){CloseHandle(output);ExitProcess(90);}
 reg_open=(void*)bind("ADVAPI32.DLL","RegOpenKeyExA");reg_query=(void*)bind("ADVAPI32.DLL","RegQueryValueExA");reg_close=(void*)bind("ADVAPI32.DLL","RegCloseKey");
 shell_execute=(void*)bind("SHELL32.DLL","ShellExecuteExA");
 shell_factory=(void*)bind("SHELL32.DLL","DllGetClassObject");
 if(!shell_factory||!reg_open||!reg_query||!reg_close||!shell_execute){CloseHandle(output);ExitProcess(92);}
 {char path[MAX_PATH];lstrcpyA(path,module);lstrcatA(path,"INSPECT.TAG");if(GetFileAttributesA(path)!=INVALID_FILE_ATTRIBUTES)launchCanaries=FALSE;value("LAUNCH_ENABLED",launchCanaries);}
 {char path[MAX_PATH];lstrcpyA(path,module);lstrcatA(path,"APPS.TAG");appsOnly=GetFileAttributesA(path)!=INVALID_FILE_ATTRIBUTES;value("APPS_ONLY",appsOnly);}
 hr=S_OK;
 if(SUCCEEDED(hr)){
  value("REGOPEN",RegOpenKeyExA(HKEY_CURRENT_USER,"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Shell Folders",0,KEY_QUERY_VALUE,&key));
  if(key){value("REGQUERY",RegQueryValueExA(key,"Programs",0,&type,(BYTE*)programs,&size));RegCloseKey(key);}
  text("PROGRAMS",programs);if(programs[0]&&!appsOnly)enumerate(programs);
  value("MENU_LINKS",links);value("MENU_MISSING",missing);value("MENU_ENUM_ERRORS",enum_errors);
  {char path[MAX_PATH];lstrcpyA(path,module);lstrcatA(path,"\xb2\xe2\xca\xd4.LNK");value("CHINESE_FILENAME",inspect(path));}
  canary("NOTEPAD","NOTE.LNK","Notepad");
  canary("PAINT","PAINT.LNK","MSPaintApp");
  canary("WORDPAD","WORD.LNK","WordPadClass");
 }
 write(add(0,"MENU_INSPECTION_COMPLETE"));
 value("SHUTDOWN_REQUESTED",ExitWindowsEx(EWX_SHUTDOWN,0));CloseHandle(output);ExitProcess(0);
}
