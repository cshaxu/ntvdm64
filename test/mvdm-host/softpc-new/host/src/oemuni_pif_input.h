static unsigned char mvdm_host_host_test_image[8192];
static UINT mvdm_host_host_test_length,mvdm_host_host_test_position,mvdm_host_host_test_reads,mvdm_host_host_test_seeks,mvdm_host_host_test_closes,mvdm_host_host_test_fail_read,mvdm_host_host_test_fail_seek;
static int mvdm_host_host_test_active;
static DWORD mvdm_host_host_test_open_error;
static HFILE WINAPI mvdm_host_host_test_fault_open(LPCSTR path,int flags)
{if(strcmp(path,"owned.pif")||flags!=OF_READ||mvdm_host_host_test_active)ExitProcess(98);if(mvdm_host_host_test_open_error){SetLastError(mvdm_host_host_test_open_error);return HFILE_ERROR;}mvdm_host_host_test_active=1;mvdm_host_host_test_position=0;return 7;}
static UINT WINAPI mvdm_host_host_test_fault_read(HFILE file,LPVOID buffer,UINT bytes)
{if(file!=7||!mvdm_host_host_test_active)ExitProcess(98);if(++mvdm_host_host_test_reads==mvdm_host_host_test_fail_read)return (UINT)-1;
 if(mvdm_host_host_test_position+bytes>mvdm_host_host_test_length)ExitProcess(98);memcpy(buffer,mvdm_host_host_test_image+mvdm_host_host_test_position,bytes);mvdm_host_host_test_position+=bytes;return bytes;}
static LONG WINAPI mvdm_host_host_test_fault_seek(HFILE file,LONG offset,int origin)
{if(file!=7||!mvdm_host_host_test_active||origin||offset<0||(UINT)offset>mvdm_host_host_test_length)ExitProcess(98);
 if(++mvdm_host_host_test_seeks==mvdm_host_host_test_fail_seek)return -1;mvdm_host_host_test_position=(UINT)offset;return offset;}
static HFILE WINAPI mvdm_host_host_test_fault_close(HFILE file)
{if(file!=7||!mvdm_host_host_test_active)ExitProcess(98);mvdm_host_host_test_active=0;++mvdm_host_host_test_closes;return 0;}
#define _lopen mvdm_host_host_test_fault_open
#define _lread mvdm_host_host_test_fault_read
#define _llseek mvdm_host_host_test_fault_seek
#define _lclose mvdm_host_host_test_fault_close
