#include <nt.h>
#include <stdio.h>
#include <dlcapi.h>
#include <dlcio.h>

/* VDMREDIR ships x86. The lifecycle fixture also builds a native x64 view. */
C_ASSERT(sizeof(LLC_PARMS) == (sizeof(void *) == 4 ? 52 : 80));
C_ASSERT(FIELD_OFFSET(LLC_CCB, hCompletionEvent) == (sizeof(void *) == 4 ? 16 : 32));
C_ASSERT(sizeof(NT_DLC_CCB) == (sizeof(void *) == 4 ? 24 : 48));
C_ASSERT(sizeof(NT_DLC_CCB_OUTPUT) == (sizeof(void *) == 4 ? 8 : 16));
C_ASSERT(sizeof(NT_DLC_TRANSMIT_PARMS) == (sizeof(void *) == 4 ? 20 : 32));
C_ASSERT(FIELD_OFFSET(NT_DLC_PARMS, Async.Parms.Transmit.XmitBuffer) == (sizeof(void *) == 4 ? 36 : 64));
C_ASSERT(sizeof(NT_DLC_PARMS) == (sizeof(void *) == 4 ? 36 + 128 * 8 : 64 + 128 * 16));

BOOLEAN VrInitialized(VOID);
BOOLEAN VrInitialize(VOID);
VOID VrUninitialize(VOID);
VOID VrTerminateDosProcess(VOID);
VOID VrUnsupportedFunction(VOID);

static ULONG mvdm_host_vdmredir_test_fixture_carry;
static ULONG mvdm_host_vdmredir_test_fixture_hook_calls;
static ULONG mvdm_host_vdmredir_test_fixture_netbios_calls;
static ULONG mvdm_host_vdmredir_test_fixture_dlc_calls;
static ULONG mvdm_host_vdmredir_test_fixture_interrupt_calls;
static USHORT mvdm_host_vdmredir_test_fixture_ax;
static USHORT mvdm_host_vdmredir_test_fixture_mailslot_pdb;
static USHORT mvdm_host_vdmredir_test_fixture_pipe_pdb;

USHORT getAX(VOID) { return mvdm_host_vdmredir_test_fixture_ax; }
VOID setAX(USHORT value) { mvdm_host_vdmredir_test_fixture_ax = value; }
VOID VrTerminateMailslots(WORD pdb) { mvdm_host_vdmredir_test_fixture_mailslot_pdb = pdb; }
VOID VrTerminateNamedPipes(WORD pdb) { mvdm_host_vdmredir_test_fixture_pipe_pdb = pdb; }

DWORD VrPeekNamedPipeTickCount;
CRITICAL_SECTION VrNmpRequestQueueCritSec;
CRITICAL_SECTION VrNamedPipeCancelCritSec;

/* The S3-selected source-defined unavailable direction: without the original
 * VDD product hook, VrInitialize must fail before touching guest state. */
int WINAPI VDDInstallUserHook(HANDLE module, FARPROC create, FARPROC terminate,
    FARPROC suspend, FARPROC resume)
{
    (void)module;
    (void)create;
    (void)terminate;
    (void)suspend;
    (void)resume;
    ++mvdm_host_vdmredir_test_fixture_hook_calls;
    return 0;
}

VOID VrNetbios5cInitialize(VOID)
{
    ++mvdm_host_vdmredir_test_fixture_netbios_calls;
}

VOID VrDlcInitialize(VOID)
{
    ++mvdm_host_vdmredir_test_fixture_dlc_calls;
}

VOID setCF(ULONG value)
{
    mvdm_host_vdmredir_test_fixture_carry = value;
}

USHORT getCS(VOID)
{
    return 0;
}

VOID WINAPI call_ica_hw_interrupt(int adapter, int line, int state)
{
    (void)adapter;
    (void)line;
    (void)state;
    ++mvdm_host_vdmredir_test_fixture_interrupt_calls;
}

/* vrdisp.c owns this historical helper.  The selected VDD-unavailable branch
 * does not call it, but the exact vrinit translation unit retains its link
 * reference.  A later selector-disabled dispatcher task owns its composition. */
LPVOID _inlinePointerFromWords(WORD segment, WORD offset)
{
    (void)segment;
    (void)offset;
    return NULL;
}

VOID VrNetbios5cInterrupt(VOID)
{
}

VOID SoftPcEoi(int adapter, int *line)
{
    (void)adapter;
    if (line != NULL)
        *line = -1;
}

BOOLEAN IsPmNcbAtQueueHead(VOID)
{
    return FALSE;
}

VOID setZF(BOOLEAN value)
{
    (void)value;
}

int main(void)
{
    if (VrInitialized())
        return 1;
    if (VrInitialize())
        return 2;
    if (mvdm_host_vdmredir_test_fixture_hook_calls != 1u || mvdm_host_vdmredir_test_fixture_netbios_calls != 0u ||
        mvdm_host_vdmredir_test_fixture_dlc_calls != 0u || mvdm_host_vdmredir_test_fixture_interrupt_calls != 0u)
        return 3;
    if (VrInitialized())
        return 4;

    mvdm_host_vdmredir_test_fixture_carry = 1u;
    VrUninitialize();
    if (VrInitialized() || mvdm_host_vdmredir_test_fixture_carry != 0u)
        return 5;
    puts("REDIRECTOR_INIT_FAILURE_PASS");

    mvdm_host_vdmredir_test_fixture_ax = 0x3172u;
    VrTerminateDosProcess();
    if (mvdm_host_vdmredir_test_fixture_mailslot_pdb != 0x3172u || mvdm_host_vdmredir_test_fixture_pipe_pdb != 0x3172u)
        return 6;
    mvdm_host_vdmredir_test_fixture_ax = 0u;
    mvdm_host_vdmredir_test_fixture_carry = 0u;
    VrUnsupportedFunction();
    if (mvdm_host_vdmredir_test_fixture_ax != ERROR_NOT_SUPPORTED || mvdm_host_vdmredir_test_fixture_carry != 1u)
        return 7;
    puts("REDIRECTOR_DOS_CLEANUP_PASS");
    return 0;
}
