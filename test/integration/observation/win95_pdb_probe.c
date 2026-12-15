/* Win9x guest witness. Run only on a fresh test drive with PDBA/B.COM.
 * BOX.BIN words: phase, launch errors A and B, wait, exit A and B.
 * Require phase 3 and five zeros, plus both DOS-side .END records. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static DWORD receipt[6];
static PROCESS_INFORMATION pi[2];
static STARTUPINFOA si;
static char names[2][16] = {"C:\\PDBA.COM", "C:\\PDBB.COM"};

static void save(void)
{
    DWORD n;
    HANDLE h = CreateFileA("C:\\BOX.BIN", GENERIC_WRITE, FILE_SHARE_READ,
                           NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h != INVALID_HANDLE_VALUE) {
        WriteFile(h, receipt, sizeof(receipt), &n, NULL);
        CloseHandle(h);
    }
}

void __stdcall entry(void)
{
    HANDLE tasks[2];
    DWORD i;
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_SHOWMINNOACTIVE;
    receipt[0] = 1;
    save();
    for (i = 0; i < 2; ++i) {
        if (!CreateProcessA(NULL, names[i], NULL, NULL, FALSE, 0, NULL,
                            "C:\\", &si, &pi[i])) {
            receipt[1+i] = GetLastError();
            save();
            ExitProcess(1);
        }
        tasks[i] = pi[i].hProcess;
        CloseHandle(pi[i].hThread);
    }
    receipt[0] = 2;
    save();
    receipt[3] = WaitForMultipleObjects(2, tasks, TRUE, 65000);
    for (i = 0; i < 2; ++i) {
        if (!GetExitCodeProcess(tasks[i], &receipt[4+i]))
            receipt[4+i] = (DWORD)-1;
        CloseHandle(tasks[i]);
    }
    receipt[0] = 3;
    save();
    ExitProcess(receipt[3] || receipt[4] || receipt[5]);
}
