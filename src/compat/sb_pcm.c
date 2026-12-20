#include "include/sb_pcm.h"

void sb_pcm_reset(sb_pcm_queue *queue, WAVEHDR *headers, ULONG capacity)
{
    ZeroMemory(queue, sizeof(*queue));
    queue->headers = headers;
    queue->capacity = capacity;
}

void sb_pcm_progress(sb_pcm_queue *queue)
{
    /* A single CPU wake can cover several returns. */
    while (queue->count && (queue->headers[queue->first].dwFlags & WHDR_DONE)) {
        queue->pending_frames -= queue->headers[queue->first].dwBufferLength / sizeof(SHORT);
        queue->first = (queue->first + 1) % queue->capacity;
        --queue->count;
        queue->waiting = FALSE;
    }
}

MMRESULT sb_pcm_write(sb_pcm_queue *queue, HWAVEOUT device,
    MMRESULT (WINAPI *submit)(HWAVEOUT, LPWAVEHDR, UINT),
    const BYTE *samples, ULONG frames, USHORT gain, ULONG *accepted)
{
    WAVEHDR *header;
    SHORT *data;
    MMRESULT status;
    ULONG i;

    *accepted = 0;
    if (queue->count == queue->capacity) return MMSYSERR_NOERROR;
    header = &queue->headers[(queue->first + queue->count) % queue->capacity];
    data = (SHORT *)header->lpData;
    /* Scale once into PCM16 so quiet U8 samples survive fractional gain. */
    for (i = 0; i < frames; ++i)
        data[i] = (SHORT)(((int)samples[i] - 128) * 256 * (int)gain / 65535);
    header->dwBufferLength = frames * sizeof(SHORT);
    status = submit(device, header, sizeof(*header));
    if (status == MMSYSERR_NOERROR) {
        *accepted = frames;
        ++queue->count;
        queue->pending_frames += frames;
    }
    return status;
}

BOOL sb_pcm_ready(sb_pcm_queue *queue, ULONG lead_frames)
{
    if (!queue->count) return TRUE;
    /* Require actual progress between early refill notifications. */
    if (queue->waiting || queue->pending_frames > lead_frames) return FALSE;
    queue->waiting = TRUE;
    return TRUE;
}
