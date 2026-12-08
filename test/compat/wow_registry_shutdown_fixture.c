#include "wow_registry_fixture_support.h"

static unsigned closes;
static HKEY closed[4];
LONG WINAPI ntvdm_shadow_reg_close_key(HKEY key) {
    if (closes >= 4) return ERROR_INVALID_PARAMETER;
    closed[closes++] = key;
    return ERROR_SUCCESS;
}

LONG WINAPI ntvdm_shadow_reg_enum_key(HKEY key, DWORD index, LPSTR name,
    DWORD name_size)
{
    (void)key; (void)index; (void)name; (void)name_size;
    return ERROR_CALL_NOT_IMPLEMENTED;
}

static DWORD WINAPI query_other_thread(void *key)
{
    char name[8];
    return wow_registry_enum_key((HKEY)key,0,name,sizeof(name));
}

int main(void) {
    HKEY a = NULL, b = NULL, c = NULL;
    HANDLE thread;
    DWORD result;
    CHECK(wow_registry_open_key(HKEY_CLASSES_ROOT,"a",&a) == ERROR_SUCCESS);
    CHECK(wow_registry_open_key(HKEY_CLASSES_ROOT,"b",&b) == ERROR_SUCCESS);
    CHECK(a && b && a != b && opens == 2 && closes == 0);
    CHECK(a != (HKEY)(ULONG_PTR)1 && b != (HKEY)(ULONG_PTR)1);
    CHECK(wow_registry_open_key(a,"child",NULL) == ERROR_INVALID_PARAMETER);
    CHECK(wow_registry_create_key(a,"child",NULL) == ERROR_INVALID_PARAMETER);
    CHECK(wow_registry_open_key_ex(a,"child",0,KEY_READ,NULL) == ERROR_INVALID_PARAMETER);
    CHECK(opens == 2 && closes == 0);
    thread=CreateThread(NULL,0,query_other_thread,a,0,NULL);
    CHECK(thread != NULL);
    CHECK(WaitForSingleObject(thread,5000) == WAIT_OBJECT_0);
    CHECK(GetExitCodeThread(thread,&result));
    CHECK(result == ERROR_CALL_NOT_IMPLEMENTED);
    CHECK(CloseHandle(thread));
    puts("WOW_REGISTRY_INVALID_OUTPUT_UNLOCK_OK");
    CHECK(wow_registry_close_key(a) == ERROR_SUCCESS);
    CHECK(closes == 1 && closed[0] == (HKEY)(ULONG_PTR)0x1001);
    wow_registry_binding_shutdown();
    CHECK(closes == 2 && closed[1] == (HKEY)(ULONG_PTR)0x1002);
    CHECK(wow_registry_close_key(a) == ERROR_INVALID_HANDLE);
    CHECK(wow_registry_close_key(b) == ERROR_INVALID_HANDLE);
    wow_registry_binding_shutdown();
    CHECK(closes == 2);
    CHECK(wow_registry_open_key(HKEY_CLASSES_ROOT,"c",&c) == ERROR_SUCCESS);
    CHECK(c && c != a && c != b);
    wow_registry_binding_shutdown();
    CHECK(closes == 3 && closed[2] == (HKEY)(ULONG_PTR)0x1003);
    puts("WOW_REGISTRY_POPULATED_SHUTDOWN_OK");
    return 0;
}
