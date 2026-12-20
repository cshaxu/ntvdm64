#ifndef WOW_DEFAULT_MESSAGE_BINDINGS_H
#define WOW_DEFAULT_MESSAGE_BINDINGS_H
#include <windows.h>
#include "compat/include/wow_control_message_abi.h"

/* OPENNT-HOST-090: selected original winuserp.h constants absent from the
 * current public SDK. These are message values, not native syscall IDs. */
#ifndef WM_CTLCOLOR
#define WM_CTLCOLOR                     0x0019
#endif
#ifndef WM_ISACTIVEICON
#define WM_ISACTIVEICON                 0x0035
#endif
#ifndef WM_CLIENTSHUTDOWN
#define WM_CLIENTSHUTDOWN               0x003B
#endif
#ifndef WM_KEYF1
#define WM_KEYF1                        0x004D
#endif
#ifndef WM_KLUDGEMINRECT
#define WM_KLUDGEMINRECT                0x008B
#endif
#ifndef WM_DROPOBJECT
#define WM_DROPOBJECT                   0x022A
#endif
#ifndef WM_QUERYDROPOBJECT
#define WM_QUERYDROPOBJECT              0x022B
#endif
#ifndef WM_IME_SYSTEM
#define WM_IME_SYSTEM                   0x0287
#endif
#ifndef WM_SYSMENU
#define WM_SYSMENU                      0x0313
#endif
#ifndef WM_FINALDESTROY
#define WM_FINALDESTROY                 0x0070
#endif
#ifndef WM_SYSTIMER
#define WM_SYSTIMER                     0x0118
#endif

/* XP winuserp.h message values used by the original default tables. */
#ifndef WM_LPKDRAWSWITCHWND
#define WM_LPKDRAWSWITCHWND             0x008C
#endif
#ifndef WM_NCUAHDRAWCAPTION
#define WM_NCUAHDRAWCAPTION             0x00AE
#endif
#ifndef WM_NCUAHDRAWFRAME
#define WM_NCUAHDRAWFRAME               0x00AF
#endif
#ifndef WM_UAHINIT
#define WM_UAHINIT                      0x031B
#endif

extern const WORD gawDefWindowMsgs[], gawDefWindowSpecMsgs[];
typedef struct wow_default_message_provider {
    const WORD *messages[2];
} wow_default_message_provider;
BOOL WINAPI wow_default_messages_bind(const wow_default_message_provider *);
#endif
