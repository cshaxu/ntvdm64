#include "machine_interface.h"

void lib_win32_whp_cancel(lib_win32_whp_machine *m)
{
    AcquireSRWLockShared(&m->lock);
    if (m->partition) WHvCancelRunVirtualProcessor(m->partition, 0, 0);
    ReleaseSRWLockShared(&m->lock);
}

static void CALLBACK lib_win32_whp_timeout(PTP_CALLBACK_INSTANCE instance, void *context, PTP_TIMER timer)
{
    lib_win32_whp_cancel(context);
}

void lib_win32_whp_deadline(lib_win32_whp_machine *m, const FILETIME *due)
{
    AcquireSRWLockShared(&m->lock);
    if (m->alarm) SetThreadpoolTimer(m->alarm, (FILETIME *)due, 0, 0);
    ReleaseSRWLockShared(&m->lock);
}

void lib_win32_whp_close(lib_win32_whp_machine *m)
{
    AcquireSRWLockExclusive(&m->lock);
    PTP_TIMER alarm = m->alarm;
    WHV_PARTITION_HANDLE partition = m->partition;
    m->alarm = NULL;
    m->partition = NULL;
    ReleaseSRWLockExclusive(&m->lock);
    if (alarm) {
        SetThreadpoolTimer(alarm, NULL, 0, 0);
        WaitForThreadpoolTimerCallbacks(alarm, TRUE);
        CloseThreadpoolTimer(alarm);
    }
    if (m->emulator) WHvEmulatorDestroyEmulator(m->emulator);
    m->emulator = NULL;
    if (partition) {
        WHvDeleteVirtualProcessor(partition, 0);
        WHvDeletePartition(partition);
    }
}

static HRESULT CALLBACK lib_win32_whp_read_registers(void *context, const WHV_REGISTER_NAME *names, UINT32 count, WHV_REGISTER_VALUE *values)
{
    lib_win32_whp_machine *m = context;
    return WHvGetVirtualProcessorRegisters(m->partition, 0, names, count, values);
}

static HRESULT CALLBACK lib_win32_whp_write_registers(void *context, const WHV_REGISTER_NAME *names, UINT32 count, const WHV_REGISTER_VALUE *values)
{
    lib_win32_whp_machine *m = context;
    return WHvSetVirtualProcessorRegisters(m->partition, 0, names, count, values);
}

HRESULT lib_win32_whp_open(lib_win32_whp_machine *m, UINT64 bitmap, const WHV_EMULATOR_CALLBACKS *bus)
{
    WHV_PARTITION_HANDLE partition;
    WHV_EXTENDED_VM_EXITS exits = {0};
    WHV_EMULATOR_CALLBACKS callbacks = *bus;
    UINT32 count = 1;
    exits.ExceptionExit = 1;
    callbacks.WHvEmulatorGetVirtualProcessorRegisters = lib_win32_whp_read_registers;
    callbacks.WHvEmulatorSetVirtualProcessorRegisters = lib_win32_whp_write_registers;
    HRESULT hr = WHvCreatePartition(&partition);
    if (FAILED(hr)) return hr;
    hr = WHvSetPartitionProperty(partition, WHvPartitionPropertyCodeProcessorCount, &count, sizeof count);
    if (SUCCEEDED(hr)) hr = WHvSetPartitionProperty(partition, WHvPartitionPropertyCodeExtendedVmExits, &exits, sizeof exits);
    if (SUCCEEDED(hr)) hr = WHvSetPartitionProperty(partition, WHvPartitionPropertyCodeExceptionExitBitmap, &bitmap, sizeof bitmap);
    if (SUCCEEDED(hr)) hr = WHvSetupPartition(partition);
    if (SUCCEEDED(hr)) hr = WHvCreateVirtualProcessor(partition, 0, 0);
    if (SUCCEEDED(hr)) hr = WHvEmulatorCreateEmulator(&callbacks, &m->emulator);
    PTP_TIMER alarm = NULL;
    if (SUCCEEDED(hr) && !(alarm = CreateThreadpoolTimer(lib_win32_whp_timeout, m, NULL))) hr = HRESULT_FROM_WIN32(GetLastError());
    if (FAILED(hr)) {
        if (m->emulator) WHvEmulatorDestroyEmulator(m->emulator);
        m->emulator = NULL;
        WHvDeletePartition(partition);
        return hr;
    }
    AcquireSRWLockExclusive(&m->lock);
    m->partition = partition;
    m->alarm = alarm;
    ReleaseSRWLockExclusive(&m->lock);
    return S_OK;
}

HRESULT lib_win32_whp_emulate(lib_win32_whp_machine *m, WHV_RUN_VP_EXIT_CONTEXT *exit)
{
    WHV_EMULATOR_STATUS status = {0};
    HRESULT hr = exit->ExitReason == WHvRunVpExitReasonMemoryAccess
        ? WHvEmulatorTryMmioEmulation(m->emulator, m, &exit->VpContext, &exit->MemoryAccess, &status)
        : WHvEmulatorTryIoEmulation(m->emulator, m, &exit->VpContext, &exit->IoPortAccess, &status);
    return FAILED(hr) ? hr : status.EmulationSuccessful ? S_OK : E_FAIL;
}

BOOL lib_win32_whp_interrupt_ready(lib_win32_whp_machine *m, HRESULT *hr)
{
    static const WHV_REGISTER_NAME names[] = {WHvRegisterPendingInterruption, WHvRegisterInterruptState, WHvRegisterPendingEvent};
    WHV_REGISTER_VALUE v[3];
    *hr = lib_win32_whp_read_registers(m, names, 3, v);
    return SUCCEEDED(*hr) && !v[0].PendingInterruption.InterruptionPending &&
        !v[1].InterruptState.InterruptShadow && !v[2].ExceptionEvent.EventPending;
}

HRESULT lib_win32_whp_interrupt(lib_win32_whp_machine *m, UINT8 vector, BOOL exception)
{
    WHV_REGISTER_VALUE value = {0};
    WHV_REGISTER_NAME name = exception ? WHvRegisterPendingEvent : WHvRegisterPendingInterruption;
    if (exception) {
        value.ExceptionEvent.EventPending = 1;
        value.ExceptionEvent.Vector = vector;
    } else {
        value.PendingInterruption.InterruptionPending = 1;
        value.PendingInterruption.InterruptionVector = vector;
    }
    return lib_win32_whp_write_registers(m, &name, 1, &value);
}

HRESULT lib_win32_whp_run(lib_win32_whp_machine *m, WHV_RUN_VP_EXIT_CONTEXT *exit)
{
    HRESULT hr = WHvRunVirtualProcessor(m->partition, 0, exit, sizeof *exit);
    if (FAILED(hr) || !exit->VpContext.ExecutionState.InterruptShadow ||
        (exit->ExitReason != WHvRunVpExitReasonMemoryAccess && exit->ExitReason != WHvRunVpExitReasonX64IoPortAccess)) return hr;
    WHV_REGISTER_NAME name = WHvRegisterInterruptState;
    WHV_REGISTER_VALUE v;
    hr = lib_win32_whp_read_registers(m, &name, 1, &v);
    if (FAILED(hr)) return hr;
    v.InterruptState.InterruptShadow = 0;
    return lib_win32_whp_write_registers(m, &name, 1, &v);
}
