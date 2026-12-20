#ifndef WOW_CLASS_REGISTER_BINDINGS_H
#define WOW_CLASS_REGISTER_BINDINGS_H
#include "wow_class_words_binding.h"
#include "wow_task_order_bindings.h"

typedef struct wow_class_register_context {
    wow_task_order_thread *thread;
    wow_class_lookup_entry *(WINAPI *register_class)(struct wow_class_register_context *, WNDCLASSEXA *, WORD, DWORD);
    PVOID binding;
} wow_class_register_context;
ATOM WINAPI xxxRegisterClassEx(WNDCLASSEXA *, PCLSMENUNAME, WORD, DWORD,
    DWORD *, wow_class_register_context *);
#ifdef WOW_ORIGINAL_CLASS_REGISTRATION
#define PCLS wow_class_lookup_entry *
/* Native USER returns the public, non-versioned class atom. Existing lookup
 * maps the resolved version name to that same native registration. */
#undef PWCFromPCLS
#define PWCFromPCLS(pcls) ((PWC)(pcls)->adwWOW)
typedef WNDCLASSEXA *LPWNDCLASSVEREX;
typedef wow_task_order_thread *PTHREADINFO;
#define PtiCurrent() (context->thread)
#define InternalRegisterClassEx(wc, fnid, flags) context->register_class(context,wc,fnid,flags)
#define TIF_16BIT WOW_TASK_TIF_16BIT
#endif
#endif
