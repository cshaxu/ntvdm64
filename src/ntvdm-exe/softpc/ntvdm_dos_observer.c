#include "ntvdm_dos_observer.h"
#include "compat/worker/mvdm_softpc_observation_interface.h"
#include "compat/include/guest_location.h"
#include <nt_vdd.h>

static ntvdm_dos_observer *registered;

static BOOL read_segment(USHORT seg, DWORD length, mvdm_guest_location_lease *view)
{
    mvdm_guest_location at;
    return mvdm_guest_location_set_real_mode(&at, seg, 0) &&
        mvdm_guest_location_acquire(&at, length, GUEST_MEMORY_ACCESS_READ, view);
}

static USHORT word(const BYTE *p)
{
    USHORT value;
    CopyMemory(&value, p, sizeof(value));
    return value;
}

static ntvdm_dos_occurrence *active_psp(ntvdm_dos_observer *o, USHORT psp)
{
    for (unsigned i = 0; i < ARRAYSIZE(o->slots); ++i)
        if (o->slots[i].occurrence && o->slots[i].psp == psp) return o->slots + i;
    return NULL;
}

static void describe(ntvdm_dos_observer *o, common_dos_observation *e)
{
    mvdm_guest_location_lease v;
    if (!read_segment((USHORT)e->psp, 48, &v)) return;
    BOOL valid = word(v.bytes) == 0x20cd;
    USHORT env = word(v.bytes + 0x2c), parent = word(v.bytes + 0x16);
    if (!mvdm_guest_location_release(&v, 0) || !valid) return;
    e->parent_psp = parent;
    ntvdm_dos_occurrence *p = active_psp(o, parent);
    if (p && parent != e->psp) e->parent = p->occurrence;
    if (!env || !read_segment(env - 1, 16, &v)) return;
    DWORD size = (v.bytes[0] == 'M' || v.bytes[0] == 'Z') ? 16u * word(v.bytes + 3) : 0;
    if (!mvdm_guest_location_release(&v, 0) || !size) return;
    if (size > 8192) size = 8192;
    if (!read_segment(env, size, &v)) return;
    /* The image follows a double NUL and a single-string count. */
    for (DWORD i = 4; i < size; ++i) {
        if (word(v.bytes + i - 4)) continue;
        const char *name = (const char *)v.bytes + i;
        size_t n = strnlen(name, size - i);
        if (word(v.bytes + i - 2) == 1 && n && n < size - i && n < ARRAYSIZE(e->image))
            if (!MultiByteToWideChar(CP_OEMCP, 0, name, -1, e->image, ARRAYSIZE(e->image))) e->image[0] = 0;
        break;
    }
    if (!mvdm_guest_location_release(&v, 0)) e->image[0] = 0;
}

static void record(USHORT psp, BOOL entering)
{
    ntvdm_dos_observer *o = registered;
    if (!o || o->cpu != GetCurrentThreadId() || session_thread_current() != o->owner) return;
    ntvdm_dos_occurrence *slot = active_psp(o, psp);
    common_dos_observation e = {0};
    e.psp = psp;
    if (!entering) {
        if (!slot) return;
        e.event = COMMON_PROTOCOL_DOS_OBSERVATION_EXIT;
        e.direct = slot->direct;
        e.occurrence = slot->occurrence;
        slot->occurrence = 0;
    } else {
        for (unsigned i = 0; !slot && i < ARRAYSIZE(o->slots); ++i)
            if (!o->slots[i].occurrence) slot = o->slots + i;
        if (!slot || o->serial == UINT64_MAX) e.event = COMMON_PROTOCOL_DOS_OBSERVATION_GAP;
        else {
            FILETIME now;
            GetSystemTimeAsFileTime(&now);
            CopyMemory(&e.event_filetime, &now, sizeof(now));
            e.event = COMMON_PROTOCOL_DOS_OBSERVATION_ENTER;
            e.direct = compat_worker_base_observation_direct();
            e.occurrence = ++o->serial;
            describe(o, &e);
            *slot = (ntvdm_dos_occurrence){e.occurrence, e.direct, psp};
        }
    }
    worker_task_observer_offer(&o->outbox, &e);
}

static VOID entered(USHORT psp) { record(psp, TRUE); }
static VOID left(USHORT psp) { record(psp, FALSE); }

DWORD ntvdm_dos_observer_start(ntvdm_dos_observer *o, session *owner)
{
    if (registered || !o || !owner || session_thread_current() != owner) return ERROR_INVALID_STATE;
    ZeroMemory(o, sizeof(*o));
    DWORD status = worker_task_observer_start(&o->outbox);
    if (status) return status;
    o->owner = owner;
    o->cpu = GetCurrentThreadId();
    registered = o;
    if (VDDInstallUserHook(GetModuleHandleW(NULL), entered, left, NULL, NULL)) return 0;
    status = GetLastError();
    registered = NULL;
    worker_task_observer_stop(&o->outbox);
    return status;
}

void ntvdm_dos_observer_stop(ntvdm_dos_observer *o)
{
    if (!o || registered != o) return;
    VDDDeInstallUserHook(GetModuleHandleW(NULL));
    registered = NULL;
    worker_task_observer_drain(&o->outbox);
    worker_task_observer_stop(&o->outbox);
}
