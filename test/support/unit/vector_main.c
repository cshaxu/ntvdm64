/* Each case has its own static storage. A reused case is a runner error. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>

#define VECTOR(id) int __cdecl vector_##id(void);
#include VECTOR_TABLE
#undef VECTOR

int main(int argc, char **argv)
{
    struct { const char *name; int (__cdecl *call)(void); } tests[] = {
#define VECTOR(id) {#id, vector_##id},
#include VECTOR_TABLE
#undef VECTOR
    };
    LARGE_INTEGER start, end, frequency;
    if (argc < 2 || !QueryPerformanceFrequency(&frequency)) return 2;
    for (int i = 1; i < argc; i++) {
        size_t j = 0;
        while (j < ARRAYSIZE(tests) && strcmp(tests[j].name, argv[i])) ++j;
        if (j == ARRAYSIZE(tests) || !tests[j].call) return 2;
        QueryPerformanceCounter(&start);
        SetLastError(ERROR_SUCCESS);
        int result = tests[j].call();
        QueryPerformanceCounter(&end);
        if (result) {
            fprintf(stderr, "%s failed: %d\n", argv[i], result);
            return result;
        }
        tests[j].call = NULL;
        printf("\nVECTOR %s us=%lld\n", argv[i],
               (end.QuadPart - start.QuadPart) * 1000000 / frequency.QuadPart);
    }
    return 0;
}
