#include "wow_class_client_bindings.h"
#include "wow_window_words_binding.h"
#include "wow_window_creation_binding.h"
#include "compat/include/wow_page_domain.h"
#include "wow_user_native_call.h"
#include <stdio.h>

WORD WINAPI wow_class_client_procedure_module(DWORD procedure, BOOL guest)
{
    wow_user_runtime_thread *runtime = wow_user_runtime_current();
    WORD (WINAPI *callback)(DWORD);
    WORD module = 0;
    BOOL held;
    DWORD error = GetLastError();
    if (!guest || !runtime || !runtime->classes ||
            !(callback = runtime->classes->procedure_module)) return 0;
    held = runtime->exclusive_held;
    if (held && !wow_user_runtime_leave_for_callout(runtime))
        wow_user_native_call_failed("leave-procedure-module", GetLastError());
    __try {
        module = callback(procedure);
    } __finally {
        if (held && !wow_user_runtime_reenter_after_callout(runtime))
            wow_user_native_call_failed("reenter-procedure-module", GetLastError());
    }
    SetLastError(error);
    return module;
}

static const wow_class_client_provider *class_client_provider;

BOOL WINAPI wow_class_client_bind(const wow_class_client_provider *provider)
{
    const wow_class_client_provider *previous;
    if (!provider || !provider->register_class || !provider->unregister_class ||
            !provider->get_class_info || !provider->register_class_ex || !provider->get_class_ptr ||
            !provider->inner_get_class_ptr || !provider->unregister_class_internal ||
            !provider->identity_bytes ||
            !provider->initialize_identity || !provider->capture_menu) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    previous = InterlockedCompareExchangePointer((PVOID volatile *)&class_client_provider,
        (PVOID)provider, NULL);
    if (previous && previous != provider) {
        SetLastError(ERROR_ALREADY_INITIALIZED);
        return FALSE;
    }
    return TRUE;
}

const wow_class_client_provider *WINAPI wow_class_client_provider_current(void)
{
    if (!class_client_provider) RaiseFailFastException(NULL, NULL, 0);
    return class_client_provider;
}
extern unsigned short __cdecl getCS(void);
extern unsigned short __cdecl getIP(void);
static __declspec(thread) wow_class_client_context *current;
static __declspec(thread) BOOL current_guest_registration;

wow_class_client_context *WINAPI wow_class_client_current(void) { return current; }

static BOOL valid(wow_class_client_context *context)
{
    if (context && context->classes && context->get_version && context->callback &&
            context->thread && context->thread->pClientInfo)
        return TRUE;
    SetLastError(ERROR_INVALID_STATE);
    return FALSE;
}

static ATOM register_class(wow_class_client_context *context,
    WNDCLASSA *wc, DWORD *words, BOOL guest)
{
    wow_class_client_context *previous;
    BOOL previous_guest;
    ATOM result;
    if (!valid(context) || !wc || !words) return 0;
    previous = current; current = context;
    previous_guest = current_guest_registration;
    current_guest_registration = guest;
    __try { result = wow_class_client_provider_current()->register_class(wc, words); }
    __finally {
        current_guest_registration = previous_guest;
        current = previous;
    }
    return result;
}

ATOM WINAPI wow_class_client_register(wow_class_client_context *context,
    WNDCLASSA *wc, DWORD *words)
{
    return register_class(context, wc, words, FALSE);
}

ATOM WINAPI wow_class_client_register_guest(wow_class_client_context *context,
    WNDCLASSA *wc, DWORD *words)
{
    if (!wc || !WOW_WINDOW_IS_GUEST_PROC((DWORD)wc->lpfnWndProc)) {
        SetLastError(ERROR_INVALID_PARAMETER); return 0;
    }
    return register_class(context, wc, words, TRUE);
}

BOOL WINAPI wow_class_client_unregister(wow_class_client_context *context,
    LPCSTR name, HINSTANCE module)
{
    wow_class_client_context *previous;
    BOOL result;
    if (!valid(context)) return FALSE;
    previous = current; current = context;
    __try { result = wow_class_client_provider_current()->unregister_class(name, module); }
    __finally { current = previous; }
    return result;
}

BOOL WINAPI wow_class_client_query(wow_class_client_context *context,
    HINSTANCE module, LPCSTR name, WNDCLASSA *output)
{
    wow_class_client_context *previous = current;
    BOOL result;
    current = context;
    __try { result = wow_class_client_provider_current()->get_class_info(module, name, output); }
    __finally { current = previous; }
    return result;
}

BOOL WINAPI wow_class_client_query_native(HINSTANCE module, PUNICODE_STRING name,
    WNDCLASSEXW *output, LPWSTR *menu, BOOL ansi)
{
    wow_class_words_binding *binding = NULL;
    wow_class_lookup_entry *entry = NULL;
    wow_window_dispatch_target target;
    WNDCLASSEXA native_class = {sizeof(native_class)};
    ANSI_STRING native_name = {0};
    LPCSTR query;
    BOOL result = FALSE;
    DWORD error;
    ATOM atom;
    C_ASSERT(sizeof(WNDCLASSEXA) == sizeof(WNDCLASSEXW));
    if (!name || !output || !menu || !ansi) {
        SetLastError(ERROR_INVALID_PARAMETER); return FALSE;
    }
    /* Preserve original _GetClassInfoEx's NULL-module lookup on hModClient,
     * not _InnerGetClassPtr's NULL wildcard. Native queries use the exact
     * module retained by the selected class, not the caller's low instance. */
    if (current && current->classes) {
        HANDLE selected_module = module ? module : current->classes->client_module;
        if (selected_module) {
            atom = wow_class_words_find_atom(current->classes, name);
            if (atom) binding = wow_class_words_acquire(current->classes, atom, selected_module);
        }
    }
    entry = wow_class_words_entry(binding);
    if (entry) query = MAKEINTATOM(entry->atomClassName);
    else if (!HIWORD(name->Buffer)) query = (LPCSTR)name->Buffer;
    else {
        if (RtlUnicodeStringToAnsiString(&native_name, name, TRUE) < 0) {
            SetLastError(ERROR_NOT_ENOUGH_MEMORY); return FALSE;
        }
        query = native_name.Buffer;
    }
    __try {
        result = GetClassInfoExA(entry ? entry->hModule : module, query, &native_class);
        if (!result) __leave;
        if (!entry && native_class.lpfnWndProc == wow_window_class_creation_proc) {
            /* Original lookup may have rejected a deferred/different-owner
             * class still registered in USER. Do not bypass that decision
             * through native fallback and expose our transport entrance. */
            result = FALSE;
            SetLastError(ERROR_CLASS_DOES_NOT_EXIST);
            __leave;
        }
        if (entry) {
            if (!wow_class_words_target(binding, &target)) {
                result = FALSE;
                SetLastError(ERROR_INVALID_STATE);
                __leave;
            }
            native_class.lpfnWndProc = (WNDPROC)target.procedure;
            native_class.lpszMenuName = entry->lpszClientAnsiMenuName;
        }
        CopyMemory(output, &native_class, sizeof(native_class));
        *menu = (LPWSTR)native_class.lpszMenuName;
    } __finally {
        error = GetLastError();
        if (native_name.Buffer) RtlFreeAnsiString(&native_name);
        wow_class_words_release(binding);
        SetLastError(error);
    }
    return result;
}

typedef struct class_publication {
    wow_class_client_context *client;
    PUNICODE_STRING name;
    PCLSMENUNAME menu;
    wow_class_lookup_entry *entry;
    wow_class_callproc native_callproc;
    BOOL normalization_failed;
} class_publication;

/* A default-off witness for the original WU32RegisterClass hand-off.  It
 * records the already-encoded procedure and the exact value passed
 * to the native class publication; it is not part of class selection or
 * lifetime. */
static void trace_publication(LPCSTR name, DWORD procedure, DWORD tagged,
    HINSTANCE instance)
{
    char path[MAX_PATH], line[256];
    HANDLE file;
    DWORD written, path_length;
    int bytes;

    path_length = GetEnvironmentVariableA("MVDM_WOW_CLASS_PUBLICATION_TRACE_PATH",
        path, sizeof(path));
    if (path_length == 0 || path_length >= sizeof(path)) return;
    file = CreateFileA(path, FILE_APPEND_DATA, FILE_SHARE_READ |
        FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return;
    bytes = sprintf_s(line, sizeof(line),
        "%lu ClassPublication name=%.128s procedure=%08lX tagged=%08lX instance=%p cpu=%04X:%04X\\r\\n",
        (unsigned long)GetCurrentProcessId(), name ? name : "<null>",
        (unsigned long)procedure, (unsigned long)tagged,
        instance,
        (unsigned)getCS(), (unsigned)getIP());
    if (bytes > 0) (void)WriteFile(file, line, (DWORD)bytes, &written, NULL);
    CloseHandle(file);
}

static wow_class_callproc *WINAPI resolve_callproc(wow_class_register_context *context,
    HANDLE handle)
{
    class_publication *publication = context->binding;
    DWORD procedure;
    /* Original WU32RegisterClass encoded a known guest target. Its FFFF
     * selector pattern is not permission to validate it as a native token. */
    if (current_guest_registration) return NULL;
    if (publication->client->resolve_callproc)
        return publication->client->resolve_callproc(handle);
    if (!wow_native_class_resolve_procedure((DWORD)handle, &procedure)) {
        publication->normalization_failed = TRUE;
        return NULL;
    }
    if (procedure == (DWORD)handle) return NULL;
    publication->native_callproc.pfnClientPrevious = procedure;
    return &publication->native_callproc;
}

static wow_class_lookup_entry *WINAPI publish_native(wow_class_register_context *context,
    WNDCLASSEXA *wc, WORD fnid, DWORD flags)
{
    class_publication *publication = context->binding;
    wow_class_lookup_context *classes = publication->client->classes;
    WNDCLASSEXA native_class = *wc;
    wow_window_dispatch_target target;
    DWORD initial[2] = {0,0};
    ATOM atom;
    wow_class_lookup_entry *entry;
    /* Preserve wuclass.c's exact 16-bit procedure encoding.  The original
     * USER client dispatches WNDPROC_WOW through pfnWowWndProcEx; without the
     * tag a valid guest far address is mistaken for a native host function. */
    /* WU32RegisterClass has already encoded both the WOW tag and the
     * virtual high selector bit. Encoding again corrupts low selectors. */
    if (publication->normalization_failed) return NULL;
    target.procedure = (DWORD)wc->lpfnWndProc;
    target.wow_encoded = current_guest_registration;
    trace_publication(wc->lpszClassName, (DWORD)wc->lpfnWndProc,
        target.procedure, wc->hInstance);
    target.callback = publication->client->callback;
    native_class.lpfnWndProc = wow_window_class_creation_proc;
    if (!native_class.lpfnWndProc) return NULL;
    /* Native USER cannot load resources from a packed WOW module. Original
     * client names remain owned by the class; creation must load through
     * the recovered resource client, not native automatic menu loading. */
    native_class.lpszMenuName = NULL;
    atom = wow_class_words_register_target(classes, &native_class,
        publication->name, initial, publication->menu, &target);
    if (!atom) return NULL;
    /* Existing native publication prepends to the original selected list. */
    entry = (native_class.style & CS_GLOBALCLASS) ?
        classes->pclsPublicList : classes->pclsPrivateList;
    if (!entry) {
        SetLastError(ERROR_INVALID_STATE);
        return NULL;
    }
    entry->fnid = fnid;
    entry->flags = flags;
    publication->entry = entry;
    return entry;
}

static BOOL publish_completed_class(class_publication *publication,
    const WNDCLASSEXA *native_class)
{
    wow_class_lookup_entry *entry = publication->entry;
    wow_class_lookup_context *classes = publication->client->classes;
    /* InternalRegisterClassEx returns before the original xxxRegisterClassEx
     * copies WC and chooses hTaskWow. Project only the completed original
     * result, not the zero-initialized allocation returned by publish_native. */
    if (!wow_class_words_publish_guest(entry, native_class)) {
        wow_class_lookup_entry **link = (native_class->style & CS_GLOBALCLASS) ?
            &classes->pclsPublicList : &classes->pclsPrivateList;

        (void)wow_class_words_destroy_native(link, native_class->hInstance,
            TRUE);
        SetLastError(ERROR_INVALID_STATE);
        return FALSE;
    }
    return TRUE;
}

/* XP NtUserGetAtomName shares USER's atom namespace with clipboard format
 * names. Integer atoms use the original RtlQueryAtomInAtomTable #decimal form;
 * do not consult the unrelated global atom table or create a private table. */
UINT WINAPI wow_class_client_atom_name(ATOM atom, PUNICODE_STRING name)
{
    WCHAR integer[8];
    UINT length, capacity;
    if (!name || !name->Buffer || !(capacity = name->MaximumLength / sizeof(WCHAR))) {
        SetLastError(ERROR_INVALID_PARAMETER); return 0;
    }
    if (atom >= 0xc000) return GetClipboardFormatNameW(atom, name->Buffer, capacity);
    if (!atom || capacity < 2) {
        SetLastError(atom ? ERROR_INSUFFICIENT_BUFFER : ERROR_INVALID_PARAMETER); return 0;
    }
    /* Integer atoms are below 0xc000: '#' plus five digits and NUL fits. */
    length = (UINT)wsprintfW(integer, L"#%u", (unsigned)atom);
    if (length >= capacity) length = capacity - 1;
    CopyMemory(name->Buffer, integer, length * sizeof(WCHAR));
    name->Buffer[length] = 0;
    return length;
}

ATOM WINAPI wow_class_client_publish(WNDCLASSEXA *wc, PUNICODE_STRING name,
    PUNICODE_STRING version_name, PCLSMENUNAME menu, WORD fnid, DWORD flags, DWORD *words)
{
    class_publication publication = {0};
    wow_class_register_context context;
    ATOM atom;
    /* Native USER owns registration/activation-context handling. Preserve
     * the caller's non-versioned WNDCLASS name; retained lookup uses the XP
     * client's resolved name and the returned native atom. */
    if (!current || !current->thread || !wc || !name || !version_name ||
            !HIWORD(version_name->Buffer) || fnid || !(flags & CSF_ANSIPROC) ||
            (flags & ~(CSF_ANSIPROC | CSF_WIN40COMPAT | CSF_VERSIONCLASS))) {
        SetLastError(ERROR_INVALID_PARAMETER); return 0;
    }
    publication.client=current; publication.name=version_name; publication.menu=menu;
    context.thread=current->thread; context.register_class=publish_native;
    context.resolve_callproc=resolve_callproc; context.binding=&publication;
    atom = wow_class_client_provider_current()->register_class_ex(wc,menu,fnid,flags,words,&context);
    if (atom && !publish_completed_class(&publication, wc)) return 0;
    return atom;
}

BOOL WINAPI wow_class_client_remove(PUNICODE_STRING name, HINSTANCE module,
    PCLSMENUNAME menu)
{
    ATOM atom = wow_class_words_find_atom(current->classes, name);
    return wow_class_words_unregister(current->classes, atom, module, menu);
}
