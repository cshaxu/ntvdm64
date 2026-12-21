#include <stdio.h>
#include <string.h>
#include <wchar.h>

int __cdecl _swprintf(wchar_t *buffer, const wchar_t *format, ...);

int main(void)
{
    char text[64];
    wchar_t wide[64];
    int number = 0;
    char word[16];
    if (sprintf(text, "%s:%04d", "value", 37) != 10 ||
        strcmp(text, "value:0037") != 0) return 1;
    if (sscanf("42 token", "%d %15s", &number, word) != 2 ||
        number != 42 || strcmp(word, "token") != 0) return 2;
    if (sscanf("invalid", "%d", &number) != 0) return 3;
    if (_swprintf(wide, L"%ls:%d", L"wide", 37) != 7 ||
        wcscmp(wide, L"wide:37") != 0) return 4;
    /* XP BaseClient STARTF_USEHOTKEY passes WCHAR reserved text through %s. */
    if (_swprintf(wide, L"hotkey.%u %s", 37u, L"reserved") != 18 ||
        wcscmp(wide, L"hotkey.37 reserved") != 0) return 5;
    if (_swprintf(wide, L"hotkey.%u %s", 37u, L"") != 10 ||
        wcscmp(wide, L"hotkey.37 ") != 0) return 6;
    if (sscanf("", "%d", &number) != EOF) return 7;
    puts("PASS CRT compatibility formatting, scanning and failure");
    return 0;
}
