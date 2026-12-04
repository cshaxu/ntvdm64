#include <windows.h>
#include <winternl.h>
#include "wow_user_borrow_scope.h"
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

/* This retains traversal structure, never an unchecked state value. Every
 * attempted reuse rereads the exact pinned fields consumed by graph publication.
 * Changed identities/relations fall back to traversal; scalar changes refresh
 * the existing rows without rebuilding their topology. Scope changes
 * and new borrow records discard scratch before any pin can be released. */
ULONGLONG ResearchKeyedView[4]; /* fresh tries, store copies, fresh store reads, key mismatches */
typedef struct research_checked_row {
    ULONG backing;
    ULONG relation_keys[4];
    wow_client_graph_fields view;
} research_checked_row;
typedef struct research_checked_graph {
    wow_user_borrow_scope *scope;
    wow_window_words_binding *root;
    ULONG count;
    wow_window_client_graph_row *rows;
    research_checked_row *views;
    ULONG *root_index;
} research_checked_graph;
static __declspec(thread) research_checked_graph research_checked;
ULONGLONG ResearchValidated[4]; /* attempts, accepted, fresh rows checked, stored */

static void research_checked_clear(void)
{
    DWORD error=GetLastError();
    if(research_checked.rows)HeapFree(GetProcessHeap(),0,research_checked.rows);
    if(research_checked.views)HeapFree(GetProcessHeap(),0,research_checked.views);
    if(research_checked.root_index)HeapFree(GetProcessHeap(),0,research_checked.root_index);
    ZeroMemory(&research_checked,sizeof(research_checked));SetLastError(error);
}


/* Graph construction transfers every exact sampled row pin to this owner.
 * An inner enter/leave does not release those pins. Scratch still receives
 * full fresh validation on each use and is invalidated by every new borrow. */
static wow_user_borrow_scope *research_graph_owner(void)
{
    wow_user_borrow_scope *owner=current_scope;
    if(owner)while(owner->previous)owner=owner->previous;
    return owner;
}
ULONGLONG ResearchScopeGraph[3]; /* preserved enter, preserved leave, nested accepted reuse */


ULONGLONG ResearchScopeAll[3]; /* all-root attempts, missing owned root, accepted */
static BOOL research_cached_contains(wow_window_words_binding *binding)
{
    ULONG h=(ULONG)((ULONG_PTR)binding>>4),n,i;
    h^=h>>12;
    for(n=0;n<4096;++n){
        i=research_checked.root_index[(h+n)&4095];
        if(!i)return FALSE;
        if(research_checked.rows[i-1].binding==binding)return TRUE;
    }
    for(i=0;i<research_checked.count;++i)if(research_checked.rows[i].binding==binding)return TRUE;
    return FALSE;
}
static BOOL research_cached_covers_owned_roots(void)
{
    wow_user_borrow_scope *scope;
    wow_user_borrow *borrow;
    wow_window_words_binding *binding;
    for(scope=current_scope;scope;scope=scope->previous)
        for(borrow=scope->borrows;borrow;borrow=borrow->next){
            if(borrow->is_class==TRUE)continue;
            binding=borrow->is_class==WOW_BORROW_SAMPLED?
                ((wow_sampled_words*)borrow->binding)->binding:borrow->binding;
            /* Same root predicate as the uncached all-root traversal. This
             * also catches in-place promotion without a new borrow record. */
            if(wow_window_words_owns_client_state(binding,wow_window_words_client_state_value(binding)) &&
                    !research_cached_contains(binding))return FALSE;
        }
    return TRUE;
}

/* Scalar projection has no relationship traversal or ownership transfer. */
static void graph_row_values(wow_window_client_graph_row *row,
    const wow_client_graph_fields *view)
{
    row->window = (HWND)(ULONG_PTR)view->links.window;
    row->info.cbSize = sizeof(WINDOWINFO);
    CopyMemory(&row->info.rcWindow, view->window_rect, sizeof(RECT));
    CopyMemory(&row->info.rcClient, view->client_rect, sizeof(RECT));
    row->info.dwStyle = view->style;
    row->info.dwExStyle = view->exstyle;
    row->control_id = view->control_id;
    row->module = view->module;
    row->class_atom = view->class_atom;
}

static BOOL research_checked_try(wow_window_words_binding *root)
{
    ULONG i,keys[4];DWORD saved=GetLastError();
    wow_client_graph_fields fresh;
    if(!research_checked.rows || research_checked.scope!=research_graph_owner() || research_checked.root!=root)return FALSE;
    if(!root){
        ++ResearchScopeAll[0];
        if(!research_cached_covers_owned_roots()){
            ++ResearchScopeAll[1];research_checked_clear();SetLastError(saved);return FALSE;
        }
    }
    ++ResearchValidated[0];
    for(i=0;i<research_checked.count;++i) {
        ++ResearchValidated[2];++ResearchKeyedView[0];
        if(!mvdm_softpc_wow_page_domain_read_graph_fields(research_checked.views[i].backing,&fresh,keys)){
            research_checked_clear();SetLastError(saved);return FALSE;
        }
        if(memcmp(keys,research_checked.views[i].relation_keys,sizeof(keys))){
            ++ResearchKeyedView[3];research_checked_clear();SetLastError(saved);return FALSE;
        }
        if(wow_window_words_client_state_value(research_checked.rows[i].binding)!=research_checked.rows[i].state) {
            research_checked_clear();SetLastError(saved);return FALSE;
        }
        if(memcmp(&fresh,&research_checked.views[i].view,sizeof(fresh))) {
            /* Raw backing keys above and public identities below jointly
             * describe topology; scalar changes cannot introduce new pins.
             * No host WND is published until every row has passed. */
            if(memcmp(&fresh.links,&research_checked.views[i].view.links,sizeof(fresh.links)) ||
                    fresh.class_atom != research_checked.views[i].view.class_atom) {
                research_checked_clear();SetLastError(saved);return FALSE;
            }
            graph_row_values(&research_checked.rows[i], &fresh);
            research_checked.views[i].view = fresh;
        }
    }
    /* Keep original scalar/link publication and its validation. Host client
     * fields may have changed even when the CCPU observation did not. */
    if(!wow_window_words_publish_client_graph(research_checked.count,research_checked.rows)) {
        research_checked_clear();SetLastError(saved);return FALSE;
    }
    if(!root)++ResearchScopeAll[2];
    ++ResearchValidated[1];if(current_scope!=research_checked.scope)++ResearchScopeGraph[2];SetLastError(saved);return TRUE;
}

static unsigned graph_borrow_slot(ULONG backing);
ULONGLONG ResearchStore[2]; /* same-walk copies, collision fallback reads */
static void research_checked_store(wow_window_client_graph_row **rows,
    ULONG count,wow_window_words_binding *root, research_checked_row **captured)
{
    research_checked_row *views=*captured;ULONG i;
    DWORD saved=GetLastError();BOOL ok=TRUE;
    research_checked_clear();
    if(!count || !views)return;
    /* Every row was captured during this traversal under its exact scope pin.
     * Publication has no guest execution; transfer, rather than reread, it. */
    *captured=NULL;
    if(ok && !root){
        ULONG n,h,at;
        research_checked.root_index=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,4096*sizeof(ULONG));
        if(!research_checked.root_index){HeapFree(GetProcessHeap(),0,views);SetLastError(saved);return;}
        for(i=0;i<count;++i){
            h=(ULONG)((ULONG_PTR)(*rows)[i].binding>>4);h^=h>>12;
            for(n=0;n<4096;++n){at=(h+n)&4095;if(!research_checked.root_index[at]){research_checked.root_index[at]=i+1;break;}}
        }
    }
    if(ok) {
        research_checked.scope=research_graph_owner();research_checked.root=root;
        research_checked.count=count;research_checked.rows=*rows;research_checked.views=views;
        *rows=NULL;++ResearchValidated[3];
    } else HeapFree(GetProcessHeap(),0,views);
    SetLastError(saved);
}

/* Opt-in evidence for the original GetClassWOWWords boundary.  This neither
 * selects a class nor changes its error: it only records the already-made
 * scoped lookup result while S2 establishes the real guest window path. */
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
    if(!current_scope)research_checked_clear();
    else if(research_checked.rows)++ResearchScopeGraph[0];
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
    if(scope==research_checked.scope)research_checked_clear();
    else if(research_checked.rows)++ResearchScopeGraph[1];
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
        if (p->is_class != TRUE)
            wow_window_words_release_name_reader(p->is_class == WOW_BORROW_SAMPLED ?
                ((wow_sampled_words *)p->binding)->binding : p->binding);
        release_binding(p->binding, p->is_class, &collection_needed);
        HeapFree(GetProcessHeap(), 0, p);
    }
    scope->previous = NULL;
    scope->classes = NULL;
    /* All alias/name releases above are host-only. Drain once before the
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
    research_checked_clear();
    if (is_class != TRUE)
        wow_window_words_retain_name_reader(is_class == WOW_BORROW_SAMPLED ?
            ((wow_sampled_words *)binding)->binding : binding);
    p->next = current_scope->borrows; current_scope->borrows = p;
    return TRUE;
}

static wow_window_words_binding *borrow_window(HWND window)
{
    wow_window_words_binding *binding;
    if (!current_scope) { SetLastError(ERROR_INVALID_STATE); return NULL; }
    binding = wow_window_words_acquire(window);
    return retain(binding, FALSE) ? binding : NULL;
}

wow_window_words_binding *WINAPI wow_user_borrow_enrolled_window(HWND window)
{
    return borrow_window(window);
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
    if (!borrow_window(window)) return FALSE;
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
typedef struct graph_borrow_index {
    wow_sampled_words *slot[GRAPH_BORROW_INDEX_SIZE];
    BOOL validated[GRAPH_BORROW_INDEX_SIZE];
    ULONG rows[4096]; /* One traversal; exact binding keys, no deletions. */
    wow_client_graph_fields *views;
    ULONG (*keys)[4];
} graph_borrow_index;
extern ULONGLONG ResearchReuse[7];
static unsigned graph_borrow_slot(ULONG backing)
{
    return (backing >> 12u) % GRAPH_BORROW_INDEX_SIZE;
}
/* Consume one exact-generation pin; the existing scope owns it on success.
 * No HWND lookup or native refresh is allowed on this retained path. */
static wow_window_words_binding *retain_window_generation(HWND window, ULONG backing,
    graph_borrow_index *index)
{
    wow_sampled_words *sample = NULL;
    wow_user_borrow_scope *scope;
    wow_user_borrow *borrow;
    ULONG process_id, thread_id;
    if (index) {
        wow_sampled_words *hit = index->slot[graph_borrow_slot(backing)];
        if (hit && hit->window == window && hit->backing == backing) sample = hit;
    }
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
    if (index) {
        unsigned slot = graph_borrow_slot(backing);
        if (index->slot[slot] != sample) index->validated[slot] = FALSE;
        index->slot[slot] = sample;
    }
    return sample->binding;
}

static struct tagWND *borrow_window_state(HWND window, BOOL prepare_graph)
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
    binding = retain_window_generation((HWND)(ULONG_PTR)full, backing, NULL);
    if (!binding) return NULL; /* Incoming pin consumed even on failure. */
    if (prepare_graph && !wow_user_borrow_client_graph(binding, GetDesktopWindow())) return NULL;
    SetLastError(saved);
    return wow_window_words_client_state_value(binding);
}

struct tagWND *WINAPI wow_user_borrow_window_state(HWND window)
{
    return borrow_window_state(window, TRUE);
}

struct tagWND *WINAPI wow_user_borrow_window_identity(HWND window)
{
    /* Revalidation retains the exact generation already admitted by the
     * caller. It does not request fresh fields or relationship traversal. */
    return borrow_window_state(window, FALSE);
}

struct _WW *WINAPI wow_user_borrow_window(HWND window)
{
    wow_window_words_binding *binding = borrow_window(window);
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
    if (!full || ((ULONG)(ULONG_PTR)window != full &&
            (ULONG)(ULONG_PTR)window != (ULONG)LOWORD(window) &&
            (ULONG)(ULONG_PTR)window != (ULONG)(LONG)(SHORT)LOWORD(window))) return NULL;
    backing = mvdm_softpc_wow_page_domain_borrow_window(full);
    if (!backing) return NULL;
    binding = retain_window_generation((HWND)(ULONG_PTR)full, backing, NULL);
    if (!binding) return NULL;
    words = wow_window_words_value(binding);
    if (!mvdm_softpc_wow_page_domain_read_window_words_view(backing,
            &view)) return NULL;
    wow_window_access_current()->restore_words(words, &view);
    return words;
}

ULONGLONG ResearchSourcePin[2]; /* scope-pin reuse, ordinary source pin */
static BOOL borrow_window_relation_indexed(wow_window_words_binding *source,
    ULONG relation, wow_window_words_binding **target, graph_borrow_index *index, ULONG retained_source)
{
    ULONG backing = 0, destination = 0, relation_keys[4];
    DWORD saved = GetLastError(), error;
    BOOL result;
    wow_client_graph_fields view;
    wow_window_words_binding *binding;
    if (!current_scope || !source || !target || relation >= 4u) {
        SetLastError(ERROR_INVALID_PARAMETER); return FALSE;
    }
    /* Only the graph loop supplies this exact generation after its scope
     * retained it. No callbacks or scope release occur across these edges. */
    if(retained_source){backing=retained_source;++ResearchSourcePin[0];}
    else {++ResearchSourcePin[1];if (!wow_window_words_pin_generation(source, &backing)) return FALSE;}
    if (!backing) { SetLastError(ERROR_INVALID_STATE); return FALSE; }
    result = mvdm_softpc_wow_page_domain_borrow_window_relation(backing, relation,
        &destination);
    error = GetLastError();
    if (!retained_source && !mvdm_softpc_wow_page_domain_release_window(backing))
        wow_user_native_call_failed("release-relation-source", ERROR_INVALID_STATE);
    SetLastError(error);
    if (!result) return FALSE;
    if (!destination) { *target = NULL; SetLastError(saved); return TRUE; }
    if (index) {
        wow_sampled_words *hit = index->slot[graph_borrow_slot(destination)];
        if (hit && hit->backing == destination && hit->binding &&
                index->validated[graph_borrow_slot(destination)]) {
            /* This synchronous traversal already validated the full view of
             * this exact pinned generation. The scope remains its owner;
             * no native callout or guest execution occurs before commit. */
            if (!mvdm_softpc_wow_page_domain_release_window(destination))
                wow_user_native_call_failed("release-graph-index-pin", ERROR_INVALID_STATE);
            *target = hit->binding;
            SetLastError(saved);
            return TRUE;
        }
    }
    ++ResearchReuse[4];
    if (!mvdm_softpc_wow_page_domain_read_graph_fields(destination, &view,relation_keys)) {
        error = GetLastError();
        if (!mvdm_softpc_wow_page_domain_release_window(destination))
            wow_user_native_call_failed("release-invalid-relation-target", ERROR_INVALID_STATE);
        SetLastError(error); return FALSE;
    }
    binding = retain_window_generation((HWND)(ULONG_PTR)view.links.window, destination, index);
    if (!binding) return FALSE; /* Pin consumed even on failure. */
    if(index && index->views) {
        unsigned slot=graph_borrow_slot(destination);
        index->views[slot]=view;CopyMemory(index->keys[slot],relation_keys,sizeof(relation_keys));index->validated[slot]=TRUE;
    }
    *target = binding;
    SetLastError(saved);
    return TRUE;
}

BOOL WINAPI wow_user_borrow_window_relation(wow_window_words_binding *source,
    ULONG relation, wow_window_words_binding **target)
{
    return borrow_window_relation_indexed(source, relation, target, NULL, 0);
}

/* An empty open-addressed slot proves absence because this transaction's
 * index has no deletions. If the bounded table fills, retain linear fallback. */
static BOOL research_row_find(wow_window_client_graph_row *rows, ULONG count,
    wow_window_words_binding *binding, graph_borrow_index *cache,
    ULONG *found, ULONG *empty)
{
    ULONG n, at, i, h=(ULONG)((ULONG_PTR)binding >> 4u);
    h ^= h >> 12u; *empty=MAXDWORD;
    for(n=0;n<ARRAYSIZE(cache->rows);++n) {
        at=(h+n)&(ARRAYSIZE(cache->rows)-1u); i=cache->rows[at];
        if(!i){*empty=at;return FALSE;}
        if(i<=count && rows[i-1u].binding==binding){*found=i-1u;return TRUE;}
    }
    for(i=0;i<count;++i)if(rows[i].binding==binding){*found=i;return TRUE;}
    return FALSE;
}

static BOOL graph_row_index(wow_window_client_graph_row **rows, ULONG *count,
    ULONG *capacity, wow_window_words_binding *binding, ULONG *index, graph_borrow_index *borrow_index)
{
    ULONG next, empty;
    wow_window_client_graph_row *grown;
    if (!binding) { *index = MAXDWORD; return TRUE; }
    if(research_row_find(*rows,*count,binding,borrow_index,index,&empty))return TRUE;
    if (*count == *capacity) {
        if (*capacity > (MAXDWORD / sizeof(**rows)) / 2) {
            SetLastError(ERROR_ARITHMETIC_OVERFLOW); return FALSE;
        }
        next = *capacity ? *capacity * 2 : 16;
        grown = *rows ? HeapReAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY,
            *rows, (SIZE_T)next * sizeof(**rows)) :
            HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, (SIZE_T)next * sizeof(**rows));
        if (!grown) { SetLastError(ERROR_NOT_ENOUGH_MEMORY); return FALSE; }
        *rows = grown; *capacity = next;
    }
    *index = *count;
    (*rows)[(*count)++].binding = binding;
    if(empty!=MAXDWORD)borrow_index->rows[empty]=*count;
    return TRUE;
}

BOOL WINAPI wow_user_borrow_client_graph(wow_window_words_binding *root, HWND desktop)
{
    wow_window_client_graph_row *rows = NULL;
    ULONG count = 0, capacity = 0, i, edge, index, backing = 0, relation_keys[4];
    DWORD saved = GetLastError(), error;
    BOOL result = FALSE, read;
    wow_client_graph_fields view;
    wow_window_words_binding *binding, *target;
    wow_user_borrow_scope *scope, *outer;
    wow_user_borrow **link, *borrow;
    graph_borrow_index index_cache = {0};
    typedef struct research_move { wow_user_borrow *borrow; BOOL move; } research_move;
    research_move *moves=NULL;
    research_checked_row *captured=NULL;ULONG captured_capacity=0;BOOL capture_ok=TRUE;
    ULONG found, empty;
    if (!current_scope && !root) return TRUE; /* No suspended original graph. */
    if (!current_scope || !desktop) {
        SetLastError(ERROR_INVALID_PARAMETER); return FALSE;
    }
    if(research_checked_try(root))return TRUE;
    __try {
        ++ResearchReuse[6];
        index_cache.views=HeapAlloc(GetProcessHeap(),0,GRAPH_BORROW_INDEX_SIZE*(sizeof(*index_cache.views)+sizeof(*index_cache.keys)));
        if(!index_cache.views){SetLastError(ERROR_NOT_ENOUGH_MEMORY);__leave;}
        index_cache.keys=(ULONG (*)[4])(index_cache.views+GRAPH_BORROW_INDEX_SIZE);
        for (scope = current_scope; scope; scope = scope->previous)
            for (borrow = scope->borrows; borrow; borrow = borrow->next)
                if (borrow->is_class == WOW_BORROW_SAMPLED) {
                    wow_sampled_words *sample = borrow->binding;
                    index_cache.slot[graph_borrow_slot(sample->backing)] = sample;
                }
        if (root) {
            if (!graph_row_index(&rows, &count, &capacity, root, &index, &index_cache)) __leave;
        } else {
            /* Snapshot roots before traversal can add/move borrow records.
             * Include retired original roots, not only the live desktop tree.
             * One combined traversal avoids rebuilding it for each control. */
            for (scope = current_scope; scope; scope = scope->previous)
                for (borrow = scope->borrows; borrow; borrow = borrow->next) {
                    if (borrow->is_class == TRUE) continue;
                    binding = borrow->is_class == WOW_BORROW_SAMPLED ?
                        ((wow_sampled_words *)borrow->binding)->binding : borrow->binding;
                    if (!wow_window_words_owns_client_state(binding,
                            wow_window_words_client_state_value(binding))) continue;
                    if (!graph_row_index(&rows, &count, &capacity, binding, &index, &index_cache)) __leave;
                }
        }
        if (!count) { result = TRUE; __leave; }
        for (i = 0; i < count; ++i) {
            binding = rows[i].binding;
            if (!wow_window_words_pin_generation(binding, &backing)) __leave;
            if (!backing) { SetLastError(ERROR_INVALID_STATE); __leave; }
            {
                unsigned slot=graph_borrow_slot(backing);
                wow_sampled_words *hit=index_cache.slot[slot];
                if(hit && hit->backing==backing && hit->binding==binding && index_cache.validated[slot]) {
                    view=index_cache.views[slot];CopyMemory(relation_keys,index_cache.keys[slot],sizeof(relation_keys));read=TRUE;++ResearchReuse[5];
                } else {read=mvdm_softpc_wow_page_domain_read_graph_fields(backing,&view,relation_keys);++ResearchReuse[4];}
            }
            if (!read) {
                error = GetLastError();
                if (!mvdm_softpc_wow_page_domain_release_window(backing))
                    wow_user_native_call_failed("release-graph-node", ERROR_INVALID_STATE);
                SetLastError(error); __leave;
            }
            target = retain_window_generation((HWND)(ULONG_PTR)view.links.window, backing, &index_cache);
            if (!target) __leave; /* Incoming pin consumed on all paths. */
            if (target != binding) { SetLastError(ERROR_INVALID_STATE); __leave; }
            if (index_cache.slot[graph_borrow_slot(backing)] &&
                    index_cache.slot[graph_borrow_slot(backing)]->backing == backing &&
                    index_cache.slot[graph_borrow_slot(backing)]->binding == binding)
            {
                index_cache.views[graph_borrow_slot(backing)] = view;
                CopyMemory(index_cache.keys[graph_borrow_slot(backing)],relation_keys,sizeof(relation_keys));
                index_cache.validated[graph_borrow_slot(backing)] = TRUE;
            }
            if (!wow_window_words_client_state_value(binding) &&
                    !wow_window_words_prepare_resource_state(binding, desktop)) __leave;
            if(capture_ok && i>=captured_capacity) {
                research_checked_row *grown=NULL;
                if(capacity<=MAXDWORD/sizeof(*captured)) {
                    if(captured)grown=HeapReAlloc(GetProcessHeap(),0,captured,capacity*sizeof(*captured));
                    else grown=HeapAlloc(GetProcessHeap(),0,capacity*sizeof(*captured));
                }
                if(!grown) {
                    if(captured)HeapFree(GetProcessHeap(),0,captured);
                    captured=NULL;capture_ok=FALSE;
                } else {captured=grown;captured_capacity=capacity;}
            }
            if(capture_ok) {
                captured[i].backing=backing;captured[i].view=view;
                CopyMemory(captured[i].relation_keys,relation_keys,sizeof(relation_keys));
                ++ResearchStore[0];++ResearchKeyedView[1];
            }
            rows[i].state = wow_window_words_client_state_value(binding);
            graph_row_values(&rows[i], &view);
            for (edge = 0; edge < 4; ++edge) {
                if (!borrow_window_relation_indexed(binding, edge, &target, &index_cache, backing)) __leave;
                if (!graph_row_index(&rows, &count, &capacity, target, &index, &index_cache)) __leave;
                rows[i].target[edge] = index;
            }
        }
        /* A nested refresh replaces links in the shared stable WND. Its new
         * targets must survive the nested scope, since suspended outer code
         * resumes with those same pointers. Transfer these exact graph pins
         * to the outermost active borrow, never restore stale links on unwind. */
        for (outer = current_scope; outer->previous; outer = outer->previous) {}
        /* Locate exact existing pins once, without changing any owner until
         * every row is accounted for. Then unlink in one pass and insert in
         * original row order: preserve the old final list/release order. */
        moves=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,count*sizeof(*moves));
        if(!moves){SetLastError(ERROR_NOT_ENOUGH_MEMORY);__leave;}
        for(scope=current_scope;scope;scope=scope->previous)
            for(borrow=scope->borrows;borrow;borrow=borrow->next) {
                if(borrow->is_class!=WOW_BORROW_SAMPLED)continue;
                binding=((wow_sampled_words*)borrow->binding)->binding;
                if(research_row_find(rows,count,binding,&index_cache,&found,&empty) && !moves[found].borrow) {
                    moves[found].borrow=borrow;moves[found].move=scope!=outer;
                }
            }
        for(i=0;i<count;++i)if(!moves[i].borrow){SetLastError(ERROR_INVALID_STATE);__leave;}
        for(scope=current_scope;scope!=outer;scope=scope->previous)
            for(link=&scope->borrows;(borrow=*link)!=NULL;) {
                if(borrow->is_class==WOW_BORROW_SAMPLED &&
                    research_row_find(rows,count,((wow_sampled_words*)borrow->binding)->binding,&index_cache,&found,&empty) &&
                    moves[found].move && moves[found].borrow==borrow) *link=borrow->next;
                else link=&borrow->next;
            }
        for(i=0;i<count;++i)if(moves[i].move) {
            moves[i].borrow->next=outer->borrows;outer->borrows=moves[i].borrow;
        }
        result = wow_window_words_publish_client_graph(count, rows);
        if(result)research_checked_store(&rows,count,root,&captured);
    } __finally {
        error = result ? saved : GetLastError();
        if (captured) HeapFree(GetProcessHeap(),0,captured);
        if (moves) HeapFree(GetProcessHeap(),0,moves);
        if (index_cache.views) HeapFree(GetProcessHeap(),0,index_cache.views);
        if (rows) HeapFree(GetProcessHeap(), 0, rows);
        /* Exact bindings/generations belong to the existing scope on every
         * path. No new permanent edge references or reciprocal cycles. */
        SetLastError(error);
    }
    return result;
}

DWORD *WINAPI wow_user_borrow_window_class(HWND window)
{
    return wow_window_class_words_value(borrow_window(window));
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
