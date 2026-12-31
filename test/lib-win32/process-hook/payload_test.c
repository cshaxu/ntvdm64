#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "lib-win32/process-hook/payload_interface.h"

#define LIB_WIN32_PROCESS_HOOK_TEST_CHECK(x) do { if (!(x)) { fprintf(stderr, "payload check failed at line %d\n", __LINE__); return 1; } ++checks; } while (0)

typedef struct lib_win32_process_hook_test_receiver { unsigned calls; BOOL fail; } lib_win32_process_hook_test_receiver;
static DWORD lib_win32_process_hook_test_receive_payload(const void *data, DWORD bytes, void *context)
{
    lib_win32_process_hook_test_receiver *r = (lib_win32_process_hook_test_receiver *)context;
    ++r->calls;
    if (bytes != 4 || memcmp(data, "test", 4)) return ERROR_INVALID_DATA;
    return r->fail ? ERROR_RETRY : ERROR_SUCCESS;
}
int main(void)
{
    unsigned checks = 0;
    lib_win32_process_hook_test_receiver r = {0};
    BOOL found = TRUE;
    HANDLE self = GetCurrentProcess();
    LIB_WIN32_PROCESS_HOOK_TEST_CHECK(lib_win32_process_hook_payload_write(NULL, "test", 4) == ERROR_INVALID_PARAMETER);
    LIB_WIN32_PROCESS_HOOK_TEST_CHECK(lib_win32_process_hook_payload_write(self, NULL, 4) == ERROR_INVALID_PARAMETER);
    LIB_WIN32_PROCESS_HOOK_TEST_CHECK(lib_win32_process_hook_payload_write(self, "test", 0) == ERROR_INVALID_PARAMETER);
    LIB_WIN32_PROCESS_HOOK_TEST_CHECK(lib_win32_process_hook_payload_take(NULL, &r, &found) == ERROR_INVALID_PARAMETER);
    LIB_WIN32_PROCESS_HOOK_TEST_CHECK(lib_win32_process_hook_payload_take(lib_win32_process_hook_test_receive_payload, NULL, &found) == ERROR_INVALID_PARAMETER);
    LIB_WIN32_PROCESS_HOOK_TEST_CHECK(lib_win32_process_hook_payload_take(lib_win32_process_hook_test_receive_payload, &r, NULL) == ERROR_INVALID_PARAMETER);
    LIB_WIN32_PROCESS_HOOK_TEST_CHECK(lib_win32_process_hook_payload_take(lib_win32_process_hook_test_receive_payload, &r, &found) == ERROR_SUCCESS && !found);
    LIB_WIN32_PROCESS_HOOK_TEST_CHECK(lib_win32_process_hook_payload_write(self, "test", 4) == ERROR_SUCCESS);
    LIB_WIN32_PROCESS_HOOK_TEST_CHECK(lib_win32_process_hook_payload_write(self, "test", 4) == ERROR_ALREADY_EXISTS);
    r.fail = TRUE;
    LIB_WIN32_PROCESS_HOOK_TEST_CHECK(lib_win32_process_hook_payload_take(lib_win32_process_hook_test_receive_payload, &r, &found) == ERROR_RETRY && found && r.calls == 1);
    r.fail = FALSE;
    LIB_WIN32_PROCESS_HOOK_TEST_CHECK(lib_win32_process_hook_payload_take(lib_win32_process_hook_test_receive_payload, &r, &found) == ERROR_SUCCESS && found && r.calls == 2);
    LIB_WIN32_PROCESS_HOOK_TEST_CHECK(lib_win32_process_hook_payload_take(lib_win32_process_hook_test_receive_payload, &r, &found) == ERROR_SUCCESS && !found && r.calls == 2);
    printf("PASS process-hook direct payload checks=%u\n", checks);
    return 0;
}
