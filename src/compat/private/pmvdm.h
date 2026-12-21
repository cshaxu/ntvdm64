#pragma once
enum { PROPERTY_HAS_CURDIR=1,PROPERTY_HAS_HOTKEY=2,PROPERTY_HAS_TITLE=4 };
#include <basemsg.h>
/* XP config.c reads only the console marker while formatting VDM titles. */
typedef struct { HANDLE ConsoleHandle; } vdm_title_parameters;
typedef struct { const vdm_title_parameters *ProcessParameters; } vdm_title_peb;
#undef NtCurrentPeb
#define NtCurrentPeb() (&(const vdm_title_peb){ \
    &(const vdm_title_parameters){ GetConsoleCP() ? (HANDLE)1 : NULL } })
