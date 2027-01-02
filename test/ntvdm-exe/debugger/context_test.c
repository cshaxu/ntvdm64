#include <stdio.h>
#include <windows.h>

#ifdef _WIN64
typedef WOW64_CONTEXT ntvdm_exe_test_context;
#else
typedef CONTEXT ntvdm_exe_test_context;
#endif

extern ntvdm_exe_test_context *ntvdm_exe_debugger_context(void);
extern void DBGDispatch(void);

static ntvdm_exe_test_context *ntvdm_exe_test_cached;
static unsigned ntvdm_exe_test_calls, ntvdm_exe_test_writes;
static USHORT ntvdm_exe_test_fs, ntvdm_exe_test_gs;

USHORT getFS(void) { return ntvdm_exe_test_fs; }
USHORT getGS(void) { return ntvdm_exe_test_gs; }
unsigned setFS(USHORT value) { ++ntvdm_exe_test_writes; ntvdm_exe_test_fs = value; return 0; }
unsigned setGS(USHORT value) { ++ntvdm_exe_test_writes; ntvdm_exe_test_gs = value; return 0; }

/* Keep the expected register set independent of the implementation list. */
static ULONG ntvdm_exe_test_words[10];
#define NTVDM_EXE_TEST_REGISTER(reg, index) \
    ULONG get##reg(void) { return ntvdm_exe_test_words[index]; } \
    void set##reg(ULONG value) { ++ntvdm_exe_test_writes; ntvdm_exe_test_words[index] = value; }
NTVDM_EXE_TEST_REGISTER(EAX, 0)
NTVDM_EXE_TEST_REGISTER(EBX, 1)
NTVDM_EXE_TEST_REGISTER(ECX, 2)
NTVDM_EXE_TEST_REGISTER(EDX, 3)
NTVDM_EXE_TEST_REGISTER(ESI, 4)
NTVDM_EXE_TEST_REGISTER(EDI, 5)
NTVDM_EXE_TEST_REGISTER(EBP, 6)
NTVDM_EXE_TEST_REGISTER(ESP, 7)
NTVDM_EXE_TEST_REGISTER(EIP, 8)
NTVDM_EXE_TEST_REGISTER(EFLAGS, 9)

static unsigned ntvdm_exe_test_error;
void ntvdm_exe_debugger_dispatch(void)
{
    ntvdm_exe_test_context *c = ntvdm_exe_test_cached;
    DWORD *fields[] = { &c->Eax, &c->Ebx, &c->Ecx, &c->Edx, &c->Esi,
                        &c->Edi, &c->Ebp, &c->Esp, &c->Eip, &c->EFlags };
    if (c != ntvdm_exe_debugger_context() || c->SegFs != getFS() || c->SegGs != getGS())
        ntvdm_exe_test_error = __LINE__;
    for (unsigned i = 0; i < ARRAYSIZE(fields); ++i)
        if (*fields[i] != ntvdm_exe_test_words[i]) ntvdm_exe_test_error = __LINE__;

    switch (++ntvdm_exe_test_calls) {
    case 1: break;
    case 2:
        c->SegFs = 0x11;
        c->SegGs = 0x22;
        for (unsigned i = 0; i < ARRAYSIZE(fields); ++i) *fields[i] = MAKELONG(0xffff, 0x5000 + i);
        setEAX(MAKELONG(1, HIWORD(getEAX()))); /* AX holds the handled result. */
        break;
    case 3:
        /* Direct writes must survive even when the cached view still holds
         * the previous value. A change in just the frame low word is inert. */
        setEBX(0x78123456);
        setFS(0x33);
        c->Eip ^= 1;
        break;
    case 4:
        c->Ebx = 0x50010000;
        c->SegFs = 0x11;
        break;
    }
}

int main(void)
{
    ntvdm_exe_test_cached = ntvdm_exe_debugger_context();
    if (!ntvdm_exe_test_cached) return 1;
    ntvdm_exe_test_fs = 0x60;
    ntvdm_exe_test_gs = 0x50;
    for (unsigned i = 0; i < ARRAYSIZE(ntvdm_exe_test_words); ++i)
        ntvdm_exe_test_words[i] = MAKELONG(10 + i, 0x1000 + i);
    DBGDispatch();
    if (ntvdm_exe_test_writes || ntvdm_exe_test_calls != 1) return 2;
    DBGDispatch();
    if (getFS() != 0x11 || getGS() != 0x22 || getEAX() != 0x50000001) return 3;
    for (unsigned i = 1; i < ARRAYSIZE(ntvdm_exe_test_words); ++i)
        if (ntvdm_exe_test_words[i] != (ULONG)MAKELONG(10 + i, 0x5000 + i)) return 4;
    ntvdm_exe_test_writes = 0;
    DBGDispatch();
    if (ntvdm_exe_test_writes != 2 || getEBX() != 0x78123456 || getFS() != 0x33) return 5;
    DBGDispatch();
    if (getEBX() != 0x50013456 || getFS() != 0x11 || ntvdm_exe_test_calls != 4) return 6;
    if (ntvdm_exe_test_error) return ntvdm_exe_test_error;
    puts("PASS NTVDM debugger context capture and writeback");
    return 0;
}
