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
#define malloc_w fixture_malloc
#define free_w fixture_free
#define CallBack16 fixture_callback
#define GlobalLock16 fixture_lock16
#define GlobalUnlockFree16 fixture_free16
#define GlobalFree fixture_native_free
#define DeleteMetaFile fixture_delete_meta
#define UnpackDDElParam fixture_unpack
#define FreeDDElParam fixture_free_packet
#define WI32DDEInitiate fixture_initiating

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
static unsigned failures, cases, live_nodes, marks, unmarks;
static unsigned native_frees, guest_frees, meta_frees;
static unsigned allocation_fail, last_guest, last_native;
static BOOL reject_mark;
static HAND16 observe_unmark;
static unsigned visible_at_unmark;
static HAND16 reenter_guest, released_drop;
static BYTE marked[65536];
static UINT packet_low, packet_high;
static unsigned packet_frees;
static BOOL initiating, fThunkDDEmsg = TRUE;

static BOOL DDEDeletehandle(HAND16, HANDLE);
#ifdef FIXTURE_CONVERSION
static BOOL DDEAddhandle(HAND16, HAND16, HAND16, HANDLE, PDDEINFO);
#endif
static BOOL W32DdeFreeHandle16(HAND16);
static BOOL W32DDEFreeGlobalMem32(HANDLE);
#include "dde_alias_mark_prototype.h"
static VOID W32UnMarkDDEHandle(HAND16);
static BOOL FASTCALL WM32DDEAck(LPWM32MSGPARAMEX);

static void *fixture_malloc(size_t bytes)
{
    void *p;
    if (allocation_fail) { --allocation_fail; return NULL; }
    p = malloc(bytes);
    if (p) ++live_nodes;
    return p;
}

static void fixture_free(void *p)
{
    if (p) {
        --live_nodes;
        free(p);
    }
}

static BOOL fixture_callback(unsigned type, PARM16 *parm,
    DWORD unused, VPVOID *result)
{
    (void)unused;
    if (type != RET_WOWDDEFREEHANDLE) ++failures;
    if (parm->WndProc.wMsg && reject_mark) return FALSE;
    marked[parm->WndProc.wParam] = (BYTE)(parm->WndProc.wMsg != 0);
    if (parm->WndProc.wMsg) ++marks; else ++unmarks;
    /* Both unchanged guest SetDdeHandleFlag implementations return AX0 on
     * normal completion. CallBack16's BOOL, not this payload, is success. */
    *result = 0;
    if (!parm->WndProc.wMsg && observe_unmark == parm->WndProc.wParam) {
        PHDDE node;
        for (node = phDDEFirst; node; node = node->pDDENext)
            if (node->hMem16 == observe_unmark) ++visible_at_unmark;
    }
    if (!parm->WndProc.wMsg && reenter_guest) {
        HAND16 key = reenter_guest;
        reenter_guest = 0;
        W32DdeFreeHandle16(key);
    }
    return TRUE;
}

static VPVOID fixture_lock16(HAND16 handle, void *size)
{
    (void)size;
    return handle;
}

static HAND16 fixture_free16(VPVOID pointer)
{
    HAND16 key = (HAND16)pointer;
    if (marked[key]) ++failures; /* Original free must clear its arena hook. */
    ++guest_frees;
    last_guest = key;
    return 0;
}

static HGLOBAL fixture_native_free(HGLOBAL handle)
{
    /* Observed modern BASE contract: notify before free, FALSE vetoes it. */
    if (W32DDEFreeGlobalMem32(handle)) {
        ++native_frees;
        last_native = (unsigned)(ULONG_PTR)handle;
    }
    return NULL;
}

static BOOL fixture_delete_meta(HMETAFILE handle)
{
    ++meta_frees;
    last_native = (unsigned)(ULONG_PTR)handle;
    return TRUE;
}

static BOOL fixture_unpack(UINT message, LPARAM packed, PUINT low, PUINT high)
{
    (void)message; (void)packed;
    *low = packet_low; *high = packet_high;
    return TRUE;
}

static BOOL fixture_free_packet(UINT message, LPARAM packed)
{
    (void)message; (void)packed; ++packet_frees;
    SetLastError(ERROR_INVALID_HANDLE);
    return TRUE;
}

static BOOL fixture_initiating(HAND16 window)
{
    (void)window;
    return initiating;
}

/* XP unknown-handle cleanup is delegated to the shell drop provider.
 * Record that delegation; unselected allocation services fail closed. */
static VOID FindAndReleaseHDrop16(HAND16 handle)
{
    released_drop = handle;
}
static BYTE payload16[16];
static BOOL receiving, reject_buffer;
static unsigned copies, unlocks;
static VPVOID GlobalAllocLock16(UINT flags, DWORD bytes, HAND16 *handle)
{
    if (!receiving || flags != GMEM_DDESHARE || bytes > sizeof(payload16)) {
        ++failures;
        return 0;
    }
    if (reject_buffer) return 0;
    ++copies;
    *handle = 73;
    return (VPVOID)payload16;
}
static BOOL GlobalUnlock16(HAND16 handle)
{
    if (!receiving || handle != 73) ++failures;
    ++unlocks;
    return FALSE;
}
/* Bodies remain externally linked exactly as extracted; previous prototypes
 * carry internal linkage in this single translation-unit fixture. */
#include "dde_alias_exact_bodies.h"

#define H(value) ((HANDLE)(ULONG_PTR)(value))
#define CHECK(name, condition) do { ++cases; if (!(condition)) { \
    ++failures; printf("FAIL %s\n", name); } } while (0)

static BOOL add(HAND16 to, HAND16 from, HAND16 guest, unsigned native,
    WORD message, WORD flags)
{
    DDEINFO info;
    memset(&info, 0, sizeof(info));
    info.Msg = message;
    info.Flags = flags;
    return DDEAddhandle(to, from, guest, H(native), &info);
}

#undef WI32DDEInitiate
#define FULLHWND32(value) ((LONG)(value))
#include "dde_initiate.h"

static void initiate(WM32MSGPARAMEX *out, MSGPARAMEX *in, unsigned direction, BOOL start)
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
static void receive_packets(void)
{
    /* New pair, reused pair, node failure, mark rejection and ADVISE buffer failure. */
    unsigned execute, consume, mode;
    HGLOBAL input = GlobalAlloc(GMEM_FIXED, sizeof(DDEADVISE));
    if (!input) { ++failures; return; }
    memset(input, 0x5a, sizeof(DDEADVISE));
    receiving = TRUE;
    for (execute = 0; execute < 2; ++execute)
        for (consume = 0; consume < 2; ++consume)
            for (mode = 0; mode < (execute ? 4u : 5u); ++mode) {
                WM32MSGPARAMEX m = {0};
                unsigned freed = guest_frees, packets = packet_frees;
                BOOL ok;
                m.fThunk = TRUE;
                m.hwnd = (HWND)1;
                m.uParam = 2;
                m.uMsg = execute ? WM_DDE_EXECUTE : WM_DDE_ADVISE;
                m.lParam = execute ? (LONG)input : 123;
                m.Parm16.WndProc.lParam = m.lParam;
                fThunkDDEmsg = consume;
                packet_low = (UINT)input;
                packet_high = 27;
                copies = unlocks = 0;
                memset(payload16, 0, sizeof(payload16));
                if (mode == 1 && !add(1, 2, 73, (unsigned)input, (WORD)m.uMsg, DDE_PACKET)) ++failures;
                allocation_fail = mode == 2;
                reject_mark = mode == 3;
                reject_buffer = mode == 4;
                ok = execute ? WM32DDEExecute(&m) : WM32DDEAdvise(&m);
                CHECK("receive-result", ok == (mode < 2));
                CHECK("receive-packet", packet_frees == packets + (!execute && consume));
                CHECK("receive-ownership", guest_frees == freed + (mode == 2 || mode == 3) &&
                    live_nodes == (unsigned)(mode < 2) && marked[73] == (mode < 2));
                CHECK("receive-copy", copies == (unsigned)(mode != 1 && mode != 4) && unlocks == copies &&
                    (!copies || !memcmp(payload16, input, sizeof(DDEADVISE))));
                CHECK("receive-alias", DDEFindPair16(1, 2, input) == (mode < 2 ? 73 : 0));
                CHECK("receive-output", !ok || m.Parm16.WndProc.lParam ==
                    (DWORD)(execute ? MAKELONG(0, 73) : MAKELONG(73, 27)));
                if (live_nodes) {
                    DDEDeletehandle(73, input);
                    W32UnMarkDDEHandle(73);
                }
                reject_mark = reject_buffer = FALSE;
                allocation_fail = 0;
            }
    fThunkDDEmsg = TRUE;
    receiving = FALSE;
    GlobalFree(input);
}

static void nested_initiators(void)
{
    unsigned outer, inner, missing;
    for (outer = 0; outer < 2; ++outer) for (inner = 0; inner < 2; ++inner)
        for (missing = 0; missing < 2; ++missing) {
            WM32MSGPARAMEX a = {0}, b = {0};
            MSGPARAMEX x = {0}, y = {0};
            initiate(&a, &x, outer, TRUE);
            allocation_fail = missing;
            initiate(&b, &y, inner, TRUE);
            CHECK("initiator-acquire", live_nodes == 2 - missing);
            initiate(&b, &y, inner, FALSE);
            CHECK("initiator-parent", live_nodes == 1 && WI32DDEInitiate(44));
            initiate(&a, &x, outer, FALSE);
            CHECK("initiator-end", !live_nodes && !WI32DDEInitiate(44));
        }
}

int __cdecl main(void)
{
    unsigned before;
    CHECK("empty-find16", !DDEFindPair16(1, 2, H(101)));
    CHECK("empty-find32", !DDEFindPair32(1, 2, 1));
    CHECK("empty-node16", !DDEFindNode16(1));
    CHECK("empty-node32", !DDEFindNode32(H(101)));
    CHECK("empty-ack", !DDEFindAckNode(1, 2, H(101)));
    CHECK("null-guest-rejected", !add(1, 2, 0, 101, WM_DDE_DATA, DDE_PACKET));
    CHECK("null-native-rejected", !add(1, 2, 1, 0, WM_DDE_DATA, DDE_PACKET));
    allocation_fail = 1;
    CHECK("node-oom-rejected", !add(1, 2, 1, 101, WM_DDE_DATA, DDE_PACKET));
    CHECK("node-oom-no-publication", !phDDEFirst && !live_nodes && !marks);
    reject_mark = TRUE;
    CHECK("mark-reject-unpublished", !add(1, 2, 7, 107, WM_DDE_DATA, DDE_PACKET));
    reject_mark = FALSE;
    CHECK("mark-reject-baseline-cleanup", !phDDEFirst || DDEDeletehandle(7, H(107)));
    CHECK("mark-reject-no-mark", !marked[7]);

    CHECK("add-tail", add(1, 2, 1, 101, WM_DDE_DATA, DDE_PACKET));
    CHECK("add-middle", add(3, 4, 2, 102, WM_DDE_POKE, DDE_PACKET));
    CHECK("add-head", add(5, 6, 3, 103, WM_DDE_ADVISE, DDE_PACKET));
    CHECK("mark-zero-is-success", marks == 3 && live_nodes == 3);
    CHECK("pair16-correct", DDEFindPair16(3, 4, H(102)) == 2);
    CHECK("pair16-peer-isolation", !DDEFindPair16(4, 3, H(102)));
    CHECK("pair32-correct", DDEFindPair32(3, 4, 2) == H(102));
    CHECK("pair32-peer-isolation", !DDEFindPair32(4, 3, 2));
    CHECK("find-node16", DDEFindNode16(2) == phDDEFirst->pDDENext);
    CHECK("find-node32", DDEFindNode32(H(102)) == phDDEFirst->pDDENext);
    CHECK("find-ack", DDEFindAckNode(3, 4, H(102)) == phDDEFirst->pDDENext);
    CHECK("ack-peer-isolation", !DDEFindAckNode(4, 3, H(102)));
    CHECK("missing-pair-false", !DDEDeletehandle(2, H(999)) && live_nodes == 3);
    CHECK("delete-middle", DDEDeletehandle(2, H(102)) && live_nodes == 2);
    CHECK("delete-tail", DDEDeletehandle(1, H(101)) && live_nodes == 1);
    CHECK("delete-head", DDEDeletehandle(3, H(103)) && !phDDEFirst && !live_nodes);
    /* Removing an alias node alone does not free payloads or clear marks. */
    CHECK("node-only-removal", native_frees == 0 && guest_frees == 0 && unmarks == 0);
    memset(marked, 0, sizeof(marked));

    before = native_frees;
    CHECK("guest-free-add", add(1, 2, 11, 111, WM_DDE_DATA, DDE_PACKET));
    CHECK("guest-free-notification", W32DdeFreeHandle16(11));
    CHECK("guest-free-native-once", native_frees == before + 1 && last_native == 111);
    CHECK("guest-free-node-removed", !phDDEFirst && !live_nodes);
    CHECK("guest-free-does-not-free-guest", guest_frees == 0);
    marked[11] = 0; /* Actual guest allocator completes its own free. */

    before = guest_frees;
    CHECK("native-free-add1", add(1, 2, 12, 112, WM_DDE_DATA, DDE_PACKET));
    CHECK("native-free-add2", add(3, 4, 13, 112, WM_DDE_DATA, DDE_PACKET));
    CHECK("native-free-allows-free", W32DDEFreeGlobalMem32(H(112)));
    CHECK("native-free-both-aliases", guest_frees == before + 2 && last_guest == 12);
    CHECK("native-free-unmarked", !marked[12] && !marked[13]);
    CHECK("native-free-list-empty", !phDDEFirst && !live_nodes);

    before = native_frees;
    CHECK("execute-add", add(1, 2, 14, 114, WM_DDE_EXECUTE, DDE_PACKET));
    CHECK("execute-guest-veto", !W32DdeFreeHandle16(14));
    CHECK("execute-retains-alias", DDEFindNode16(14) != NULL && live_nodes == 1);
    CHECK("execute-records-late-free", (DDEFindNode16(14)->DdeFlags & DDE_EXECUTE_FREE_MEM) != 0);
    CHECK("execute-not-freed-early", native_frees == before);
    /* ACK behavior is a separate exact converter obligation, not simulated
     * here. Exercise native eventual release, not a claimed ACK roundtrip. */
    CHECK("execute-native-final-release", W32DDEFreeGlobalMem32(H(114)));
    CHECK("execute-final-empty", !live_nodes && !phDDEFirst && !marked[14]);

    before = meta_frees;
    CHECK("meta-add", add(1, 2, 15, 115, WM_DDE_DATA, DDE_METAFILE));
    CHECK("meta-native-veto", !W32DDEFreeGlobalMem32(H(115)));
    CHECK("meta-delete-not-global", meta_frees == before + 1 && last_native == 115);
    CHECK("meta-final-empty", !live_nodes && !phDDEFirst && !marked[15]);
    before = meta_frees;
    CHECK("meta-guest-add", add(1, 2, 16, 116, WM_DDE_DATA, DDE_METAFILE));
    CHECK("meta-guest-allows-free", W32DdeFreeHandle16(16));
    CHECK("meta-guest-delete", meta_frees == before + 1 && !phDDEFirst && !live_nodes);
    marked[16] = 0;

    /* Real original callbacks may reenter. Remove an unrelated alias while
     * native retirement is in progress; it must not be skipped or freed twice. */
    before = native_frees;
    CHECK("reentry-add-other", add(1, 2, 17, 117, WM_DDE_DATA, DDE_PACKET));
    CHECK("reentry-add-target", add(3, 4, 18, 118, WM_DDE_DATA, DDE_PACKET));
    reenter_guest = 17;
    CHECK("reentry-native-free", W32DDEFreeGlobalMem32(H(118)));
    CHECK("reentry-other-once", native_frees == before + 1 && last_native == 117);
    CHECK("reentry-target-once", last_guest == 18 && !marked[18]);
    CHECK("reentry-list-empty", !phDDEFirst && !live_nodes);
    marked[17] = 0;
    CHECK("unknown-guest-free", W32DdeFreeHandle16(99) && released_drop == 99);
    CHECK("unknown-native-free", W32DDEFreeGlobalMem32(H(199)));
    CHECK("null-native-veto", !W32DDEFreeGlobalMem32(NULL));
    /* Complete original ACK body, with only packing/window/guest services
     * doubled. HDDE remains the same original list used above. */
    {
        WM32MSGPARAMEX ack;
        unsigned mode;
        for (mode = 0; mode < 3; ++mode) {
            unsigned old_native = native_frees, old_guest = guest_frees;
            memset(&ack, 0, sizeof(ack));
            ack.hwnd = (HWND)1; ack.uParam = 2; ack.uMsg = WM_DDE_ACK;
            ack.fThunk = TRUE; ack.fFree = TRUE;
            packet_low = 0x8000; packet_high = 0x10072;
            CHECK("ack-add", add(2, 1, 20, packet_high, WM_DDE_EXECUTE,
                DDE_PACKET | (mode == 1 ? DDE_EXECUTE_FREE_MEM :
                    mode == 2 ? DDE_EXECUTE_FREE_H16 : 0)));
            phDDEFirst->h16 = 77;
            CHECK("ack-convert", WM32DDEAck(&ack));
            CHECK("ack-result", LOWORD(ack.Parm16.WndProc.lParam) == 0x8000 &&
                HIWORD(ack.Parm16.WndProc.lParam) == (mode == 2 ? 77 : 20));
            CHECK("ack-release-policy", native_frees == old_native + 1 &&
                guest_frees == old_guest + (mode ? 1 : 0) &&
                !live_nodes && !phDDEFirst);
            marked[20] = 0;
        }
        /* SetDdeHandleFlag clears the guest arena bit; it does not retire
         * the host alias. The three real ACK release policies are above. */
        CHECK("ack-wrapper-release", packet_frees == 3);
    }
#ifdef FIXTURE_CONVERSION
    /* Candidate-only exact original conversion bodies. A failed conversion
     * must not clear a mark still owned by an independent association, and
     * an EXECUTE compatibility alias is owned by the conversion. These are
     * deterministic service-double checks, not actual guest/post evidence. */
    {
        DDECONVERSION conversion;
        DDEINFO info;
        unsigned old_native = native_frees, old_guest = guest_frees;
        memset(&info, 0, sizeof(info));
        info.Msg = WM_DDE_DATA; info.Flags = DDE_PACKET;
        {
            unsigned start = guest_frees, native = native_frees, meta = meta_frees;
            CHECK("three-compact-entries", sizeof(DDECONVERSIONPAIR) == 8 && sizeof(conversion) == 28);
            conversion.Count = 0;
            CHECK("guest-child", DDETrackhandle(&conversion, 1, 2, 50, H(150), &info));
            CHECK("guest-second", DDETrackhandle(&conversion, 1, 2, 51, H(151), &info));
            observe_unmark = 51;
            DDERollback16(&conversion, 1, 2);
            observe_unmark = 0;
            CHECK("detached-before-unmark", !visible_at_unmark);
            CHECK("guest-only", !conversion.Count && !live_nodes && guest_frees == start+2 && last_guest==50 && native_frees==native);
            CHECK("guest-marks", !marked[50] && !marked[51]);
            info.Flags = DDE_METAFILE;
            CHECK("native-meta", DDETrackhandle(&conversion, 1, 2, 52, H(152), &info));
            info.Flags = DDE_PACKET;
            CHECK("native-packet", DDETrackhandle(&conversion, 1, 2, 53, H(153), &info));
            CHECK("native-container", DDETrackhandle(&conversion, 1, 2, 54, H(154), &info));
            DDERollback32(&conversion, 1, 2);
            CHECK("native-only", !conversion.Count && !live_nodes && native_frees==native+2 && meta_frees==meta+1 && last_native==152 && guest_frees==start+2);
            CHECK("native-marks", !marked[52] && !marked[53] && !marked[54]);
            /* Both numbers can be reused by a different window pair. */
            CHECK("retired-track", DDETrackhandle(&conversion, 1, 2, 55, H(155), &info));
            CHECK("retired-unlink", DDEDeletehandle(55, H(155)));
            CHECK("replacement-add", add(3, 4, 55, 155, WM_DDE_DATA, DDE_PACKET));
            DDERollback16(&conversion, 1, 2);
            CHECK("replacement-guest-kept", marked[55] && guest_frees == start+2 && live_nodes == 1);
            CHECK("replacement-clean", !live_nodes || DDEDeletehandle(55, H(155)));
            marked[55] = 0;
            CHECK("retired-native-track", DDETrackhandle(&conversion, 1, 2, 56, H(156), &info));
            CHECK("retired-native-unlink", DDEDeletehandle(56, H(156)));
            CHECK("replacement-native-add", add(3, 4, 56, 156, WM_DDE_DATA, DDE_PACKET));
            DDERollback32(&conversion, 1, 2);
            CHECK("replacement-native-kept", marked[56] && native_frees == native+2 && live_nodes == 1);
            CHECK("replacement-native-clean", !live_nodes || DDEDeletehandle(56, H(156)));
            marked[56] = 0;
            old_native = native_frees;
            old_guest = guest_frees;
        }
        CHECK("rollback-peer-add", add(3, 4, 30, 130, WM_DDE_DATA, DDE_PACKET));
        conversion.Count = 0;
        CHECK("missing-guest", !DDETrackhandle(&conversion, 1, 2, 0, H(131), &info));
        CHECK("missing-native", !DDETrackhandle(&conversion, 1, 2, 30, NULL, &info));
        CHECK("missing-untracked", !conversion.Count && live_nodes == 1 && marked[30]);
        CHECK("rollback-track", DDETrackhandle(&conversion, 1, 2, 30, H(131), &info));
        CHECK("rollback-mark-before", marked[30] && live_nodes == 2);
        DDERollback32(&conversion, 1, 2);
        CHECK("rollback-peer-retained", DDEFindPair32(3, 4, 30) == H(130));
        CHECK("rollback-peer-mark-retained", marked[30]);
        CHECK("rollback-new-native-once", native_frees == old_native + 1 && last_native == 131);
        CHECK("rollback-peer-cleanup", DDEDeletehandle(30, H(130)) && !live_nodes);
        marked[30] = 0;
        conversion.Count = 0;
        info.Msg = WM_DDE_EXECUTE; info.Flags = DDE_PACKET | DDE_EXECUTE_FREE_H16;
        info.h16 = 77;
        CHECK("rollback-execute-track", DDETrackhandle(&conversion, 1, 2, 31, H(132), &info));
        DDERollback32(&conversion, 1, 2);
        CHECK("rollback-execute-alias-freed", guest_frees == old_guest + 1 && last_guest == 31);
        CHECK("rollback-execute-native-freed", native_frees == old_native + 2 && last_native == 132);
        CHECK("rollback-execute-unmarked", !marked[31]);
        CHECK("rollback-execute-empty", !phDDEFirst && !live_nodes && !conversion.Count);
        {
            MSGPARAMEX message;
            unsigned old_packets = packet_frees;
            memset(&message, 0, sizeof(message));
            message.Parm16.WndProc.hwnd = 1;
            message.Parm16.WndProc.wParam = 2;
            message.Parm16.WndProc.wMsg = WM_DDE_POKE;
            message.lParam = 0x1234;
            message.ddePostPacked = TRUE;
            conversion.Count = 0;
            info.Msg = WM_DDE_POKE; info.Flags = DDE_PACKET;
            CHECK("post-cancel-track", DDETrackhandle(&conversion, 1, 2, 33, H(134), &info));
            /* A successful post transfers both resources even if unthunking unwinds. */
            SetLastError(ERROR_ACCESS_DENIED);
            W32CancelDDEPost(&message, &conversion);
            CHECK("post-transfer-retained", conversion.Count == 1 && marked[33] &&
                packet_frees == old_packets && native_frees == old_native + 2);
            CHECK("post-transfer-error", GetLastError() == ERROR_ACCESS_DENIED);
            message.ddePostConversion = &conversion;
            SetLastError(ERROR_ACCESS_DENIED);
            W32CancelDDEPost(&message, &conversion);
            CHECK("post-cancel-error-preserved", GetLastError() == ERROR_ACCESS_DENIED);
            CHECK("post-cancel-packet-once", packet_frees == old_packets + 1);
            CHECK("post-cancel-native-once", native_frees == old_native + 3 && last_native == 134);
            CHECK("post-cancel-guest-retained", guest_frees == old_guest + 1 && !marked[33]);
            /* The post finalizer runs once per frame. No packet belongs to a new, empty frame. */
            {
                MSGPARAMEX empty = {0};
                empty.Parm16.WndProc.wMsg = WM_DDE_POKE;
                empty.lParam = 0x1234;
                W32CancelDDEPost(&empty, &conversion);
            }
            CHECK("post-cancel-no-ownership", packet_frees == old_packets + 1 && native_frees == old_native + 3);
            CHECK("post-cancel-empty", !phDDEFirst && !live_nodes && !conversion.Count);
        }
        {
            static const WORD messages[] = { WM_DDE_POKE, WM_DDE_ADVISE, WM_DDE_DATA };
            unsigned i, mode;
            for (i = 0; i < 3; ++i) for (mode = 0; mode < 3; ++mode) {
                unsigned before_free = native_frees;
                BOOL nested = messages[i] != WM_DDE_ADVISE;
                info.Msg = messages[i]; info.Flags = 0;
                if (nested)
                    CHECK("packet-child", DDETrackhandle(&conversion, 1, 2, 41, H(141), &info));
                info.Flags = DDE_PACKET;
                allocation_fail = mode == 1;
                reject_mark = mode == 2;
                CHECK("packet-result", W16TrackDDEPacket(&conversion, 1, 2, 42, H(142), &info) == (mode == 0));
                reject_mark = FALSE;
                if (!mode) {
                    CHECK("packet-owned", DDEFindPair32(1, 2, 42) == H(142) && native_frees == before_free);
                    DDERollback32(&conversion, 1, 2);
                }
                CHECK("packet-clean", !conversion.Count && !live_nodes && !marked[41] && !marked[42]);
                CHECK("packet-frees", native_frees == before_free + 1 + nested &&
                    last_native == (nested && !mode ? 141u : 142u));
            }
        }
    }
#endif
    nested_initiators();
    receive_packets();
    printf("DDE_ALIAS cases=%u errors=%u nodes=%u guest_proof=0 transport_proof=0\n",
        cases, failures, live_nodes);
    return failures ? 1 : 0;
}
