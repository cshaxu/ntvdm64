/* Actual product dispatcher object; service 4 uses the production directory body. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
static unsigned mvdm_host_command_test_selected, mvdm_host_command_test_calls, mvdm_host_command_test_carry;
extern int CmdDispatch(unsigned long);
void setCF(unsigned value) { mvdm_host_command_test_carry=value; }
void cmdExitVDM(void) { mvdm_host_command_test_selected=0; ++mvdm_host_command_test_calls; }
void cmdGetNextCmd(void) { mvdm_host_command_test_selected=1; ++mvdm_host_command_test_calls; }
void cmdComSpec(void) { mvdm_host_command_test_selected=2; ++mvdm_host_command_test_calls; }
void cmdSaveWorld(void) { mvdm_host_command_test_selected=3; ++mvdm_host_command_test_calls; }
void cmdSetInfo(void) { mvdm_host_command_test_selected=5; ++mvdm_host_command_test_calls; }
void cmdGetStdHandle(void) { mvdm_host_command_test_selected=6; ++mvdm_host_command_test_calls; }
void cmdCheckBinary(void) { mvdm_host_command_test_selected=7; ++mvdm_host_command_test_calls; }
void cmdExec(void) { mvdm_host_command_test_selected=8; ++mvdm_host_command_test_calls; }
void cmdInitConsole(void) { mvdm_host_command_test_selected=9; ++mvdm_host_command_test_calls; }
void cmdExecComspec32(void) { mvdm_host_command_test_selected=10; ++mvdm_host_command_test_calls; }
void cmdReturnExitCode(void) { mvdm_host_command_test_selected=11; ++mvdm_host_command_test_calls; }
void cmdGetConfigSys(void) { mvdm_host_command_test_selected=12; ++mvdm_host_command_test_calls; }
void cmdGetAutoexecBat(void) { mvdm_host_command_test_selected=13; ++mvdm_host_command_test_calls; }
void cmdGetKbdLayout(void) { mvdm_host_command_test_selected=14; ++mvdm_host_command_test_calls; }
void cmdGetInitEnvironment(void) { mvdm_host_command_test_selected=15; ++mvdm_host_command_test_calls; }
void cmdGetStartInfo(void) { mvdm_host_command_test_selected=16; ++mvdm_host_command_test_calls; }

#define MAXIMUM_VDM_CURRENT_DIR 64
typedef struct { USHORT segment, offset; } mvdm_guest_location;
static unsigned mvdm_host_command_test_ax, mvdm_host_command_test_length, mvdm_host_command_test_written, mvdm_host_command_test_drive, mvdm_host_command_test_reject;
static int mvdm_host_command_test_updated;
static char mvdm_host_command_test_guest[MAXIMUM_VDM_CURRENT_DIR + 4];
#define getAL() 2
#define getDS() 123
#define getSI() 9
#define setAX(value) (mvdm_host_command_test_ax=(value))
#define demGetPhysicalDriveType(index) mvdm_host_command_test_drive
#define GetDriveTypeOem(root) DRIVE_FIXED
static void mvdm_guest_location_set_real_mode(mvdm_guest_location *loc, USHORT ds, USHORT si)
{
    mvdm_host_command_test_selected=4; ++mvdm_host_command_test_calls;
    loc->segment=ds; loc->offset=si;
}
static int mvdm_guest_location_copy_to_guest(mvdm_guest_location *loc, PBYTE src, unsigned size)
{
    if (mvdm_host_command_test_reject || loc->segment!=123 || loc->offset!=9 || size>=sizeof(mvdm_host_command_test_guest)) return 0;
    memcpy(mvdm_host_command_test_guest,src,size);
    mvdm_host_command_test_written=size;
    return 1;
}
static DWORD GetEnvironmentVariableOem(char *key, char *out, DWORD cap)
{
    if (strcmp(key,"=C:") || cap!=sizeof(mvdm_host_command_test_guest)-1) return MAXDWORD;
    if (mvdm_host_command_test_length>=cap) return mvdm_host_command_test_length+1;
    memset(out,'x',mvdm_host_command_test_length);
    out[mvdm_host_command_test_length]=0;
    return mvdm_host_command_test_length;
}
static void SetEnvironmentVariableOem(char *key, char *value)
{
    if (strcmp(key,"=C:") || (value && (strcmp(value,"C:\\") || mvdm_host_command_test_written!=4 || memcmp(mvdm_host_command_test_guest,value,4))))
        mvdm_host_command_test_updated=2;
    else mvdm_host_command_test_updated=value ? 1 : -1;
}
#include "cmd-directory-body.inc"

static int mvdm_host_command_test_directory(unsigned kind, unsigned size, unsigned fail)
{
    unsigned error=fail || size>=sizeof(mvdm_host_command_test_guest)-1 || kind==DRIVE_NO_ROOT_DIR;
    unsigned want=error ? 0 : (size ? size+1 : 4);
    mvdm_host_command_test_drive=kind; mvdm_host_command_test_length=size; mvdm_host_command_test_reject=fail;
    mvdm_host_command_test_carry=2; mvdm_host_command_test_ax=7; mvdm_host_command_test_updated=mvdm_host_command_test_written=0;
    memset(mvdm_host_command_test_guest,'?',sizeof(mvdm_host_command_test_guest));
    return CmdDispatch(4) && mvdm_host_command_test_carry==error && mvdm_host_command_test_ax==(error ? 0 : 7) &&
        mvdm_host_command_test_updated==(kind==DRIVE_NO_ROOT_DIR ? -1 : (!size && !error)) &&
        mvdm_host_command_test_written==want && mvdm_host_command_test_guest[want]=='?' && (!want || !mvdm_host_command_test_guest[want-1]) &&
        (!want || !size || (mvdm_host_command_test_guest[0]=='x' && mvdm_host_command_test_guest[size-1]=='x'));
}

int main(void)
{
    unsigned i;
    for (i=0;i<17;++i) {
        mvdm_host_command_test_selected=99;mvdm_host_command_test_calls=0;mvdm_host_command_test_carry=0;
        if (!CmdDispatch(i) || mvdm_host_command_test_selected!=i || mvdm_host_command_test_calls!=1 || mvdm_host_command_test_carry) return 1;
    }
    puts("COMMAND_ORIGINAL_OBJECT_17_ROUTES_OK");
    for (i=17;i<=30;++i) {
        mvdm_host_command_test_selected=99;mvdm_host_command_test_calls=0;mvdm_host_command_test_carry=0;
        if (!CmdDispatch(i) || mvdm_host_command_test_selected!=99 || mvdm_host_command_test_calls || mvdm_host_command_test_carry!=1) return 2;
    }
    puts("COMMAND_XP_UNIMPLEMENTED_ROUTES_SET_CARRY_OK");
    for (i=0;i<2;++i)
        if (!mvdm_host_command_test_directory(DRIVE_FIXED,0,i) || !mvdm_host_command_test_directory(DRIVE_FIXED,15,i) ||
            !mvdm_host_command_test_directory(DRIVE_FIXED,66,i)) return 3;
    if (!mvdm_host_command_test_directory(DRIVE_FIXED,67,0) || !mvdm_host_command_test_directory(DRIVE_FIXED,150,0) ||
        !mvdm_host_command_test_directory(DRIVE_NO_ROOT_DIR,0,0) || !mvdm_host_command_test_directory(DRIVE_UNKNOWN,0,0)) return 4;
    puts("COMMAND_DIRECTORY_10_CASES_OK");
    return 0;
}
