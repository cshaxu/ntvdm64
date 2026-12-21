#pragma once
#include <windows.h>
#include "console_input.h"
#include "console_mouse.h"
typedef struct {void (*lock)(void),(*unlock)(void),(*interrupt)(void);} mvdm_mouse_services;
typedef struct {
    int32_t dx,dy;
    uint16_t width,height;
    uint16_t :16;
    uint16_t buttons:8,action:8;
} console_mouse_input;
C_ASSERT(sizeof(console_mouse_input)==sizeof(console_frame_mouse_input));

enum { MVDM_MOUSE_INPUT_CAPACITY=128 };
typedef struct {LONG dx,dy; DWORD buttons,action; WORD width,height;} mvdm_mouse_input_sample;
typedef struct {
    mvdm_mouse_input_sample samples[MVDM_MOUSE_INPUT_CAPACITY];
    unsigned head,count,delivered_buttons;
} mvdm_mouse_input;
typedef struct {
    const mvdm_mouse_services *services;
    HANDLE input_ready;
    mvdm_mouse_input queue;
    int active,submitted;
    LONG rx,ry,width,height;
} mvdm_mouse_bridge;
int console_mouse_input_valid(const console_mouse_input *);
int mvdm_mouse_input_push(mvdm_mouse_input *,const mvdm_mouse_input_sample *);
int mvdm_mouse_input_take(mvdm_mouse_input *,mvdm_mouse_input_sample *);
int mvdm_softpc_mouse_route_active(void);
int mvdm_softpc_mouse_active(mvdm_mouse_bridge *);
DWORD mvdm_softpc_mouse_capacity(mvdm_mouse_bridge *);
void mvdm_softpc_mouse_reset(mvdm_mouse_bridge *);
DWORD mvdm_softpc_mouse_submit(mvdm_mouse_bridge *,const console_mouse_input *);
mvdm_mouse_bridge *mvdm_softpc_mouse_current(void);
DWORD mvdm_softpc_mouse_prepare(mvdm_mouse_bridge *,LONG,LONG);
int mvdm_softpc_mouse_next(mvdm_mouse_bridge *,mvdm_mouse_input_sample *);
SHORT mvdm_mouse_coordinate_delta(LONG,LONG);
void mvdm_softpc_mouse_leave(mvdm_mouse_bridge *);
DWORD mvdm_softpc_mouse_receive(const INPUT_RECORD *);
int mvdm_softpc_mouse_pending(mvdm_mouse_bridge *);
void mvdm_softpc_mouse_cancel(mvdm_mouse_bridge *);
