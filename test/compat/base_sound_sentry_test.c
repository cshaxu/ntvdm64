/* Exercise the original caller and actual host adapter with a controlled
 * public BOOL provider; never invoke the desktop accessibility signal. */
#include <base_interactive.h>
#include <stdio.h>

extern BOOL _UserSoundSentry(UINT);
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
    if (_UserSoundSentry(0) != FALSE || calls != 2) return 2;
    answer = TRUE;
    if (!NT_SUCCESS(NtUserSoundSentry()) || calls != 3) return 3;
    if (_UserSoundSentry(3) != TRUE || calls != 4) return 4;
    answer = 7;
    if (_UserSoundSentry(0xffffffffu) != TRUE || calls != 5) return 5;
    puts("PASS public BOOL -> XP NTSTATUS -> original BOOL; one provider call");
    return 0;
}
