#include "registry_fixture_support.h"

static unsigned compat_wow_test_closes;
static HKEY compat_wow_test_closed[4];
LONG WINAPI ntvdm_shadow_reg_close_key(HKEY key) {
    if (compat_wow_test_closes >= 4) return ERROR_INVALID_PARAMETER;
    compat_wow_test_closed[compat_wow_test_closes++] = key;
    return ERROR_SUCCESS;
}

LONG WINAPI ntvdm_shadow_reg_enum_key(HKEY key, DWORD index, LPSTR name,
    DWORD name_size)
{
    (void)key; (void)index; (void)name; (void)name_size;
    return ERROR_CALL_NOT_IMPLEMENTED;
}

static DWORD WINAPI compat_wow_test_query_other_thread(void *key)
{
    char name[8];
    return wow_registry_enum_key((HKEY)key,0,name,sizeof(name));
}

int main(void) {
    HKEY a = NULL, b = NULL, c = NULL;
    HANDLE thread;
    DWORD result;
    COMPAT_WOW_TEST_CHECK(wow_registry_open_key(HKEY_CLASSES_ROOT,"a",&a) == ERROR_SUCCESS);
    COMPAT_WOW_TEST_CHECK(wow_registry_open_key(HKEY_CLASSES_ROOT,"b",&b) == ERROR_SUCCESS);
    COMPAT_WOW_TEST_CHECK(a && b && a != b && compat_wow_test_opens == 2 && compat_wow_test_closes == 0);
    COMPAT_WOW_TEST_CHECK(a != (HKEY)(ULONG_PTR)1 && b != (HKEY)(ULONG_PTR)1);
    COMPAT_WOW_TEST_CHECK(wow_registry_open_key(a,"child",NULL) == ERROR_INVALID_PARAMETER);
    COMPAT_WOW_TEST_CHECK(wow_registry_create_key(a,"child",NULL) == ERROR_INVALID_PARAMETER);
    COMPAT_WOW_TEST_CHECK(wow_registry_open_key_ex(a,"child",0,KEY_READ,NULL) == ERROR_INVALID_PARAMETER);
    COMPAT_WOW_TEST_CHECK(compat_wow_test_opens == 2 && compat_wow_test_closes == 0);
    thread=CreateThread(NULL,0,compat_wow_test_query_other_thread,a,0,NULL);
    COMPAT_WOW_TEST_CHECK(thread != NULL);
    COMPAT_WOW_TEST_CHECK(WaitForSingleObject(thread,5000) == WAIT_OBJECT_0);
    COMPAT_WOW_TEST_CHECK(GetExitCodeThread(thread,&result));
    COMPAT_WOW_TEST_CHECK(result == ERROR_CALL_NOT_IMPLEMENTED);
    COMPAT_WOW_TEST_CHECK(CloseHandle(thread));
    puts("WOW_REGISTRY_INVALID_OUTPUT_UNLOCK_OK");
    COMPAT_WOW_TEST_CHECK(wow_registry_close_key(a) == ERROR_SUCCESS);
    COMPAT_WOW_TEST_CHECK(compat_wow_test_closes == 1 && compat_wow_test_closed[0] == (HKEY)(ULONG_PTR)0x1001);
    compat_wow_registry_binding_shutdown();
    COMPAT_WOW_TEST_CHECK(compat_wow_test_closes == 2 && compat_wow_test_closed[1] == (HKEY)(ULONG_PTR)0x1002);
    COMPAT_WOW_TEST_CHECK(wow_registry_close_key(a) == ERROR_INVALID_HANDLE);
    COMPAT_WOW_TEST_CHECK(wow_registry_close_key(b) == ERROR_INVALID_HANDLE);
    compat_wow_registry_binding_shutdown();
    COMPAT_WOW_TEST_CHECK(compat_wow_test_closes == 2);
    COMPAT_WOW_TEST_CHECK(wow_registry_open_key(HKEY_CLASSES_ROOT,"c",&c) == ERROR_SUCCESS);
    COMPAT_WOW_TEST_CHECK(c && c != a && c != b);
    compat_wow_registry_binding_shutdown();
    COMPAT_WOW_TEST_CHECK(compat_wow_test_closes == 3 && compat_wow_test_closed[2] == (HKEY)(ULONG_PTR)0x1003);
    puts("WOW_REGISTRY_POPULATED_SHUTDOWN_OK");
    return 0;
}
