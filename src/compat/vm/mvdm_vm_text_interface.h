#pragma once
#include "mvdm_vm_application_interface.h"
#include "../console/console_io_interface.h"
#define COMPAT_VM_VIDEO_SIGNATURE 0x31564d56u
#define COMPAT_VM_VIDEO_VERSION 1
typedef struct {uint32_t signature,version;compat_console_video_description description;} compat_vm_video_application;
C_ASSERT(sizeof(compat_vm_video_application)==1056);
typedef struct {
    const void *text;
    uint32_t text_bytes,video_serial;
    const compat_console_video_description *video;
    const void *video_bytes;
} compat_vm_text_publication;
DWORD compat_vm_text_pack(const compat_vm_text_publication *,void **,uint32_t *);
typedef struct {uint32_t columns,rows,x,y,shape,mode,page,codepage,font_height;} compat_vm_text_header;
DWORD compat_vm_text_create(const void *,uint32_t,compat_vm_text **);
void compat_vm_text_disconnect(compat_vm_text *);
DWORD compat_vm_text_dispatch(compat_vm_text *,const compat_console_io_request *,compat_console_io_reply *);
DWORD compat_vm_text_begin(compat_vm_text *,BOOL);
unsigned compat_vm_text_pending(const compat_vm_text *);
BOOL compat_vm_text_ready(const compat_vm_text *);
DWORD compat_vm_text_candidate(compat_vm_text *,compat_vm_text_publication *);
DWORD compat_vm_text_finish(compat_vm_text *,DWORD);
DWORD compat_vm_application_publish(compat_vm_continuation *,const compat_vm_text_publication *,const HANDLE *);
DWORD compat_vm_application_dispatch(compat_vm_continuation *,compat_vm_text *,const HANDLE *,const compat_console_io_request *,compat_console_io_reply *);
DWORD compat_vm_text_apply(compat_vm_text *,const compat_console_io_request *,compat_console_io_reply *);
