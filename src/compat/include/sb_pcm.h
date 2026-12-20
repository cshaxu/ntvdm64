#pragma once

#include <windows.h>
#include <mmsystem.h>

/* One CPU owner. WinMM borrows each prepared header until WHDR_DONE. */
typedef struct {
    WAVEHDR *headers;
    ULONG capacity, first, count, pending_frames;
    BOOL waiting;
} sb_pcm_queue;

void sb_pcm_reset(sb_pcm_queue *queue, WAVEHDR *headers, ULONG capacity);
void sb_pcm_progress(sb_pcm_queue *queue);
MMRESULT sb_pcm_write(sb_pcm_queue *queue, HWAVEOUT device,
    MMRESULT (WINAPI *submit)(HWAVEOUT, LPWAVEHDR, UINT),
    const BYTE *samples, ULONG frames, USHORT gain, ULONG *accepted);
BOOL sb_pcm_ready(sb_pcm_queue *queue, ULONG lead_frames);
