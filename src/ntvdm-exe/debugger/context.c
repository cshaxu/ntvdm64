#include <windows.h>

/* The guest register image is always x86, including on the x64 monitor. */
#ifdef _WIN64
typedef WOW64_CONTEXT ntvdm_exe_x86_context;
#else
typedef CONTEXT ntvdm_exe_x86_context;
#endif

/* XP caches this address at DLL attach. Only the active guest CPU owns
 * the register view while dispatching a debugger BOP. */
static ntvdm_exe_x86_context ntvdm_exe_debugger_registers;

ntvdm_exe_x86_context *ntvdm_exe_debugger_context(void)
{
    return &ntvdm_exe_debugger_registers;
}

extern void ntvdm_exe_debugger_dispatch(void);
extern USHORT getFS(void), getGS(void);
extern unsigned setFS(USHORT), setGS(USHORT);

/* Second-chance faults use the 16-bit frame for low words and the x86
 * context for high words. Other registers go through normal CPU setters. */
#define NTVDM_EXE_FAULT_WORDS(X) \
    X(EAX, Eax) X(EBX, Ebx) X(ECX, Ecx) X(EDX, Edx) \
    X(EDI, Edi) X(ESI, Esi) X(EBP, Ebp) X(ESP, Esp) \
    X(EIP, Eip) X(EFLAGS, EFlags)

#define NTVDM_EXE_DECLARE(reg, field) \
    extern ULONG get##reg(void); \
    extern void set##reg(ULONG);
NTVDM_EXE_FAULT_WORDS(NTVDM_EXE_DECLARE)

void DBGDispatch(void)
{
    ntvdm_exe_x86_context *cpu = &ntvdm_exe_debugger_registers;
    USHORT fs = getFS(), gs = getGS();
    cpu->SegFs = fs;
    cpu->SegGs = gs;
#define NTVDM_EXE_CAPTURE(reg, field) ULONG saved##reg = cpu->field = get##reg();
    NTVDM_EXE_FAULT_WORDS(NTVDM_EXE_CAPTURE)

    ntvdm_exe_debugger_dispatch();

    /* Preserve direct setter updates, including AX's handled result. */
    if (cpu->SegGs != gs) setGS((USHORT)cpu->SegGs);
    if (cpu->SegFs != fs) setFS((USHORT)cpu->SegFs);
#define NTVDM_EXE_COMMIT(reg, field) \
    if (HIWORD(cpu->field) != HIWORD(saved##reg)) \
        set##reg(MAKELONG(LOWORD(get##reg()), HIWORD(cpu->field)));
    NTVDM_EXE_FAULT_WORDS(NTVDM_EXE_COMMIT)
}
