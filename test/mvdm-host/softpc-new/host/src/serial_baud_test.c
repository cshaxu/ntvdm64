/* Execute the production HOST_COM_BAUD arm with a bounded serial provider. */
#include <windows.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#define HOST_COM_BAUD 1
#define EHS_UNSUPPORTED_BAUD 2
#define ERR_CONT 3
static struct { HANDLE handle; struct { DWORD BaudRate; } ComStates; } mvdm_host_host_test_state;
static int mvdm_host_host_test_forwarded, mvdm_host_host_test_succeed, mvdm_host_host_test_calls, mvdm_host_host_test_errors;
static char mvdm_host_host_test_error_text[32];
static BOOL FastCommSetBaudRate(HANDLE handle, int baud)
{
    assert(handle == mvdm_host_host_test_state.handle);
    assert(mvdm_host_host_test_state.ComStates.BaudRate == 123);
    mvdm_host_host_test_forwarded = baud; ++mvdm_host_host_test_calls;
    return mvdm_host_host_test_succeed;
}
static void host_error(int error, int action, const char *text)
{
    assert(error == EHS_UNSUPPORTED_BAUD && action == ERR_CONT);
    assert(mvdm_host_host_test_calls == 1 && mvdm_host_host_test_state.ComStates.BaudRate == 123);
    strcpy(mvdm_host_host_test_error_text, text); ++mvdm_host_host_test_errors;
}
/* The production debug.h discards both arguments. */
#define always_trace1(format, value)
static void mvdm_host_host_test_apply(int arg)
{
    char BaudRateStr[32];
#define current (&mvdm_host_host_test_state)
    switch (HOST_COM_BAUD) {
#include "serial_baud_arm.inc"
    }
#undef current
}
int main(void)
{
    const int values[] = {0, 9600, 115200, INT_MAX, -1, INT_MIN};
    unsigned i;
    for (mvdm_host_host_test_succeed = 0; mvdm_host_host_test_succeed <= 1; ++mvdm_host_host_test_succeed) {
        for (i = 0; i < sizeof(values)/sizeof(values[0]); ++i) {
            char expected[80];
            mvdm_host_host_test_state.handle = (HANDLE)1; mvdm_host_host_test_state.ComStates.BaudRate = 123;
            mvdm_host_host_test_calls = mvdm_host_host_test_errors = 0;
            mvdm_host_host_test_apply(values[i]);
            assert(mvdm_host_host_test_calls == 1 && mvdm_host_host_test_forwarded == values[i]);
            /* The serial provider applies the baud rate to the device. */
            assert(mvdm_host_host_test_state.ComStates.BaudRate == 123);
            assert(mvdm_host_host_test_errors == !mvdm_host_host_test_succeed);
            if (!mvdm_host_host_test_succeed) {
                sprintf(expected, "(%d)", values[i]);
                assert(strcmp(mvdm_host_host_test_error_text, expected) == 0);
            }
        }
    }
    puts("PASS baud forwarding, failure ordering and unchanged cached state: 12 cases");
    return 0;
}
