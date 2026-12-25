/* Exact original KnownDLL initializer;controlled registry and filesystem boundaries. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef char *PSZ;
#define MAX_KNOWN_DLLS 32
#define LOGDEBUG(a,b) ((void)0)
#define malloc_w_or_die malloc
static char *apszKnownDLL[MAX_KNOWN_DLLS],*pszControlExeWinDirPath,*pszProgmanExeWinDirPath,*pszControlExeSysDirPath,*pszProgmanExeSysDirPath;
static const char *pszWindowsDirectory="O:\\W31",*pszSystemDirectory="O:\\WINNT\\SYSTEM32";
static const char szBackslashControlExe[]="\\control.exe",szBackslashProgmanExe[]="\\progman.exe";
static unsigned mvdm_host_wow32_test_queries,mvdm_host_wow32_test_checks,mvdm_host_wow32_test_failures,mvdm_host_wow32_test_mode;
#define MVDM_HOST_WOW32_TEST_CHECK(x) do {++mvdm_host_wow32_test_checks;if(!(x)){++mvdm_host_wow32_test_failures;printf("FAIL line%d %s\n",__LINE__,#x);}}while(0)
static LONG mvdm_host_wow32_test_query(HKEY h,LPCSTR name,LPDWORD reserved,LPDWORD type,LPBYTE data,LPDWORD size) {
 const char value[]="FOO.DLL BAR.DLL";(void)name;(void)reserved;++mvdm_host_wow32_test_queries;
 if(!h)return ERROR_INVALID_HANDLE;
 *type=mvdm_host_wow32_test_mode==2?REG_DWORD:REG_SZ;MVDM_HOST_WOW32_TEST_CHECK(*size>=sizeof(value));memcpy(data,value,sizeof(value));*size=sizeof(value);return 0;
}
#define RegQueryValueEx mvdm_host_wow32_test_query
static DWORD GetFileAttributesOem(LPCSTR p){(void)p;return 0xffffffff;}
static BOOL SetFileAttributesOem(LPCSTR p,DWORD a){(void)p;(void)a;MVDM_HOST_WOW32_TEST_CHECK(0);return FALSE;}
#define WOW32_strchr strchr
#define WOW32_strlwr _strlwr
#include THUNK_SOURCE
int main(void){
 for(mvdm_host_wow32_test_mode=0;mvdm_host_wow32_test_mode<3;++mvdm_host_wow32_test_mode){
  mvdm_host_wow32_test_queries=0;WK32InitWowIsKnownDLL(mvdm_host_wow32_test_mode?(HANDLE)1:NULL);
  MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_queries==1u);
  MVDM_HOST_WOW32_TEST_CHECK(!strcmp(pszControlExeWinDirPath,"O:\\W31\\control.exe"));
  MVDM_HOST_WOW32_TEST_CHECK(!strcmp(pszProgmanExeWinDirPath,"O:\\W31\\progman.exe"));
  MVDM_HOST_WOW32_TEST_CHECK(!strcmp(pszControlExeSysDirPath,"O:\\WINNT\\SYSTEM32\\control.exe"));
  MVDM_HOST_WOW32_TEST_CHECK(!strcmp(pszProgmanExeSysDirPath,"O:\\WINNT\\SYSTEM32\\progman.exe"));
  if(mvdm_host_wow32_test_mode==1){MVDM_HOST_WOW32_TEST_CHECK(apszKnownDLL[0]&&!strcmp(apszKnownDLL[0],"foo.dll"));MVDM_HOST_WOW32_TEST_CHECK(apszKnownDLL[1]&&!strcmp(apszKnownDLL[1],"bar.dll"));free(apszKnownDLL[0]);}
  else MVDM_HOST_WOW32_TEST_CHECK(apszKnownDLL[0]==NULL);
  memset(apszKnownDLL,0,sizeof(apszKnownDLL));free(pszControlExeWinDirPath);free(pszProgmanExeWinDirPath);free(pszControlExeSysDirPath);free(pszProgmanExeSysDirPath);
 }
 printf("KNOWN_DLL checks=%u failures=%u\n",mvdm_host_wow32_test_checks,mvdm_host_wow32_test_failures);return mvdm_host_wow32_test_failures?1:0;
}
