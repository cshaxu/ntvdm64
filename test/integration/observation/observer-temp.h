#ifndef NTVDM_TEST_OBSERVER_TEMP_H
#define NTVDM_TEST_OBSERVER_TEMP_H
#include <windows.h>
#include <wchar.h>

/* NTVDM_TEMP is the validated temp.ini path inherited from the test runner. */
static inline const WCHAR *observer_temp_child(const WCHAR *path)
{
    WCHAR root[MAX_PATH];
    DWORD n = GetEnvironmentVariableW(L"NTVDM_TEMP", root, MAX_PATH);
    if (n <= 3 || n >= MAX_PATH || root[1] != L':') return NULL;
    for (DWORD i = 0; i < n; ++i) if (root[i] == L'/') root[i] = L'\\';
    if (root[2] != L'\\' || _wcsnicmp(path, root, n) || path[n] != L'\\') return NULL;
    return path + n + 1;
}

static inline BOOL observer_stage_path(const WCHAR *path, const WCHAR *suffix)
{
    const WCHAR *child = observer_temp_child(path);
    return child && wcsspn(child, L"0123456789abcdefABCDEF") == 1 &&
        !_wcsicmp(child + 1, suffix);
}

static inline BOOL observer_current_path(const WCHAR *path)
{
    const WCHAR *child = observer_temp_child(path);
    return child && !_wcsnicmp(child, L"current\\", 8) &&
        !wcschr(child, L'/') && !wcsstr(child, L"\\..\\");
}
#endif
