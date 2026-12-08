#include <base_interactive.h>
#include <stdio.h>

extern BOOL _UserSoundSentry(UINT);
static NTSTATUS answer;
static unsigned calls;

NTSTATUS NtUserSoundSentry(VOID)
{
    ++calls;
    return answer;
}

NTSTATUS NtUserTestForInteractiveUser(PLUID caller)
{
    UNREFERENCED_PARAMETER(caller);
    return STATUS_NOT_IMPLEMENTED;
}

int main(void)
{
    answer = STATUS_UNSUCCESSFUL;
    if (_UserSoundSentry(0) != FALSE || calls != 1) return 1;
    answer = STATUS_SUCCESS;
    if (_UserSoundSentry(3) != TRUE || calls != 2) return 2;
    answer = 1;
    if (_UserSoundSentry(0xffffffffu) != TRUE || calls != 3) return 3;
    puts("PASS original SoundSentry caller translates success and failure");
    return 0;
}
