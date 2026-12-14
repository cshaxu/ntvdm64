/* Actual product dispatcher object; service 4 uses the production directory body. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
static unsigned selected, calls, carry;
extern int CmdDispatch(unsigned long);
void setCF(unsigned value) { carry=value; }
void cmdExitVDM(void) { selected=0; ++calls; }
void cmdGetNextCmd(void) { selected=1; ++calls; }
void cmdComSpec(void) { selected=2; ++calls; }
void cmdSaveWorld(void) { selected=3; ++calls; }
void cmdSetInfo(void) { selected=5; ++calls; }
void cmdGetStdHandle(void) { selected=6; ++calls; }
void cmdCheckBinary(void) { selected=7; ++calls; }
void cmdExec(void) { selected=8; ++calls; }
void cmdInitConsole(void) { selected=9; ++calls; }
void cmdExecComspec32(void) { selected=10; ++calls; }
void cmdReturnExitCode(void) { selected=11; ++calls; }
void cmdGetConfigSys(void) { selected=12; ++calls; }
void cmdGetAutoexecBat(void) { selected=13; ++calls; }
void cmdGetKbdLayout(void) { selected=14; ++calls; }
void cmdGetInitEnvironment(void) { selected=15; ++calls; }
void cmdGetStartInfo(void) { selected=16; ++calls; }

#define MAXIMUM_VDM_CURRENT_DIR 64
typedef struct { USHORT segment, offset; } mvdm_guest_location;
static unsigned ax, length, written, drive, reject;
static int updated;
static char guest[MAXIMUM_VDM_CURRENT_DIR + 4];
#define getAL() 2
#define getDS() 123
#define getSI() 9
#define setAX(value) (ax=(value))
#define demGetPhysicalDriveType(index) drive
#define GetDriveTypeOem(root) DRIVE_FIXED
static void mvdm_guest_location_set_real_mode(mvdm_guest_location *loc, USHORT ds, USHORT si)
{
    selected=4; ++calls;
    loc->segment=ds; loc->offset=si;
}
static int mvdm_guest_location_copy_to_guest(mvdm_guest_location *loc, PBYTE src, unsigned size)
{
    if (reject || loc->segment!=123 || loc->offset!=9 || size>=sizeof(guest)) return 0;
    memcpy(guest,src,size);
    written=size;
    return 1;
}
static DWORD GetEnvironmentVariableOem(char *key, char *out, DWORD cap)
{
    if (strcmp(key,"=C:") || cap!=sizeof(guest)-1) return MAXDWORD;
    if (length>=cap) return length+1;
    memset(out,'x',length);
    out[length]=0;
    return length;
}
static void SetEnvironmentVariableOem(char *key, char *value)
{
    if (strcmp(key,"=C:") || (value && (strcmp(value,"C:\\") || written!=4 || memcmp(guest,value,4))))
        updated=2;
    else updated=value ? 1 : -1;
}
#include "cmd-directory-body.inc"

static int directory(unsigned kind, unsigned size, unsigned fail)
{
    unsigned error=fail || size>=sizeof(guest)-1 || kind==DRIVE_NO_ROOT_DIR;
    unsigned want=error ? 0 : (size ? size+1 : 4);
    drive=kind; length=size; reject=fail;
    carry=2; ax=7; updated=written=0;
    memset(guest,'?',sizeof(guest));
    return CmdDispatch(4) && carry==error && ax==(error ? 0 : 7) &&
        updated==(kind==DRIVE_NO_ROOT_DIR ? -1 : (!size && !error)) &&
        written==want && guest[want]=='?' && (!want || !guest[want-1]) &&
        (!want || !size || (guest[0]=='x' && guest[size-1]=='x'));
}

int main(void)
{
    unsigned i;
    for (i=0;i<17;++i) {
        selected=99;calls=0;carry=0;
        if (!CmdDispatch(i) || selected!=i || calls!=1 || carry) return 1;
    }
    puts("COMMAND_ORIGINAL_OBJECT_17_ROUTES_OK");
    for (i=17;i<=30;++i) {
        selected=99;calls=0;carry=0;
        if (!CmdDispatch(i) || selected!=99 || calls || carry!=1) return 2;
    }
    puts("COMMAND_XP_UNIMPLEMENTED_ROUTES_SET_CARRY_OK");
    for (i=0;i<2;++i)
        if (!directory(DRIVE_FIXED,0,i) || !directory(DRIVE_FIXED,15,i) ||
            !directory(DRIVE_FIXED,66,i)) return 3;
    if (!directory(DRIVE_FIXED,67,0) || !directory(DRIVE_FIXED,150,0) ||
        !directory(DRIVE_NO_ROOT_DIR,0,0) || !directory(DRIVE_UNKNOWN,0,0)) return 4;
    puts("COMMAND_DIRECTORY_10_CASES_OK");
    return 0;
}
