#pragma once
#include <windows.h>
typedef struct { LPARAM lp; INT index; BOOL dde; } wow_hook_context;
typedef struct {
    void (WINAPI *capture)(wow_hook_context *);
    void (WINAPI *restore)(const wow_hook_context *);
    BOOL (WINAPI *query_type)(INT,INT *);
    LONG (WINAPI *call)(INT,LONG,LONG,INT);
} wow_hook_callbacks;
