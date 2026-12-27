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
#include <bios.h>
#include <ntthread.h>
#include <c_main.h>
#include <c_page.h>
#include <c_reg.h>
#include <c_intr.h>
#include <c_xcptn.h>
#include <fault.h>
#include <ica.h>
#include <timer.h>
#include "compat/include/mvdm_softpc_ccpu_wait.h"

enum { NTVDM_EXE_R_AX,NTVDM_EXE_R_CX,NTVDM_EXE_R_DX,NTVDM_EXE_R_BX,NTVDM_EXE_R_SP,NTVDM_EXE_R_BP,NTVDM_EXE_R_SI,NTVDM_EXE_R_DI,NTVDM_EXE_R_IP,NTVDM_EXE_R_FLAGS,NTVDM_EXE_R_ES,NTVDM_EXE_R_CS,NTVDM_EXE_R_SS,NTVDM_EXE_R_DS,
       NTVDM_EXE_R_FS,NTVDM_EXE_R_GS,NTVDM_EXE_R_IDT,NTVDM_EXE_R_GDT,NTVDM_EXE_R_CR0,NTVDM_EXE_R_LDT,NTVDM_EXE_R_TR,NTVDM_EXE_R_CR3,NTVDM_EXE_R_CR2,NTVDM_EXE_R_COUNT };
typedef WHV_REGISTER_VALUE ntvdm_exe_cpu_image[NTVDM_EXE_R_COUNT];
extern lib_win32_whp_machine ntvdm_exe_cpu_machine;
extern BOOL ntvdm_exe_cpu_wrap;
extern IU8 phy_r8(IU32);
extern void phy_w8(IU32,IU8);
extern LARGE_INTEGER qevNextDueTime;
extern void host_TimeStamp(PLARGE_INTEGER);
extern ISM32 in_C;
void ntvdm_exe_cpu_push(ntvdm_exe_cpu_image);
void ntvdm_exe_cpu_pull(ntvdm_exe_cpu_image);
void ntvdm_exe_cpu_check(HRESULT);
int ntvdm_exe_cpu_batch(long *);
void ntvdm_exe_cpu_video(WHV_RUN_VP_EXIT_CONTEXT *,ntvdm_exe_cpu_image,void (*)(long));
#define NTVDM_EXE_VP ntvdm_exe_cpu_machine.partition
#define NTVDM_EXE_CHECK ntvdm_exe_cpu_check
void ntvdm_exe_cpu_clock_mask(BOOL);
BOOL ntvdm_exe_cpu_clock_hit(void);
void ntvdm_exe_cpu_clock_reset(void);
void ntvdm_exe_cpu_wait(LONGLONG);
#include <in.h>
#include <out.h>
extern UTINY *CCPU_M;
extern void host_sigio_event(void), dispatch_q_event(void), EDL_fast_bop(ULONG);
