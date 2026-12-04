/* Test-only observation; no guest register or error-state mutation. */
#include <stdio.h>
#include <stdarg.h>
static void setup_record(const char *format, ...)
{
    DWORD error=GetLastError();
    FILE *stream=fopen(DPMI_TRACE_LOG,"a");
    if(stream){
        va_list args;
        fprintf(stream,"tick=%lu pid=%lu tid=%lu ",GetTickCount(),GetCurrentProcessId(),GetCurrentThreadId());
        va_start(args,format);vfprintf(stream,format,args);va_end(args);
        fputc('\n',stream);fclose(stream);
    }
    SetLastError(error);
}
