/* Each tool has a private static CRT. Flush before the driver frames its result. */
#include <stdio.h>
#include <stdlib.h>

int wmain(int argc, wchar_t **argv);

__declspec(dllexport) int run_vector(int argc, wchar_t **argv)
{
    int status = wmain(argc, argv);
    if (fflush(stdout) || fflush(stderr)) abort();
    return status;
}
