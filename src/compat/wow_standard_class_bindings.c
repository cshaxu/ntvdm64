#include <windows.h>
#include "immutable_binding.h"
#include <winternl.h>
#include "wow_standard_class_bindings.h"
#include "wow_dialog_state_bindings.h"
#include "wow_edit_entry_bindings.h"
#include <stddef.h>

#include "wow_standard_class_provider.h"
#include "wow_class_client_bindings.h"

static const wow_standard_class_provider *provider;

BOOL WINAPI wow_standard_class_bind(const wow_standard_class_provider *value)
{
    return compat_bind_once((PVOID volatile *)&provider, value);
}

/* Original WALIAS.H order to XP user.h ICLS order. */
static const BYTE class_indices[] = {
    0, 0, 0, 5, 1, 3, 6, 4, 2, 16, 17, 20, 18, 19, 7
};

static BOOL process_control(unsigned index)
{
    return index != WOW_WC_DESKTOP && index != WOW_WC_MENU &&
        index != WOW_WC_SWITCH && index != WOW_WC_ICON;
}

BOOL WINAPI wow_standard_classes_bind_cleanup(wow_cleanup_context *context)
{
    wow_cleanup_shared shared = {0};
    const WORD *fnids;
    PROC restore = (PROC)wow_class_call_original_native;
    unsigned i;
    if (!context || !context->shared || !provider) {
        SetLastError(ERROR_INVALID_PARAMETER); return FALSE;
    }
    fnids = wow_class_client_provider_current()->fnids;
    for (i = WOW_WC_BUTTON; i < WOW_WC_COUNT; ++i) {
        wow_standard_class_view view;
        if (!process_control(i)) continue;
        if (!wow_standard_class_describe(provider->name(i), &view))
            return FALSE;
        shared.atomSysClass[class_indices[i]] = view.atom;
    }
    shared.apfnClientA.pfnDefWindowProc = (PROC)DefWindowProcA;
    shared.apfnClientW.pfnDefWindowProc = (PROC)DefWindowProcW;
    shared.apfnClientW.pfnButtonWndProc = restore;
    shared.apfnClientW.pfnStaticWndProc = restore;
    shared.apfnClientW.pfnListBoxWndProc = (PROC)wow_control_client_procedure(fnids[WOW_WC_LIST], TRUE);
    shared.apfnClientW.pfnComboBoxWndProc = (PROC)wow_control_client_procedure(fnids[WOW_WC_COMBO], TRUE);
    /* Recovered dialog state must keep its canonical original owner after
     * a guest module unload; modern USER has no corresponding PDLG. */
    shared.apfnClientW.pfnDialogWndProc = (PROC)wow_dialog_window_procW;
    shared.apfnClientW.pfnMDIClientWndProc = restore;
    shared.apfnClientW.pfnComboListBoxProc = (PROC)wow_control_client_procedure(fnids[WOW_WC_COMBO_LIST], TRUE);
    /* XP init.c:2546-2566, same original ICLS order and null DDE/IME slots.
     * Native USER owns desktop/menu/switch/icon-title/tooltip/ghost windows;
     * none is a published WOW process-control class in this binding. */
    shared.restore_procs[0] = shared.apfnClientW.pfnButtonWndProc;
    shared.restore_procs[1] = shared.apfnClientW.pfnDefWindowProc;
    shared.restore_procs[2] = shared.apfnClientW.pfnStaticWndProc;
    shared.restore_procs[3] = shared.apfnClientW.pfnListBoxWndProc;
    shared.restore_procs[4] = restore;
    shared.restore_procs[5] = shared.apfnClientW.pfnComboBoxWndProc;
    shared.restore_procs[6] = shared.apfnClientW.pfnMDIClientWndProc;
    shared.restore_procs[7] = shared.apfnClientW.pfnComboListBoxProc;
    shared.restore_procs[17] = shared.apfnClientW.pfnDialogWndProc;
    *context->shared = shared;
    context->scroll_proc = restore;
    return TRUE;
}

BOOL WINAPI wow_standard_class_describe(LPCSTR name,
    wow_standard_class_view *output)
{
    wow_standard_class_view result = {0};
    WNDCLASSEXA by_atom = {sizeof(by_atom)};
    LPCSTR class_name;
    ATOM atom;
    INT index;
    if (!name || !output) {
        SetLastError(ERROR_INVALID_PARAMETER); return FALSE;
    }
    if (!provider) { SetLastError(ERROR_INVALID_STATE); return FALSE; }
    index = provider->classify((LPSTR)name);
    if (index <= 1 || (UINT)index >= WOW_WC_COUNT) {
        SetLastError(ERROR_CLASS_DOES_NOT_EXIST); return FALSE;
    }
    class_name = provider->name((UINT)index);
    result.native.cbSize = sizeof(result.native);
    if (!GetClassInfoExA(NULL, class_name, &result.native))
        return FALSE;
    /* Same producer/cache as GetStdClassNumber's integer path. Predefined
     * #327xx atoms are already in the original table. No Base atom table. */
    atom = provider->atom((UINT)index);
    if (!atom) return FALSE;
    if (!GetClassInfoExA(NULL, MAKEINTATOM(atom), &by_atom))
        return FALSE;
    if (result.native.lpfnWndProc != by_atom.lpfnWndProc ||
            result.native.hInstance != by_atom.hInstance ||
            result.native.style != by_atom.style ||
            result.native.cbClsExtra != by_atom.cbClsExtra ||
            result.native.cbWndExtra != by_atom.cbWndExtra) {
        SetLastError(ERROR_INVALID_DATA); return FALSE;
    }
    result.atom = atom;
    result.fnid = wow_class_client_provider_current()->fnids[index];
    *output = result;
    return TRUE;
}

BOOL WINAPI wow_standard_classes_publish(wow_class_lookup_context *classes)
{
    wow_class_lookup_entry *entry;
    if (!classes || !classes->client_module) {
        SetLastError(ERROR_INVALID_STATE); return FALSE;
    }
    for (entry = classes->pclsPublicList; entry; entry = entry->next) {
        wow_standard_class_view view;
        if (!wow_class_words_native_registration((wow_class_words_binding *)entry) ||
                entry->guest_server) continue;
        if (!wow_standard_class_describe(MAKEINTATOM(entry->atomClassName), &view) ||
                !wow_class_words_publish_guest(entry, &view.native)) return FALSE;
    }
    /* Successful members remain owned by the process on failure. No task
     * enters guest code until the entire group is available; retry fills
     * only missing members, and normal process disposal releases all of them. */
    return TRUE;
}

BOOL WINAPI wow_standard_classes_prepare(wow_class_lookup_context *classes,
    wow_window_callback callback)
{
    unsigned i;
    DWORD error;
    if (!provider || !classes || !classes->client_module || classes->pclsPrivateList ||
            classes->pclsPublicList || classes->system_classes) {
        SetLastError(ERROR_INVALID_STATE); return FALSE;
    }
    for (i = WOW_WC_BUTTON; i < WOW_WC_COUNT; ++i) {
        wow_standard_class_view view;
        UNICODE_STRING name = {0};
        BOOL imported;
        /* These four are original LW_RegisterWindows desktop/menu/switch/
         * icon-title classes, not this process-control registration group. */
        if (!process_control(i)) continue;
        if (!wow_standard_class_describe(provider->name(i), &view))
            goto fail;
        if (!provider->capture_name(provider->name(i), &name))
            goto fail;
        imported = wow_class_words_import_native(classes, &view.native,
            &name, view.atom, view.fnid, callback);
        error = GetLastError();
        if (name.Buffer)
            HeapFree(GetProcessHeap(), 0, name.Buffer);
        SetLastError(error);
        if (!imported) goto fail;
    }
    return TRUE;
fail:
    error = GetLastError();
    /* No callbacks, HWND associations or guest pages are created here;
     * retirement cannot unregister the borrowed native registrations. */
    (void)wow_class_words_forget_native(classes);
    SetLastError(error);
    return FALSE;
}
