/* Original WOW synchronization with a bounded CP932 current-directory provider. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
typedef enum { DIR_NT_TO_DOS, DIR_DOS_TO_NT } UDCDFUNC;
typedef struct { int TDB_sig, TDB_Drive; char TDB_LFNDirectory[MAX_PATH]; } *PTDB;
static WORD *pCurTDB, *pCurDirOwner;
static struct { ULONG_PTR lpCurDrv; } DosWowData;
static char *CurDirs[26];
#define WOW32ASSERT(x) ((void)0)
#define Dumpdir(a,b) ((void)0)
#define LOGDEBUG(a,b) ((void)0)
#define SEGPTR(a,b) NULL
#define TDB_SIGNATURE 1
#define TDB_DIR_VALID 128
#define SetCurrentDirectoryOem(p) FALSE
#define DosWowUpdateCDSDir(a,b) ((void)0)
#define DosWowUpdateTDBDir(a,b) ((void)0)
#define DosWowGetCurrentDirectory(a,b) 1
static WCHAR mvdm_host_wow32_test_path[MAX_PATH];
static DWORD mvdm_host_wow32_test_returned;
static int mvdm_host_wow32_test_drives, mvdm_host_wow32_test_directories;
static DWORD GetCurrentDirectoryOem(DWORD cap, UCHAR *output)
{
    int size;
    /* Model residual stack contents. Short queries leave this path untouched. */
    strcpy((char *)output,"D:\\stale");
    if (!mvdm_host_wow32_test_path[0]) return mvdm_host_wow32_test_returned=0;
    size=WideCharToMultiByte(932,0,mvdm_host_wow32_test_path,-1,NULL,0,NULL,NULL);
    if (size>(int)cap) return mvdm_host_wow32_test_returned=size;
    return mvdm_host_wow32_test_returned=WideCharToMultiByte(932,0,mvdm_host_wow32_test_path,-1,(char *)output,cap,NULL,NULL)-1;
}
static void DosWowSetDefaultDrive(UCHAR drive) { ++mvdm_host_wow32_test_drives; }
static void DosWowSetCurrentDirectory(UCHAR *name) { ++mvdm_host_wow32_test_directories; }
#include THUNK_SOURCE
static int mvdm_host_wow32_test_check(DWORD result, int publish)
{
    mvdm_host_wow32_test_drives=mvdm_host_wow32_test_directories=0;
    return UpdateDosCurrentDirectory(DIR_NT_TO_DOS)==publish && mvdm_host_wow32_test_returned==result &&
        mvdm_host_wow32_test_drives==publish && mvdm_host_wow32_test_directories==publish;
}
int main(void)
{
    if (!mvdm_host_wow32_test_check(0,0)) return 1;
    wcscpy(mvdm_host_wow32_test_path,L"C:\\");
    for (int i=3;i<131;++i) mvdm_host_wow32_test_path[i]=0x8868;
    if (!mvdm_host_wow32_test_check(259,1)) return 2;
    mvdm_host_wow32_test_path[131]=L'A';
    if (!mvdm_host_wow32_test_check(261,0)) return 3;
    puts("WOW_CURRENT_DIRECTORY error=0 exact=259 short=261 stale=0");
    return 0;
}
