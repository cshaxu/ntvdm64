#include "../../src/run16-exe/admission.h"
#include <stdio.h>

int main(void)
{
    static const struct {
        const wchar_t *input, *target;
        int wait;
    } cases[] = {
        { L"--id= command", NULL, 0 },
        { L"--id=-1 command", NULL, 0 },
        { L"--id=+1 command", NULL, 0 },
        { L"--id=0x1 command", NULL, 0 },
        { L"--id=4294967296 command", NULL, 0 },
        { L"--id=1 --id=1 command", NULL, 0 },
        { L"--id=0 --wait cmd --id=3", L"cmd --id=3", 1 },
        { L"--wait --id=0001 cmd", L"cmd", 1 },
        { L"--win16-style command/c ver", NULL, 0 },
        { L"--win16-style-all x", NULL, 0 },
        { L"command/c ver", L"command/c ver", 0 },
        { L"  --wait\t\"a b.exe\"  /x \"a\\\"b\"", L"\"a b.exe\"  /x \"a\\\"b\"", 1 },
        { L"cmd.exe /c echo --wait", L"cmd.exe /c echo --wait", 0 },
        { L"--wait command.com /c \"ver >> out.txt\"", L"command.com /c \"ver >> out.txt\"", 1 },
        { L"--wait x", L"x", 1 },
        { L"--resolve-guest-path C:\\x", NULL, 0 },
        { L"-- --wait x", NULL, 0 },
        { L"\"--wait\" x", L"\"--wait\" x", 0 },
        { L"--wait.exe x", NULL, 0 },
        { L"--waited x", NULL, 0 },
        { L"--wait=1 x", NULL, 0 },
        { L"--wait \"C:\\guest apps\\winmine.exe\"  ", L"\"C:\\guest apps\\winmine.exe\"  ", 1 },
        { L"--wait", NULL, 1 },
        { L"--wait --wait x", NULL, 1 },
        { L"--wait --", NULL, 1 },
        { L"--", NULL, 0 },
        { L" \t", NULL, 0 },
        { L"", NULL, 0 },
        { NULL, NULL, 0 },
        { L"--win16-window-style x", NULL, 0 },
        { L"--win16-window-style-all x", NULL, 0 },
        { L"--win16-style.exe /x", NULL, 0 },
        { L"\"--win16-style\" x", L"\"--win16-style\" x", 0 }
    };
    unsigned i, count = (unsigned)(sizeof(cases)/sizeof(cases[0]));
    for (i = 0; i < count; ++i) {
        run16_exe_launch_options parsed;
        int ok = run16_exe_parse_launch_options(cases[i].input, &parsed);
        if (ok != (cases[i].target != NULL) || parsed.wait != cases[i].wait ||
            (ok && wcscmp(parsed.command, cases[i].target)) ||
            (!ok && parsed.command != NULL)) {
            fprintf(stderr, "FAIL launch-options case %u\n", i);
            return 1;
        }
        /* No allocation or re-serialization: preserve the exact target tail. */
        if (ok && parsed.command != cases[i].input +
            (wcslen(cases[i].input) - wcslen(cases[i].target))) return 2;
    }
    run16_exe_launch_options selected;
    if (!run16_exe_parse_launch_options(L"--id=4294967295 x",&selected) || selected.run16_id!=4294967295UL) return 4;
    if (run16_exe_parse_launch_options(L"x", NULL)) return 3;
    printf("RUN16-LAUNCH-OPTIONS-PASS cases=%u\n", count);
    return 0;
}
