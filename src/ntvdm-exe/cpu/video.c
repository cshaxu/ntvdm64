#include "cpu.h"

/* Execute the faulting instruction once. Continue simple VGA and port loops
   using the interpreter's translated fetch pointer and instruction budget. */
int ntvdm_exe_cpu_batch(long *budget, const unsigned char *op)
{
    if (*budget<0) {
        *budget=-*budget;
        return 1;
    }
    /* Leave masked IRQs pending. Timer, reset and async I/O still yield. */
    unsigned pending=cpu_interrupt_map;
    if (!GET_IF()) pending &= ~NTVDM_EXE_IRQ;
    if (--*budget==0 || pending || c_cpu_q_ev_get_count()==1 ||
        GET_TF() || GET_RF() || !op || ((ULONG_PTR)op&4095)>4092) return 0;
    switch (*op) {
    case 0xe4: return op[1]==0x84 || op[1]==0x20 || op[1]==0x60 || op[1]==0x64;
    case 0xee: case 0xef: return ntvdm_exe_cpu_vga_port((IU16)GET_EDX());
    case 0x26: return op[1]==0x8a || op[1]==0x86 || op[1]==0x32 || op[1]==0x22;
    case 0x51: case 0x59: case 0xa8: case 0xb9: case 0x25: case 0xb0: case 0xb2: case 0xbd:
    case 0x7d: case 0x72: case 0x73: case 0x3c: case 0x14: case 0x4a: case 0x47: return 1;
    case 0x81: case 0x83: case 0x32: case 0x03: case 0x0a: case 0x23:
    case 0xd0: case 0xc0: case 0xfe: return op[1]>=192;
    case 0x66: return op[1]==0xad;
    case 0xf3: return op[1]==0xae || op[1]==0xaf;
    case 0xaa: case 0xab: case 0xac: case 0xad: case 0xa4: case 0xa5:
    case 0x74: case 0x75: case 0xe2: case 0x90: case 0xeb: return 1;
    case 0x85: case 0x88: case 0x89: case 0x8a: case 0x8b: return op[1]>=192;
    default: return 0;
    }
}
