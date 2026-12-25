#pragma once
#include <windows.h>
#include <stdint.h>
typedef struct {uint16_t cs,ip;int32_t pe,vm,cpl;} wow_callback_control;
void WINAPI wow_callback_control_capture(wow_callback_control *);
BOOL WINAPI wow_callback_control_restore(const wow_callback_control *,uint32_t);
