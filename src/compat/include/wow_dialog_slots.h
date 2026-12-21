#pragma once
#include <windows.h>
static __inline LONG wow_dialog_host_get(HWND h,int index,BOOL ansi)
{return ansi?GetWindowLongA(h,index):GetWindowLongW(h,index);}
static __inline LONG wow_dialog_host_set(HWND h,int index,LONG value,BOOL ansi)
{return ansi?SetWindowLongA(h,index,value):SetWindowLongW(h,index,value);}
