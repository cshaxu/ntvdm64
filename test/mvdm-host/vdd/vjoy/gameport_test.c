#include <windows.h>
#include <vddsvc.h>
#include <ntddjoy.h>
#include "mvdm-host/vdd/vjoy/vjoy.h"

#include <stdio.h>

extern JOY_DD_INPUT_DATA JoyData;
extern BOOL bEnabled, bAttemptedInit, bDataValid;

static const USHORT timer_counts[] = {91, 88, 73, 94, 0, 0, 0, 0};
static unsigned timer_reads, timer_writes, invalid_calls;

BOOL VDDInstallIOHook(HANDLE module, WORD count, PVDD_IO_PORTRANGE ports,
    PVDD_IO_HANDLERS handlers)
{
    ++invalid_calls;
    return FALSE;
}

VOID VDDDeInstallIOHook(HANDLE module, WORD count, PVDD_IO_PORTRANGE ports)
{
    ++invalid_calls;
}

BOOL VdmParametersInfo(VDM_INFO_TYPE type, PVOID data, ULONG size)
{
    if (type == VDM_GET_TIMER0_INITIAL_COUNT && size == sizeof(LONG)) {
        ++timer_reads;
        *(LONG *)data = 100;
        return TRUE;
    }
    if (type == VDM_GET_LAST_UPDATED_TIMER0_COUNT && size == sizeof(USHORT)) {
        ++timer_reads;
        *(USHORT *)data = 3;
        return TRUE;
    }
    if (type == VDM_SET_NEXT_TIMER0_COUNT && size == sizeof(USHORT) &&
        timer_writes < ARRAYSIZE(timer_counts)) {
        if (*(USHORT *)data != timer_counts[timer_writes++]) ++invalid_calls;
        return TRUE;
    }
    ++invalid_calls;
    return FALSE;
}

static BYTE read_gameport(void)
{
    BYTE data;
    JoystickPortRead(JOYSTICK_PORT, &data);
    return data;
}

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "VJOY_GAMEPORT_FAIL line=%d\n", __LINE__); return 1; } } while (0)

int main(void)
{
    /* Seed the device sample directly so there is no real device or poll thread. */
    bAttemptedInit = TRUE;
    CHECK(read_gameport() == 0xff);
    bEnabled = TRUE;
    CHECK(read_gameport() == 0xff);
    bDataValid = TRUE;
    JoyData.Unplugged = TRUE;
    CHECK(read_gameport() == 0xff && timer_reads == 0 && timer_writes == 0);

    JoyData.Unplugged = FALSE;
    JoyData.Buttons = 5;
    JoyData.XTime = 10;
    JoyData.YTime = 4;
    JoyData.TTime = 5;
    JoystickPortWrite(JOYSTICK_PORT, 0);
    CHECK(read_gameport() == 0xad);
    CHECK(read_gameport() == 0xa5);
    CHECK(read_gameport() == 0xa4);
    CHECK(read_gameport() == 0xa4 && timer_reads == 2 && timer_writes == 3);

    JoyData.XTime = 3;
    JoyData.YTime = JoyData.TTime = 0;
    JoystickPortWrite(JOYSTICK_PORT, 0);
    CHECK(read_gameport() == 0xae && timer_reads == 4 && timer_writes == 4);

    /* Tied axes retain X, Y, Z, T ordering. No timer access after T. */
    JoyData.XTime = JoyData.YTime = JoyData.ZTime = JoyData.TTime = 1;
    JoystickPortWrite(JOYSTICK_PORT, 0);
    CHECK(read_gameport() == 0xae);
    CHECK(read_gameport() == 0xac);
    CHECK(read_gameport() == 0xa8);
    CHECK(read_gameport() == 0xa0 && timer_reads == 6 && timer_writes == 8);
    CHECK(read_gameport() == 0xa0 && timer_reads == 6 && timer_writes == 8);
    CHECK(invalid_calls == 0);
    puts("VJOY_GAMEPORT_PASS");
    return 0;
}
