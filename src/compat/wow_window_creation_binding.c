#include <windows.h>
#include <winternl.h>
#include "wow_window_access_provider.h"
#include "wow_page_domain.h"
#include "wow_window_creation_binding.h"
#include "wow_dialog_creation_binding.h"
#include "wow_dialog_flags.h"
#include "wow_window_procedure_entry.h"
#include "wow_edit_entry_bindings.h"
#include "wow_dialog_state_bindings.h"
#include "wow_class_client_bindings.h"
#include "compat/include/wow_user_runtime.h"
#include "wow_user_task_lifecycle.h"
#include "wow_user_private_access.h"
#include "wow_user_borrow_scope.h"
#include <stdio.h>
#include <malloc.h>
#include <string.h>

/* ADAPTER-WOW-031: original createw.c binds class and WW before CBT/WNDPROC.
 * Public USER owns creation, message order and failure; a thread-local CBT
 * scope supplies only unavailable metadata publication. Application creation
 * parameters are never changed. No guest conversion or USER policy lives here. */
typedef struct creation_scope {
    struct creation_scope *previous;
    const CREATESTRUCTA *request;
    const struct _WW *words;
    const wow_window_dispatch_target *target;
    wow_window_dispatch_target target_snapshot;
    ATOM atom;
    HHOOK hook;
    HWND window;
    BOOL claimed;
    BOOL unicode;
    BOOL facts_known;
    DWORD module_version, compatibility_flags;
    int class_extra_bytes;
    DWORD failure;
    wow_class_words_binding *class_words;
    wow_window_words_binding *borrow;
    wow_task_order_thread *thread;
    WNDPROC previous_native;
    WNDPROC installed_native;
    wow_dialog_request *dialog;
    HWND dialog_child;
    BOOL told;
} creation_scope;
static __declspec(thread) creation_scope *current_scope;
static BOOL claim_explicit(HWND, const CREATESTRUCTA *, wow_task_order_thread *,
    wow_window_creation_enrollment *, BOOL *);

LRESULT CALLBACK wow_window_class_creation_proc(HWND window, UINT message,
    WPARAM wp, LPARAM lp)
{
    if (message == WM_NCCREATE) return FALSE;
    if (message == WM_CREATE) return -1;
    return DefWindowProcA(window, message, wp, lp);
}

/* These are the recovered client procedures, not USER's borrowed class
 * procedures. Enrollment must preserve all recovered control families. */
static BOOL recovered_control_procedure(DWORD procedure)
{
    const WORD *fnids = wow_class_client_provider_current()->fnids;
    const WORD controls[] = {
        fnids[WOW_WC_EDIT], fnids[WOW_WC_COMBO], fnids[WOW_WC_LIST],
        fnids[WOW_WC_COMBO_LIST]
    };
    unsigned i;
    for (i = 0; i < ARRAYSIZE(controls); ++i)
        if (procedure == (DWORD)wow_control_client_procedure(controls[i], FALSE) ||
                procedure == (DWORD)wow_control_client_procedure(controls[i], TRUE))
            return TRUE;
    return procedure == (DWORD)wow_dialog_window_procA ||
        procedure == (DWORD)wow_dialog_window_procW;
}

static void rollback_enrollment(HWND window, wow_window_words_binding *borrow,
    WNDPROC previous, WNDPROC installed)
{
    DWORD error = GetLastError();
    wow_window_words_binding *current = wow_window_words_acquire(window);
    if (current == borrow && previous &&
            GetWindowLongA(window, GWL_WNDPROC) == (LONG)installed)
        SetWindowLongA(window, GWL_WNDPROC, (LONG)previous);
    wow_window_words_release(current);
    (void)wow_window_words_terminal(window, borrow);
    SetLastError(error);
}

/* One WW/class/object ownership boundary for explicit and internal creation.
 * The native class remains registered with USER. Its existing per-window
 * procedure is retained below our entrance, including opaque CallProc values. */
static BOOL enroll_created_window(HWND window, const CREATESTRUCTA *request,
    const struct _WW *input, wow_class_words_binding **class_words,
    const wow_window_dispatch_target *selected, wow_task_order_thread *thread,
    BOOL original_creator, wow_window_words_binding **borrow, WNDPROC *previous,
    WNDPROC *installed)
{
    struct _WW *words = _alloca(wow_window_access_current()->layout()->words_bytes);
    wow_window_dispatch_target target = {0};
    BOOL native = wow_class_words_native_registration(*class_words);
    DWORD error;
    CopyMemory(words, input, wow_window_access_current()->layout()->words_bytes);
    *borrow = NULL;
    *previous = NULL;
    *installed = NULL;
    if (selected) target = *selected;
    /* ADAPTER-WOW-063: enrollment is not ownership of control behavior.
     * WCD32FindReplaceText calls native COMMDLG, whose implicit windows
     * already have a native creator/procedure/private-state owner. Preserve
     * that target, while still publishing WOW identity and task lifetime.
     * Original USER/dialog/combo creators use claim_explicit with captured
     * version/encoding/extent and must retain their recovered procedures.
     * A guest class procedure remains guest-owned in either case. */
    if (native && (!original_creator || !recovered_control_procedure(target.procedure)) &&
            (!target.wow_encoded && (HIWORD(target.procedure) == wow_window_access_current()->layout()->procedure_handle_tag ||
            !WOW_WINDOW_IS_GUEST_PROC(target.procedure)))) {
        target.procedure = (DWORD)GetWindowLongA(window, GWL_WNDPROC);
        target.wow_encoded = FALSE;
        if (!target.procedure) {
            SetLastError(ERROR_INVALID_WINDOW_HANDLE); return FALSE;
        }
    }
    {
        mvdm_softpc_wow_window_words_view view;
        wow_window_access_current()->capture_words(words, &view);
        view.style = request->style;
        view.exstyle = request->dwExStyle;
        view.module = (ULONG)(ULONG_PTR)request->hInstance;
        wow_window_access_current()->restore_words(words, &view);
    }
    if (target.procedure) {
        *installed = target.wow_encoded ? wow_window_entry_for_guest(&target) :
            (WNDPROC)target.procedure;
        if (!*installed) return FALSE;
    }
    if (!wow_window_words_attach_target(window, words, *class_words,
            target.procedure ? &target : NULL)) return FALSE;
    *class_words = NULL; /* Attachment owns this acquired reference. */
    *borrow = wow_window_words_acquire(window);
    if (!*borrow) {
        error = GetLastError();
        wow_window_words_detach(window);
        SetLastError(error); return FALSE;
    }
    wow_window_words_begin_creation(*borrow, request->hMenu);
    if (!wow_window_words_publish_owner(window, *borrow, thread)) goto failed;
    /* Native controls can be subclassed without ever calling the WOW thunk.
     * Remember the attached class owner for PatchThreadWindows. */
    if (native && *installed && !target.wow_encoded)
        wow_window_note_native_procedure(window, (WNDPROC)GetClassLongA(window, GCL_WNDPROC), FALSE);
    if (*installed && GetWindowLongA(window, GWL_WNDPROC) != (LONG)*installed) {
        SetLastError(ERROR_SUCCESS);
        *previous = (WNDPROC)SetWindowLongA(window, GWL_WNDPROC,
            (LONG)*installed);
        if (!*previous) {
            if (!GetLastError()) SetLastError(ERROR_INVALID_STATE);
            goto failed;
        }
    }
    return TRUE;
failed:
    error = GetLastError();
    rollback_enrollment(window, *borrow, *previous, *installed);
    wow_window_words_release(*borrow);
    *borrow = NULL;
    SetLastError(error);
    return FALSE;
}

static BOOL enroll_internal_locked(wow_task_order_thread *thread,
    HWND window, const CREATESTRUCTA *request,
    wow_window_creation_enrollment *enrollment)
{
    wow_window_words_binding *existing = NULL, *parent = NULL;
    wow_class_words_binding *class_words = NULL;
    wow_window_dispatch_target target = {0};
    struct _WW *words = memset(
        _alloca(wow_window_access_current()->layout()->words_bytes), 0,
        wow_window_access_current()->layout()->words_bytes);
    DWORD error = GetLastError();
    BOOL claimed = FALSE;

    ZeroMemory(enrollment, sizeof(*enrollment));
    if (!request || !thread || !thread->ppi)
        return TRUE;
    if (thread->TIF_flags & WOW_TASK_TIF_INCLEANUP) {
        SetLastError(ERROR_INVALID_STATE);
        return FALSE;
    }
    /* Nested explicit scopes may already own this HWND. Never steal their
     * metadata or retire it when a later hook rejects creation. */
    existing = wow_window_words_acquire(window);
    if (existing) {
        wow_window_words_release(existing);
        SetLastError(error);
        return TRUE;
    }
    if (!claim_explicit(window, request, thread, enrollment, &claimed)) return FALSE;
    if (claimed) { SetLastError(error); return TRUE; }
    /* Original dialog roots/children use the same explicit enrollment.
     * Only generic implicit creation reaches this class lookup. */
    if (!thread->ppi->classes) { SetLastError(error); return TRUE; }
    if (request->hwndParent)
        parent = wow_window_words_acquire(request->hwndParent);
    __try {
        class_words = wow_class_words_acquire(thread->ppi->classes,
            (ATOM)GetClassLongA(window, GCW_ATOM), request->hInstance);
        /* Application classes already belong to this WOW process. Native
         * standard classes still require an enrolled parent/owner; do not turn
         * unrelated host top-level windows into WOW objects. */
        if (class_words && wow_class_words_native_registration(class_words) && !parent) {
            wow_class_words_release(class_words);
            class_words = NULL;
        }
    } __finally {
        /* Parent is only an admission witness, never a retained relation. */
        wow_window_words_release(parent);
    }
    if (!class_words) {
        SetLastError(error);
        return TRUE;
    }
    __try {
        (void)wow_class_words_target(class_words, &target);
        /* Publish the rollback identity before any step can acquire a borrow.
         * An exception during enrollment must not retire that borrow as HWND 0. */
        enrollment->window = window;
        if (!enroll_created_window(window, request, words, &class_words,
                &target, thread, FALSE, &enrollment->borrow, &enrollment->previous_native,
                &enrollment->installed_native))
            return FALSE;
    } __finally {
        DWORD release_error = GetLastError();
        /* Successful attachment consumes and clears this reference. Before
         * that transfer, including exceptional exit, the local owns it. */
        wow_class_words_release(class_words);
        SetLastError(release_error);
    }
    SetLastError(error);
    return TRUE;
}

BOOL WINAPI wow_window_creation_enroll_internal(wow_task_order_thread *thread,
    HWND window, const CREATESTRUCTA *request,
    wow_window_creation_enrollment *enrollment)
{
    DWORD error = GetLastError();
    wow_user_runtime_thread *runtime = wow_user_runtime_current();
    BOOL held, result;
    ZeroMemory(enrollment, sizeof(*enrollment));
    if (!request || !thread || !thread->ppi) return TRUE;
    if (!runtime || runtime->thread != thread) {
        SetLastError(ERROR_INVALID_STATE); return FALSE;
    }
    held = runtime->exclusive_held;
    if (!held && !wow_user_runtime_enter(runtime)) return FALSE;
    __try {
        SetLastError(error);
        result = enroll_internal_locked(thread, window, request, enrollment);
    } __finally {
        error = GetLastError();
        if (!held && !wow_user_runtime_leave(runtime))
            wow_user_native_call_failed("release-creation-enrollment", GetLastError());
        SetLastError(error);
    }
    return result;
}

void WINAPI wow_window_creation_finish(wow_window_creation_enrollment *enrollment,
    BOOL accepted)
{
    DWORD error = GetLastError();
    if (enrollment->borrow) {
        wow_user_runtime_thread *runtime = wow_user_runtime_current();
        BOOL held;
        if (!runtime)
            wow_user_native_call_failed("creation-finish-owner", ERROR_INVALID_STATE);
        held = runtime->exclusive_held;
        if (!held && !wow_user_runtime_enter(runtime))
            wow_user_native_call_failed("creation-finish-enter", GetLastError());
        __try {
            __try {
                if (!accepted) rollback_enrollment(enrollment->window,
                    enrollment->borrow, enrollment->previous_native,
                    enrollment->installed_native);
            } __finally {
                wow_window_words_release(enrollment->borrow);
                enrollment->borrow = NULL;
            }
        } __finally {
            if (!held && !wow_user_runtime_leave(runtime))
                wow_user_native_call_failed("creation-finish-leave", GetLastError());
            SetLastError(error);
        }
    }
    SetLastError(error);
}

LRESULT WINAPI wow_window_creation_forward_internal(wow_task_order_thread *thread,
    int code, WPARAM wp, LPARAM lp)
{
    wow_window_creation_enrollment enrollment = {0};
    wow_user_runtime_thread *runtime = wow_user_runtime_current();
    BOOL released = FALSE;
    BOOL accepted = FALSE;
    LRESULT result;
    __try {
        DWORD error;
        if (code == HCBT_CREATEWND && lp &&
                !wow_window_creation_enroll_internal(thread, (HWND)wp,
                    ((CBT_CREATEWNDA *)lp)->lpcs, &enrollment)) return 1;
        /* Class publication is serialized, but a downstream Hook may run
         * application code or synchronously enter another task. Never carry
         * the USER domain lock into that callout. Restore the caller's exact
         * entry lock state before finalizing its enrollment. */
        error = GetLastError();
        if (runtime && runtime->exclusive_held) {
            if (!wow_user_runtime_leave_for_callout(runtime))
                wow_user_native_call_failed("creation-hook-callout", GetLastError());
            released = TRUE;
        }
        SetLastError(error);
        result = CallNextHookEx(NULL, code, wp, lp);
        accepted = result == 0;
    } __finally {
        DWORD error = GetLastError();
        if (released && !wow_user_runtime_reenter_after_callout(runtime))
            wow_user_native_call_failed("creation-hook-return", GetLastError());
        SetLastError(error);
        wow_window_creation_finish(&enrollment, accepted);
    }
    return result;
}

LRESULT CALLBACK wow_window_creation_observer(int code, WPARAM wp, LPARAM lp)
{
    wow_user_runtime_thread *binding = wow_user_runtime_current();
    wow_user_borrow_scope borrow;
    BOOL borrowed = FALSE;
    LRESULT result = code == HCBT_CREATEWND ? 1 : 0;
    if (code != HCBT_CREATEWND || !binding || !binding->thread)
        return CallNextHookEx(NULL, code, wp, lp);
    /* This observer supplies metadata, not a guest callback. Original guest
     * hooks and tagged WNDPROCs enter their own existing task scopes; native
     * controls must not acquire WOW execution merely for being created. */
    __try {
        if (!wow_user_borrow_enter(&borrow)) __leave;
        borrowed = TRUE;
        result = wow_window_creation_forward_internal(binding->thread, code, wp, lp);
    } __finally {
        if (borrowed) wow_user_borrow_leave_required(&borrow);
    }
    return result;
}

BOOL WINAPI wow_window_creation_menu(HWND window, CREATESTRUCTA *creation,
    wow_class_lookup_entry *entry, wow_window_creation_menu_state *state)
{
    HMENU menu;
    DWORD error;
    creation_scope *scope = current_scope;
    if (scope && scope->dialog && creation &&
            (scope->window == window || scope->dialog_child == window)) {
        creation->hInstance = scope->dialog->module;
        /* ConvertDialog16 supplies a size WORD followed by the guest far
         * pointer. USER32 gives us fresh structures for both create messages. */
        if (scope->dialog_child == window && creation->lpCreateParams &&
                (LOWORD(scope->dialog->module) || (scope->dialog->flags & SCDLG_16BIT))) {
            const WORD *extra = creation->lpCreateParams;
            if (*extra == sizeof(DWORD))
                memcpy(&creation->lpCreateParams, extra + 1, sizeof(DWORD));
        }
    }
    if (state->failure) { SetLastError(state->failure); return FALSE; }
    if (state->checked) {
        /* Native USER supplies a fresh CREATESTRUCT for WM_CREATE; the
         * earlier callback's temporary structure is not retained. */
        if (state->attached && creation)
            creation->hMenu = GetMenu(window);
        return TRUE;
    }
    state->checked = TRUE; /* Resource loading can reenter creation. */
    /* Original createw.c/TestwndChild: the combined popup/child type has
     * a menu role, not the numeric child-ID role. */
    if (!creation || creation->hMenu ||
            (creation->style & (WS_CHILD | WS_POPUP)) == WS_CHILD)
        return TRUE;
    if (!entry || !entry->lpszClientUnicodeMenuName) return TRUE;
    /* Original createw.c loads the class module's menu after CBT, before
     * WM_NCCREATE. Native registration intentionally has no menu name.
     * Reuse the original resource client/converter/parser, not USER32's
     * PE loader. The enrolled window retains the class across this callback. */
    if (!wow_window_access_current()) {
        state->failure = ERROR_INVALID_STATE;
        SetLastError(state->failure);
        return FALSE;
    }
    menu = wow_window_access_current()->load_menu(entry->hModule,
        entry->lpszClientUnicodeMenuName);
    if (!menu) return TRUE; /* Original creation tolerates load failure. */
    /* Original getset.c's non-child GWL_ID branch performs the same menu
     * association as createw.c, without xxxSetMenu's frame recalculation.
     * SetMenu here would send size/move messages before guest WM_CREATE. */
    SetLastError(ERROR_SUCCESS);
    SetWindowLongPtrA(window, GWLP_ID, (LONG_PTR)menu);
    if (GetMenu(window) != menu) {
        error = GetLastError();
        if (!error) error = ERROR_INVALID_WINDOW_HANDLE;
        state->failure = error;
        DestroyMenu(menu);
        SetLastError(error);
        return FALSE;
    }
    /* USER now owns destruction of the attached menu, including rejected
     * creation. Both the original guest message and GetMenu see this handle. */
    creation->hMenu = menu;
    state->attached = TRUE;
    return TRUE;
}

/* Default-off creation-boundary witness. Do not replace USER's failure or
 * change the callback sequence merely to make creation succeed. */
static void trace_creation(const creation_scope *scope, HWND result, DWORD error)
{
    char path[MAX_PATH], line[256];
    HANDLE file;
    DWORD size, written, path_length;
    path_length = GetEnvironmentVariableA("MVDM_WOW_WINDOW_TRACE_PATH", path,
        sizeof(path));
    if (!path_length || path_length >= sizeof(path)) return;
    file=CreateFileA(path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,
        NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if (file==INVALID_HANDLE_VALUE) return;
    size=(DWORD)sprintf_s(line,sizeof(line),
        "%lu WindowCreate atom=%04X result=%p error=%lu bindingError=%lu claimed=%d menu=%p instance=%p style=%08lX tid=%lu actualMenu=%p\r\n",
        GetCurrentProcessId(),scope->atom,result,error,scope->failure,
        scope->claimed,scope->request->hMenu,scope->request->hInstance,
        scope->request->style,GetCurrentThreadId(),result ? GetMenu(result) : NULL);
    if (size) (void)WriteFile(file,line,size,&written,NULL);
    CloseHandle(file);
}

static LPVOID application_parameter(const creation_scope *scope,
    const CREATESTRUCTA *creation)
{
    /* Original _CreateWindowEx wraps this parameter for WS_EX_MDICHILD.
     * Public USER performs that policy; match the original opaque value,
     * without replacing or retaining its temporary MDICREATESTRUCT. */
    if ((scope->request->dwExStyle & WS_EX_MDICHILD) &&
            (creation->dwExStyle & WS_EX_MDICHILD) && creation->lpCreateParams)
        return (LPVOID)((const MDICREATESTRUCTA *)creation->lpCreateParams)->lParam;
    return creation->lpCreateParams;
}

BOOL WINAPI wow_dialog_start_message(HWND window, UINT message)
{
    creation_scope *scope = current_scope;
    if (scope && scope->dialog && scope->window == window) {
        if (message == WM_NCCREATE && scope->dialog->menu) {
            SetWindowLongPtrA(window, GWLP_ID, (LONG_PTR)scope->dialog->menu);
            if (GetMenu(window) != scope->dialog->menu) return FALSE;
            scope->dialog->menu = NULL; /* USER32 now owns the menu. */
        }
        if (!scope->told && (scope->dialog->flags & SCDLG_16BIT) &&
                (message == WM_INITDIALOG || GetWindowLongPtrW(window, DWLP_DLGPROC))) {
            scope->told = TRUE;
            wow_dialog_announce(window);
            if (!IsWindow(window)) return FALSE;
        }
        if (message == WM_INITDIALOG)
            scope->dialog->initialized = TRUE;
    }
    return TRUE;
}

static BOOL claim_window(creation_scope *scope, HWND window, const CREATESTRUCTA *cs,
    wow_window_creation_enrollment *enrollment)
{
    /* USER32's template loader requires a PE module. Once a window exists
     * its instance is the WOW module (or the shared EDIT DS). Keep it on
     * the HWND itself so later graph refreshes read the same identity. */
    if (current_scope->dialog && (HINSTANCE)GetWindowLongPtrA(window, GWLP_HINSTANCE) != cs->hInstance) {
        SetLastError(ERROR_SUCCESS);
        if (!SetWindowLongPtrA(window, GWLP_HINSTANCE, (LONG_PTR)cs->hInstance) && GetLastError())
            return FALSE;
    }
    if (!enroll_created_window(window, cs, scope->words, &scope->class_words,
            scope->target, scope->thread, TRUE, &scope->borrow,
            &scope->previous_native, &scope->installed_native))
        return FALSE;
    if (!wow_window_words_set_creation_ansi(scope->borrow, !scope->unicode))
        goto failed;
    if (scope->facts_known) {
        wow_window_creation_facts facts = {scope->module_version,
            scope->compatibility_flags, scope->class_extra_bytes};
        wow_user_borrow_scope borrow;
        BOOL initialized;
        if (!wow_window_words_set_creation_facts(scope->borrow, &facts) ||
                !wow_user_borrow_enter(&borrow))
            goto failed;
        __try {
            initialized = wow_window_client_create_state(window, facts.module_version,
                facts.compatibility_flags, facts.class_extra_bytes);
        } __finally {
            wow_user_borrow_leave_required(&borrow);
        }
        if (!initialized) goto failed;
    }
    enrollment->window = window;
    enrollment->borrow = wow_window_words_acquire(window);
    enrollment->previous_native = scope->previous_native;
    enrollment->installed_native = scope->installed_native;
    if (enrollment->borrow) return TRUE;
failed:
    rollback_enrollment(window, scope->borrow, scope->previous_native, scope->installed_native);
    return FALSE;
}

/* Children generated by USER32 from this template need the same explicit
 * enrollment as a Win16 CreateWindow, not implicit COMMDLG enrollment. */
static BOOL claim_dialog_child(creation_scope *root, HWND window, CREATESTRUCTA *cs,
    wow_window_creation_enrollment *enrollment)
{
    creation_scope child = {0};
    BOOL ok = FALSE;
    DWORD error;
    child.thread = root->thread;
    child.words = root->words;
    child.unicode = root->unicode;
    child.module_version = root->module_version;
    child.compatibility_flags = root->compatibility_flags;
    child.class_extra_bytes = GetClassLongA(window, GCL_CBWNDEXTRA);
    child.facts_known = TRUE;
    child.class_words = wow_class_words_acquire(root->thread->ppi->classes,
        (ATOM)GetClassLongA(window, GCW_ATOM), cs->hInstance);
    if (!child.class_words) return FALSE;
    __try {
        if (wow_class_words_target(child.class_words, &child.target_snapshot))
            child.target = &child.target_snapshot;
        if (LOWORD(cs->hInstance) && !(root->request->style & DS_LOCALEDIT) &&
                wow_class_words_entry(child.class_words)->fnid ==
                    wow_class_client_provider_current()->fnids[WOW_WC_EDIT]) {
            HANDLE *slot = wow_dialog_ds_slot(root->borrow);
            if (!*slot) {
                HANDLE segment = wow_dialog_allocate_ds();
                if (!segment) __leave;
                if (!IsWindow(root->window)) {
                    wow_dialog_release_ds(segment);
                    __leave;
                }
                *slot = segment;
            }
            cs->hInstance = *slot;
        }
        root->dialog_child = window;
        ok = claim_window(&child, window, cs, enrollment);
    } __finally {
        error = GetLastError();
        wow_window_words_release(child.borrow);
        wow_class_words_release(child.class_words);
        SetLastError(error);
    }
    return ok;
}

static BOOL claim_explicit(HWND window, const CREATESTRUCTA *cs,
    wow_task_order_thread *thread, wow_window_creation_enrollment *enrollment,
    BOOL *claimed)
{
    creation_scope *scope = current_scope;
    wow_user_runtime_thread *runtime;
    wow_task_callback_scope execution;
    BOOL task_execution, task_lock, child;
    CREATESTRUCTA projected;
    *claimed = FALSE;
    if (!scope || scope->thread != thread) return TRUE;
    child = scope->claimed;
    if (child) {
        if (!scope->dialog || scope->dialog->initialized || !scope->borrow ||
                cs->hwndParent != scope->window || !(cs->style & WS_CHILD)) return TRUE;
    } else {
        if ((ATOM)GetClassLongA(window, GCW_ATOM) != scope->atom) return TRUE;
        if (!scope->dialog && (cs->hInstance != scope->request->hInstance ||
                application_parameter(scope, cs) != scope->request->lpCreateParams))
            return TRUE;
        scope->claimed = TRUE;
        scope->window = window;
    }
    projected = *cs;
    if (scope->dialog) projected.hInstance = scope->dialog->module;
    runtime = wow_user_runtime_current();
    task_execution = (thread->TIF_flags & WOW_TASK_TIF_16BIT) != 0;
    task_lock = task_execution && runtime && runtime->exclusive_held;
    if (task_execution && !wow_task_callback_enter(&execution)) {
        scope->failure = GetLastError();
        return FALSE;
    }
    if (task_lock && !wow_user_runtime_enter(runtime))
        wow_user_native_call_failed("creation-task-reenter", GetLastError());
    __try {
        *claimed = child ? claim_dialog_child(scope, window, &projected, enrollment) :
            claim_window(scope, window, &projected, enrollment);
        if (!*claimed) scope->failure = GetLastError();
    } __finally {
        DWORD error = GetLastError();
        if (task_lock && !wow_user_runtime_leave(runtime))
            wow_user_native_call_failed("creation-task-release", GetLastError());
        if (task_execution && !wow_task_callback_leave(&execution))
            wow_user_native_call_failed("creation-task-leave", ERROR_INVALID_STATE);
        SetLastError(error);
    }
    return *claimed;
}

static LRESULT CALLBACK creation_hook(int code, WPARAM wp, LPARAM lp)
{
    return wow_window_creation_forward_internal(
        current_scope ? current_scope->thread : NULL, code, wp, lp);
}

static HWND create_bound(wow_task_order_thread *thread,
    ATOM atom, const CREATESTRUCTA *request, const struct _WW *words,
    const wow_window_dispatch_target *target, BOOL unicode,
    const DWORD *captured_module_version,
    wow_dialog_request *dialog)
{
    creation_scope scope = {0};
    wow_user_native_call call;
    BOOL call_started = FALSE;
    HWND result = NULL;
    DWORD error = ERROR_SUCCESS;
    wow_class_lookup_context *context;
    if (!thread || !thread->ppi || !thread->ppi->classes || !thread->ppi->objects ||
            !atom || !request || !words) {
        SetLastError(ERROR_INVALID_PARAMETER); return NULL;
    }
    context = thread->ppi->classes;
    if (thread->TIF_flags & WOW_TASK_TIF_INCLEANUP) {
        SetLastError(ERROR_INVALID_STATE); return NULL;
    }
    scope.thread = thread;
    scope.dialog = dialog;
    scope.unicode = unicode;
    scope.class_words = wow_class_words_acquire(context, atom, request->hInstance);
    if (!scope.class_words) return NULL;
    scope.request = request; scope.words = words; scope.atom = atom;
    /* Original createw.c initializes the window's procedure from its class.
     * Explicit targets remain available for already resolved creation paths. */
    if (target) scope.target_snapshot = *target;
    else (void)wow_class_words_target(scope.class_words, &scope.target_snapshot);
    scope.target = (target || scope.target_snapshot.procedure) ? &scope.target_snapshot : NULL;
    if (recovered_control_procedure(scope.target_snapshot.procedure) ||
            (wow_class_words_native_registration(scope.class_words) &&
             wow_class_words_entry(scope.class_words)->fnid == wow_class_client_provider_current()->fnids[WOW_WC_BUTTON]) ||
            captured_module_version) {
        wow_user_runtime_thread *runtime = wow_user_runtime_current();
        wow_class_lookup_entry *entry = wow_class_words_entry(scope.class_words);
        WNDCLASSEXA native_class = {sizeof(native_class)};
        if (!runtime || runtime->thread != thread || !entry ||
                (!captured_module_version && (!runtime->classes ||
                    !runtime->classes->get_version))) {
            wow_class_words_release(scope.class_words);
            SetLastError(ERROR_INVALID_STATE);
            return NULL;
        }
        if (!GetClassInfoExA(entry->hModule, MAKEINTATOM(atom), &native_class)) {
            error = GetLastError();
            wow_class_words_release(scope.class_words);
            SetLastError(error);
            return NULL;
        }
        scope.class_extra_bytes = native_class.cbWndExtra;
        /* Original _CreateWindowEx queries the module before native create,
         * not inside the first control message. Retain the null-module
         * GETEXPWINVER substitution, not the current task's version. */
        if (captured_module_version) scope.module_version = *captured_module_version;
        else {
            __try {
                scope.module_version = runtime->classes->get_version(request->hInstance ?
                    request->hInstance : GetModuleHandleW(NULL));
            } __finally {
                if (AbnormalTermination())
                    wow_class_words_release(scope.class_words);
            }
        }
        scope.compatibility_flags = thread->dwCompatFlags;
        scope.facts_known = TRUE;
    }
    scope.previous = current_scope;
    scope.hook = SetWindowsHookExA(WH_CBT, creation_hook, NULL, GetCurrentThreadId());
    if (!scope.hook) {
        error = GetLastError();
        wow_class_words_release(scope.class_words);
        SetLastError(error); return NULL;
    }
    current_scope = &scope;
    __try {
        /* Creation can destroy a partially built window internally. Cover
         * the complete native operation, not only explicit rollback calls. */
        if (!wow_user_native_call_begin(&call, NULL)) {
            error = GetLastError();
            __leave;
        }
        call_started = TRUE;
        if (dialog) {
            HINSTANCE instance = LOWORD(dialog->module) ? GetModuleHandleW(NULL) : dialog->module;
            if (dialog->modal) {
                dialog->result = unicode ? DialogBoxIndirectParamW(instance, dialog->resource,
                    dialog->owner, dialog->procedure, dialog->parameter) :
                    DialogBoxIndirectParamA(instance, dialog->resource, dialog->owner,
                        dialog->procedure, dialog->parameter);
                result = scope.window;
            } else {
                result = unicode ? CreateDialogIndirectParamW(instance, dialog->resource,
                    dialog->owner, dialog->procedure, dialog->parameter) :
                    CreateDialogIndirectParamA(instance, dialog->resource, dialog->owner,
                        dialog->procedure, dialog->parameter);
                /* XP SCDLG_NOREVALIDATE preserves the carrier when the app
                 * itself destroys the dialog during WM_INITDIALOG. */
                if (!result && dialog->initialized && (dialog->flags & SCDLG_NOREVALIDATE))
                    result = scope.window;
            }
        }
        else if (unicode)
            result = CreateWindowExW(request->dwExStyle, (LPCWSTR)request->lpszClass,
                (LPCWSTR)request->lpszName, request->style, request->x, request->y,
                request->cx, request->cy, request->hwndParent, request->hMenu,
                request->hInstance, request->lpCreateParams);
        else result = CreateWindowExA(request->dwExStyle, request->lpszClass,
            request->lpszName, request->style, request->x, request->y,
            request->cx, request->cy, request->hwndParent, request->hMenu,
            request->hInstance, request->lpCreateParams);
        error = scope.failure ? scope.failure : GetLastError();
        if (result && (!scope.borrow || scope.window != result)) {
            DestroyWindow(result);
            result = NULL; error = ERROR_INVALID_DATA;
        }
    } __finally {
        DWORD unwind_error = GetLastError();
        __try {
            if (!result && scope.borrow)
                (void)wow_window_words_terminal(scope.window, scope.borrow);
        } __finally {
            /* Original control finalization can call out and raise. Even
             * then, never leave TLS pointing at this unwound stack frame or
             * retain its CBT hook. Pop before releasing retained objects. */
            current_scope = scope.previous;
            UnhookWindowsHookEx(scope.hook);
            __try {
                __try {
                    wow_window_words_release(scope.borrow);
                } __finally {
                    wow_class_words_release(scope.class_words);
                }
            } __finally {
                /* Retire vetoed/failed enrollment before publishing the final
                 * native graph, but restore execution ownership even when
                 * a preceding finalizer or retained release raised. */
                /* The failed operation still has an exact affected HWND.
                 * Preserve it for post-native identity retirement. */
                if (call_started && !result && scope.window)
                    call.target_window = scope.window;
                if (call_started && !wow_user_native_call_end(&call)) {
                    error = GetLastError();
                    if (result && (!dialog || !dialog->modal) && IsWindow(result))
                        (void)wow_native_DestroyWindow(result);
                    result = NULL;
                }
                SetLastError(unwind_error);
            }
        }
    }
    trace_creation(&scope, result, error);
    SetLastError(error);
    return result;
}

HWND WINAPI wow_user_create_window_ex(DWORD ex_style, LPCTSTR class_name,
    LPCTSTR window_name, DWORD style, int x, int y, int width, int height,
    HWND parent, HMENU menu, HANDLE instance, LPVOID parameter, DWORD flags)
{
    wow_user_runtime_thread *binding = wow_user_runtime_current();
    UNICODE_STRING name;
    WCHAR *converted = NULL;
    int characters;
    ATOM atom;
    CREATESTRUCTA request = {0};
    struct _WW *words = memset(
        _alloca(wow_window_access_current()->layout()->words_bytes), 0,
        wow_window_access_current()->layout()->words_bytes);
    HWND result;
    DWORD module_version;

    /* `wuwind.c` is the sole selected caller and passes wow_window_access_current()->layout()->ansi_creation_flag.  Other
     * historical create flags were private NtUser policy; reject them rather
     * than silently changing their meaning at the public USER32 boundary. */
    if (!binding || !binding->thread || !binding->thread->ppi ||
            !binding->thread->ppi->classes || !binding->classes ||
            !binding->classes->get_version || !class_name ||
            flags != wow_window_access_current()->layout()->ansi_creation_flag) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return NULL;
    }
    /* Original _CreateWindowEx obtains GETEXPWINVER before capturing the
     * class string or resolving the server class. This may enter the guest;
     * no class borrow, CBT scope or native creation exists yet. Carry its
     * value down, never query it again from a control's first message. */
    module_version = binding->classes->get_version(instance ? instance :
        GetModuleHandleW(NULL));
    if (!HIWORD((ULONG_PTR)class_name)) {
        name.Buffer = (PWSTR)class_name;
        name.Length = name.MaximumLength = 0;
    } else {
        characters = MultiByteToWideChar(CP_ACP, 0, (LPCSTR)class_name, -1,
            NULL, 0);
        if (!characters) return NULL;
        converted = HeapAlloc(GetProcessHeap(), 0,
            (SIZE_T)characters * sizeof(*converted));
        if (!converted) {
            SetLastError(ERROR_NOT_ENOUGH_MEMORY);
            return NULL;
        }
        if (!MultiByteToWideChar(CP_ACP, 0, (LPCSTR)class_name, -1,
                converted, characters)) {
            DWORD error = GetLastError();
            HeapFree(GetProcessHeap(), 0, converted);
            SetLastError(error);
            return NULL;
        }
        name.Buffer = converted;
        name.Length = name.MaximumLength =
            (USHORT)((characters - 1) * sizeof(*converted));
    }
    atom = wow_class_words_find_atom(binding->thread->ppi->classes, &name);
    if (converted) HeapFree(GetProcessHeap(), 0, converted);
    if (!atom) return NULL;

    /* XP creation starts with a zeroed complete WW. */
    request.dwExStyle = ex_style;
    request.lpszClass = (LPCSTR)class_name;
    request.lpszName = (LPCSTR)window_name;
    request.style = style;
    request.x = x;
    request.y = y;
    request.cx = width;
    request.cy = height;
    request.hwndParent = parent;
    request.hMenu = menu;
    request.hInstance = (HINSTANCE)instance;
    request.lpCreateParams = parameter;
    result = create_bound(binding->thread, atom, &request, words,
        NULL, FALSE, &module_version, NULL);
    return result;
}

static const WORD *after_field(const WORD *field)
{
    return *field == 0xffff ? field + 2 : field + wcslen(field) + 1;
}

static const DLGITEMTEMPLATE *first_item(const WORD *after)
{
    return (const DLGITEMTEMPLATE *)(((ULONG_PTR)after + 3) & ~(ULONG_PTR)3);
}

/* ConvertDialog16 emits standard templates. Only a guest menu requires a
 * copy: USER32 cannot load NE resources from the process's PE module. */
static DLGTEMPLATE *without_menu(LPCDLGTEMPLATE source, const WORD *class_field)
{
    const WORD *tail = after_field(after_field(class_field));
    const DLGITEMTEMPLATE *first, *item;
    const BYTE *end;
    DLGTEMPLATE *copy;
    WORD *fields;
    UINT i;
    if (source->style & DS_SETFONT) tail = after_field(tail + 1);
    first = item = first_item(tail);
    end = (const BYTE *)tail;
    for (i = 0; i < source->cdit; ++i) {
        const WORD *extra = after_field(after_field((const WORD *)(item + 1)));
        end = (const BYTE *)(extra + 1) + *extra;
        item = first_item((const WORD *)end);
    }
    copy = HeapAlloc(GetProcessHeap(), 0, end - (const BYTE *)source);
    if (!copy) return NULL;
    *copy = *source;
    fields = (WORD *)(copy + 1) + 1;
    fields[-1] = 0;
    memcpy(fields, class_field, (tail - class_field) * sizeof(WORD));
    if (source->cdit)
        memcpy((BYTE *)first_item(fields + (tail - class_field)), first, end - (const BYTE *)first);
    return copy;
}

INT_PTR WINAPI wow_window_create_dialog(wow_dialog_request *dialog)
{
    wow_user_runtime_thread *runtime = wow_user_runtime_current();
    LPCDLGTEMPLATE resource = dialog->resource;
    BOOL extended = HIWORD(resource->style) == 0xffff;
    const WORD *menu = extended ? (const WORD *)resource + 13 : (const WORD *)(resource + 1);
    const WORD *class_field = after_field(menu);
    DLGTEMPLATE *copy = NULL;
    CREATESTRUCTA request = {0};
    UNICODE_STRING name;
    ATOM atom;
    DWORD version, error;
    HWND window;
    INT_PTR failed = dialog->modal ? -1 : 0;
    struct _WW *words = memset(_alloca(wow_window_access_current()->layout()->words_bytes),
        0, wow_window_access_current()->layout()->words_bytes);
    if (!runtime->classes || !runtime->classes->get_version) {
        SetLastError(ERROR_INVALID_STATE);
        return failed;
    }
    version = runtime->classes->get_version(dialog->module ? dialog->module : GetModuleHandleW(NULL));
    if (!*class_field) atom = 32770; /* WC_DIALOG */
    else if (*class_field == 0xffff) atom = class_field[1];
    else {
        name.Buffer = (PWSTR)class_field;
        name.Length = name.MaximumLength = (USHORT)(wcslen(class_field) * sizeof(WCHAR));
        atom = wow_class_words_find_atom(runtime->thread->ppi->classes, &name);
        if (!atom) return failed;
    }
    request.hInstance = dialog->module;
    request.hwndParent = dialog->owner;
    request.style = extended ? ((const DWORD *)resource)[3] : resource->style;
    dialog->result = failed;
    if (LOWORD(dialog->module) && *menu && !extended) {
        dialog->menu = wow_window_access_current()->load_menu(dialog->module,
            *menu == 0xffff ? MAKEINTRESOURCEW(menu[1]) : menu);
        if (!dialog->menu) return failed;
    }
    __try {
        if (dialog->menu) {
            copy = without_menu(resource, class_field);
            if (!copy) return failed;
            dialog->resource = copy;
        }
        window = create_bound(runtime->thread, atom, &request, words, NULL,
            !(dialog->flags & SCDLG_ANSI), &version, dialog);
        return window && dialog->modal ? dialog->result : window ? (INT_PTR)window : failed;
    } __finally {
        error = GetLastError();
        if (dialog->menu) DestroyMenu(dialog->menu);
        if (copy) HeapFree(GetProcessHeap(), 0, copy);
        SetLastError(error);
    }
}
