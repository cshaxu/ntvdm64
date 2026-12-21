#pragma once
#include <windows.h>
#include <mmsystem.h>
typedef struct {WAVEHDR *headers; ULONG slots,head,count,pending,advanced;} sb_pcm_queue;
void sb_pcm_reset(sb_pcm_queue *,WAVEHDR *,ULONG);
void sb_pcm_progress(sb_pcm_queue *);
int sb_pcm_ready(sb_pcm_queue *,ULONG);
MMRESULT sb_pcm_write(sb_pcm_queue *,HWAVEOUT,MMRESULT (WINAPI *)(HWAVEOUT,LPWAVEHDR,UINT),const BYTE *,ULONG,USHORT,ULONG *);
