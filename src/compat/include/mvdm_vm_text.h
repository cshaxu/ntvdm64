#pragma once
#include "mvdm_vm_application.h"
#include "console_io.h"
#define NTVDM_VM_VIDEO_SIGNATURE 0x31564d56u
#define NTVDM_VM_VIDEO_VERSION 1
typedef struct {uint32_t signature,version;console_video_description description;} ntvdm_vm_video_application;
C_ASSERT(sizeof(ntvdm_vm_video_application)==1056);
typedef struct {
    const void *text;
    uint32_t text_bytes,video_serial;
    const console_video_description *video;
    const void *video_bytes;
} ntvdm_vm_text_publication;
DWORD ntvdm_vm_text_pack(const ntvdm_vm_text_publication *,void **,uint32_t *);
typedef struct {uint32_t columns,rows,x,y,shape,mode,page,codepage,font_height;} ntvdm_vm_text_header;
DWORD ntvdm_vm_text_create(const void *,uint32_t,ntvdm_vm_text **);
void ntvdm_vm_text_disconnect(ntvdm_vm_text *);
DWORD ntvdm_vm_text_dispatch(ntvdm_vm_text *,const console_io_request *,console_io_reply *);
DWORD ntvdm_vm_text_begin(ntvdm_vm_text *,BOOL);
unsigned ntvdm_vm_text_pending(const ntvdm_vm_text *);
BOOL ntvdm_vm_text_ready(const ntvdm_vm_text *);
DWORD ntvdm_vm_text_candidate(ntvdm_vm_text *,ntvdm_vm_text_publication *);
DWORD ntvdm_vm_text_finish(ntvdm_vm_text *,DWORD);
DWORD mvdm_vm_application_publish(mvdm_vm_continuation *,const ntvdm_vm_text_publication *,const HANDLE *);
DWORD mvdm_vm_application_dispatch(mvdm_vm_continuation *,ntvdm_vm_text *,const HANDLE *,const console_io_request *,console_io_reply *);
DWORD mvdm_vm_text_apply(ntvdm_vm_text *,const console_io_request *,console_io_reply *);
