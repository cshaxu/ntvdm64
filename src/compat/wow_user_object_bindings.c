#include <windows.h>
#include "compat/include/wow_window_capture.h"
#include <winternl.h>
#include "wow_user_object_bindings.h"
#include "wow_cleanup_bindings.h"
#include "wow_window_dispatch_bindings.h"
#include "compat/include/wow_user_runtime.h"
#include "wow_task_order_bindings.h"
#include "wow_window_words_binding.h"
#include "compat/include/wow_page_domain.h"
#include "compat/include/wow_window_access_provider.h"

DWORD WINAPI wow_user_full_handle(wow_user_object_table *table, WORD handle)
{
    DWORD full;
    if (!table) { SetLastError(ERROR_INVALID_PARAMETER); return 0; }
    full = mvdm_softpc_wow_page_domain_window_handle(handle);
    /* GetFullUserHandle passes a dead DDE peer through unchanged. */
    return full ? full : handle;
}

static BOOL observe(HWND window)
{
    if (!window) return TRUE;
    if (wow_user_window_is_short_handle(window)) {
        window = wow_user_window_native_handle(window);
        if (!window) return FALSE;
    }
    return mvdm_softpc_wow_page_domain_refresh_window(HandleToULong(window));
}

BOOL WINAPI wow_user_window_refresh_payload(HWND window, const HWND *payload, ULONG count)
{
    wow_user_runtime_thread *binding = wow_user_runtime_current();
    DWORD error, saved = GetLastError();
    BOOL held, result = FALSE;
    ULONG i;
    if (count && !payload) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    if (!mvdm_softpc_wow_page_domain_active()) return TRUE;
    if (!binding || !binding->thread || !binding->thread->ppi || !binding->thread->ppi->objects) {
        SetLastError(ERROR_INVALID_STATE); return FALSE;
    }
    held = binding->exclusive_held;
    if (!held && !wow_user_runtime_enter(binding)) return FALSE;
    __try {
        result = wow_window_words_collect_retired(binding->thread->ppi->objects) && observe(window);
        /* Typed message operands may contain pseudo handles or a dead DDE
         * peer. Only live native identities can be returned as aliases. */
        for (i = 0; result && i < count; ++i) {
            HWND h = payload[i];
            if (h == window || !h) continue;
            /* Never admit a short alias as a new generation. */
            if (wow_user_window_is_short_handle(h))
                h = (HWND)(ULONG_PTR)mvdm_softpc_wow_page_domain_window_handle(LOWORD(h));
            if (h && !observe(h) && IsWindow(h)) result = FALSE;
        }
    } __finally {
        error = result ? saved : GetLastError();
        if (!held && !wow_user_runtime_leave(binding))
            wow_user_native_call_failed("release-window-owner", GetLastError());
        SetLastError(error);
    }
    return result;
}

HWND WINAPI wow_user_window_native_handle(HWND window)
{
    wow_user_runtime_thread *binding;
    if (!window || !wow_user_window_is_short_handle(window)) return window;
    binding = wow_user_runtime_current();
    if (!binding || !binding->thread || !binding->thread->ppi ||
            !binding->thread->ppi->objects) {
        SetLastError(ERROR_INVALID_STATE); return NULL;
    }
    return (HWND)(ULONG_PTR)wow_user_full_handle(
        binding->thread->ppi->objects, LOWORD(window));
}

HWND WINAPI wow_user_window_owned_handle(HWND window, BOOL allow_null)
{
    wow_user_runtime_thread *binding;
    HWND full;
    if (!window) {
        if (allow_null) return NULL;
        SetLastError(ERROR_INVALID_WINDOW_HANDLE);
        return NULL;
    }
    binding = wow_user_runtime_current();
    if (!binding || !binding->thread || !binding->thread->ppi ||
            !binding->thread->ppi->objects) {
        SetLastError(ERROR_INVALID_STATE);
        return NULL;
    }
    full = wow_user_window_full_handle(binding->thread->ppi->objects,
        LOWORD(window));
    if (!full) return NULL;
    if (!wow_user_window_is_short_handle(window) && window != full) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return NULL;
    }
    return full;
}

HWND WINAPI wow_user_window_public_handle(HWND window)
{
    wow_user_runtime_thread *binding;
    ULONG full;
    if (!window) return NULL;
    /* This is deliberately narrower than wow_user_window_native_handle().
     * A public modern USER boundary accepts only the original HWND32 carrier:
     * either zero-extended or sign-extended from a 16-bit guest HWND.  Letting
     * an arbitrary full native HWND pass through would hide a caller which
     * escaped the sole identity authority (the worker's published table). */
    if (!wow_user_window_is_short_handle(window)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return NULL;
    }
    binding = wow_user_runtime_current();
    if (!binding || !binding->thread || !binding->thread->ppi ||
            !binding->thread->ppi->objects) {
        SetLastError(ERROR_INVALID_STATE); return NULL;
    }
    /* MVDM-HOST-DIV-454: only a public modern USER call needs this live
     * HWND; every original conversion continues to use native_handle above. */
    full = (ULONG)(ULONG_PTR)wow_user_window_full_handle(
        binding->thread->ppi->objects, LOWORD(window));
    if (full) return (HWND)(ULONG_PTR)full;
    /* A public Clipboard return can legitimately be an externally observed
     * window.  It was admitted only through refresh_payload(), which committed
     * this exact full HWND into the existing page-domain view.  Reuse that
     * same snapshot on the reverse public boundary so a returned viewer can
     * be supplied to the next original ChangeClipboardChain call.  This is
     * deliberately not used by the general original HWND conversion path. */
    full = mvdm_softpc_wow_page_domain_window_handle(LOWORD(window));
    return (HWND)(ULONG_PTR)full;
}

HWND WINAPI wow_user_window_public_guest_handle(HWND window)
{
    wow_user_runtime_thread *binding = wow_user_runtime_current();
    ULONG full;
    HWND guest;
    if (!binding || !binding->thread || !binding->thread->ppi ||
            !binding->thread->ppi->objects) return NULL;
    if (!window) return NULL;
    /* A public USER result can name another process's window.  The existing
     * typed observation records its current identity: refresh this typed
     * result before lookup, then accept only its precise committed generation.
     * This reuses original-style observed HWND identity, rather than either
     * fabricating an alias or truncating the host's native value. */
    if (!wow_user_window_refresh_payload(NULL, &window, 1u)) return NULL;
    guest = wow_user_window_guest_handle(binding->thread->ppi->objects, window);
    if (guest) return guest;
    full = mvdm_softpc_wow_page_domain_window_handle(LOWORD(window));
    if (full == (ULONG)(ULONG_PTR)window)
        return (HWND)(ULONG_PTR)LOWORD(window);
    return NULL;
}

BOOL WINAPI wow_user_window_refresh_message(HWND window, UINT message,
    WPARAM wp, LPARAM lp)
{
    HWND roots[4];
    ULONG count = wow_user_message_window_roots(message, wp, lp, roots);
    if (window) {
        window = wow_user_window_native_handle(window);
        if (!window) return FALSE;
    }
    return wow_user_window_refresh_payload(window, roots, count);
}
BOOL WINAPI wow_user_window_publish(wow_user_object_table *table, HWND window,
    struct wow_cleanup_window *object, struct wow_task_order_thread *thread)
{
    WORD index=LOWORD(window);
    wow_cleanup_handle *entry;
    mvdm_softpc_wow_window_words_view words;
    if (!table || !object || !thread || !index || index==0xffff) {
        SetLastError(ERROR_INVALID_PARAMETER); return FALSE;
    }
    entry=&table->entries[index];
    if (entry->bType!=wow_cleanup_provider_current()->free_type) {
        SetLastError(ERROR_ALREADY_EXISTS); return FALSE;
    }
    entry->phead=object; entry->pOwner=thread;
    entry->wUniq=HIWORD(window); entry->bFlags=0;
    entry->bType=wow_cleanup_provider_current()->window_type;
    if (object->words)
        wow_window_access_current()->capture_words(object->words, &words);
    if (!mvdm_softpc_wow_page_domain_publish_handle(HandleToULong(window),
            object->words ? &words : NULL)) {
        ZeroMemory(entry,sizeof(*entry));
        SetLastError(ERROR_INVALID_STATE); return FALSE;
    }
    table->windows[index]=window;
    object->native_window=window;
    if (index>table->last_handle) table->last_handle=index;
    return TRUE;
}

BOOL WINAPI wow_user_window_cancel_native_adoption(wow_user_object_table *table,
    HWND window, struct wow_cleanup_window *object, ULONG backing)
{
    wow_cleanup_handle *entry;
    if (!table || !object) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    entry = &table->entries[LOWORD(window)];
    if (entry->bType != wow_cleanup_provider_current()->window_type || entry->wUniq != HIWORD(window) ||
            entry->phead != object || table->windows[LOWORD(window)] != window) {
        SetLastError(ERROR_INVALID_STATE); return FALSE;
    }
    if (!mvdm_softpc_wow_page_domain_cancel_native_adoption(
            (ULONG)(ULONG_PTR)window, backing)) {
        SetLastError(ERROR_INVALID_STATE); return FALSE;
    }
    ZeroMemory(entry, sizeof(*entry));
    table->windows[LOWORD(window)] = NULL;
    return TRUE;
}

BOOL WINAPI wow_user_window_retire(wow_user_object_table *table, HWND window,
    struct wow_cleanup_window *object, ULONG *retained_backing)
{
    wow_cleanup_handle *entry;
    if (!table || !object) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    entry=&table->entries[LOWORD(window)];
    if (entry->bType!=wow_cleanup_provider_current()->window_type || entry->wUniq!=HIWORD(window) || entry->phead!=object) {
        SetLastError(ERROR_NOT_FOUND); return FALSE;
    }
    if (!mvdm_softpc_wow_page_domain_retire_handle(LOWORD(window), retained_backing)) {
        SetLastError(ERROR_INVALID_STATE); return FALSE;
    }
    ZeroMemory(entry,sizeof(*entry));
    table->windows[LOWORD(window)]=NULL;
    return TRUE;
}

HWND WINAPI wow_user_window_full_handle(wow_user_object_table *table,
    WORD index)
{
    wow_cleanup_handle *entry;

    if (!table || !index || index == 0xffffu) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return NULL;
    }
    entry = &table->entries[index];
    if (entry->bType != wow_cleanup_provider_current()->window_type || !entry->phead ||
            LOWORD(table->windows[index]) != index) {
        SetLastError(ERROR_NOT_FOUND);
        return NULL;
    }
    return table->windows[index];
}

HWND WINAPI wow_user_window_guest_handle(wow_user_object_table *table,
    HWND window)
{
    WORD index;
    wow_cleanup_handle *entry;
    if (!table || !window) return NULL;
    /* The existing publication table is indexed by the original short USER
     * handle.  Verify the whole native identity before returning that index:
     * a foreign HWND with the same low word is not a guest handle. */
    index = LOWORD(window);
    if (!index || index == 0xffffu) return NULL;
    entry = &table->entries[index];
    if (entry->bType != wow_cleanup_provider_current()->window_type || !entry->phead ||
            table->windows[index] != window) return NULL;
    return (HWND)(ULONG_PTR)index;
}
