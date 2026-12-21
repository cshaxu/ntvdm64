#pragma once
#include "command_services.h"
#include "command_process.h"
int mvdm_command_native_child_capture_guest(uint16_t,uint16_t,uint16_t,uint16_t,uint16_t,uint16_t,uint8_t);
int mvdm_command_native_child_capture_host_command(const char *,uint16_t,uint16_t,uint16_t,uint16_t,uint8_t);
const ULONG *mvdm_command_native_child_prepare_launch(void);
const char *mvdm_command_native_child_command(void);
const char *mvdm_command_native_child_environment(void);
BOOL mvdm_command_native_child_is_dos(uint16_t,uint16_t,uint16_t);
int mvdm_command_native_child_execute(const char *);
void mvdm_command_native_child_apply(compat_command_child_request *);
DWORD mvdm_command_prepare_comspec(char *,const char *);
void mvdm_command_native_child_finish(void);
typedef struct native_capture mvdm_command_capture;
typedef struct {
    const char *host_command;
    uint32_t vm_linear_base;
    uint16_t command_segment,command_offset,environment_segment,environment_offset,standard_segment,standard_offset;
    unsigned default_drive,service;
} mvdm_command_capture_input;
typedef struct {
    const char *command,*environment,*directory;
    size_t environment_bytes;
    unsigned default_drive,service;
    ULONG standard_handles[3];
} mvdm_command_capture_view;
BOOL mvdm_command_capture_create(const mvdm_command_capture_input *,mvdm_command_capture **);
BOOL mvdm_command_capture_read(const mvdm_command_capture *,mvdm_command_capture_view *);
void mvdm_command_capture_destroy(mvdm_command_capture *);
