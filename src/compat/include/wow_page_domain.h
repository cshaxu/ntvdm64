#ifndef COMMON_WOW_PAGE_DOMAIN_H
#define COMMON_WOW_PAGE_DOMAIN_H

/* Call-local XP WW values; no pointer or independent object ownership. */
typedef struct mvdm_softpc_wow_window_words_view {
    unsigned long state, state2, exstyle, style, module;
    unsigned short module16, fnid;
} mvdm_softpc_wow_window_words_view;

int __cdecl mvdm_softpc_wow_page_domain_active(void);

/* Original task initialization publishes the expected Windows version in the
 * current guest TEB before USER16 can take a version-sensitive branch. */
int __cdecl mvdm_softpc_wow_page_domain_set_expected_windows_version(
    unsigned long version);
/* Serialized original execution handoff. The inactive callback snapshot is
 * not an owning reference; its existing scoped borrow must still be live.
 * NULL next clears the pair. A failed validation leaves both view and output
 * unchanged; shared desktop/self/delta fields are never transferred. */
int __cdecl mvdm_softpc_wow_page_domain_exchange_client_context(
    unsigned long *previous_callback, unsigned long version,
    const unsigned long next_callback[2]);
/* Original monitor debug contexts follow the registered native task thread. */
int __cdecl mvdm_debug_task_register(unsigned long thread_id);
int __cdecl mvdm_debug_task_exchange(unsigned long previous, unsigned long next);
void __cdecl mvdm_debug_task_retire(unsigned long thread_id, int rollback);

int __cdecl mvdm_softpc_wow_page_domain_client_desktop_ready(void);

/* One host generation per full HWND. Observation never takes cleanup
 * ownership. Publishing adopts the same generation for a managed HWND. */
int __cdecl mvdm_softpc_wow_page_domain_refresh_window(unsigned long window);
int __cdecl mvdm_softpc_wow_page_domain_publish_handle(unsigned long window,
    const mvdm_softpc_wow_window_words_view *words);
int __cdecl mvdm_softpc_wow_page_domain_cancel_native_adoption(unsigned long,
    unsigned long);
/* Non-NULL retained_backing transfers the unpublished allocation to the
 * caller's existing borrow; that owner calls release_retained_window after
 * its final borrow. Shared-view borrows can independently defer physical
 * release. NULL drops publication ownership at this boundary. */
int __cdecl mvdm_softpc_wow_page_domain_retire_handle(unsigned short index,
    unsigned long *retained_backing);
/* Synchronous shared-view borrows retain allocation, not native HWND
 * ownership. The numeric backing token remains valid after handle retirement
 * until its final release; it is not a native pointer or another handle ID. */
unsigned long __cdecl mvdm_softpc_wow_page_domain_borrow_window(unsigned long window);
unsigned long __cdecl mvdm_softpc_wow_page_domain_window_handle(unsigned short index);
int __cdecl mvdm_softpc_wow_page_domain_release_window(unsigned long backing);
int __cdecl mvdm_softpc_wow_page_domain_release_retained_window(unsigned long backing);
/* ADAPTER-WOW-069: one host-only storage owner per existing WND generation.
 * Success transfers storage to the generation; failure transfers nothing.
 * Bind/read require an outstanding borrow. Binding is single-assignment and
 * only allowed while live; reads remain valid during retained retirement.
 * dispose must only release host storage without throwing, never enter guest/USER or reenter
 * this domain. It runs once at physical reclamation or quiesced domain exit.
 * Storage must not hold a reference back to this backing (no owner cycle).
 * Neither pointer is written to guest memory or used as a handle identity. */
typedef void (__cdecl *mvdm_softpc_wow_host_window_dispose)(void *);
int __cdecl mvdm_softpc_wow_page_domain_bind_window_host_storage(unsigned long,
    void *, mvdm_softpc_wow_host_window_dispose);
void *__cdecl mvdm_softpc_wow_page_domain_window_host_storage(unsigned long);
/* Scope-only pin of an exact existing generation/storage pair. Unlike an
 * HWND lookup this may retain withdrawn backing still alive for a borrower.
 * Pair with release_window; storage itself must not own this reference. */
int __cdecl mvdm_softpc_wow_page_domain_retain_host_window(unsigned long, void *);

/* Identity belongs to the retained backing generation, not a fresh HWND
 * query. Requires a live borrow; zero/unknown metadata is not synthesized. */
int __cdecl mvdm_softpc_wow_page_domain_read_window_identity(unsigned long backing,
    unsigned long *process_id, unsigned long *thread_id);
/* All fields come from the committed retained generation, without a USER
 * query. Module is the original x86 handle value, never a host memory pointer. */
int __cdecl mvdm_softpc_wow_page_domain_read_window_words_view(unsigned long backing,
    mvdm_softpc_wow_window_words_view *view);

int __cdecl mvdm_softpc_wow_page_domain_callback_window(unsigned long window,
    unsigned long saved[2]);
int __cdecl mvdm_softpc_wow_page_domain_restore_callback(const unsigned long saved[2]);
/* Read the existing callback pair, not the current handle slot. Success with
 * zero means no exact HWND match. Nonzero transfers one backing borrow;
 * failure leaves output untouched. Caller owns the active execution domain. */
int __cdecl mvdm_softpc_wow_page_domain_borrow_callback_window(
    unsigned long window, unsigned long *backing);

#endif
