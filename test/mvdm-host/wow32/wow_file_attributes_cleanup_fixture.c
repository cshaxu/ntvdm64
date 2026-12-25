/* Exact selected thunk; guest addressing and pathname/API providers are bounded
 * test substitutes. This proves cleanup ownership, not DOS path integration. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
typedef struct {WORD pszPathSegment,pszPathOffset,wAttributes;} mvdm_host_wow32_test_args,*PWOWFILESETATTRIBUTES16,*PVDMFRAME;
typedef mvdm_host_wow32_test_args WOWFILESETATTRIBUTES16;
static char *mvdm_host_wow32_test_input;static BYTE mvdm_host_wow32_test_drive;static struct {ULONG_PTR lpCurDrv;} DosWowData;
static int mvdm_host_wow32_test_normalizes,mvdm_host_wow32_test_sets,mvdm_host_wow32_test_frees,mvdm_host_wow32_test_pipe_case,mvdm_host_wow32_test_normalize_failure,mvdm_host_wow32_test_set_failure,mvdm_host_wow32_test_checks,mvdm_host_wow32_test_failures;
static DWORD mvdm_host_wow32_test_seen_attributes;
#define FASTCALL
#define GETARGPTR(frame,size,p) ((p)=(frame))
#define FREEARGPTR(p) ((void)0)
#define FETCHWORD(x) (x)
#define SEGPTR(s,o) mvdm_host_wow32_test_input
#define WOW32ASSERT(x) ((void)0)
#define IS_ASCII_PATH_SEPARATOR(c) ((c)=='\\'||(c)=='/')
#define DOS_ATTR_MASK 0x003f
#define MVDM_HOST_WOW32_TEST_CHECK(x) do{++mvdm_host_wow32_test_checks;if(!(x)){++mvdm_host_wow32_test_failures;printf("FAIL line=%d %s\n",__LINE__,#x);}}while(0)
static PSTR NormalizeDosPath(PSTR path,WORD current,PBOOL pipe) {
 (void)current;++mvdm_host_wow32_test_normalizes;*pipe=mvdm_host_wow32_test_pipe_case;
 if(mvdm_host_wow32_test_normalize_failure)return NULL;
 return mvdm_host_wow32_test_pipe_case?(PSTR)LocalAlloc(LMEM_FIXED,8):path;
}
static BOOL SetFileAttributesOem(PSTR path,DWORD attributes){MVDM_HOST_WOW32_TEST_CHECK(path!=NULL);++mvdm_host_wow32_test_sets;mvdm_host_wow32_test_seen_attributes=attributes;SetLastError(ERROR_ACCESS_DENIED);return !mvdm_host_wow32_test_set_failure;}
static HLOCAL mvdm_host_wow32_test_free_owned(HLOCAL p){++mvdm_host_wow32_test_frees;return LocalFree(p);}
#define LocalFree mvdm_host_wow32_test_free_owned
#include THUNK_SOURCE
#undef LocalFree
static void mvdm_host_wow32_test_run(char *path,int pipe,int nf,int sf,WORD attributes,ULONG expected,int n,int s,int f) {
 mvdm_host_wow32_test_args args={0,0,attributes};ULONG result;
 mvdm_host_wow32_test_input=path;mvdm_host_wow32_test_pipe_case=pipe;mvdm_host_wow32_test_normalize_failure=nf;mvdm_host_wow32_test_set_failure=sf;mvdm_host_wow32_test_normalizes=mvdm_host_wow32_test_sets=mvdm_host_wow32_test_frees=0;mvdm_host_wow32_test_seen_attributes=0;
 result=WK32WOWFileSetAttributes(&args);
 MVDM_HOST_WOW32_TEST_CHECK(result==expected);MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_normalizes==n);MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_sets==s);MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_frees==f);
 if(s)MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_seen_attributes==((attributes?attributes:FILE_ATTRIBUTE_NORMAL)&DOS_ATTR_MASK));
}
int main(void){
 DosWowData.lpCurDrv=(ULONG_PTR)&mvdm_host_wow32_test_drive;
 mvdm_host_wow32_test_run("C:\\dir\\",0,0,0,0,0xffff0003,0,0,0);
 mvdm_host_wow32_test_run("C:\\dir/",0,0,0,0,0xffff0003,0,0,0);
 mvdm_host_wow32_test_run("C:\\",0,0,0,0,0,1,1,0);
 mvdm_host_wow32_test_run("\\",0,0,0,0,0,1,1,0);
 mvdm_host_wow32_test_run("file",0,0,0,0xffff,0,1,1,0);
 mvdm_host_wow32_test_run("file",0,0,1,1,0xffff0005,1,1,0);
 mvdm_host_wow32_test_run("file",0,1,0,0,0xffff0003,1,0,0);
 mvdm_host_wow32_test_run("pipe",1,0,0,1,0,1,1,1);
 mvdm_host_wow32_test_run("pipe",1,0,1,1,0xffff0005,1,1,1);
 mvdm_host_wow32_test_run("pipe",1,1,0,0,0xffff0003,1,0,1);
 printf("WOW_FILE_ATTRIBUTES checks=%d failures=%d\n",mvdm_host_wow32_test_checks,mvdm_host_wow32_test_failures);return mvdm_host_wow32_test_failures?1:0;
}
