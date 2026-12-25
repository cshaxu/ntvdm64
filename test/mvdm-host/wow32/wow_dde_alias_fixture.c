/* Exact original DDE list/free bodies are supplied by the fixture build.
 * Service doubles exercise ownership and reentry, not the guest ABI, actual
 * heap implementation, DDE transport, native BASE or complete conversations.
 * Keep the original algorithm under test: no copied list implementation. */
#include <windows.h>
#include <dde.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef WORD HAND16;
typedef DWORD VPVOID;
typedef struct { struct { WORD hwnd, wMsg, wParam; DWORD lParam; } WndProc; } PARM16;
#define FASTCALL __stdcall
#define GETHWND16(value) ((WORD)(ULONG_PTR)(value))
#define LOW(value) (*(WORD *)&(value))
#define HIW(value) (*((WORD *)&(value) + 1))
#define WOW32ASSERT(test) ((void)0)
#define WOW32WARNMSG(test, text) ((void)0)
#define WOWGLOBALFREE(handle) GlobalFree(handle)
#define GETMISCPTR(value, pointer) ((pointer) = (LPBYTE)(ULONG_PTR)(value))
#define FREEMISCPTR(pointer) ((void)0)
typedef struct _WM32MSGPARAMEX {
    HWND hwnd; UINT uMsg, uParam; LONG lParam; PARM16 Parm16;
    BOOL fThunk, fFree; LONG lReturn; DWORD dwTmp[4];
} WM32MSGPARAMEX, *LPWM32MSGPARAMEX;
#define LOGDEBUG(level, args) ((void)0)
#define WOW32ASSERTMSG(test, text) ((void)0)
#define RET_WOWDDEFREEHANDLE 51
#define malloc_w mvdm_host_wow32_test_fixture_malloc
#define free_w mvdm_host_wow32_test_fixture_free
#define CallBack16 mvdm_host_wow32_test_fixture_callback
#define GlobalLock16 mvdm_host_wow32_test_fixture_lock16
#define GlobalUnlockFree16 mvdm_host_wow32_test_fixture_free16
#define GlobalFree mvdm_host_wow32_test_fixture_native_free
#define DeleteMetaFile mvdm_host_wow32_test_fixture_delete_meta
#define UnpackDDElParam mvdm_host_wow32_test_fixture_unpack
#define FreeDDElParam mvdm_host_wow32_test_fixture_free_packet
#define WI32DDEInitiate mvdm_host_wow32_test_fixture_initiating

#include "dde_alias_types.h"

#ifdef FIXTURE_CONVERSION
typedef struct _MSGPARAMEX {
    PARM16 Parm16;
    LONG lParam;
    BOOL ddePostPacked;
    PDDECONVERSION ddePostConversion;
    LONG uParam;
    struct { DWORD ownershipFlags; } MsgBuffer[1];
} MSGPARAMEX, *LPMSGPARAMEX;
#endif

static PHDDE phDDEFirst;
static unsigned mvdm_host_wow32_test_failures, mvdm_host_wow32_test_cases, mvdm_host_wow32_test_live_nodes, mvdm_host_wow32_test_marks, mvdm_host_wow32_test_unmarks;
static unsigned mvdm_host_wow32_test_native_frees, mvdm_host_wow32_test_guest_frees, mvdm_host_wow32_test_meta_frees;
static unsigned mvdm_host_wow32_test_allocation_fail, mvdm_host_wow32_test_last_guest, mvdm_host_wow32_test_last_native;
static BOOL mvdm_host_wow32_test_reject_mark;
static HAND16 mvdm_host_wow32_test_observe_unmark;
static unsigned mvdm_host_wow32_test_visible_at_unmark;
static HAND16 mvdm_host_wow32_test_reenter_guest, mvdm_host_wow32_test_released_drop;
static BYTE mvdm_host_wow32_test_marked[65536];
static UINT mvdm_host_wow32_test_packet_low, mvdm_host_wow32_test_packet_high;
static unsigned mvdm_host_wow32_test_packet_frees;
static BOOL mvdm_host_wow32_test_initiating, fThunkDDEmsg = TRUE;

static BOOL DDEDeletehandle(HAND16, HANDLE);
#ifdef FIXTURE_CONVERSION
static BOOL DDEAddhandle(HAND16, HAND16, HAND16, HANDLE, PDDEINFO);
#endif
static BOOL W32DdeFreeHandle16(HAND16);
static BOOL W32DDEFreeGlobalMem32(HANDLE);
#include "dde_alias_mark_prototype.h"
static VOID W32UnMarkDDEHandle(HAND16);
static BOOL FASTCALL WM32DDEAck(LPWM32MSGPARAMEX);

static void *mvdm_host_wow32_test_fixture_malloc(size_t bytes)
{
    void *p;
    if (mvdm_host_wow32_test_allocation_fail) { --mvdm_host_wow32_test_allocation_fail; return NULL; }
    p = malloc(bytes);
    if (p) ++mvdm_host_wow32_test_live_nodes;
    return p;
}

static void mvdm_host_wow32_test_fixture_free(void *p)
{
    if (p) {
        --mvdm_host_wow32_test_live_nodes;
        free(p);
    }
}

static BOOL mvdm_host_wow32_test_fixture_callback(unsigned type, PARM16 *parm,
    DWORD unused, VPVOID *result)
{
    (void)unused;
    if (type != RET_WOWDDEFREEHANDLE) ++mvdm_host_wow32_test_failures;
    if (parm->WndProc.wMsg && mvdm_host_wow32_test_reject_mark) return FALSE;
    mvdm_host_wow32_test_marked[parm->WndProc.wParam] = (BYTE)(parm->WndProc.wMsg != 0);
    if (parm->WndProc.wMsg) ++mvdm_host_wow32_test_marks; else ++mvdm_host_wow32_test_unmarks;
    /* Both unchanged guest SetDdeHandleFlag implementations return AX0 on
     * normal completion. CallBack16's BOOL, not this payload, is success. */
    *result = 0;
    if (!parm->WndProc.wMsg && mvdm_host_wow32_test_observe_unmark == parm->WndProc.wParam) {
        PHDDE node;
        for (node = phDDEFirst; node; node = node->pDDENext)
            if (node->hMem16 == mvdm_host_wow32_test_observe_unmark) ++mvdm_host_wow32_test_visible_at_unmark;
    }
    if (!parm->WndProc.wMsg && mvdm_host_wow32_test_reenter_guest) {
        HAND16 key = mvdm_host_wow32_test_reenter_guest;
        mvdm_host_wow32_test_reenter_guest = 0;
        W32DdeFreeHandle16(key);
    }
    return TRUE;
}

static VPVOID mvdm_host_wow32_test_fixture_lock16(HAND16 handle, void *size)
{
    (void)size;
    return handle;
}

static HAND16 mvdm_host_wow32_test_fixture_free16(VPVOID pointer)
{
    HAND16 key = (HAND16)pointer;
    if (mvdm_host_wow32_test_marked[key]) ++mvdm_host_wow32_test_failures; /* Original free must clear its arena hook. */
    ++mvdm_host_wow32_test_guest_frees;
    mvdm_host_wow32_test_last_guest = key;
    return 0;
}

static HGLOBAL mvdm_host_wow32_test_fixture_native_free(HGLOBAL handle)
{
    /* Observed modern BASE contract: notify before free, FALSE vetoes it. */
    if (W32DDEFreeGlobalMem32(handle)) {
        ++mvdm_host_wow32_test_native_frees;
        mvdm_host_wow32_test_last_native = (unsigned)(ULONG_PTR)handle;
    }
    return NULL;
}

static BOOL mvdm_host_wow32_test_fixture_delete_meta(HMETAFILE handle)
{
    ++mvdm_host_wow32_test_meta_frees;
    mvdm_host_wow32_test_last_native = (unsigned)(ULONG_PTR)handle;
    return TRUE;
}

static BOOL mvdm_host_wow32_test_fixture_unpack(UINT message, LPARAM packed, PUINT low, PUINT high)
{
    (void)message; (void)packed;
    *low = mvdm_host_wow32_test_packet_low; *high = mvdm_host_wow32_test_packet_high;
    return TRUE;
}

static BOOL mvdm_host_wow32_test_fixture_free_packet(UINT message, LPARAM packed)
{
    (void)message; (void)packed; ++mvdm_host_wow32_test_packet_frees;
    SetLastError(ERROR_INVALID_HANDLE);
    return TRUE;
}

static BOOL mvdm_host_wow32_test_fixture_initiating(HAND16 window)
{
    (void)window;
    return mvdm_host_wow32_test_initiating;
}

/* XP unknown-handle cleanup is delegated to the shell drop provider.
 * Record that delegation; unselected allocation services fail closed. */
static VOID FindAndReleaseHDrop16(HAND16 handle)
{
    mvdm_host_wow32_test_released_drop = handle;
}
static BYTE mvdm_host_wow32_test_payload16[16];
static BOOL mvdm_host_wow32_test_receiving, mvdm_host_wow32_test_reject_buffer;
static unsigned mvdm_host_wow32_test_copies, mvdm_host_wow32_test_unlocks;
static VPVOID GlobalAllocLock16(UINT flags, DWORD bytes, HAND16 *handle)
{
    if (!mvdm_host_wow32_test_receiving || flags != GMEM_DDESHARE || bytes > sizeof(mvdm_host_wow32_test_payload16)) {
        ++mvdm_host_wow32_test_failures;
        return 0;
    }
    if (mvdm_host_wow32_test_reject_buffer) return 0;
    ++mvdm_host_wow32_test_copies;
    *handle = 73;
    return (VPVOID)mvdm_host_wow32_test_payload16;
}
static BOOL GlobalUnlock16(HAND16 handle)
{
    if (!mvdm_host_wow32_test_receiving || handle != 73) ++mvdm_host_wow32_test_failures;
    ++mvdm_host_wow32_test_unlocks;
    return FALSE;
}
/* Bodies remain externally linked exactly as extracted; previous prototypes
 * carry internal linkage in this single translation-unit fixture. */
#include "dde_alias_exact_bodies.h"

#define MVDM_HOST_WOW32_TEST_H(value) ((HANDLE)(ULONG_PTR)(value))
#define MVDM_HOST_WOW32_TEST_CHECK(name, condition) do { ++mvdm_host_wow32_test_cases; if (!(condition)) { \
    ++mvdm_host_wow32_test_failures; printf("FAIL %s\n", name); } } while (0)

static BOOL mvdm_host_wow32_test_add(HAND16 to, HAND16 from, HAND16 guest, unsigned native,
    WORD message, WORD flags)
{
    DDEINFO info;
    memset(&info, 0, sizeof(info));
    info.Msg = message;
    info.Flags = flags;
    return DDEAddhandle(to, from, guest, MVDM_HOST_WOW32_TEST_H(native), &info);
}

#undef WI32DDEInitiate
#define FULLHWND32(value) ((LONG)(value))
#include "dde_initiate.h"

static void mvdm_host_wow32_test_initiate(WM32MSGPARAMEX *out, MSGPARAMEX *in, unsigned direction, BOOL start)
{
    if (direction) {
        out->fThunk = start;
        if (start) out->uParam = 0x1234002c;
        WM32DDEInitiate(out);
    } else {
        if (start) in->Parm16.WndProc.wParam = 44;
        initiate16(in, start);
    }
}

#undef GlobalFree
static void mvdm_host_wow32_test_receive_packets(void)
{
    /* New pair, reused pair, node failure, mark rejection and ADVISE buffer failure. */
    unsigned execute, consume, mode;
    HGLOBAL input = GlobalAlloc(GMEM_FIXED, sizeof(DDEADVISE));
    if (!input) { ++mvdm_host_wow32_test_failures; return; }
    memset(input, 0x5a, sizeof(DDEADVISE));
    mvdm_host_wow32_test_receiving = TRUE;
    for (execute = 0; execute < 2; ++execute)
        for (consume = 0; consume < 2; ++consume)
            for (mode = 0; mode < (execute ? 4u : 5u); ++mode) {
                WM32MSGPARAMEX m = {0};
                unsigned freed = mvdm_host_wow32_test_guest_frees, packets = mvdm_host_wow32_test_packet_frees;
                BOOL ok;
                m.fThunk = TRUE;
                m.hwnd = (HWND)1;
                m.uParam = 2;
                m.uMsg = execute ? WM_DDE_EXECUTE : WM_DDE_ADVISE;
                m.lParam = execute ? (LONG)input : 123;
                m.Parm16.WndProc.lParam = m.lParam;
                fThunkDDEmsg = consume;
                mvdm_host_wow32_test_packet_low = (UINT)input;
                mvdm_host_wow32_test_packet_high = 27;
                mvdm_host_wow32_test_copies = mvdm_host_wow32_test_unlocks = 0;
                memset(mvdm_host_wow32_test_payload16, 0, sizeof(mvdm_host_wow32_test_payload16));
                if (mode == 1 && !mvdm_host_wow32_test_add(1, 2, 73, (unsigned)input, (WORD)m.uMsg, DDE_PACKET)) ++mvdm_host_wow32_test_failures;
                mvdm_host_wow32_test_allocation_fail = mode == 2;
                mvdm_host_wow32_test_reject_mark = mode == 3;
                mvdm_host_wow32_test_reject_buffer = mode == 4;
                ok = execute ? WM32DDEExecute(&m) : WM32DDEAdvise(&m);
                MVDM_HOST_WOW32_TEST_CHECK("receive-result", ok == (mode < 2));
                MVDM_HOST_WOW32_TEST_CHECK("receive-packet", mvdm_host_wow32_test_packet_frees == packets + (!execute && consume));
                MVDM_HOST_WOW32_TEST_CHECK("receive-ownership", mvdm_host_wow32_test_guest_frees == freed + (mode == 2 || mode == 3) &&
                    mvdm_host_wow32_test_live_nodes == (unsigned)(mode < 2) && mvdm_host_wow32_test_marked[73] == (mode < 2));
                MVDM_HOST_WOW32_TEST_CHECK("receive-copy", mvdm_host_wow32_test_copies == (unsigned)(mode != 1 && mode != 4) && mvdm_host_wow32_test_unlocks == mvdm_host_wow32_test_copies &&
                    (!mvdm_host_wow32_test_copies || !memcmp(mvdm_host_wow32_test_payload16, input, sizeof(DDEADVISE))));
                MVDM_HOST_WOW32_TEST_CHECK("receive-alias", DDEFindPair16(1, 2, input) == (mode < 2 ? 73 : 0));
                MVDM_HOST_WOW32_TEST_CHECK("receive-output", !ok || m.Parm16.WndProc.lParam ==
                    (DWORD)(execute ? MAKELONG(0, 73) : MAKELONG(73, 27)));
                if (mvdm_host_wow32_test_live_nodes) {
                    DDEDeletehandle(73, input);
                    W32UnMarkDDEHandle(73);
                }
                mvdm_host_wow32_test_reject_mark = mvdm_host_wow32_test_reject_buffer = FALSE;
                mvdm_host_wow32_test_allocation_fail = 0;
            }
    fThunkDDEmsg = TRUE;
    mvdm_host_wow32_test_receiving = FALSE;
    GlobalFree(input);
}

static void mvdm_host_wow32_test_nested_initiators(void)
{
    unsigned outer, inner, missing;
    for (outer = 0; outer < 2; ++outer) for (inner = 0; inner < 2; ++inner)
        for (missing = 0; missing < 2; ++missing) {
            WM32MSGPARAMEX a = {0}, b = {0};
            MSGPARAMEX x = {0}, y = {0};
            mvdm_host_wow32_test_initiate(&a, &x, outer, TRUE);
            mvdm_host_wow32_test_allocation_fail = missing;
            mvdm_host_wow32_test_initiate(&b, &y, inner, TRUE);
            MVDM_HOST_WOW32_TEST_CHECK("initiator-acquire", mvdm_host_wow32_test_live_nodes == 2 - missing);
            mvdm_host_wow32_test_initiate(&b, &y, inner, FALSE);
            MVDM_HOST_WOW32_TEST_CHECK("initiator-parent", mvdm_host_wow32_test_live_nodes == 1 && WI32DDEInitiate(44));
            mvdm_host_wow32_test_initiate(&a, &x, outer, FALSE);
            MVDM_HOST_WOW32_TEST_CHECK("initiator-end", !mvdm_host_wow32_test_live_nodes && !WI32DDEInitiate(44));
        }
}

int __cdecl main(void)
{
    unsigned before;
    MVDM_HOST_WOW32_TEST_CHECK("empty-find16", !DDEFindPair16(1, 2, MVDM_HOST_WOW32_TEST_H(101)));
    MVDM_HOST_WOW32_TEST_CHECK("empty-find32", !DDEFindPair32(1, 2, 1));
    MVDM_HOST_WOW32_TEST_CHECK("empty-node16", !DDEFindNode16(1));
    MVDM_HOST_WOW32_TEST_CHECK("empty-node32", !DDEFindNode32(MVDM_HOST_WOW32_TEST_H(101)));
    MVDM_HOST_WOW32_TEST_CHECK("empty-ack", !DDEFindAckNode(1, 2, MVDM_HOST_WOW32_TEST_H(101)));
    MVDM_HOST_WOW32_TEST_CHECK("null-guest-rejected", !mvdm_host_wow32_test_add(1, 2, 0, 101, WM_DDE_DATA, DDE_PACKET));
    MVDM_HOST_WOW32_TEST_CHECK("null-native-rejected", !mvdm_host_wow32_test_add(1, 2, 1, 0, WM_DDE_DATA, DDE_PACKET));
    mvdm_host_wow32_test_allocation_fail = 1;
    MVDM_HOST_WOW32_TEST_CHECK("node-oom-rejected", !mvdm_host_wow32_test_add(1, 2, 1, 101, WM_DDE_DATA, DDE_PACKET));
    MVDM_HOST_WOW32_TEST_CHECK("node-oom-no-publication", !phDDEFirst && !mvdm_host_wow32_test_live_nodes && !mvdm_host_wow32_test_marks);
    mvdm_host_wow32_test_reject_mark = TRUE;
    MVDM_HOST_WOW32_TEST_CHECK("mark-reject-unpublished", !mvdm_host_wow32_test_add(1, 2, 7, 107, WM_DDE_DATA, DDE_PACKET));
    mvdm_host_wow32_test_reject_mark = FALSE;
    MVDM_HOST_WOW32_TEST_CHECK("mark-reject-baseline-cleanup", !phDDEFirst || DDEDeletehandle(7, MVDM_HOST_WOW32_TEST_H(107)));
    MVDM_HOST_WOW32_TEST_CHECK("mark-reject-no-mark", !mvdm_host_wow32_test_marked[7]);

    MVDM_HOST_WOW32_TEST_CHECK("add-tail", mvdm_host_wow32_test_add(1, 2, 1, 101, WM_DDE_DATA, DDE_PACKET));
    MVDM_HOST_WOW32_TEST_CHECK("add-middle", mvdm_host_wow32_test_add(3, 4, 2, 102, WM_DDE_POKE, DDE_PACKET));
    MVDM_HOST_WOW32_TEST_CHECK("add-head", mvdm_host_wow32_test_add(5, 6, 3, 103, WM_DDE_ADVISE, DDE_PACKET));
    MVDM_HOST_WOW32_TEST_CHECK("mark-zero-is-success", mvdm_host_wow32_test_marks == 3 && mvdm_host_wow32_test_live_nodes == 3);
    MVDM_HOST_WOW32_TEST_CHECK("pair16-correct", DDEFindPair16(3, 4, MVDM_HOST_WOW32_TEST_H(102)) == 2);
    MVDM_HOST_WOW32_TEST_CHECK("pair16-peer-isolation", !DDEFindPair16(4, 3, MVDM_HOST_WOW32_TEST_H(102)));
    MVDM_HOST_WOW32_TEST_CHECK("pair32-correct", DDEFindPair32(3, 4, 2) == MVDM_HOST_WOW32_TEST_H(102));
    MVDM_HOST_WOW32_TEST_CHECK("pair32-peer-isolation", !DDEFindPair32(4, 3, 2));
    MVDM_HOST_WOW32_TEST_CHECK("find-node16", DDEFindNode16(2) == phDDEFirst->pDDENext);
    MVDM_HOST_WOW32_TEST_CHECK("find-node32", DDEFindNode32(MVDM_HOST_WOW32_TEST_H(102)) == phDDEFirst->pDDENext);
    MVDM_HOST_WOW32_TEST_CHECK("find-ack", DDEFindAckNode(3, 4, MVDM_HOST_WOW32_TEST_H(102)) == phDDEFirst->pDDENext);
    MVDM_HOST_WOW32_TEST_CHECK("ack-peer-isolation", !DDEFindAckNode(4, 3, MVDM_HOST_WOW32_TEST_H(102)));
    MVDM_HOST_WOW32_TEST_CHECK("missing-pair-false", !DDEDeletehandle(2, MVDM_HOST_WOW32_TEST_H(999)) && mvdm_host_wow32_test_live_nodes == 3);
    MVDM_HOST_WOW32_TEST_CHECK("delete-middle", DDEDeletehandle(2, MVDM_HOST_WOW32_TEST_H(102)) && mvdm_host_wow32_test_live_nodes == 2);
    MVDM_HOST_WOW32_TEST_CHECK("delete-tail", DDEDeletehandle(1, MVDM_HOST_WOW32_TEST_H(101)) && mvdm_host_wow32_test_live_nodes == 1);
    MVDM_HOST_WOW32_TEST_CHECK("delete-head", DDEDeletehandle(3, MVDM_HOST_WOW32_TEST_H(103)) && !phDDEFirst && !mvdm_host_wow32_test_live_nodes);
    /* Removing an alias node alone does not free payloads or clear marks. */
    MVDM_HOST_WOW32_TEST_CHECK("node-only-removal", mvdm_host_wow32_test_native_frees == 0 && mvdm_host_wow32_test_guest_frees == 0 && mvdm_host_wow32_test_unmarks == 0);
    memset(mvdm_host_wow32_test_marked, 0, sizeof(mvdm_host_wow32_test_marked));

    before = mvdm_host_wow32_test_native_frees;
    MVDM_HOST_WOW32_TEST_CHECK("guest-free-add", mvdm_host_wow32_test_add(1, 2, 11, 111, WM_DDE_DATA, DDE_PACKET));
    MVDM_HOST_WOW32_TEST_CHECK("guest-free-notification", W32DdeFreeHandle16(11));
    MVDM_HOST_WOW32_TEST_CHECK("guest-free-native-once", mvdm_host_wow32_test_native_frees == before + 1 && mvdm_host_wow32_test_last_native == 111);
    MVDM_HOST_WOW32_TEST_CHECK("guest-free-node-removed", !phDDEFirst && !mvdm_host_wow32_test_live_nodes);
    MVDM_HOST_WOW32_TEST_CHECK("guest-free-does-not-free-guest", mvdm_host_wow32_test_guest_frees == 0);
    mvdm_host_wow32_test_marked[11] = 0; /* Actual guest allocator completes its own free. */

    before = mvdm_host_wow32_test_guest_frees;
    MVDM_HOST_WOW32_TEST_CHECK("native-free-add1", mvdm_host_wow32_test_add(1, 2, 12, 112, WM_DDE_DATA, DDE_PACKET));
    MVDM_HOST_WOW32_TEST_CHECK("native-free-add2", mvdm_host_wow32_test_add(3, 4, 13, 112, WM_DDE_DATA, DDE_PACKET));
    MVDM_HOST_WOW32_TEST_CHECK("native-free-allows-free", W32DDEFreeGlobalMem32(MVDM_HOST_WOW32_TEST_H(112)));
    MVDM_HOST_WOW32_TEST_CHECK("native-free-both-aliases", mvdm_host_wow32_test_guest_frees == before + 2 && mvdm_host_wow32_test_last_guest == 12);
    MVDM_HOST_WOW32_TEST_CHECK("native-free-unmarked", !mvdm_host_wow32_test_marked[12] && !mvdm_host_wow32_test_marked[13]);
    MVDM_HOST_WOW32_TEST_CHECK("native-free-list-empty", !phDDEFirst && !mvdm_host_wow32_test_live_nodes);

    before = mvdm_host_wow32_test_native_frees;
    MVDM_HOST_WOW32_TEST_CHECK("execute-add", mvdm_host_wow32_test_add(1, 2, 14, 114, WM_DDE_EXECUTE, DDE_PACKET));
    MVDM_HOST_WOW32_TEST_CHECK("execute-guest-veto", !W32DdeFreeHandle16(14));
    MVDM_HOST_WOW32_TEST_CHECK("execute-retains-alias", DDEFindNode16(14) != NULL && mvdm_host_wow32_test_live_nodes == 1);
    MVDM_HOST_WOW32_TEST_CHECK("execute-records-late-free", (DDEFindNode16(14)->DdeFlags & DDE_EXECUTE_FREE_MEM) != 0);
    MVDM_HOST_WOW32_TEST_CHECK("execute-not-freed-early", mvdm_host_wow32_test_native_frees == before);
    /* ACK behavior is a separate exact converter obligation, not simulated
     * here. Exercise native eventual release, not a claimed ACK roundtrip. */
    MVDM_HOST_WOW32_TEST_CHECK("execute-native-final-release", W32DDEFreeGlobalMem32(MVDM_HOST_WOW32_TEST_H(114)));
    MVDM_HOST_WOW32_TEST_CHECK("execute-final-empty", !mvdm_host_wow32_test_live_nodes && !phDDEFirst && !mvdm_host_wow32_test_marked[14]);

    before = mvdm_host_wow32_test_meta_frees;
    MVDM_HOST_WOW32_TEST_CHECK("meta-add", mvdm_host_wow32_test_add(1, 2, 15, 115, WM_DDE_DATA, DDE_METAFILE));
    MVDM_HOST_WOW32_TEST_CHECK("meta-native-veto", !W32DDEFreeGlobalMem32(MVDM_HOST_WOW32_TEST_H(115)));
    MVDM_HOST_WOW32_TEST_CHECK("meta-delete-not-global", mvdm_host_wow32_test_meta_frees == before + 1 && mvdm_host_wow32_test_last_native == 115);
    MVDM_HOST_WOW32_TEST_CHECK("meta-final-empty", !mvdm_host_wow32_test_live_nodes && !phDDEFirst && !mvdm_host_wow32_test_marked[15]);
    before = mvdm_host_wow32_test_meta_frees;
    MVDM_HOST_WOW32_TEST_CHECK("meta-guest-add", mvdm_host_wow32_test_add(1, 2, 16, 116, WM_DDE_DATA, DDE_METAFILE));
    MVDM_HOST_WOW32_TEST_CHECK("meta-guest-allows-free", W32DdeFreeHandle16(16));
    MVDM_HOST_WOW32_TEST_CHECK("meta-guest-delete", mvdm_host_wow32_test_meta_frees == before + 1 && !phDDEFirst && !mvdm_host_wow32_test_live_nodes);
    mvdm_host_wow32_test_marked[16] = 0;

    /* Real original callbacks may reenter. Remove an unrelated alias while
     * native retirement is in progress; it must not be skipped or freed twice. */
    before = mvdm_host_wow32_test_native_frees;
    MVDM_HOST_WOW32_TEST_CHECK("reentry-add-other", mvdm_host_wow32_test_add(1, 2, 17, 117, WM_DDE_DATA, DDE_PACKET));
    MVDM_HOST_WOW32_TEST_CHECK("reentry-add-target", mvdm_host_wow32_test_add(3, 4, 18, 118, WM_DDE_DATA, DDE_PACKET));
    mvdm_host_wow32_test_reenter_guest = 17;
    MVDM_HOST_WOW32_TEST_CHECK("reentry-native-free", W32DDEFreeGlobalMem32(MVDM_HOST_WOW32_TEST_H(118)));
    MVDM_HOST_WOW32_TEST_CHECK("reentry-other-once", mvdm_host_wow32_test_native_frees == before + 1 && mvdm_host_wow32_test_last_native == 117);
    MVDM_HOST_WOW32_TEST_CHECK("reentry-target-once", mvdm_host_wow32_test_last_guest == 18 && !mvdm_host_wow32_test_marked[18]);
    MVDM_HOST_WOW32_TEST_CHECK("reentry-list-empty", !phDDEFirst && !mvdm_host_wow32_test_live_nodes);
    mvdm_host_wow32_test_marked[17] = 0;
    MVDM_HOST_WOW32_TEST_CHECK("unknown-guest-free", W32DdeFreeHandle16(99) && mvdm_host_wow32_test_released_drop == 99);
    MVDM_HOST_WOW32_TEST_CHECK("unknown-native-free", W32DDEFreeGlobalMem32(MVDM_HOST_WOW32_TEST_H(199)));
    MVDM_HOST_WOW32_TEST_CHECK("null-native-veto", !W32DDEFreeGlobalMem32(NULL));
    /* Complete original ACK body, with only packing/window/guest services
     * doubled. HDDE remains the same original list used above. */
    {
        WM32MSGPARAMEX ack;
        unsigned mode;
        for (mode = 0; mode < 3; ++mode) {
            unsigned old_native = mvdm_host_wow32_test_native_frees, old_guest = mvdm_host_wow32_test_guest_frees;
            memset(&ack, 0, sizeof(ack));
            ack.hwnd = (HWND)1; ack.uParam = 2; ack.uMsg = WM_DDE_ACK;
            ack.fThunk = TRUE; ack.fFree = TRUE;
            mvdm_host_wow32_test_packet_low = 0x8000; mvdm_host_wow32_test_packet_high = 0x10072;
            MVDM_HOST_WOW32_TEST_CHECK("ack-add", mvdm_host_wow32_test_add(2, 1, 20, mvdm_host_wow32_test_packet_high, WM_DDE_EXECUTE,
                DDE_PACKET | (mode == 1 ? DDE_EXECUTE_FREE_MEM :
                    mode == 2 ? DDE_EXECUTE_FREE_H16 : 0)));
            phDDEFirst->h16 = 77;
            MVDM_HOST_WOW32_TEST_CHECK("ack-convert", WM32DDEAck(&ack));
            MVDM_HOST_WOW32_TEST_CHECK("ack-result", LOWORD(ack.Parm16.WndProc.lParam) == 0x8000 &&
                HIWORD(ack.Parm16.WndProc.lParam) == (mode == 2 ? 77 : 20));
            MVDM_HOST_WOW32_TEST_CHECK("ack-release-policy", mvdm_host_wow32_test_native_frees == old_native + 1 &&
                mvdm_host_wow32_test_guest_frees == old_guest + (mode ? 1 : 0) &&
                !mvdm_host_wow32_test_live_nodes && !phDDEFirst);
            mvdm_host_wow32_test_marked[20] = 0;
        }
        /* SetDdeHandleFlag clears the guest arena bit; it does not retire
         * the host alias. The three real ACK release policies are above. */
        MVDM_HOST_WOW32_TEST_CHECK("ack-wrapper-release", mvdm_host_wow32_test_packet_frees == 3);
    }
#ifdef FIXTURE_CONVERSION
    /* Candidate-only exact original conversion bodies. A failed conversion
     * must not clear a mark still owned by an independent association, and
     * an EXECUTE compatibility alias is owned by the conversion. These are
     * deterministic service-double checks, not actual guest/post evidence. */
    {
        DDECONVERSION conversion;
        DDEINFO info;
        unsigned old_native = mvdm_host_wow32_test_native_frees, old_guest = mvdm_host_wow32_test_guest_frees;
        memset(&info, 0, sizeof(info));
        info.Msg = WM_DDE_DATA; info.Flags = DDE_PACKET;
        {
            unsigned start = mvdm_host_wow32_test_guest_frees, native = mvdm_host_wow32_test_native_frees, meta = mvdm_host_wow32_test_meta_frees;
            MVDM_HOST_WOW32_TEST_CHECK("three-compact-entries", sizeof(DDECONVERSIONPAIR) == 8 && sizeof(conversion) == 28);
            conversion.Count = 0;
            MVDM_HOST_WOW32_TEST_CHECK("guest-child", DDETrackhandle(&conversion, 1, 2, 50, MVDM_HOST_WOW32_TEST_H(150), &info));
            MVDM_HOST_WOW32_TEST_CHECK("guest-second", DDETrackhandle(&conversion, 1, 2, 51, MVDM_HOST_WOW32_TEST_H(151), &info));
            mvdm_host_wow32_test_observe_unmark = 51;
            DDERollback16(&conversion, 1, 2);
            mvdm_host_wow32_test_observe_unmark = 0;
            MVDM_HOST_WOW32_TEST_CHECK("detached-before-unmark", !mvdm_host_wow32_test_visible_at_unmark);
            MVDM_HOST_WOW32_TEST_CHECK("guest-only", !conversion.Count && !mvdm_host_wow32_test_live_nodes && mvdm_host_wow32_test_guest_frees == start+2 && mvdm_host_wow32_test_last_guest==50 && mvdm_host_wow32_test_native_frees==native);
            MVDM_HOST_WOW32_TEST_CHECK("guest-marks", !mvdm_host_wow32_test_marked[50] && !mvdm_host_wow32_test_marked[51]);
            info.Flags = DDE_METAFILE;
            MVDM_HOST_WOW32_TEST_CHECK("native-meta", DDETrackhandle(&conversion, 1, 2, 52, MVDM_HOST_WOW32_TEST_H(152), &info));
            info.Flags = DDE_PACKET;
            MVDM_HOST_WOW32_TEST_CHECK("native-packet", DDETrackhandle(&conversion, 1, 2, 53, MVDM_HOST_WOW32_TEST_H(153), &info));
            MVDM_HOST_WOW32_TEST_CHECK("native-container", DDETrackhandle(&conversion, 1, 2, 54, MVDM_HOST_WOW32_TEST_H(154), &info));
            DDERollback32(&conversion, 1, 2);
            MVDM_HOST_WOW32_TEST_CHECK("native-only", !conversion.Count && !mvdm_host_wow32_test_live_nodes && mvdm_host_wow32_test_native_frees==native+2 && mvdm_host_wow32_test_meta_frees==meta+1 && mvdm_host_wow32_test_last_native==152 && mvdm_host_wow32_test_guest_frees==start+2);
            MVDM_HOST_WOW32_TEST_CHECK("native-marks", !mvdm_host_wow32_test_marked[52] && !mvdm_host_wow32_test_marked[53] && !mvdm_host_wow32_test_marked[54]);
            /* Both numbers can be reused by a different window pair. */
            MVDM_HOST_WOW32_TEST_CHECK("retired-track", DDETrackhandle(&conversion, 1, 2, 55, MVDM_HOST_WOW32_TEST_H(155), &info));
            MVDM_HOST_WOW32_TEST_CHECK("retired-unlink", DDEDeletehandle(55, MVDM_HOST_WOW32_TEST_H(155)));
            MVDM_HOST_WOW32_TEST_CHECK("replacement-add", mvdm_host_wow32_test_add(3, 4, 55, 155, WM_DDE_DATA, DDE_PACKET));
            DDERollback16(&conversion, 1, 2);
            MVDM_HOST_WOW32_TEST_CHECK("replacement-guest-kept", mvdm_host_wow32_test_marked[55] && mvdm_host_wow32_test_guest_frees == start+2 && mvdm_host_wow32_test_live_nodes == 1);
            MVDM_HOST_WOW32_TEST_CHECK("replacement-clean", !mvdm_host_wow32_test_live_nodes || DDEDeletehandle(55, MVDM_HOST_WOW32_TEST_H(155)));
            mvdm_host_wow32_test_marked[55] = 0;
            MVDM_HOST_WOW32_TEST_CHECK("retired-native-track", DDETrackhandle(&conversion, 1, 2, 56, MVDM_HOST_WOW32_TEST_H(156), &info));
            MVDM_HOST_WOW32_TEST_CHECK("retired-native-unlink", DDEDeletehandle(56, MVDM_HOST_WOW32_TEST_H(156)));
            MVDM_HOST_WOW32_TEST_CHECK("replacement-native-add", mvdm_host_wow32_test_add(3, 4, 56, 156, WM_DDE_DATA, DDE_PACKET));
            DDERollback32(&conversion, 1, 2);
            MVDM_HOST_WOW32_TEST_CHECK("replacement-native-kept", mvdm_host_wow32_test_marked[56] && mvdm_host_wow32_test_native_frees == native+2 && mvdm_host_wow32_test_live_nodes == 1);
            MVDM_HOST_WOW32_TEST_CHECK("replacement-native-clean", !mvdm_host_wow32_test_live_nodes || DDEDeletehandle(56, MVDM_HOST_WOW32_TEST_H(156)));
            mvdm_host_wow32_test_marked[56] = 0;
            old_native = mvdm_host_wow32_test_native_frees;
            old_guest = mvdm_host_wow32_test_guest_frees;
        }
        MVDM_HOST_WOW32_TEST_CHECK("rollback-peer-add", mvdm_host_wow32_test_add(3, 4, 30, 130, WM_DDE_DATA, DDE_PACKET));
        conversion.Count = 0;
        MVDM_HOST_WOW32_TEST_CHECK("missing-guest", !DDETrackhandle(&conversion, 1, 2, 0, MVDM_HOST_WOW32_TEST_H(131), &info));
        MVDM_HOST_WOW32_TEST_CHECK("missing-native", !DDETrackhandle(&conversion, 1, 2, 30, NULL, &info));
        MVDM_HOST_WOW32_TEST_CHECK("missing-untracked", !conversion.Count && mvdm_host_wow32_test_live_nodes == 1 && mvdm_host_wow32_test_marked[30]);
        MVDM_HOST_WOW32_TEST_CHECK("rollback-track", DDETrackhandle(&conversion, 1, 2, 30, MVDM_HOST_WOW32_TEST_H(131), &info));
        MVDM_HOST_WOW32_TEST_CHECK("rollback-mark-before", mvdm_host_wow32_test_marked[30] && mvdm_host_wow32_test_live_nodes == 2);
        DDERollback32(&conversion, 1, 2);
        MVDM_HOST_WOW32_TEST_CHECK("rollback-peer-retained", DDEFindPair32(3, 4, 30) == MVDM_HOST_WOW32_TEST_H(130));
        MVDM_HOST_WOW32_TEST_CHECK("rollback-peer-mark-retained", mvdm_host_wow32_test_marked[30]);
        MVDM_HOST_WOW32_TEST_CHECK("rollback-new-native-once", mvdm_host_wow32_test_native_frees == old_native + 1 && mvdm_host_wow32_test_last_native == 131);
        MVDM_HOST_WOW32_TEST_CHECK("rollback-peer-cleanup", DDEDeletehandle(30, MVDM_HOST_WOW32_TEST_H(130)) && !mvdm_host_wow32_test_live_nodes);
        mvdm_host_wow32_test_marked[30] = 0;
        conversion.Count = 0;
        info.Msg = WM_DDE_EXECUTE; info.Flags = DDE_PACKET | DDE_EXECUTE_FREE_H16;
        info.h16 = 77;
        MVDM_HOST_WOW32_TEST_CHECK("rollback-execute-track", DDETrackhandle(&conversion, 1, 2, 31, MVDM_HOST_WOW32_TEST_H(132), &info));
        DDERollback32(&conversion, 1, 2);
        MVDM_HOST_WOW32_TEST_CHECK("rollback-execute-alias-freed", mvdm_host_wow32_test_guest_frees == old_guest + 1 && mvdm_host_wow32_test_last_guest == 31);
        MVDM_HOST_WOW32_TEST_CHECK("rollback-execute-native-freed", mvdm_host_wow32_test_native_frees == old_native + 2 && mvdm_host_wow32_test_last_native == 132);
        MVDM_HOST_WOW32_TEST_CHECK("rollback-execute-unmarked", !mvdm_host_wow32_test_marked[31]);
        MVDM_HOST_WOW32_TEST_CHECK("rollback-execute-empty", !phDDEFirst && !mvdm_host_wow32_test_live_nodes && !conversion.Count);
        {
            MSGPARAMEX message;
            unsigned old_packets = mvdm_host_wow32_test_packet_frees;
            memset(&message, 0, sizeof(message));
            message.Parm16.WndProc.hwnd = 1;
            message.Parm16.WndProc.wParam = 2;
            message.Parm16.WndProc.wMsg = WM_DDE_POKE;
            message.lParam = 0x1234;
            message.ddePostPacked = TRUE;
            conversion.Count = 0;
            info.Msg = WM_DDE_POKE; info.Flags = DDE_PACKET;
            MVDM_HOST_WOW32_TEST_CHECK("post-cancel-track", DDETrackhandle(&conversion, 1, 2, 33, MVDM_HOST_WOW32_TEST_H(134), &info));
            /* A successful post transfers both resources even if unthunking unwinds. */
            SetLastError(ERROR_ACCESS_DENIED);
            W32CancelDDEPost(&message, &conversion);
            MVDM_HOST_WOW32_TEST_CHECK("post-transfer-retained", conversion.Count == 1 && mvdm_host_wow32_test_marked[33] &&
                mvdm_host_wow32_test_packet_frees == old_packets && mvdm_host_wow32_test_native_frees == old_native + 2);
            MVDM_HOST_WOW32_TEST_CHECK("post-transfer-error", GetLastError() == ERROR_ACCESS_DENIED);
            message.ddePostConversion = &conversion;
            SetLastError(ERROR_ACCESS_DENIED);
            W32CancelDDEPost(&message, &conversion);
            MVDM_HOST_WOW32_TEST_CHECK("post-cancel-error-preserved", GetLastError() == ERROR_ACCESS_DENIED);
            MVDM_HOST_WOW32_TEST_CHECK("post-cancel-packet-once", mvdm_host_wow32_test_packet_frees == old_packets + 1);
            MVDM_HOST_WOW32_TEST_CHECK("post-cancel-native-once", mvdm_host_wow32_test_native_frees == old_native + 3 && mvdm_host_wow32_test_last_native == 134);
            MVDM_HOST_WOW32_TEST_CHECK("post-cancel-guest-retained", mvdm_host_wow32_test_guest_frees == old_guest + 1 && !mvdm_host_wow32_test_marked[33]);
            /* The post finalizer runs once per frame. No packet belongs to a new, empty frame. */
            {
                MSGPARAMEX empty = {0};
                empty.Parm16.WndProc.wMsg = WM_DDE_POKE;
                empty.lParam = 0x1234;
                W32CancelDDEPost(&empty, &conversion);
            }
            MVDM_HOST_WOW32_TEST_CHECK("post-cancel-no-ownership", mvdm_host_wow32_test_packet_frees == old_packets + 1 && mvdm_host_wow32_test_native_frees == old_native + 3);
            MVDM_HOST_WOW32_TEST_CHECK("post-cancel-empty", !phDDEFirst && !mvdm_host_wow32_test_live_nodes && !conversion.Count);
        }
        {
            static const WORD messages[] = { WM_DDE_POKE, WM_DDE_ADVISE, WM_DDE_DATA };
            unsigned i, mode;
            for (i = 0; i < 3; ++i) for (mode = 0; mode < 3; ++mode) {
                unsigned before_free = mvdm_host_wow32_test_native_frees;
                BOOL nested = messages[i] != WM_DDE_ADVISE;
                info.Msg = messages[i]; info.Flags = 0;
                if (nested)
                    MVDM_HOST_WOW32_TEST_CHECK("packet-child", DDETrackhandle(&conversion, 1, 2, 41, MVDM_HOST_WOW32_TEST_H(141), &info));
                info.Flags = DDE_PACKET;
                mvdm_host_wow32_test_allocation_fail = mode == 1;
                mvdm_host_wow32_test_reject_mark = mode == 2;
                MVDM_HOST_WOW32_TEST_CHECK("packet-result", W16TrackDDEPacket(&conversion, 1, 2, 42, MVDM_HOST_WOW32_TEST_H(142), &info) == (mode == 0));
                mvdm_host_wow32_test_reject_mark = FALSE;
                if (!mode) {
                    MVDM_HOST_WOW32_TEST_CHECK("packet-owned", DDEFindPair32(1, 2, 42) == MVDM_HOST_WOW32_TEST_H(142) && mvdm_host_wow32_test_native_frees == before_free);
                    DDERollback32(&conversion, 1, 2);
                }
                MVDM_HOST_WOW32_TEST_CHECK("packet-clean", !conversion.Count && !mvdm_host_wow32_test_live_nodes && !mvdm_host_wow32_test_marked[41] && !mvdm_host_wow32_test_marked[42]);
                MVDM_HOST_WOW32_TEST_CHECK("packet-frees", mvdm_host_wow32_test_native_frees == before_free + 1 + nested &&
                    mvdm_host_wow32_test_last_native == (nested && !mode ? 141u : 142u));
            }
        }
    }
#endif
    mvdm_host_wow32_test_nested_initiators();
    mvdm_host_wow32_test_receive_packets();
    printf("DDE_ALIAS cases=%u errors=%u nodes=%u guest_proof=0 transport_proof=0\n",
        mvdm_host_wow32_test_cases, mvdm_host_wow32_test_failures, mvdm_host_wow32_test_live_nodes);
    return mvdm_host_wow32_test_failures ? 1 : 0;
}
