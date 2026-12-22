#include <windows.h>
/* Public debugger entries pop the argument. CCPU setters are cdecl. */
#define REG_WRITE(reg, width) \
    extern void __cdecl set##reg(width); \
    void WINAPI ntvdm_debug_set##reg(width v) { set##reg(v); }
REG_WRITE(AX, USHORT)
REG_WRITE(EAX, ULONG)
REG_WRITE(EBX, ULONG)
REG_WRITE(ECX, ULONG)
REG_WRITE(EDX, ULONG)
REG_WRITE(ESI, ULONG)
REG_WRITE(EDI, ULONG)
REG_WRITE(ESP, ULONG)
REG_WRITE(EBP, ULONG)
REG_WRITE(EIP, ULONG)
REG_WRITE(EFLAGS, ULONG)
extern unsigned __cdecl setES(USHORT);
unsigned WINAPI ntvdm_debug_setES(USHORT selector) { return setES(selector); }
