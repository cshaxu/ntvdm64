#include <WinHvPlatform.h>
#include <stdio.h>
#include "pass6/monitorp.h"
#include <dbgsvc.h>
static VDM_TIB tib;
static guest_teb_view teb;
guest_teb_view *compat_runtime_guest_current_teb(void){teb.Vdm=&tib;return &teb;}
static LONG state;
volatile LONG *whp_vdm_state=&state;
static unsigned called;
typedef ULONG (*MYFARPROC)();
void (*BIOS[256])(void);
BOOLEAN IRQ13BeingHandled;
BOOL VDMForWOW;
void host_unsimulate(void);
void cpu_simulate(void);
#define UNREACHED() do{fprintf(stderr,"unexpected path %s\n",__FUNCTION__);exit(3);}while(0)
void cpu_createthread(HANDLE h,PVDM_TIB t){UNREACHED();}
NTSTATUS whp_initial_context(HANDLE h,WOW64_CONTEXT *c){UNREACHED();}
void InterruptInit(void){UNREACHED();}
void InterruptTerminate(void){UNREACHED();}
void DispatchInterrupts(void){UNREACHED();}
void DispatchPageFault(ULONG a,ULONG b){UNREACHED();}
void TerminateVDM(void){UNREACHED();}
void ica_eoi(ULONG a,LONG *l,int r){UNREACHED();}
void ica_hw_interrupt(ULONG a,ULONG l,LONG c){UNREACHED();}
void host_ica_lock(void){UNREACHED();}
void host_ica_unlock(void){UNREACHED();}
UCHAR *Sim32pGetVDMPointer(ULONG addr,UCHAR pm){UNREACHED();}
void inb(WORD p,BYTE *v){UNREACHED();}
void outb(WORD p,BYTE v){UNREACHED();}
void inw(WORD p,WORD *v){UNREACHED();}
void outw(WORD p,WORD v){UNREACHED();}
void insb(WORD p,BYTE *v,WORD n){UNREACHED();}
void outsb(WORD p,BYTE *v,WORD n){UNREACHED();}
void insw(WORD p,WORD *v,WORD n){UNREACHED();}
void outsw(WORD p,WORD *v,WORD n){UNREACHED();}
