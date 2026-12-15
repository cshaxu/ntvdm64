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
static WCHAR path[MAX_PATH];
static DWORD returned;
static int drives, directories;
static DWORD GetCurrentDirectoryOem(DWORD cap, UCHAR *output)
{
    int size;
    /* Model residual stack contents. Short queries leave this path untouched. */
    strcpy((char *)output,"D:\\stale");
    if (!path[0]) return returned=0;
    size=WideCharToMultiByte(932,0,path,-1,NULL,0,NULL,NULL);
    if (size>(int)cap) return returned=size;
    return returned=WideCharToMultiByte(932,0,path,-1,(char *)output,cap,NULL,NULL)-1;
}
static void DosWowSetDefaultDrive(UCHAR drive) { ++drives; }
static void DosWowSetCurrentDirectory(UCHAR *name) { ++directories; }
#include THUNK_SOURCE
static int check(DWORD result, int publish)
{
    drives=directories=0;
    return UpdateDosCurrentDirectory(DIR_NT_TO_DOS)==publish && returned==result &&
        drives==publish && directories==publish;
}
int main(void)
{
    if (!check(0,0)) return 1;
    wcscpy(path,L"C:\\");
    for (int i=3;i<131;++i) path[i]=0x8868;
    if (!check(259,1)) return 2;
    path[131]=L'A';
    if (!check(261,0)) return 3;
    puts("WOW_CURRENT_DIRECTORY error=0 exact=259 short=261 stale=0");
    return 0;
}
