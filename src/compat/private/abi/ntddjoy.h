#pragma once
typedef struct {
    BOOL Unplugged;
    DWORD Axi, Buttons;
    DWORD XTime, YTime, ZTime, TTime;
} JOY_DD_INPUT_DATA;
C_ASSERT(sizeof(JOY_DD_INPUT_DATA) == 28);
