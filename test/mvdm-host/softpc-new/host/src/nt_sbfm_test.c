/* Link the actual product FM object and unavailable-service provider. */
#include <windows.h>
#include <stdio.h>
#include "nt_sb.h"
#include "sndblst.h"

extern BOOL FMActive;
extern int Position;

WORD BasePort = 0x220;
static unsigned mvdm_host_host_test_devices, mvdm_host_host_test_opens, mvdm_host_host_test_resets, mvdm_host_host_test_closes, mvdm_host_host_test_volumes;
static BOOL mvdm_host_host_test_fail_open, mvdm_host_host_test_fail_caps;

static UINT WINAPI mvdm_host_host_test_device_count(void) { return mvdm_host_host_test_devices; }
static MMRESULT WINAPI mvdm_host_host_test_device_caps(UINT id, LPMIDIOUTCAPSA caps, UINT size)
{
    (void)id;
    if (mvdm_host_host_test_fail_caps) return MMSYSERR_ERROR;
    ZeroMemory(caps, size);
    caps->wTechnology = MOD_FMSYNTH;
    return MMSYSERR_NOERROR;
}
static MMRESULT WINAPI mvdm_host_host_test_device_open(LPHMIDIOUT out, UINT id, DWORD cb,
                                  DWORD instance, DWORD flags)
{
    (void)id; (void)cb; (void)instance; (void)flags;
    ++mvdm_host_host_test_opens;
    if (mvdm_host_host_test_fail_open) return MMSYSERR_ERROR;
    *out = (HMIDIOUT)(ULONG_PTR)0x1234;
    return MMSYSERR_NOERROR;
}
static MMRESULT WINAPI mvdm_host_host_test_device_reset(HMIDIOUT handle)
{
    if (handle != (HMIDIOUT)(ULONG_PTR)0x1234) return MMSYSERR_ERROR;
    ++mvdm_host_host_test_resets;
    return MMSYSERR_NOERROR;
}
static MMRESULT WINAPI mvdm_host_host_test_device_close(HMIDIOUT handle)
{
    if (handle != (HMIDIOUT)(ULONG_PTR)0x1234) return MMSYSERR_ERROR;
    ++mvdm_host_host_test_closes;
    return MMSYSERR_NOERROR;
}
MIDIGETNUMDEVSPROC MidiGetNumDevsProc = mvdm_host_host_test_device_count;
MIDIGETDEVCAPSPROC MidiGetDevCapsProc = mvdm_host_host_test_device_caps;
MIDIOPENPROC MidiOpenProc = mvdm_host_host_test_device_open;
MIDIRESETPROC MidiResetProc = mvdm_host_host_test_device_reset;
MIDICLOSEPROC MidiCloseProc = mvdm_host_host_test_device_close;

VOID MixerSetMidiVolume(BYTE level)
{
    if (level == 8) ++mvdm_host_host_test_volumes;
}

int main(void)
{
    unsigned scenario, cycle;
    for (scenario = 0; scenario != 4; ++scenario) {
        mvdm_host_host_test_devices = scenario != 0;
        mvdm_host_host_test_fail_caps = scenario == 1;
        mvdm_host_host_test_fail_open = scenario == 2;
        mvdm_host_host_test_opens = mvdm_host_host_test_resets = mvdm_host_host_test_closes = mvdm_host_host_test_volumes = 0;
        for (cycle = 0; cycle != 2; ++cycle) {
            BYTE status;
            ResetFM();
            if (!OpenFMDevice() || FMActive) return 1;
            if ((HFM != NULL) != (scenario == 3)) return 2;
            FMRegisterSelect(0x20);
            FMDataWrite(0x01);
            if (Position != 2) return 7;
            FMRegisterSelect(0xb0);
            FMDataWrite(0x20);
            if (Position != 0) return 8;
            FMRegisterSelect(AD_MASK);
            FMDataWrite(0x80);
            FMStatusRead(&status);
            if (status != 0 || Position != 0) return 3;
            FMDataWrite(1);
            FMStatusRead(&status);
            if ((status & 0xc0) != 0xc0 || Position != 0) return 4;
            CloseFMDevice();
            CloseFMDevice();
            if (HFM || FMActive) return 5;
        }
        if (mvdm_host_host_test_opens != (scenario >= 2 ? 2u : 0u) ||
            mvdm_host_host_test_resets != (scenario == 3 ? 2u : 0u) ||
            mvdm_host_host_test_closes != mvdm_host_host_test_resets || mvdm_host_host_test_volumes != mvdm_host_host_test_resets) return 6;
    }
    puts("PASS product FM: unavailable service, absent/failed/open MIDI, timer writes and repeated cleanup");
    return 0;
}
