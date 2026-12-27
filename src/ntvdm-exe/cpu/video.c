#include "cpu.h"

/* Execute the faulting instruction once. Continue only simple VGA loops
   using the interpreter's translated fetch pointer and instruction budget. */
int ntvdm_exe_cpu_batch(long *budget, const unsigned char *op)
{
    if (*budget<0) {
        *budget=-*budget;
        return 1;
    }
    if (--*budget==0 || cpu_interrupt_map || c_cpu_q_ev_get_count()==1 ||
        GET_TF() || GET_RF() || !op || ((ULONG_PTR)op&4095)>4092) return 0;
    switch (*op) {
    case 0x66: return op[1]==0xad;
    case 0xf3: return op[1]==0xae || op[1]==0xaf;
    case 0xaa: case 0xab: case 0xac: case 0xad: case 0xa4: case 0xa5:
    case 0x74: case 0x75: case 0xe2: case 0x90: case 0xeb: return 1;
    case 0x85: case 0x88: case 0x89: case 0x8a: case 0x8b: return op[1]>=192;
    default: return 0;
    }
}
