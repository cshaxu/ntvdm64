/* Actual VrRemoteApi plus production RTL; NetAPI data and unavailable RAP
 * transport are controlled. No remote server or guest execution is claimed. */
#include <nt.h>
#include <windows.h>
#include <lm.h>
#include <rxp.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
NET_API_STATUS VrRemoteApi(DWORD, LPBYTE, LPSTR, LPSTR, LPSTR, BOOL);
static LPCWSTR name_value;
static DWORD api_error, freed, reached;
static WCHAR observed[64];
static DWORD fixed = 2;
static char body[] = "external";
static BOOL packed;
NET_API_STATUS NET_API_FUNCTION NetWkstaGetInfo(LMSTR server, DWORD level, LPBYTE *out)
{
    static WKSTA_INFO_100 info;
    if (server || level != 100) return ERROR_INVALID_PARAMETER;
    if (api_error) return api_error;
    memset(&info, 0, sizeof(info));
    info.wki100_computername = (LPWSTR)name_value;
    *out = (LPBYTE)&info;
    return 0;
}
NET_API_STATUS NET_API_FUNCTION NetApiBufferFree(LPVOID p)
{ if (p) ++freed; return 0; }
LPVOID _inlinePointerFromWords(WORD seg, WORD off)
{
    if (seg) return NULL;
    if (off == 1) return &fixed;
    return off == 2 ? body : NULL;
}
NET_API_STATUS RxpTransactSmb(LPTSTR name, LPTSTR transport, LPVOID sp, DWORD spl,
    LPVOID sd, DWORD sdl, LPVOID rp, DWORD rpl, LPVOID rd, LPDWORD rdl, BOOL np)
{
    packed = sd && sd != &fixed && sdl == sizeof(fixed) + sizeof(body) &&
        !memcmp((BYTE *)sd + sizeof(fixed), body, sizeof(body));
    ++reached; wcsncpy(observed, (LPCWSTR)name, 63);
    if (rpl >= 4) memset(rp, 0, 4);
    return ERROR_CALL_NOT_IMPLEMENTED;
}
int main(void)
{
    static const struct {
        LPCWSTR name;
        DWORD error;
        BOOL pack;
        DWORD status, reached, freed;
    } cases[] = {
        {L"AB",0,FALSE,ERROR_CALL_NOT_IMPLEMENTED,1,1},
        {L"\x00e9",0,FALSE,ERROR_CALL_NOT_IMPLEMENTED,1,1},
        {L"123456789012345",0,FALSE,ERROR_INVALID_DATA,0,1},
        {L"AB",ERROR_ACCESS_DENIED,FALSE,ERROR_ACCESS_DENIED,0,0},
        {L"1234567890123",0,TRUE,ERROR_CALL_NOT_IMPLEMENTED,1,1},
        {L"12345678901234",0,TRUE,ERROR_INVALID_DATA,0,1}
    };
    unsigned i, failures = 0;
    printf("ACP=%u OEM=%u CNLEN=%u\n", GetACP(), GetOEMCP(), CNLEN);
    for (i = 0; i < ARRAYSIZE(cases); ++i) {
        /* sT supplies a four-byte structure with an external string at offset 2. */
        WORD stack[] = {sizeof(fixed), 1, 0, 0, 0};
        DWORD zero = 0, result; WCHAR expected[64]; CHAR ansi[64]; int ok, name_match;
        name_value = cases[i].name; api_error = cases[i].error;
        packed = FALSE;
        freed = reached = 0; memset(observed, 0, sizeof(observed));
        wcscpy(expected, L"\\\\");
        if (!WideCharToMultiByte(CP_ACP, 0, name_value, -1,
                                ansi, sizeof(ansi), NULL, NULL) ||
            !MultiByteToWideChar(CP_ACP, 0, ansi, -1, expected + 2, 62))
            return 2;
        result = !cases[i].pack ? VrRemoteApi(0, (LPBYTE)&zero, "", "", "", FALSE) :
            VrRemoteApi(0, (LPBYTE)&stack[3], "sT", "z", "", FALSE);
        name_match = !wcscmp(observed, expected);
        ok = result == cases[i].status && reached == cases[i].reached && freed == cases[i].freed &&
            (!reached || (packed == cases[i].pack && name_match));
        printf("case=%u result=%lu reached=%lu freed=%lu name_match=%d ok=%d\n", i, result, reached, freed, name_match, ok);
        if (!ok) ++failures;
    }
    printf("cases=%u failures=%u; long-name rejection is retained boundary, not fixed\n", (unsigned)ARRAYSIZE(cases), failures);
    return failures ? 1 : 0;
}
