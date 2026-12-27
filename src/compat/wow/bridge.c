#include "native_return_interface.h"
#include "wow_user_session_binding_interface.h"
#include "wow_user_native_call_interface.h"
#include "task_input_interface.h"

VOID WINAPI WowOriginalFreeTask(void *);
VOID WINAPI wow_original_task_retire_async(void);
VOID WINAPI W32FreeTask(PVOID task) {
    compat_wow_user_runtime_thread *owner = wow_user_runtime_current();
    BOOL nested = owner && owner->resource_cleanup_live;
    __try {
        if (owner) {
            owner->resource_cleanup_live = TRUE;
            if (owner->thread) owner->thread->idle = NULL;
        }
        wow_original_task_retire_async();
        WowOriginalFreeTask(task);
    } __finally {
        if (owner) owner->resource_cleanup_live = nested;
    }
}
/* ConvertMenuItems16 represents owner-drawn payloads as packed far pointers. */
static HMENU compat_wow_read_items(const WORD **stream, BOOL nested) {
    HMENU result = nested ? CreatePopupMenu() : CreateMenu();
    if (!result) return NULL;
    for (;;) {
        const WORD *p = *stream;
        WORD style = *p++;
        BOOL popup = (style & MF_POPUP) != 0;
        UINT_PTR item = popup ? 0 : *p++;
        PCWSTR text = p;
        if (!(style & MF_OWNERDRAW)) p += lstrlenW(text)+1;
        else if (*p) {
            text = (PCWSTR)(UINT_PTR)MAKELONG(p[0],p[1]);
            p += 2;
        } else { text = NULL; ++p; }
        *stream = p;
        if (popup) {
            item = (UINT_PTR)compat_wow_read_items(stream,TRUE);
            if (!item) break;
        }
        if (!AppendMenuW(result,style & ~MF_END,item,text)) {
            if (popup) DestroyMenu((HMENU)item);
            break;
        }
        if (style & MF_END) return result;
    }
    DestroyMenu(result);
    return NULL;
}
HMENU WINAPI wow_user_load_menu_indirect(const MENUTEMPLATE *data) {
    if (!data) return NULL;
    const WORD *p = (const WORD *)data;
    if (!*p) {
        p += 2 + (p[1]+1)/2;
        const WORD *first = p;
        unsigned depth = 1;
        while (depth) {
            WORD style = *p++;
            if (style & MF_OWNERDRAW) return compat_wow_read_items(&first,FALSE);
            if (style & MF_END) --depth;
            if (style & MF_POPUP) ++depth;
            else ++p;
            p += lstrlenW(p)+1;
        }
    }
    return LoadMenuIndirectW(data);
}
ULONG __cdecl WOWSysErrorBox(PSTR,PSTR,USHORT,USHORT,USHORT);
ULONG __cdecl compat_wow_user_sys_error_box(PSTR title,PSTR text,USHORT first,USHORT second,USHORT third) {
    COMPAT_WOW_NATIVE_RETURN(WOWSysErrorBox(title,text,first,second,third),
        compat_wow_user_native_call_failed("hard-error-native-entry",GetLastError()),"hard-error-native-return")
}
