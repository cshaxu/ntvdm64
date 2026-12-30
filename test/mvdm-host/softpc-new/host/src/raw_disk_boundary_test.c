/* Original host disk function bodies with counted in-process I/O substitutes.
 * The mapped drive configuration lives only in memory. */
#include <windows.h>
#include <winioctl.h>
#include <stdio.h>
#include <wchar.h>
#include "compat/include/guest_fs.h"
#include "../../../../support/unit/mock_fs.h"
typedef BYTE UTINY;
typedef struct mvdm_host_host_test_disk_state {
    HANDLE fdisk_fd;
    CHAR drive_letter;
    BOOL auto_locked;
    USHORT owner_pdb;
    DWORD align_factor,idle_counter;
    CHAR device_name[16];
} FDISKDATA,*PFDISKDATA;
typedef struct mvdm_host_host_test_floppy_state {
    HANDLE diskette_fd;
    BOOL auto_locked;
    USHORT owner_pdb;
    DWORD align_factor,idle_counter;
    CHAR device_name[16];
} FLOPPY,*FLP;
static FDISKDATA mvdm_host_host_test_fixed;
static FLOPPY floppy_data[26];
static DWORD cur_align_factor,fdisk_open_count,floppy_open_count,mvdm_host_host_test_activity;
static DWORD *pFDAccess=&mvdm_host_host_test_activity;
static BYTE mvdm_host_host_test_scratch[512],*disk_buffer;
static BOOL fdc_reset;
static USHORT pdb=7,*pusCurrentPDB=&pdb;
static unsigned mvdm_host_host_test_opens,mvdm_host_host_test_reads,mvdm_host_host_test_writes,mvdm_host_host_test_ioctls;
#define FDISK_IDLE_PERIOD 10
#define FLOPPY_IDLE_PERIOD 10
#define RMB_RETRY 1
#define NOSUPPORT_HARDDISK 1
static BOOL close_fdisk(PFDISKDATA d){d->fdisk_fd=INVALID_HANDLE_VALUE;return TRUE;}
static BOOL nt_floppy_close(BYTE d){floppy_data[d].diskette_fd=INVALID_HANDLE_VALUE;return TRUE;}
static void host_direct_access_error(ULONG reason){(void)reason;}
static int DiskOpenRetry(char drive){(void)drive;return 0;}
static PBYTE get_aligned_disk_buffer(void){return mvdm_host_host_test_scratch;}
static PFDISKDATA get_fdisk_data(BYTE drive){(void)drive;return &mvdm_host_host_test_fixed;}
static HANDLE WINAPI mvdm_host_host_test_trap_open(LPCSTR name,DWORD access,DWORD share,
    LPSECURITY_ATTRIBUTES sa,DWORD disposition,DWORD flags,HANDLE template_file)
{
    (void)name;(void)access;(void)share;(void)sa;(void)disposition;(void)flags;(void)template_file;
    ++mvdm_host_host_test_opens;return (HANDLE)(ULONG_PTR)0x1234;
}
static ULONG disk_read(HANDLE h,PLARGE_INTEGER off,ULONG size,PBYTE buffer)
{(void)h;(void)off;(void)buffer;++mvdm_host_host_test_reads;return size;}
static ULONG disk_write(HANDLE h,PLARGE_INTEGER off,ULONG size,PBYTE buffer)
{(void)h;(void)off;(void)buffer;++mvdm_host_host_test_writes;return size;}
static BOOL disk_verify(HANDLE h,PLARGE_INTEGER off,ULONG size)
{(void)h;(void)off;(void)size;++mvdm_host_host_test_reads;return TRUE;}
static BOOL WINAPI mvdm_host_host_test_trap_ioctl(HANDLE h,DWORD code,LPVOID in,DWORD ni,LPVOID out,
    DWORD no,LPDWORD returned,LPOVERLAPPED overlapped)
{(void)h;(void)code;(void)in;(void)ni;(void)out;(void)no;(void)overlapped;
 ++mvdm_host_host_test_ioctls;if(returned)*returned=0;return TRUE;}
#undef CreateFile
#define CreateFile mvdm_host_host_test_trap_open
#define DeviceIoControl mvdm_host_host_test_trap_ioctl
#include "raw-fixed-handles.inc"
#include "raw-fixed-io.inc"
#include "raw-floppy-handles.inc"
#include "raw-floppy-io.inc"
#undef CreateFile
#undef DeviceIoControl
#define MVDM_HOST_HOST_TEST_CHECK(x) do {if(!(x)){printf("RAW_FAIL line=%u error=%lu\n",__LINE__,GetLastError());goto done;}}while(0)
static DWORD mvdm_host_host_test_failed_context(void *arg,compat_guest_fs_drives **out)
{(void)arg;*out=NULL;return ERROR_INVALID_STATE;}
/* Exercise the BDS-missing geometry path without opening any volume. */
static unsigned mvdm_host_host_test_dpm_opens;
static DWORD mvdm_host_host_test_dpm_error;
static BOOL mvdm_host_host_test_dpm_carry;
#define demGetDiskFreeSpace(d,a,b,c,e) (SetLastError(ERROR_PATH_NOT_FOUND),space_ok)
#define CreateFileA(a,b,c,d,e,f,g) (++mvdm_host_host_test_dpm_opens,SetLastError(ERROR_ACCESS_DENIED),INVALID_HANDLE_VALUE)
#define demWinErrorToDosError(error) (error)
#define setAX(value) (mvdm_host_host_test_dpm_error=(value))
#define setCF(value) (mvdm_host_host_test_dpm_carry=(value))
static void mvdm_host_host_test_geometry(BYTE Drive, BOOL space_ok)
{
    HANDLE hVolume;
    CHAR achRoot[]="\\\\.\\?:";
    mvdm_host_host_test_dpm_error=mvdm_host_host_test_dpm_carry=0;
#include "raw-dem-dpm.inc"
}
#undef demGetDiskFreeSpace
#undef CreateFileA
#undef demWinErrorToDosError
#undef setAX
#undef setCF
static BOOL mvdm_host_host_test_blocked_io(void)
{
    LARGE_INTEGER off;off.QuadPart=0;
    return !nt_fdisk_read(0,&off,512,mvdm_host_host_test_scratch) && !nt_fdisk_write(0,&off,512,mvdm_host_host_test_scratch)
        && !nt_fdisk_verify(0,&off,512) && !nt_floppy_read(0,0,512,mvdm_host_host_test_scratch)
        && !nt_floppy_write(0,0,512,mvdm_host_host_test_scratch) && !nt_floppy_format(0,0,0,F3_1Pt44_512)
        && !nt_floppy_verify(0,0,512);
}
int main(void)
{
    WCHAR root[MAX_PATH],ini[MAX_PATH],text[2048];
    compat_guest_fs_drives *context=NULL;
    HANDLE file=INVALID_HANDLE_VALUE;DWORD written;int count,result=1;
    wcscpy_s(root,MAX_PATH,L"X:\\mapped");
    MVDM_HOST_HOST_TEST_CHECK(unit_directory(root,NULL));
    MVDM_HOST_HOST_TEST_CHECK(swprintf_s(ini,MAX_PATH,L"%ls\\raw-test.ini",root)>0);
    count=swprintf_s(text,2048,L"\xfeff[Drives]\r\nA=%ls\r\nB=%ls\r\nC=%ls\r\n",root,root,root);
    MVDM_HOST_HOST_TEST_CHECK(count>0);
    file=CreateFileW(ini,GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
    MVDM_HOST_HOST_TEST_CHECK(file!=INVALID_HANDLE_VALUE);
    MVDM_HOST_HOST_TEST_CHECK(WriteFile(file,text,count*sizeof(WCHAR),&written,NULL) && written==count*sizeof(WCHAR));
    CloseHandle(file);file=INVALID_HANDLE_VALUE;
    MVDM_HOST_HOST_TEST_CHECK(!compat_guest_fs_drives_open(ini,&context) && context);
    compat_guest_fs_bind(context);
    mvdm_host_host_test_geometry(2,FALSE);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_dpm_carry && mvdm_host_host_test_dpm_error==ERROR_PATH_NOT_FOUND && !mvdm_host_host_test_dpm_opens);
    mvdm_host_host_test_geometry(2,TRUE);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_dpm_carry && mvdm_host_host_test_dpm_error==ERROR_NOT_SUPPORTED && !mvdm_host_host_test_dpm_opens);
    mvdm_host_host_test_geometry(26,TRUE);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_dpm_carry && mvdm_host_host_test_dpm_error==ERROR_INVALID_DRIVE && !mvdm_host_host_test_dpm_opens);
    mvdm_host_host_test_fixed.drive_letter='C';mvdm_host_host_test_fixed.fdisk_fd=INVALID_HANDLE_VALUE;
    floppy_data[0].diskette_fd=INVALID_HANDLE_VALUE;
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_blocked_io() && !mvdm_host_host_test_opens && !mvdm_host_host_test_reads && !mvdm_host_host_test_writes && !mvdm_host_host_test_ioctls);
    MVDM_HOST_HOST_TEST_CHECK(GetLastError()==ERROR_NOT_SUPPORTED);
    mvdm_host_host_test_fixed.fdisk_fd=floppy_data[0].diskette_fd=(HANDLE)(ULONG_PTR)0x1234;
    mvdm_host_host_test_fixed.owner_pdb=floppy_data[0].owner_pdb=pdb;
    mvdm_host_host_test_fixed.auto_locked=floppy_data[0].auto_locked=TRUE;
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_blocked_io() && !mvdm_host_host_test_opens && !mvdm_host_host_test_reads && !mvdm_host_host_test_writes && !mvdm_host_host_test_ioctls);
    compat_guest_fs_select_provider(mvdm_host_host_test_failed_context,NULL);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_blocked_io() && !mvdm_host_host_test_opens && !mvdm_host_host_test_reads && !mvdm_host_host_test_writes && !mvdm_host_host_test_ioctls);
    MVDM_HOST_HOST_TEST_CHECK(GetLastError()==ERROR_INVALID_STATE);
    mvdm_host_host_test_geometry(2,TRUE);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_dpm_carry && mvdm_host_host_test_dpm_error==ERROR_INVALID_STATE && !mvdm_host_host_test_dpm_opens);
    compat_guest_fs_select_provider(NULL,NULL);
    mvdm_host_host_test_geometry(4,TRUE);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_dpm_carry && mvdm_host_host_test_dpm_error==ERROR_ACCESS_DENIED && mvdm_host_host_test_dpm_opens==1);
    puts("DEM_GEOMETRY_ORDER_AND_VOLUME_BOUNDARY_OK");
    /* Sensitivity: unconfigured E and no-map A really reach the fake I/O. */
    mvdm_host_host_test_fixed.drive_letter='E';mvdm_host_host_test_fixed.fdisk_fd=INVALID_HANDLE_VALUE;
    {LARGE_INTEGER off;off.QuadPart=0;MVDM_HOST_HOST_TEST_CHECK(nt_fdisk_write(0,&off,512,mvdm_host_host_test_scratch)==512);}
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_opens==1 && mvdm_host_host_test_writes==1);
    compat_guest_fs_bind(NULL);floppy_data[0].diskette_fd=INVALID_HANDLE_VALUE;
    MVDM_HOST_HOST_TEST_CHECK(nt_floppy_format(0,0,0,F3_1Pt44_512));
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_opens==2 && mvdm_host_host_test_ioctls==1);
    puts("PASS original fixed/floppy read-write-verify-format: mapped and cached denied; invalid context denied; native traps sensitive; no real volume opened");
    result=0;
done:
    compat_guest_fs_select_provider(NULL,NULL);compat_guest_fs_bind(NULL);
    compat_guest_fs_drives_close(context);
    if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);
    return result;
}
