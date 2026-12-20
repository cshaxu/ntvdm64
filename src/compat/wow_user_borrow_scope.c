#include <windows.h>
#include <winternl.h>
#include "wow_user_borrow_scope.h"
#include "wow_user_object_bindings.h"
#include "compat/include/wow_user_runtime.h"
#include "wow_user_task_lifecycle.h"
#include "wow_class_client_bindings.h"
#include "wow_task_order_bindings.h"
#include "wow_window_access_provider.h"
#include "compat/include/wow_page_domain.h"

#include <stdio.h>

/* Original private getters return aliases into retained WND/CLS objects.
 * Native storage references provide that lifetime, without reproducing USER
 * thread locks, window IDs or policy. Repeated reads share one scope borrow. */
typedef struct wow_user_borrow {
    struct wow_user_borrow *next;
    PVOID binding;
    BOOL is_class;
    ULONG generation; /* Transient pin, never owned by the host storage. */
} wow_user_borrow;
static __declspec(thread) wow_user_borrow_scope *current_scope;

/* Scope owns a reference to unpublished WW storage plus shared WND backing.
 * Enrollment reuses that same WW, so previously returned PWW aliases remain
 * live. Observation alone never attaches a property or cleanup ownership. */
typedef struct wow_sampled_words {
    HWND window;
    ULONG backing;
    wow_window_words_binding *binding;
} wow_sampled_words;
#define WOW_BORROW_SAMPLED 2

static void trace_named_class(HINSTANCE module, const UNICODE_STRING *name,
    ATOM atom, const void *result)
{
    char path[MAX_PATH], line[320], class_name[96] = "<invalid>";
    DWORD written, bytes, path_length, saved = GetLastError();
    HANDLE file;
    path_length = GetEnvironmentVariableA("MVDM_WOW_CLASS_TRACE_PATH", path,
        sizeof(path));
    if (!path_length || path_length >= sizeof(path)) { SetLastError(saved); return; }
    if (name && name->Buffer && name->Length && HIWORD(name->Buffer)) {
        int copied = WideCharToMultiByte(CP_ACP, 0, name->Buffer,
            name->Length / sizeof(WCHAR), class_name,
            (int)sizeof(class_name) - 1, NULL, NULL);
        if (copied > 0) class_name[copied] = '\0';
    }
    file = CreateFileA(path, FILE_APPEND_DATA, FILE_SHARE_READ |
        FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) { SetLastError(saved); return; }
    bytes = (DWORD)sprintf_s(line, sizeof(line),
        "%lu GetClassWOWWords module=%08lX class=%s chars=%u atom=%04X result=%08lX error=%lu scope=%08lX runtime=%08lX runtimeClasses=%08lX\r\n",
        (unsigned long)GetCurrentProcessId(), (unsigned long)(ULONG_PTR)module,
        class_name, name ? (unsigned)(name->Length / sizeof(WCHAR)) : 0u, (unsigned)atom,
        (unsigned long)(ULONG_PTR)result, (unsigned long)saved,
        (unsigned long)(ULONG_PTR)(current_scope ? current_scope->classes : NULL),
        (unsigned long)(ULONG_PTR)wow_user_runtime_current(),
        (unsigned long)(ULONG_PTR)(wow_user_runtime_current() &&
            wow_user_runtime_current()->classes ?
            wow_user_runtime_current()->classes->classes : NULL));
    if (bytes) (void)WriteFile(file, line, bytes, &written, NULL);
    CloseHandle(file);
    SetLastError(saved);
}

BOOL WINAPI wow_user_borrow_enter(wow_user_borrow_scope *scope)
{
    wow_user_borrow_scope *p;
    wow_user_runtime_thread *runtime;
    if (!scope) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    for (p = current_scope; p; p = p->previous) {
        if (p == scope) { SetLastError(ERROR_ALREADY_EXISTS); return FALSE; }
    }
    scope->previous = current_scope;
    scope->borrows = NULL;
    scope->callback_published = FALSE;
    ZeroMemory(scope->saved_callback, sizeof(scope->saved_callback));
    /* The top-level W32Dispatch scope has no parent borrow, but it still
     * executes inside the worker's already-bound original WOW task.  Carry
     * that task's existing class view into the scoped original client getter;
     * do not allocate a parallel registry or infer a class from host USER. */
    runtime = wow_user_runtime_current();
    scope->classes = current_scope && current_scope->classes ? current_scope->classes :
        (runtime && runtime->classes ? runtime->classes->classes : NULL);
    current_scope = scope;
    return TRUE;
}

static void release_binding(PVOID binding, BOOL is_class, int *collection_needed)
{
    if (is_class == WOW_BORROW_SAMPLED) {
        wow_sampled_words *sample = binding;
        if (collection_needed)
            (void)mvdm_softpc_wow_page_domain_release_window_deferred(sample->backing, collection_needed);
        else (void)mvdm_softpc_wow_page_domain_release_window(sample->backing);
        wow_window_words_release(sample->binding);
        HeapFree(GetProcessHeap(), 0, sample);
    }
    else if (is_class) wow_class_words_release(binding);
    else wow_window_words_release(binding);
}

static BOOL pin_generation(wow_user_borrow *borrow)
{
    /* Sampled records already own their backing; class records have none.
     * An existing property-only borrow can acquire a generation later during
     * creation. Upgrade on the next exposure, without resolving HWND again. */
    return borrow->is_class || borrow->generation ||
        wow_window_words_pin_generation(borrow->binding, &borrow->generation);
}

BOOL WINAPI wow_user_borrow_leave(wow_user_borrow_scope *scope)
{
    wow_user_borrow *p;
    wow_user_runtime_thread *runtime;
    BOOL reclaimed = TRUE;
    int collection_needed = 0;
    DWORD error = GetLastError();
    if (!scope || current_scope != scope) {
        SetLastError(ERROR_INVALID_PARAMETER); return FALSE;
    }
    if (scope->callback_published) {
        if (!mvdm_softpc_wow_page_domain_restore_callback(scope->saved_callback))
            wow_user_native_call_failed("restore-scoped-window-callback", ERROR_INVALID_STATE);
        scope->callback_published = FALSE;
    }
    current_scope = scope->previous;
    while ((p = scope->borrows) != NULL) {
        scope->borrows = p->next;
        if (p->generation && !mvdm_softpc_wow_page_domain_release_window_deferred(p->generation, &collection_needed))
            wow_user_native_call_failed("release-scoped-window-generation", ERROR_INVALID_STATE);
        release_binding(p->binding, p->is_class, &collection_needed);
        HeapFree(GetProcessHeap(), 0, p);
    }
    scope->previous = NULL;
    scope->classes = NULL;
    /* Alias releases above are host-only. Drain once before the
     * terminal collector can enter original cleanup or call native USER. */
    if (collection_needed && !mvdm_softpc_wow_page_domain_collect_retired_windows())
        reclaimed = FALSE;
    runtime = wow_user_runtime_current();
    if (runtime && runtime->thread && runtime->thread->ppi &&
            !wow_window_words_collect_retired(runtime->thread->ppi->objects))
        reclaimed = FALSE;
    /* Do not rescan or mutate native window relationships here. Drain
     * retired WND allocations and their now-unreferenced sampled CLS after
     * releasing this scope's aliases; the existing collector owns both. */
    if (mvdm_softpc_wow_page_domain_active() &&
            !mvdm_softpc_wow_page_domain_collect_observed_classes())
        reclaimed = FALSE;
    if (!reclaimed) {
        SetLastError(ERROR_INVALID_STATE);
        return FALSE; /* Scope is consumed; domain still owns pending frees. */
    }
    SetLastError(error);
    return TRUE;
}

VOID WINAPI wow_user_borrow_leave_required(wow_user_borrow_scope *scope)
{
    DWORD error = GetLastError();
    /* The low-level diagnostic API must still reject an unmatched leave
     * without consuming either scope. A production finally cannot continue
     * after that rejection: current_scope would point into an unwound stack.
     * After this check FALSE means only deferred collector work, whose owner
     * and backing remain live; never pop the already consumed scope again. */
    if (!scope || current_scope != scope)
        wow_user_native_call_failed("restore-callback-borrow", ERROR_INVALID_STATE);
    (void)wow_user_borrow_leave(scope);
    SetLastError(error);
}

/* Consumes the incoming reference on every path. */
static BOOL retain(PVOID binding, BOOL is_class)
{
    wow_user_borrow *p;
    if (!binding) return FALSE;
    for (p = current_scope->borrows; p; p = p->next) {
        if (p->binding == binding && p->is_class == is_class) {
            BOOL pinned = pin_generation(p);
            DWORD error = GetLastError();
            release_binding(binding, is_class, NULL);
            SetLastError(error);
            return pinned;
        }
    }
    p = HeapAlloc(GetProcessHeap(), 0, sizeof(*p));
    if (!p) {
        release_binding(binding, is_class, NULL);
        SetLastError(ERROR_NOT_ENOUGH_MEMORY); return FALSE;
    }
    p->binding = binding; p->is_class = is_class; p->generation = 0;
    if (!pin_generation(p)) {
        DWORD error = GetLastError();
        release_binding(binding, is_class, NULL);
        HeapFree(GetProcessHeap(), 0, p);
        SetLastError(error); return FALSE;
    }
    p->next = current_scope->borrows; current_scope->borrows = p;
    return TRUE;
}

wow_window_words_binding *WINAPI wow_user_borrow_enrolled_window(HWND window)
{
    wow_window_words_binding *binding;
    if (!current_scope) { SetLastError(ERROR_INVALID_STATE); return NULL; }
    binding = wow_window_words_acquire(window);
    return retain(binding, FALSE) ? binding : NULL;
}


BOOL WINAPI wow_user_borrow_set_callback(HWND window)
{
    DWORD saved = GetLastError();
    if (!current_scope || !window) {
        SetLastError(ERROR_INVALID_PARAMETER); return FALSE;
    }
    if (current_scope->callback_published) {
        SetLastError(ERROR_ALREADY_EXISTS); return FALSE;
    }
    /* Recovered control/dialog entries have already published their graph.
     * Keep the enrolled allocation/generation through callback restoration;
     * this is an actual entry, not a search of arbitrary outer borrows. */
    if (!wow_user_borrow_enrolled_window(window)) return FALSE;
    if (!mvdm_softpc_wow_page_domain_callback_window((ULONG)(ULONG_PTR)window,
            current_scope->saved_callback)) return FALSE;
    current_scope->callback_published = TRUE;
    SetLastError(saved);
    return TRUE;
}

wow_window_words_binding *WINAPI wow_user_borrow_client_state(HWND window,
    struct tagWND *state)
{
    DWORD error = GetLastError();
    wow_user_borrow_scope *scope;
    wow_user_borrow *borrow;
    wow_window_words_binding *binding;
    if (!current_scope || !state) {
        SetLastError(ERROR_INVALID_STATE); return NULL;
    }
    /* Retained state can outlive native destruction, so validate its stored
     * identity, not the current HWND property (which may denote a successor). */
    if (wow_window_access_current()->window_handle(state) != window) {
        SetLastError(ERROR_INVALID_WINDOW_HANDLE); return NULL;
    }
    for (scope = current_scope; scope; scope = scope->previous)
        for (borrow = scope->borrows; borrow; borrow = borrow->next) {
            if (borrow->is_class == TRUE) continue;
            binding = borrow->is_class == WOW_BORROW_SAMPLED ?
                ((wow_sampled_words *)borrow->binding)->binding : borrow->binding;
            if (wow_window_words_client_state_value(binding) == state) {
                if (!pin_generation(borrow)) return NULL;
                SetLastError(error); return binding;
            }
        }
    binding = wow_window_words_acquire(window);
    if (!binding) return NULL;
    if (wow_window_words_client_state_value(binding) != state) {
        wow_window_words_release(binding);
        SetLastError(ERROR_INVALID_STATE); return NULL;
    }
    if (!retain(binding, FALSE)) return NULL;
    SetLastError(error);
    return binding;
}

wow_window_words_binding *WINAPI wow_user_borrow_observed_binding(HWND window)
{
    wow_user_borrow_scope *scope;
    wow_user_borrow *borrow;
    struct _WW *words;
    /* Resolve the current generation first. A matching HWND in an outer
     * scope can denote an already retired allocation after handle reuse. */
    if (!current_scope || !(words = wow_user_borrow_window(window))) return NULL;
    for (scope = current_scope; scope; scope = scope->previous)
        for (borrow = scope->borrows; borrow; borrow = borrow->next)
            if (borrow->is_class == WOW_BORROW_SAMPLED) {
                wow_sampled_words *sample = borrow->binding;
                if (wow_window_words_value(sample->binding) == words)
                    return sample->binding;
            }
    return NULL;
}

/* Transaction scratch only. The existing scope list owns every sample;
 * collisions or mismatched generations always use the original search. */
#define GRAPH_BORROW_INDEX_SIZE 512u
static wow_window_words_binding *retain_window_generation(HWND window, ULONG backing)
{
    wow_sampled_words *sample = NULL;
    wow_user_borrow_scope *scope;
    wow_user_borrow *borrow;
    ULONG process_id, thread_id;
    for (scope = current_scope; scope && !sample; scope = scope->previous)
        for (borrow = scope->borrows; borrow; borrow = borrow->next)
            if (borrow->is_class == WOW_BORROW_SAMPLED &&
                    ((wow_sampled_words *)borrow->binding)->window == window &&
                    ((wow_sampled_words *)borrow->binding)->backing == backing) {
                sample = borrow->binding;
                break;
            }
    if (sample) {
        DWORD error = GetLastError();
        if (!mvdm_softpc_wow_page_domain_release_window(backing))
            wow_user_native_call_failed("release-duplicate-observed-borrow", ERROR_INVALID_STATE);
        SetLastError(error);
    } else {
        sample = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*sample));
        if (!sample) {
            if (!mvdm_softpc_wow_page_domain_release_window(backing))
                wow_user_native_call_failed("release-unallocated-observed-borrow", ERROR_INVALID_STATE);
            SetLastError(ERROR_NOT_ENOUGH_MEMORY); return NULL;
        }
        sample->window = window;
        sample->backing = backing;
        sample->binding = wow_window_words_acquire_generation(sample->backing);
        if (!sample->binding) {
            release_binding(sample, WOW_BORROW_SAMPLED, NULL); return NULL;
        }
        if (!mvdm_softpc_wow_page_domain_read_window_identity(sample->backing,
                &process_id, &thread_id) ||
                (wow_window_words_thread_id(sample->binding) ?
                    wow_window_words_thread_id(sample->binding) != thread_id :
                    !wow_window_words_set_observed_thread_id(sample->binding, thread_id))) {
            release_binding(sample, WOW_BORROW_SAMPLED, NULL);
            SetLastError(ERROR_INVALID_STATE); return NULL;
        }
        if (!retain(sample, WOW_BORROW_SAMPLED)) return NULL;
    }
    return sample->binding;
}

struct tagWND *WINAPI wow_user_borrow_window_state(HWND window)
{
    DWORD saved = GetLastError();
    ULONG full = (ULONG)(ULONG_PTR)window, backing = 0;
    wow_window_words_binding *binding;
    if (!current_scope) { SetLastError(ERROR_INVALID_STATE); return NULL; }
    /* client/wow.c ValidateHwnd's callback fast path precedes the shared
     * table check. It deliberately keeps a retired callback's exact WND. */
    if (!mvdm_softpc_wow_page_domain_borrow_callback_window(full, &backing)) return NULL;
    if (!backing) {
        ULONG current = mvdm_softpc_wow_page_domain_window_handle(LOWORD(window));
        /* rtl/wow.c accepts matching uniqueness or either original 16-bit
         * form (zero/all-ones high word). Never accept a stale full handle. */
        if (!full || !current || (full != current && HIWORD(window) != 0 &&
                HIWORD(window) != 0xffffu)) {
            SetLastError(ERROR_INVALID_WINDOW_HANDLE); return NULL;
        }
        full = current;
        backing = mvdm_softpc_wow_page_domain_borrow_window(full);
        if (!backing) { SetLastError(ERROR_INVALID_STATE); return NULL; }
    }
    binding = retain_window_generation((HWND)(ULONG_PTR)full, backing);
    if (!binding) return NULL; /* Incoming pin consumed even on failure. */
    SetLastError(saved);
    return wow_window_words_client_state_value(binding);
}

struct _WW *WINAPI wow_user_borrow_window(HWND window)
{
    wow_window_words_binding *binding = wow_user_borrow_enrolled_window(window);
    mvdm_softpc_wow_window_words_view view;
    ULONG full, backing;
    struct _WW *words;
    if (binding) {
        if (!wow_window_words_refresh(window, binding)) return NULL;
        return wow_window_words_value(binding);
    }
    if (!current_scope || (GetLastError() != ERROR_NOT_FOUND &&
            GetLastError() != ERROR_ACCESS_DENIED)) return NULL;
    full = mvdm_softpc_wow_page_domain_window_handle(LOWORD(window));
    if (!full || ((ULONG)(ULONG_PTR)window != full && !wow_user_window_is_short_handle(window))) return NULL;
    backing = mvdm_softpc_wow_page_domain_borrow_window(full);
    if (!backing) return NULL;
    binding = retain_window_generation((HWND)(ULONG_PTR)full, backing);
    if (!binding) return NULL;
    words = wow_window_words_value(binding);
    if (!mvdm_softpc_wow_page_domain_read_window_words_view(backing,
            &view)) return NULL;
    wow_window_access_current()->restore_words(words, &view);
    return words;
}

DWORD *WINAPI wow_user_borrow_window_class(HWND window)
{
    return wow_window_class_words_value(wow_user_borrow_enrolled_window(window));
}

DWORD *WINAPI wow_user_borrow_class(wow_class_lookup_context *context,
    ATOM atom, HANDLE module)
{
    wow_class_words_binding *binding;
    if (!current_scope) { SetLastError(ERROR_INVALID_STATE); return NULL; }
    binding = wow_class_words_acquire(context, atom, module);
    return retain(binding, TRUE) ? wow_class_words_value(binding) : NULL;
}

/* Same storage and original GetClassPtr policy as window-based WC queries.
 * The caller retains the class context and serializes list access. No USER
 * shared-heap pointer, desktop clone or new class namespace is fabricated. */
DWORD *WINAPI wow_user_borrow_named_class(HINSTANCE module,
    const UNICODE_STRING *name)
{
    ATOM atom;
    DWORD *result;
    if (!current_scope || !current_scope->classes) {
        trace_named_class(module, name, 0, NULL);
        SetLastError(ERROR_INVALID_STATE); return NULL;
    }
    if (!name || !name->Length || !HIWORD(name->Buffer)) {
        trace_named_class(module, name, 0, NULL);
        SetLastError(ERROR_INVALID_PARAMETER); return NULL;
    }
    atom = wow_class_words_find_atom(current_scope->classes, name);
    if (!atom) {
        trace_named_class(module, name, atom, NULL); return NULL;
    }
    result = wow_user_borrow_class(current_scope->classes, atom, module);
    trace_named_class(module, name, atom, result);
    return result;
}
