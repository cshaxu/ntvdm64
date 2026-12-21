/* DIVERGENCE(ADAPTER-WIN32-036): leave printf and fprintf to fprt.c. */
#ifndef _NO_CRT_STDIO_INLINE
#define _NO_CRT_STDIO_INLINE
#endif
#include <stdarg.h>
#include <stdio.h>
#include <wchar.h>

int __cdecl sprintf(char *out, const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    int rc = __stdio_common_vsprintf(0, out, (size_t)-1, fmt, NULL, args);
    va_end(args);
    return rc;
}

int __cdecl sscanf(const char *text, const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    int rc = __stdio_common_vsscanf(0, text, (size_t)-1, fmt, NULL, args);
    va_end(args);
    return rc;
}

/* BaseClient's hotkey format consumes a wide string for %s. */
int __cdecl _swprintf(wchar_t *out, const wchar_t *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    int rc = __stdio_common_vswprintf(_CRT_INTERNAL_PRINTF_LEGACY_WIDE_SPECIFIERS,
                                      out, (size_t)-1, fmt, NULL, args);
    va_end(args);
    return rc;
}
