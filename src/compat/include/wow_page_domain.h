#ifndef COMMON_WOW_PAGE_DOMAIN_H
#define COMMON_WOW_PAGE_DOMAIN_H

#include "compat/include/wow_window_graph.h"

/* Call-local XP WW values; no pointer or independent object ownership. */
typedef struct mvdm_softpc_wow_window_words_view {
    unsigned long state, state2, exstyle, style, module;
    unsigned short module16, fnid;
} mvdm_softpc_wow_window_words_view;



int __cdecl mvdm_softpc_wow_page_domain_active(void);

/* Guest-linear SHAREDINFO projection for the immutable USER16 client. This
 * is intentionally distinct from WOW32's native gpsi pointer. */
unsigned long __cdecl mvdm_softpc_wow_page_domain_guest_shared_info(void);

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

/* Original USER's SetSysColor updates SERVERINFO.argbSystem after its public
 * SetSysColors call succeeds. This worker-local carrier only publishes that
 * accepted fixed-width value; it owns neither a host brush nor colour policy. */
int __cdecl mvdm_softpc_wow_page_domain_publish_system_color(
    unsigned long index, unsigned long rgb);
/* Original USER16 per-worker call-server flag, initially zero. */
unsigned long __cdecl mvdm_softpc_wow_page_domain_guest_csr_flag(void);
/* The worker's source-shaped desktop root is published as one client/server
 * relation before USER16 can observe SHAREDINFO.  It contains no host pointer
 * and does not own ordinary native window creation. */
int __cdecl mvdm_softpc_wow_page_domain_client_desktop_ready(void);


/* Publish/retire one worker-owned original-layout WND projection. `window`
 * is a host-only HWND identity used solely to sample public geometry before
 * the call returns; the guest record contains only client/server linear
 * addresses and fixed-width original fields. This does not associate, hook
 * or own the native HWND. The caller owns projection lifetime: managed
 * associations retire at their destruction boundary; sampled unowned views
 * may be withdrawn without destroying the native window. */
/* Managed publication is per WND, independent of class provenance. An
 * existing observation may be adopted only for the same full native identity;
 * zero class_server preserves its CLS, as native-window subclassing requires.
 * Keep its WND backing/links; supplied creator WOW words replace observation
 * values. NULL words retain existing words (or zero for a new view).
 * Duplicate management is an error. Observation retirement cannot remove a
 * managed WND even when its class remains an observed native-class view. */
int __cdecl mvdm_softpc_wow_page_domain_publish_handle(unsigned short index,
    unsigned short uniqueness, unsigned char type, unsigned char flags,
    unsigned long window, unsigned long class_server,
    const mvdm_softpc_wow_window_words_view *words);
/* Roll back only a managed adoption that retained its observed native CLS.
 * Caller supplies its pinned exact generation; observation/words remain live. */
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
/* Copy HANDLEENTRY's type/flags/uniqueness DWORD, not phead/pOwner. This is
 * the shared query domain, including observations, not task-cleanup ownership. */
int __cdecl mvdm_softpc_wow_page_domain_handle_metadata(unsigned short index,
    unsigned long *metadata);

int __cdecl mvdm_softpc_wow_page_domain_release_window(unsigned long backing);
/* Scope teardown only: consume the pin now, defer physical release until the
 * caller drains collect_retired_windows before its next callout. Caller starts
 * collection_needed at zero; a last retired pin sets it to one. No flag is
 * cleared here and failed release leaves it unchanged. Ordinary release above
 * retains immediate reclamation; this creates no persistent deferred queue. */
int __cdecl mvdm_softpc_wow_page_domain_release_window_deferred(unsigned long,
    int *collection_needed);

/* Valid release consumes its reference even if physical decommit fails.
 * The existing domain list then owns pending reclamation; caller must not
 * retry the consumed reference. Collection reports outstanding free failures. */
int __cdecl mvdm_softpc_wow_page_domain_collect_retired_windows(void);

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


int __cdecl mvdm_softpc_wow_page_domain_collect_observed_classes(void);


/* Read an exact retained generation, including after logical retirement.
 * Requires an outstanding borrow and the existing execution owner. Returned
 * links are historical identities, not permission to resolve reused HWNDs.
 * Failure leaves output unchanged. No native observation is performed. */
int __cdecl mvdm_softpc_wow_page_domain_read_window_view(unsigned long backing,
    mvdm_softpc_wow_window_observation *row);
/* Same exact-generation and execution-owner requirements as read_window_view.
 * Read only graph-publication fields, plus the four raw relation backing keys.
 * Class text is neither consumed nor validated. Failure leaves row unchanged. */
int __cdecl mvdm_softpc_wow_page_domain_read_graph_fields(unsigned long backing,
    wow_client_graph_fields *row, unsigned long *relation_keys);
/* Pin a relationship's exact target allocation under the same execution
 * owner. relation: 0 next, 1 parent, 2 child, 3 owner. Success with target=0
 * means no edge; nonzero target owns one release_window reference. Failure
 * leaves output unchanged. The source must already have an active borrow. */
int __cdecl mvdm_softpc_wow_page_domain_borrow_window_relation(
    unsigned long backing, unsigned long relation, unsigned long *target);
int __cdecl mvdm_softpc_wow_page_domain_copy_window_view(
    unsigned long capacity, mvdm_softpc_wow_window_observation *rows,
    unsigned long *count);
/* Menu attachment refresh consumes only these committed numeric fields.
 * Same current-generation, sizing/order/LastError rules as the full view;
 * no class/relationship parsing, native sampling or new retained state. */
typedef struct mvdm_softpc_wow_window_menu_observation {
    unsigned long window, style, process_id;
} mvdm_softpc_wow_window_menu_observation;
int __cdecl mvdm_softpc_wow_page_domain_copy_window_menu_view(
    unsigned long capacity, mvdm_softpc_wow_window_menu_observation *rows,
    unsigned long *count);
/* Update existing generations only. Rows are ordered by increasing handle
 * slot; duplicate slots are rejected. The execution owner excludes readers
 * throughout validation and commit. No native sampling, relationship update,
 * class change, new identity, or withdrawal occurs here. Callers determine the
 * affected objects and capture their fields before this boundary. */
typedef struct mvdm_softpc_wow_window_field_update {
    unsigned long window;
    long window_rect[4], client_rect[4];
    unsigned long style, exstyle, control_id, module, context_help_id;
} mvdm_softpc_wow_window_field_update;
int __cdecl mvdm_softpc_wow_page_domain_update_window_fields(
    unsigned long count, const mvdm_softpc_wow_window_field_update *rows);
/* Caller supplies one structurally consistent observation view, including
 * every affected record, with guest entry excluded. This is not an atomic
 * native desktop snapshot. Resolve full identities before changing guest memory.
 * NULL links are explicit; an unknown identity is never silently omitted.
 * This copies relationships, not native tree policy. In particular parent
 * and child links need not be symmetric during original window creation. */
int __cdecl mvdm_softpc_wow_page_domain_project_window_graph(
    unsigned long count, const mvdm_softpc_wow_window_observation *rows);
/* Atomically update fields and links of existing full identities. Omitted
 * observations remain published. Every target resolves to a staged or retained
 * exact identity; new/replaced identities require complete acquisition. */
int __cdecl mvdm_softpc_wow_page_domain_update_window_observations(
    unsigned long count, const mvdm_softpc_wow_window_observation *rows);



int __cdecl mvdm_softpc_wow_page_domain_callback_window(unsigned long window,
    unsigned long saved[2]);
int __cdecl mvdm_softpc_wow_page_domain_restore_callback(const unsigned long saved[2]);
/* Read the existing callback pair, not the current handle slot. Success with
 * zero means no exact HWND match. Nonzero transfers one backing borrow;
 * failure leaves output untouched. Caller owns the active execution domain. */
int __cdecl mvdm_softpc_wow_page_domain_borrow_callback_window(
    unsigned long window, unsigned long *backing);
/* A selected original CLS is represented in the same worker client/server
 * address space. The returned value is its server-form address; zero means
 * publication did not occur. Fields are fixed-width original values; the
 * counted ANSI name includes its NUL and is copied synchronously. Its host
 * pointer is never retained or published to guest memory. */
unsigned long __cdecl mvdm_softpc_wow_page_domain_publish_named_class(
    unsigned short atom, unsigned short fnid, unsigned long flags, unsigned long wow0,
    unsigned long wow1, unsigned long task, unsigned long style,
    unsigned long procedure, unsigned long window_extra,
    unsigned long module, const char *class_name, unsigned long name_bytes);
/* Reject a CLS still referenced by a published WND. Owners of unpublished
 * retained WND borrows must also retain the class until their final release;
 * this carrier does not replace the existing native class-reference owner. */
int __cdecl mvdm_softpc_wow_page_domain_retire_class(unsigned long server);
/* Native registration has ended: transfer copied storage to the existing
 * collector. Published WND associations still reject release; retired
 * borrowers keep the bytes until their final release. No new WND may use it. */
int __cdecl mvdm_softpc_wow_page_domain_release_class(unsigned long server);

/* Copied query fields consumed by USER16's unchanged local menu walkers.
 * This is not a native MENU/ITEM layout. Submenu values are full identities,
 * resolved to already published guest objects here; never host pointers.
 * The USER owner serializes graph updates with CCPU entry and must complete
 * every affected node/attachment/retirement before resuming guest execution.
 * Native menu policy, graph discovery and task cleanup remain with that owner. */
typedef struct mvdm_softpc_wow_menu_query_item {
    unsigned long type, state, id, submenu;
} mvdm_softpc_wow_menu_query_item;
typedef struct mvdm_softpc_wow_menu_observation {
    unsigned long menu, task, first_item, item_count;
    unsigned long local_state; /* Required local state, independent of creator ownership. */
} mvdm_softpc_wow_menu_observation;
/* Complete child-before-parent trees, copied in one non-reentrant commit. */
int __cdecl mvdm_softpc_wow_page_domain_publish_menus(unsigned long count,
    const mvdm_softpc_wow_menu_observation *menus, unsigned long item_count,
    const mvdm_softpc_wow_menu_query_item *items);

/* Refuses while required local WND/ITEM edges still reference MENU. External
 * observation edges may be cleared in the same retirement transaction. */
int __cdecl mvdm_softpc_wow_page_domain_retire_menu(unsigned long menu);
/* Caller selects native-dead or quiesced views. Optional external observations
 * may remain on BUSY/ENOMEM; required views report failure. Every retired flag
 * reports committed identity withdrawal, including a completed prefix on
 * failure. No native/guest callout may occur during this synchronous batch. */
typedef struct mvdm_softpc_wow_menu_retirement {
    unsigned long menu;
    int optional, retired;
} mvdm_softpc_wow_menu_retirement;
int __cdecl mvdm_softpc_wow_page_domain_retire_menus(unsigned long count,
    mvdm_softpc_wow_menu_retirement *requests);

int __cdecl mvdm_softpc_wow_page_domain_window_menu(unsigned long window,
    unsigned long menu);

#endif
