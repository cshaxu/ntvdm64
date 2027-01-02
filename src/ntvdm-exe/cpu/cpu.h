#pragma once
#include "lib-win32/whp/machine_interface.h"
#include <cpu_backend.h>
#include <insignia.h>
#include <host_def.h>
#include <setjmp.h>
#include <xt.h>
#include <sas.h>
#include <ccpusas4.h>
#include <cpu4.h>
#include <ntthread.h>
#include <c_main.h>
#include <c_reg.h>
#include <c_intr.h>
#include <c_xcptn.h>
#include <ica.h>
#include <timer.h>
#include "compat/include/mvdm_softpc_ccpu_wait.h"

enum { NTVDM_EXE_R_AX,NTVDM_EXE_R_CX,NTVDM_EXE_R_DX,NTVDM_EXE_R_BX,NTVDM_EXE_R_SP,NTVDM_EXE_R_BP,NTVDM_EXE_R_SI,NTVDM_EXE_R_DI,NTVDM_EXE_R_IP,NTVDM_EXE_R_FLAGS,NTVDM_EXE_R_ES,NTVDM_EXE_R_CS,NTVDM_EXE_R_SS,NTVDM_EXE_R_DS,
       NTVDM_EXE_R_FS,NTVDM_EXE_R_GS,NTVDM_EXE_R_IDT,NTVDM_EXE_R_GDT,NTVDM_EXE_R_CR0,NTVDM_EXE_R_LDT,NTVDM_EXE_R_TR,NTVDM_EXE_R_CR3,NTVDM_EXE_R_CR2,NTVDM_EXE_R_COUNT };
typedef WHV_REGISTER_VALUE ntvdm_exe_cpu_image[NTVDM_EXE_R_COUNT];
extern lib_win32_whp_machine ntvdm_exe_cpu_machine;
extern void flush_tlb(void);
extern LARGE_INTEGER qevNextDueTime;
extern void host_TimeStamp(PLARGE_INTEGER);
void ntvdm_exe_cpu_push(ntvdm_exe_cpu_image);
void ntvdm_exe_cpu_pull(ntvdm_exe_cpu_image);
void ntvdm_exe_cpu_check(HRESULT);
enum { NTVDM_EXE_IRQ=1 };
static __inline int ntvdm_exe_cpu_vga_port(unsigned port)
{
    return port==0x3c5 || port==0x3ce || port==0x3cf;
}
int ntvdm_exe_cpu_batch(long *,const unsigned char *);
#define NTVDM_EXE_VP ntvdm_exe_cpu_machine.partition
#define NTVDM_EXE_CHECK ntvdm_exe_cpu_check
void ntvdm_exe_cpu_clock_mask(BOOL);
BOOL ntvdm_exe_cpu_clock_hit(void);
void ntvdm_exe_cpu_clock_reset(void);
void ntvdm_exe_cpu_wait(LONGLONG);
extern UTINY *CCPU_M;
extern void host_sigio_event(void), dispatch_q_event(void);
