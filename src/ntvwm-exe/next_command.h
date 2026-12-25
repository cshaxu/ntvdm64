#pragma once
#include "common/codec/native_launch_interface.h"
typedef struct {
    VDM_NATIVE start;
    HANDLE sender, execution, frontend;
    DWORD request, caller_generation;
} ntvwm_exe_next_command;

DWORD ntvwm_exe_get_next_command(ntvwm_exe_next_command *);
DWORD ntvwm_exe_complete_next_command(DWORD,DWORD);
static inline void ntvwm_exe_dispose_next_command(ntvwm_exe_next_command *c)
{
    common_codec_native_launch_free(&c->start);
    HANDLE attachments[]={c->frontend,c->execution,c->sender};
    for(unsigned i=0;i<ARRAYSIZE(attachments);i++)
        if(attachments[i])CloseHandle(attachments[i]);
    *c=(ntvwm_exe_next_command){0};
}
