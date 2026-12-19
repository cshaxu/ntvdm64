#ifndef WOW_USER_GLOBALS_BINDING_H
#define WOW_USER_GLOBALS_BINDING_H
#include <windows.h>

/* Original globals declarations need only tags for these opaque objects;
 * their runtime layouts and ownership stay with the existing USER providers. */
typedef struct tagSERVERINFO *PSERVERINFO;
/* XP client/usercli.h: original message-dispatch ABI, also declared there. */
typedef LRESULT (APIENTRY *CFNSCSENDMESSAGE)(HWND, UINT, WPARAM, LPARAM,
    ULONG_PTR, DWORD, BOOL);

/* Complete zero-object definition remains in original C w32err.h. */
typedef union tagALWAYSZERO ALWAYSZERO;
#endif
