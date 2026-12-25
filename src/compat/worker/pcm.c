#include "compat/include/sb_pcm.h"
void sb_pcm_reset(sb_pcm_queue *stream,WAVEHDR *pool,ULONG count){*stream=(sb_pcm_queue){pool,count};}
int sb_pcm_ready(sb_pcm_queue *stream,ULONG limit){
    if(stream->count){
        if(stream->pending>limit || stream->advanced)return 0;
        stream->advanced=1;
    }
    return 1;
}
void sb_pcm_progress(sb_pcm_queue *stream){
    while(stream->count){
        WAVEHDR *block=&stream->headers[stream->head];
        if(!(block->dwFlags&WHDR_DONE))break;
        stream->pending-=block->dwBufferLength/2;
        stream->count--;stream->advanced=0;
        if(++stream->head==stream->slots)stream->head=0;
    }
}
MMRESULT sb_pcm_write(sb_pcm_queue *stream,HWAVEOUT output,MMRESULT (WINAPI *send)(HWAVEOUT,LPWAVEHDR,UINT),
                      const BYTE *source,ULONG n,USHORT volume,ULONG *done){
    *done=0;
    if(stream->count==stream->slots)return MMSYSERR_NOERROR;
    ULONG index=(stream->count+stream->head)%stream->slots;
    WAVEHDR *block=&stream->headers[index];
    int scale=volume*256;
    for(ULONG i=0;i<n;i++)((SHORT *)block->lpData)[i]=(SHORT)((source[i]-128)*scale/65535);
    block->dwBufferLength=2*n;
    MMRESULT rc=send(output,block,sizeof *block);
    if(!rc){stream->count++;stream->pending+=n;*done=n;}
    return rc;
}
