#include "compat/include/sb_pcm.h"

void sb_pcm_reset(sb_pcm_queue *q,WAVEHDR *headers,ULONG slots)
{ *q=(sb_pcm_queue){headers,slots,0,0,0,0}; }
void sb_pcm_progress(sb_pcm_queue *q)
{
    while(q->count && q->headers[q->head].dwFlags&WHDR_DONE) {
        q->pending-=q->headers[q->head].dwBufferLength/sizeof(SHORT);
        q->head=(q->head+1)%q->slots;
        --q->count;
        q->advanced=0;
    }
}
int sb_pcm_ready(sb_pcm_queue *q,ULONG lead)
{
    if (!q->count) return 1;
    if (q->advanced || q->pending>lead) return 0;
    q->advanced=1;
    return 1;
}
MMRESULT sb_pcm_write(sb_pcm_queue *q,HWAVEOUT device,MMRESULT (WINAPI *write)(HWAVEOUT,LPWAVEHDR,UINT),
    const BYTE *data,ULONG samples,USHORT gain,ULONG *accepted)
{
    *accepted=0;
    if (q->count==q->slots) return MMSYSERR_NOERROR;
    WAVEHDR *h=q->headers+(q->head+q->count)%q->slots;
    SHORT *out=(SHORT *)h->lpData;
    for(ULONG i=0;i<samples;i++) out[i]=(SHORT)(((int)data[i]-128)*256*gain/65535);
    h->dwBufferLength=samples*sizeof(SHORT);
    MMRESULT status=write(device,h,sizeof(*h));
    if (!status) { *accepted=samples; q->pending+=samples; ++q->count; }
    return status;
}
