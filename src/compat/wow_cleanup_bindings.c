#include "wow_cleanup_bindings.h"
#include "wow_window_words_binding.h"
#include "wow_window_procedure_entry.h"

static const wow_cleanup_provider *cleanup_provider;

const wow_cleanup_provider *WINAPI wow_cleanup_provider_current(void)
{
    return cleanup_provider;
}

BOOL WINAPI wow_cleanup_bind(const wow_cleanup_provider *provider)
{
    if (!provider || !provider->cleanup || !provider->module_unload ||
            (cleanup_provider && cleanup_provider != provider)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    cleanup_provider = provider;
    return TRUE;
}

void WINAPI wow_cleanup_set_class_procedure(wow_class_lookup_entry *entry,
    WNDPROC procedure)
{
    wow_class_words_restore_procedure((wow_class_words_binding *)entry, procedure);
}

void WINAPI wow_cleanup_set_window_procedure(wow_cleanup_context *context,
    wow_cleanup_window *view, WNDPROC procedure)
{
    DWORD error = GetLastError(), pid;
    wow_window_words_binding *binding = NULL;
    BOOL valid;
    if (!view || !view->native_window || !procedure ||
            !GetWindowThreadProcessId(view->native_window, &pid) ||
            pid != GetCurrentProcessId()) {
        context->object_release_failed = TRUE;
        SetLastError(ERROR_INVALID_WINDOW_HANDLE); return;
    }
    if (view->storage) {
        binding = wow_window_words_acquire(view->native_window);
        valid = binding == view->storage;
        wow_window_words_release(binding);
        if (!valid) {
            context->object_release_failed = TRUE;
            SetLastError(ERROR_INVALID_STATE); return;
        }
    }
    /* The non-xxx original cleanup cannot call application code. Native
     * GWL_WNDPROC assignment is the finite no-callout storage operation;
     * style/layout/message services do not belong in this leaf. */
    SetLastError(ERROR_SUCCESS);
    if (!SetWindowLongA(view->native_window, GWL_WNDPROC, (LONG)procedure)) {
        if (!GetLastError()) SetLastError(ERROR_INVALID_STATE);
        context->object_release_failed = TRUE;
        return;
    }
    view->lpfnWndProc = procedure;
    view->procedure_is_guest = FALSE;
    SetLastError(error);
}

static BOOL sample_procedures(wow_user_object_table *table)
{
    ULONG i;
    for (i=0;i<=table->last_handle;++i) {
        wow_cleanup_handle *entry=&table->entries[i];
        wow_cleanup_window *window;
        HWND window_handle;
        if (entry->bType!=cleanup_provider->window_type) continue;
        window=entry->phead;
        window_handle=(HWND)(ULONG_PTR)(i|((DWORD)entry->wUniq<<16));
        if (!IsWindow(window_handle)) {
            SetLastError(ERROR_INVALID_WINDOW_HANDLE); return FALSE;
        }
        {
            wow_window_dispatch_target target;
            WNDPROC native = (WNDPROC)GetWindowLongA(window_handle, GWL_WNDPROC);
            if (!native) return FALSE;
            window->procedure_is_guest = wow_window_entry_guest_target(native, &target);
            window->lpfnWndProc = window->procedure_is_guest ?
                (WNDPROC)target.procedure : native;
            window->native_window = window_handle;
        }
    }
    return TRUE;
}

BOOL WINAPI wow_user_cleanup_bound(HANDLE instance, DWORD task, wow_cleanup_context *context)
{
    wow_user_object_table *objects;
    if (!context || !context->thread || !context->thread->ppi ||
        !context->thread->ppi->objects || !context->thread->rpdesk) {
        SetLastError(ERROR_INVALID_STATE); return FALSE;
    }
    if (!cleanup_provider) RaiseFailFastException(NULL, NULL, 0);
    objects=context->thread->ppi->objects;
    if (!wow_window_words_collect_retired(objects) || !sample_procedures(objects)) return FALSE;
    context->handles.aheList=objects->entries;
    context->last_handle=objects->last_handle;
    context->object_release_failed=FALSE;
    if (task) cleanup_provider->cleanup(instance,task,context);
    else cleanup_provider->module_unload(instance,context);
    return !context->object_release_failed;
}
