#ifndef WOW_CLASS_WORDS_BINDING_H
#define WOW_CLASS_WORDS_BINDING_H
#include "wow_class_lookup_bindings.h"
#include <winternl.h>
#include "wow_window_dispatch_bindings.h"

typedef struct wow_class_words_binding wow_class_words_binding;
/* Public native class owner resolves recognized CPDs and preserves unknown
 * values, matching original xxxRegisterClassEx. No HWND or token cache.
 * FALSE is a resource/query/cleanup failure; output is then unchanged. */
BOOL WINAPI wow_native_class_resolve_procedure(DWORD, DWORD *);
/* Same borrowed lifetime as class words; no new lookup or copied entry. */
wow_class_lookup_entry *WINAPI wow_class_words_entry(wow_class_words_binding *);
struct tagCLS;
/* Immutable original-layout atom projection, retained by this class binding.
 * Only atomClassName is an admitted consumer; no native private CLS access. */
struct tagCLS *WINAPI wow_class_words_client_identity(wow_class_words_binding *);
BOOL WINAPI wow_class_words_native_registration(wow_class_words_binding *);
/* Match the actually called target under the USER lock, not its HWND class. */
BOOL WINAPI wow_class_words_match_native(wow_class_lookup_context *, WNDPROC,
    BOOL, WORD *, WNDPROC *);
/* Project a completed owned entry once. The caller retains the class and
 * serializes its domain. Native procedures/modules stay host-local; named
 * guest CLS storage is retired with this same registration. */
BOOL WINAPI wow_class_words_publish_guest(wow_class_lookup_entry *,
    const WNDCLASSEXA *);
/* Bottom native release for an already selected, locked class link. Cleanup
 * must not repeat ordinary GetClassPtr, which excludes deferred classes.
 * TRUE in the last argument means the caller has accounted for client menu
 * names before release. Native rejection preserves the link and metadata;
 * failure to release required storage after native success is terminal. */
BOOL WINAPI wow_class_words_destroy_native(wow_class_lookup_entry **,
    HINSTANCE, BOOL);
/* Original windows/core/ntuser/inc/user.h declaration. The captured Unicode
 * descriptor is call-local; only the two client pointers survive register. */
typedef struct tagCLSMENUNAME CLSMENUNAME, *PCLSMENUNAME;
/* Caller holds its class-publication lock across all list operations.
 * Original server registration can publish hTaskWow. cWndReferenceCount tracks enrolled window
 * associations; acquire/release independently counts storage borrowers.
 * Register receives an already validated native WNDCLASSEXA, not a tagged
 * guest procedure. Original client policy/version/capture runs before this
 * boundary. Native registration records whether a menu carrier exists.
 * xxxRegisterClassEx then stores both client names before unlocking.
 * All context entries must originate from register/import_native;
 * do not mix raw lookup views with owned bindings. No raw words survive release. */
ATOM WINAPI wow_class_words_register(wow_class_lookup_context *,
    const WNDCLASSEXA *, const UNICODE_STRING *, const DWORD words[2],
    const struct tagCLSMENUNAME *);
/* Gateway class variant: native_class already names the native entrance;
 * target preserves original CLS.lpfnWndProc and its registered WOW callback.
 * No CPD resolution or guest selector conversion takes place here. */
ATOM WINAPI wow_class_words_register_target(wow_class_lookup_context *,
    const WNDCLASSEXA *, const UNICODE_STRING *, const DWORD words[2],
    const struct tagCLSMENUNAME *, const wow_window_dispatch_target *);
/* Native USER already owns the original standard-control registrations.
 * Import only their per-process shared WC storage into the public list;
 * no RegisterClass/SetClassLong or guest publication is performed here.
 * Caller supplies the source-audited native descriptor and canonical name. */
BOOL WINAPI wow_class_words_import_native(wow_class_lookup_context *,
    const WNDCLASSEXA *, const UNICODE_STRING *, ATOM, WORD,
    wow_window_callback);
/* Paired process-storage teardown, not guest UnregisterClass. Retains
 * application registrations; refuses to forget any live native-control WND.
 * Outstanding scoped borrows remain valid until their ordinary release. */
BOOL WINAPI wow_class_words_forget_native(wow_class_lookup_context *);
/* Native standard-class restoration target for original _WOWCleanup's
 * procedure table. Logical reads resolve it to the borrowed original USER
 * identity; an opaque CPD is never installed as a raw cleanup procedure. */
LRESULT CALLBACK wow_class_call_original_native(HWND, UINT, WPARAM, LPARAM);
BOOL WINAPI wow_class_words_target(wow_class_words_binding *,
    wow_window_dispatch_target *);
/* Snapshot/replace the original owned CLS behavior. New WNDs snapshot this
 * selection before first callback. Original SetClassLongA resolves a native CPD
 * to its address and selects ANSI; it must not retain the source-owned token.
 * Callback identity is immutable. Neither operation changes existing WNDs. */
BOOL WINAPI wow_class_words_exchange_procedure(wow_class_words_binding *,
    DWORD, BOOL guest, DWORD *, BOOL *previous_guest);
/* Original module cleanup's already selected native/default target. No
 * native class recreation or HWND-dependent setter belongs to this leaf. */
void WINAPI wow_class_words_restore_procedure(wow_class_words_binding *, WNDPROC);
/* Name is the original client's captured Unicode class name. This maps
 * retained names to native class atoms, never allocates another atom ID. */
ATOM WINAPI wow_class_words_find_atom(wow_class_lookup_context *,
    const UNICODE_STRING *);
BOOL WINAPI wow_class_words_unregister(wow_class_lookup_context *, ATOM,
    HINSTANCE, struct tagCLSMENUNAME *);
/* Menu pointers transfer on successful register only. Successful unregister
 * returns them for original client cleanup, never a captured stack descriptor.
 * Failure leaves ownership and the output unchanged. Registrations without
 * a menu carrier may use NULL output; otherwise output is required. */
wow_class_words_binding *WINAPI wow_class_words_acquire(
    wow_class_lookup_context *, ATOM, HANDLE);
DWORD *WINAPI wow_class_words_value(wow_class_words_binding *);
void WINAPI wow_class_words_release(wow_class_words_binding *);
/* Called only when publishing/removing a window's association, while that
 * window's property-publication lock is held. NULL means no enrolled class. */
void WINAPI wow_class_words_window_association(wow_class_words_binding *, BOOL);
#endif
