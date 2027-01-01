#include <windows.h>
/* Public debugger entries pop the argument. CCPU setters are cdecl. */
#define NTVDM_EXE_REG_WRITE(reg, width) \
    extern void __cdecl set##reg(width); \
    void WINAPI ntvdm_debug_set##reg(width v) { set##reg(v); }
NTVDM_EXE_REG_WRITE(AX, USHORT)
NTVDM_EXE_REG_WRITE(BX, USHORT)
NTVDM_EXE_REG_WRITE(CX, USHORT)
NTVDM_EXE_REG_WRITE(CF, ULONG)
NTVDM_EXE_REG_WRITE(EAX, ULONG)
NTVDM_EXE_REG_WRITE(EBX, ULONG)
NTVDM_EXE_REG_WRITE(ECX, ULONG)
NTVDM_EXE_REG_WRITE(EDX, ULONG)
NTVDM_EXE_REG_WRITE(ESI, ULONG)
NTVDM_EXE_REG_WRITE(EDI, ULONG)
NTVDM_EXE_REG_WRITE(ESP, ULONG)
NTVDM_EXE_REG_WRITE(EBP, ULONG)
NTVDM_EXE_REG_WRITE(EIP, ULONG)
NTVDM_EXE_REG_WRITE(EFLAGS, ULONG)
extern unsigned __cdecl setES(USHORT);
unsigned WINAPI ntvdm_debug_setES(USHORT selector) { return setES(selector); }
