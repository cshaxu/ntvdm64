#include <windows.h>
#include <vddsvc.h>
#include <ntddjoy.h>
#include "mvdm-host/vdd/vjoy/vjoy.h"

#include <stdio.h>

extern JOY_DD_INPUT_DATA JoyData;
extern BOOL bEnabled, bAttemptedInit, bDataValid;

static const USHORT mvdm_host_vjoy_test_timer_counts[] = {91, 88, 73, 94, 0, 0, 0, 0};
static unsigned mvdm_host_vjoy_test_timer_reads, mvdm_host_vjoy_test_timer_writes, mvdm_host_vjoy_test_invalid_calls;

BOOL VDDInstallIOHook(HANDLE module, WORD count, PVDD_IO_PORTRANGE ports,
    PVDD_IO_HANDLERS handlers)
{
    ++mvdm_host_vjoy_test_invalid_calls;
    return FALSE;
}

VOID VDDDeInstallIOHook(HANDLE module, WORD count, PVDD_IO_PORTRANGE ports)
{
    ++mvdm_host_vjoy_test_invalid_calls;
}

BOOL VdmParametersInfo(VDM_INFO_TYPE type, PVOID data, ULONG size)
{
    if (type == VDM_GET_TIMER0_INITIAL_COUNT && size == sizeof(LONG)) {
        ++mvdm_host_vjoy_test_timer_reads;
        *(LONG *)data = 100;
        return TRUE;
    }
    if (type == VDM_GET_LAST_UPDATED_TIMER0_COUNT && size == sizeof(USHORT)) {
        ++mvdm_host_vjoy_test_timer_reads;
        *(USHORT *)data = 3;
        return TRUE;
    }
    if (type == VDM_SET_NEXT_TIMER0_COUNT && size == sizeof(USHORT) &&
        mvdm_host_vjoy_test_timer_writes < ARRAYSIZE(mvdm_host_vjoy_test_timer_counts)) {
        if (*(USHORT *)data != mvdm_host_vjoy_test_timer_counts[mvdm_host_vjoy_test_timer_writes++]) ++mvdm_host_vjoy_test_invalid_calls;
        return TRUE;
    }
    ++mvdm_host_vjoy_test_invalid_calls;
    return FALSE;
}

static BYTE mvdm_host_vjoy_test_read_gameport(void)
{
    BYTE data;
    JoystickPortRead(JOYSTICK_PORT, &data);
    return data;
}

#define MVDM_HOST_VJOY_TEST_CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "VJOY_GAMEPORT_FAIL line=%d\n", __LINE__); return 1; } } while (0)

int main(void)
{
    /* Seed the device sample directly so there is no real device or poll thread. */
    bAttemptedInit = TRUE;
    MVDM_HOST_VJOY_TEST_CHECK(mvdm_host_vjoy_test_read_gameport() == 0xff);
    bEnabled = TRUE;
    MVDM_HOST_VJOY_TEST_CHECK(mvdm_host_vjoy_test_read_gameport() == 0xff);
    bDataValid = TRUE;
    JoyData.Unplugged = TRUE;
    MVDM_HOST_VJOY_TEST_CHECK(mvdm_host_vjoy_test_read_gameport() == 0xff && mvdm_host_vjoy_test_timer_reads == 0 && mvdm_host_vjoy_test_timer_writes == 0);

    JoyData.Unplugged = FALSE;
    JoyData.Buttons = 5;
    JoyData.XTime = 10;
    JoyData.YTime = 4;
    JoyData.TTime = 5;
    JoystickPortWrite(JOYSTICK_PORT, 0);
    MVDM_HOST_VJOY_TEST_CHECK(mvdm_host_vjoy_test_read_gameport() == 0xad);
    MVDM_HOST_VJOY_TEST_CHECK(mvdm_host_vjoy_test_read_gameport() == 0xa5);
    MVDM_HOST_VJOY_TEST_CHECK(mvdm_host_vjoy_test_read_gameport() == 0xa4);
    MVDM_HOST_VJOY_TEST_CHECK(mvdm_host_vjoy_test_read_gameport() == 0xa4 && mvdm_host_vjoy_test_timer_reads == 2 && mvdm_host_vjoy_test_timer_writes == 3);

    JoyData.XTime = 3;
    JoyData.YTime = JoyData.TTime = 0;
    JoystickPortWrite(JOYSTICK_PORT, 0);
    MVDM_HOST_VJOY_TEST_CHECK(mvdm_host_vjoy_test_read_gameport() == 0xae && mvdm_host_vjoy_test_timer_reads == 4 && mvdm_host_vjoy_test_timer_writes == 4);

    /* Tied axes retain X, Y, Z, T ordering. No timer access after T. */
    JoyData.XTime = JoyData.YTime = JoyData.ZTime = JoyData.TTime = 1;
    JoystickPortWrite(JOYSTICK_PORT, 0);
    MVDM_HOST_VJOY_TEST_CHECK(mvdm_host_vjoy_test_read_gameport() == 0xae);
    MVDM_HOST_VJOY_TEST_CHECK(mvdm_host_vjoy_test_read_gameport() == 0xac);
    MVDM_HOST_VJOY_TEST_CHECK(mvdm_host_vjoy_test_read_gameport() == 0xa8);
    MVDM_HOST_VJOY_TEST_CHECK(mvdm_host_vjoy_test_read_gameport() == 0xa0 && mvdm_host_vjoy_test_timer_reads == 6 && mvdm_host_vjoy_test_timer_writes == 8);
    MVDM_HOST_VJOY_TEST_CHECK(mvdm_host_vjoy_test_read_gameport() == 0xa0 && mvdm_host_vjoy_test_timer_reads == 6 && mvdm_host_vjoy_test_timer_writes == 8);
    MVDM_HOST_VJOY_TEST_CHECK(mvdm_host_vjoy_test_invalid_calls == 0);
    puts("VJOY_GAMEPORT_PASS");
    return 0;
}
