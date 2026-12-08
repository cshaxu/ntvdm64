/* Exercise the adapter against a controlled public BOOL provider. */
#include "compat/include/base_interactive.h"
#include <stdio.h>

static BOOL answer;
static unsigned calls;

BOOL WINAPI TestSoundSentry(VOID)
{
    ++calls;
    return answer;
}

int main(void)
{
    answer = FALSE;
    if (NT_SUCCESS(NtUserSoundSentry()) || calls != 1) return 1;
    answer = TRUE;
    if (!NT_SUCCESS(NtUserSoundSentry()) || calls != 2) return 2;
    answer = 7;
    if (!NT_SUCCESS(NtUserSoundSentry()) || calls != 3) return 3;
    puts("PASS Compat translates FALSE and nonzero BOOL to NTSTATUS");
    return 0;
}
