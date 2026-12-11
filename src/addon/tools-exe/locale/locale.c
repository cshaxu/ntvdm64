#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <wchar.h>

/* Query the named locale, never the host user's regional overrides. */
int wmain(int argc, wchar_t **argv)
{
    DWORD locale = 0;
    wchar_t country[16];
    if (argc != 2 || wcslen(argv[1]) != 8) return 64;
    for (unsigned i = 0; i < 8; ++i) {
        wchar_t c = argv[1][i];
        unsigned digit;
        if (c >= L'0' && c <= L'9') digit = c - L'0';
        else if (c >= L'a' && c <= L'f') digit = c - L'a' + 10;
        else if (c >= L'A' && c <= L'F') digit = c - L'A' + 10;
        else return 64;
        locale = (locale << 4) | digit;
    }
    /* Reject pseudo/default and neutral identifiers: input must name a locale. */
    if (!SUBLANGID(LANGIDFROMLCID(locale)) ||
        locale == LOCALE_USER_DEFAULT || locale == LOCALE_SYSTEM_DEFAULT ||
        locale == LOCALE_CUSTOM_DEFAULT || locale == LOCALE_CUSTOM_UNSPECIFIED ||
        locale == LOCALE_CUSTOM_UI_DEFAULT || !IsValidLocale(locale, LCID_INSTALLED)) return 2;
    if (!GetLocaleInfoW(locale, LOCALE_IDEFAULTCOUNTRY | LOCALE_NOUSEROVERRIDE,
                        country, ARRAYSIZE(country))) return 2;
    for (unsigned i = 0; country[i]; ++i)
        if (country[i] < L'0' || country[i] > L'9') return 2;
    if (!country[0] || !wcscmp(country, L"0")) return 2;
    return wprintf(L"%ls\n", country) < 0 ? 1 : 0;
}
