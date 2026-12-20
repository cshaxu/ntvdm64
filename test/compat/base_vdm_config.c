/* Exercise the production Base configuration body with independent inputs. */
#include "compat/include/base_config.h"
#include "non-mvdm/base/win32/inc/basevdm.h"
#include <wchar.h>

static unsigned failures;
#define CHECK(x) do { if (!(x)) { ++failures; printf("line=%u\n", __LINE__); } } while (0)

static DWORD WINAPI independent_thread(void *unused)
{
    UNICODE_STRING line = {0};
    ULONG reserve = 0;
    DWORD result;
    (void)unused;
    if (!BaseGetVdmConfigInfo("child.exe", "kernel", 0, BINARY_TYPE_DOS, &line, &reserve))
        return 1;
    result = wcscmp(line.Buffer, L"\"child.exe\" -f") != 0;
    RtlFreeUnicodeString(&line);
    return result;
}

int main(void)
{
    static const char image[] = "package with spaces\\ntvdm.exe";
    static const char kernel[] = "missing path\\krnl386";
    UNICODE_STRING line = {0}, wow = {0};
    ULONG reserve = 0;
    char limit[MAX_VDM_CFG_LINE];
    DWORD code;
    HANDLE thread;

    CHECK(!BaseGetVdmConfigInfo("", kernel, 0, BINARY_TYPE_DOS, &line, &reserve));
    CHECK(!BaseGetVdmConfigInfo(image, NULL, 0, BINARY_TYPE_WIN16, &line, &reserve));
    CHECK(!BaseGetVdmConfigInfo(image, "bad\npath", 0, BINARY_TYPE_WIN16, &line, &reserve));
    CHECK(!BaseGetVdmConfigInfo("bad\"path", kernel, 0, BINARY_TYPE_DOS, &line, &reserve));
    CHECK(GetLastError() == ERROR_BAD_PATHNAME && !line.Buffer && !reserve);

    /* Exactly 256 bytes including the original separator and final NUL. */
    memset(limit, 'x', sizeof(limit));
    limit[sizeof(limit) - 5] = 0;
    CHECK(!BaseGetVdmConfigInfo(limit, "k", 0, BINARY_TYPE_DOS, &line, &reserve));
    limit[sizeof(limit) - 6] = 0;
    CHECK(BaseGetVdmConfigInfo(limit, "k", 0, BINARY_TYPE_DOS, &line, &reserve));
    CHECK(reserve == 32UL * 1024 * 1024);
    RtlFreeUnicodeString(&line);

    CHECK(BaseGetVdmConfigInfo(image, kernel, MAXDWORD, BINARY_TYPE_DOS, &line, &reserve));
    CHECK(BaseGetVdmConfigInfo(image, kernel, 0, BINARY_TYPE_SEPWOW, &wow, &reserve));
    CHECK(wow.Buffer && !wcscmp(wow.Buffer,
        L"\"package with spaces\\ntvdm.exe\" -f -ws -a missing path\\krnl386.exe"));
    RtlFreeUnicodeString(&wow);
    reserve = 1;
    CHECK(BaseGetVdmConfigInfo(image, kernel, 0x12ab, BINARY_TYPE_SEPWOW, &wow, &reserve));
    CHECK(wow.Buffer && !wcscmp(wow.Buffer,
        L"\"package with spaces\\ntvdm.exe\" -f -i12ab -wsm -a missing path\\mekr386.exe"));
    RtlFreeUnicodeString(&wow);

    thread = CreateThread(NULL, 0, independent_thread, NULL, 0, NULL);
    CHECK(thread != NULL);
    if (thread) {
        CHECK(WaitForSingleObject(thread, 10000) == WAIT_OBJECT_0);
        CHECK(GetExitCodeThread(thread, &code) && code == 0);
        CloseHandle(thread);
    }
    CHECK(line.Buffer && !wcscmp(line.Buffer, L"\"package with spaces\\ntvdm.exe\" -f -iffffffff"));
    RtlFreeUnicodeString(&line);
    printf("BASE_VDM_CONFIG failures=%u\n", failures);
    return failures ? 1 : 0;
}
