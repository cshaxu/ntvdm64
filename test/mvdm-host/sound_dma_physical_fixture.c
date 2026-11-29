/* Real DSP transfer and CCPU physical memory; deliberately nonidentity paging. */
#include <stdio.h>
#include <windows.h>
#include <mmsystem.h>
#include <insignia.h>
#include <host_def.h>
#include <xt.h>
#include <sas.h>
#include <dma.h>
#include "ntvdm-exe/session/session.h"

extern void sas_init(PHY_ADDR), c_cpu_init(void), c_setPG(int), c_setPE(int), c_setCR3(IU32);
extern IU8 *c_GetLinAdd(IU32);
extern int mvdm_softpc_guest_memory_begin(session *);
extern void mvdm_softpc_guest_memory_end(session *);
extern void TableMunger(BYTE);
extern void DmaDataToDsp(int);
extern ULONG GetDMATransferAddress(void);
extern DMA_ADAPT *pDmaAdp;
extern DMA_CNTRL *pDcp;
extern WORD Chan;
extern USHORT SbDmaChannel;
extern CRITICAL_SECTION DspLock;
extern HANDLE DspWaveSem;
extern WAVEHDR *WaveHdrs;
extern ULONG *WaveBlockSizes, BurstSize, DspNextWrite, DspBufferTotalBursts;
extern DWORD SBBlockSize;
extern PUCHAR DspBuffer;
extern DWORD WINAPI DspThreadEntry(void *);
extern BOOL bExitDMAThread, SbAnswerDMAPosition, bWriteBurstStarted, bDspPaused;
extern HANDLE ThreadStarted, ThreadFinished, DspResetEvent, DspResetDone;
extern ULONG DspNextRead, NextWaveOutPos;
extern USHORT StartingDmaAddr, StartingDmaCount;
extern PCMWAVEFORMAT WaveFormat;
extern MMRESULT (WINAPI *WriteProc)(HWAVEOUT, LPWAVEHDR, UINT);
static unsigned completion_seen, completion_locked, completion_stale;
void SoundDmaInterruptProbe(unsigned adapter, unsigned line, int count)
{
    (void)adapter; (void)line; (void)count;
    completion_seen++;
    completion_locked = DspLock.OwningThread == (HANDLE)(ULONG_PTR)GetCurrentThreadId();
    completion_stale = SbAnswerDMAPosition || bWriteBurstStarted;
    bExitDMAThread = TRUE;
}
static MMRESULT WINAPI accept_wave(HWAVEOUT h, LPWAVEHDR b, UINT n)
{ (void)h; (void)b; (void)n; return 0; }
static DMA_ADAPT dma;
static WAVEHDR headers[8];
static ULONG sizes[8];
static BYTE output[128];

int main(void)
{
    session owner;
    HANDLE paused_thread;
    ULONG tables = 0x1000;
    unsigned pg, reverse, k, i, cases = 0;
    const WORD starts[] = {0x0ff8, 0xfff8, 7};
    session_initialize(&owner, 41);
    if (!session_activate(&owner) || !session_thread_bind(&owner)) return 2;
    sas_init(0x200000);
    if (!mvdm_softpc_guest_memory_begin(&owner)) return 2;
    c_cpu_init();
    for (i = 0; i < 2048; i++) sas_PW32(tables + i * 4, 0);
    sas_PW32(tables, (tables + 4096) | 7);
    /* Every CPU linear page resolves to a distinct poison page. */
    for (i = 0; i < 1024; i++) sas_PW32(tables + 4096 + i * 4, 0x90007);
    for (i = 0; i < 4096; i++) sas_PW8(0x90000 + i, 0xee);
    InitializeCriticalSection(&DspLock);
    DspWaveSem = CreateSemaphore(NULL, 0, 1000, NULL);
    if (!DspWaveSem) return 2;
    pDmaAdp = &dma; pDcp = &dma.controller[0]; Chan = 1; SbDmaChannel = 1;
    WaveHdrs = headers; WaveBlockSizes = sizes; DspBuffer = output;
    BurstSize = 16; DspBufferTotalBursts = 8; SBBlockSize = 36;
    dma.pages.page[1] = 8;
    for (pg = 0; pg < 2; pg++) {
        c_setPG(0);
        c_setCR3(tables);
        if (pg) { c_setPE(1); c_setPG(1); }
        for (reverse = 0; reverse < 2; reverse++) for (k = 0; k < 3; k++) {
            WORD offset = starts[k];
            pDcp->current_address[1][0] = (BYTE)offset;
            pDcp->current_address[1][1] = (BYTE)(offset >> 8);
            pDcp->current_count[1][0] = 36; pDcp->current_count[1][1] = 0;
            pDcp->mode[1].all = reverse ? 0x20 : 0;
            for (i = 0; i < 37; i++) {
                sas_PW8(0x80000 | offset, (BYTE)(i + 1));
                offset = (WORD)(offset + (reverse ? -1 : 1));
            }
            memset(output, 0xcc, sizeof(output)); DspNextWrite = 0;
            if (GetDMATransferAddress() != (0x80000u | starts[k])) return 3;
            if (pg && *c_GetLinAdd(0x80000u | starts[k]) != 0xee) return 7;
            DmaDataToDsp(1);
            for (i = 0; i < 37; i++) if (output[i] != i + 1) {
                printf("FAIL paging=%u reverse=%u start=%04x byte=%u actual=%02x\n",
                    pg, reverse, starts[k], i, output[i]); return 1;
            }
            if (output[37] != 0xcc || DspNextWrite != 3) return 4;
            for (i = 0; i < 3; i++) if (WaitForSingleObject(DspWaveSem, 0) != WAIT_OBJECT_0) return 5;
            if (WaitForSingleObject(DspWaveSem, 0) != WAIT_TIMEOUT) return 6;
            cases++;
        }
        pDcp->current_address[1][0] = 0;
        pDcp->current_address[1][1] = 0x40;
        pDcp->current_count[1][0] = 10;
        TableMunger(0); TableMunger(0);
        if (sas_PR8(0x84000) != 0x20 || sas_PR8(0x84001) != 0xc5) return 8;
    }
    c_setPG(0);
    /* Run the real completion loop. Only the external IRQ sink is observed. */
    ThreadStarted = CreateEvent(NULL,TRUE,FALSE,NULL);
    ThreadFinished = CreateEvent(NULL,TRUE,FALSE,NULL);
    DspResetEvent = CreateEvent(NULL,TRUE,FALSE,NULL);
    DspResetDone = CreateEvent(NULL,TRUE,FALSE,NULL);
    DspNextRead=7; DspNextWrite=1; sizes[0]=15; SBBlockSize=15;
    StartingDmaAddr=0x4000; StartingDmaCount=31;
    NextWaveOutPos=1; WaveFormat.wf.nAvgBytesPerSec=22050;
    WriteProc=accept_wave;
    SbAnswerDMAPosition=TRUE; bWriteBurstStarted=TRUE;
    ReleaseSemaphore(DspWaveSem,1,NULL);
    DspThreadEntry(NULL);
    fprintf(stderr,"completion seen=%u held-dsp-lock=%u stale-state=%u\n",
            completion_seen,completion_locked,completion_stale);
    if(completion_seen!=1 || completion_locked || completion_stale) return 9;
    /* A guest stop must not receive a trailing completion IRQ from an already
     * submitted block. A fresh auto-init command remains able to start again. */
    completion_seen = 0;
    bExitDMAThread = FALSE; bDspPaused = TRUE;
    DspNextRead = 7; DspNextWrite = 1; NextWaveOutPos = 1;
    ResetEvent(ThreadStarted); ResetEvent(ThreadFinished);
    ReleaseSemaphore(DspWaveSem, 1, NULL);
    paused_thread = CreateThread(NULL, 0, DspThreadEntry, NULL, 0, NULL);
    if (!paused_thread) return 10;
    if (WaitForSingleObject(ThreadStarted, 1000) != WAIT_OBJECT_0) return 11;
    if (WaitForSingleObject(paused_thread, 100) != WAIT_TIMEOUT || completion_seen) {
        fprintf(stderr, "FAIL paused DMA generated a trailing completion IRQ\n");
        return 12;
    }
    bExitDMAThread = TRUE;
    SetEvent(DspResetEvent);
    if (WaitForSingleObject(paused_thread, 1000) != WAIT_OBJECT_0) return 13;
    CloseHandle(paused_thread);
    bDspPaused = FALSE;
    fprintf(stderr, "PASS paused DMA: no trailing completion IRQ\n");
    CloseHandle(ThreadStarted); CloseHandle(ThreadFinished);
    CloseHandle(DspResetEvent); CloseHandle(DspResetDone);
    CloseHandle(DspWaveSem); DeleteCriticalSection(&DspLock);
    mvdm_softpc_guest_memory_end(&owner);
    fprintf(stderr, "PASS %u real DSP/CCPU transfers: paging off/nonidentity, forward/reverse, page/64KiB wrap, partial burst\n", cases);
    return 0;
}
