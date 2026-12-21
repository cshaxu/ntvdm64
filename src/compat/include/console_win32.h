#pragma once
#include <windows.h>
BOOL WINAPI MvdmWriteConsoleA(HANDLE h,const void *p,DWORD n,LPDWORD written,LPVOID unused);
BOOL WINAPI MvdmSetConsoleCursorPosition(HANDLE h,COORD pos);
BOOL WINAPI MvdmSetConsoleScreenBufferSize(HANDLE h,COORD size);
BOOL WINAPI MvdmSetConsoleWindowInfo(HANDLE h,BOOL absolute,const SMALL_RECT *r);
BOOL WINAPI MvdmSetConsoleCursorInfo(HANDLE h,const CONSOLE_CURSOR_INFO *cursor);
BOOL WINAPI MvdmGetConsoleCursorInfo(HANDLE h,CONSOLE_CURSOR_INFO *cursor);
BOOL WINAPI MvdmGetConsoleScreenBufferInfo(HANDLE h,CONSOLE_SCREEN_BUFFER_INFO *info);
BOOL WINAPI MvdmSetConsoleTextAttribute(HANDLE h,WORD attr);
BOOL WINAPI MvdmFillConsoleOutputCharacterA(HANDLE h,CHAR ch,DWORD n,COORD pos,LPDWORD written);
BOOL WINAPI MvdmFillConsoleOutputAttribute(HANDLE h,WORD attr,DWORD n,COORD pos,LPDWORD written);
BOOL WINAPI MvdmScrollConsoleScreenBufferA(HANDLE h,const SMALL_RECT *r,const SMALL_RECT *clip,COORD pos,const CHAR_INFO *fill);
BOOL WINAPI MvdmSetConsoleMode(HANDLE h,DWORD mode);
BOOL WINAPI MvdmGetConsoleMode(HANDLE h,LPDWORD mode);
BOOL WINAPI MvdmGetCurrentConsoleFont(HANDLE h,BOOL maximum,CONSOLE_FONT_INFO *font);
COORD WINAPI MvdmGetConsoleFontSize(HANDLE h,DWORD index);
UINT WINAPI MvdmGetConsoleCP(void);
UINT WINAPI MvdmGetConsoleOutputCP(void);
BOOL WINAPI MvdmGetConsoleDisplayMode(LPDWORD mode);
BOOL WINAPI MvdmSetConsoleDisplayMode(HANDLE h,DWORD mode,COORD *size);
BOOL WINAPI MvdmReadConsoleOutputA(HANDLE h,CHAR_INFO *p,COORD size,COORD origin,SMALL_RECT *rect);
BOOL WINAPI MvdmWriteConsoleOutputA(HANDLE h,const CHAR_INFO *p,COORD size,COORD origin,SMALL_RECT *rect);
BOOL WINAPI MvdmReadConsoleOutputW(HANDLE h,CHAR_INFO *p,COORD size,COORD origin,SMALL_RECT *rect);
BOOL WINAPI MvdmWriteConsoleOutputW(HANDLE h,const CHAR_INFO *p,COORD size,COORD origin,SMALL_RECT *rect);
#ifndef MVDM_CONSOLE_API_IMPLEMENTATION
#define WriteConsoleA MvdmWriteConsoleA
#define SetConsoleCursorPosition MvdmSetConsoleCursorPosition
#define SetConsoleScreenBufferSize MvdmSetConsoleScreenBufferSize
#define SetConsoleWindowInfo MvdmSetConsoleWindowInfo
#define SetConsoleCursorInfo MvdmSetConsoleCursorInfo
#define GetConsoleCursorInfo MvdmGetConsoleCursorInfo
#define GetConsoleScreenBufferInfo MvdmGetConsoleScreenBufferInfo
#define SetConsoleTextAttribute MvdmSetConsoleTextAttribute
#define FillConsoleOutputCharacterA MvdmFillConsoleOutputCharacterA
#define FillConsoleOutputAttribute MvdmFillConsoleOutputAttribute
#define ScrollConsoleScreenBufferA MvdmScrollConsoleScreenBufferA
#define SetConsoleMode MvdmSetConsoleMode
#define GetConsoleMode MvdmGetConsoleMode
#define GetCurrentConsoleFont MvdmGetCurrentConsoleFont
#define GetConsoleFontSize MvdmGetConsoleFontSize
#define GetConsoleCP MvdmGetConsoleCP
#define GetConsoleOutputCP MvdmGetConsoleOutputCP
#define GetConsoleDisplayMode MvdmGetConsoleDisplayMode
#define SetConsoleDisplayMode MvdmSetConsoleDisplayMode
#define ReadConsoleOutputA MvdmReadConsoleOutputA
#define WriteConsoleOutputA MvdmWriteConsoleOutputA
#define ReadConsoleOutputW MvdmReadConsoleOutputW
#define WriteConsoleOutputW MvdmWriteConsoleOutputW
#endif
