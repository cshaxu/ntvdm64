#include <windows.h>
#include <stdio.h>

int wmain(int argc, wchar_t **argv)
{
    HANDLE file;
    HANDLE input;
    char byte;
    DWORD count;

    if (argc != 2)
        return 2;
    file = CreateFileW(argv[1], GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (file == INVALID_HANDLE_VALUE)
        return 1;
    input = GetStdHandle(STD_INPUT_HANDLE);
    puts("LOCKED");
    fflush(stdout);
    ReadFile(input, &byte, sizeof(byte), &count, NULL);
    CloseHandle(file);
    return 0;
}
