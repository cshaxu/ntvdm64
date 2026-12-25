#pragma once
#include <windows.h>
#include "console_input.h"
#include "../console/console_mouse_interface.h"
typedef struct {void (*lock)(void),(*unlock)(void),(*interrupt)(void);} compat_console_mouse_services;
typedef struct {
    int32_t dx,dy;
    uint16_t width,height;
    uint16_t :16;
    uint16_t buttons:8,action:8;
} compat_console_mouse_input;
C_ASSERT(sizeof(compat_console_mouse_input)==sizeof(compat_console_frame_mouse_input));

enum { COMPAT_CONSOLE_MOUSE_INPUT_CAPACITY=128 };
typedef struct {LONG dx,dy; DWORD buttons,action; WORD width,height;} mvdm_mouse_input_sample;
typedef struct {
    mvdm_mouse_input_sample samples[COMPAT_CONSOLE_MOUSE_INPUT_CAPACITY];
    unsigned head,count,delivered_buttons;
} compat_console_mouse_queue;
typedef struct {
    const compat_console_mouse_services *services;
    HANDLE input_ready;
    compat_console_mouse_queue queue;
    int active,submitted;
    LONG rx,ry,width,height;
} mvdm_mouse_bridge;
int compat_console_mouse_input_valid(const compat_console_mouse_input *);
int compat_console_mouse_input_push(compat_console_mouse_queue *,const mvdm_mouse_input_sample *);
int compat_console_mouse_input_take(compat_console_mouse_queue *,mvdm_mouse_input_sample *);
int mvdm_softpc_mouse_route_active(void);
DWORD compat_console_softpc_mouse_capacity(mvdm_mouse_bridge *);
void compat_console_softpc_mouse_reset(mvdm_mouse_bridge *);
DWORD compat_console_softpc_mouse_submit(mvdm_mouse_bridge *,const compat_console_mouse_input *);
mvdm_mouse_bridge *mvdm_softpc_mouse_current(void);
DWORD mvdm_softpc_mouse_prepare(mvdm_mouse_bridge *,LONG,LONG);
int mvdm_softpc_mouse_next(mvdm_mouse_bridge *,mvdm_mouse_input_sample *);
SHORT mvdm_mouse_coordinate_delta(LONG,LONG);
void mvdm_softpc_mouse_leave(mvdm_mouse_bridge *);
DWORD mvdm_softpc_mouse_receive(const INPUT_RECORD *);
int mvdm_softpc_mouse_pending(mvdm_mouse_bridge *);
void mvdm_softpc_mouse_cancel(mvdm_mouse_bridge *);
