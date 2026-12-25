#include <windows.h>
#include <stdio.h>

static DWORD mvdm_host_wow32_test_sequence, mvdm_host_wow32_test_owner_pid, mvdm_host_wow32_test_clears;
static BOOL mvdm_host_wow32_test_locked, mvdm_host_wow32_test_native_accept = TRUE, mvdm_host_wow32_test_reenter;
static unsigned mvdm_host_wow32_test_failures, mvdm_host_wow32_test_assertions;
#define MVDM_HOST_WOW32_TEST_CHECK(x) do { ++mvdm_host_wow32_test_assertions; if (!(x)) { ++mvdm_host_wow32_test_failures; \
    printf("failed line %d: %s\n", __LINE__, #x); } } while (0)

DWORD WINAPI epoch_sequence(void) { MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_locked); return mvdm_host_wow32_test_sequence; }
HWND WINAPI epoch_owner(void) { MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_locked); return (HWND)1; }
DWORD WINAPI epoch_owner_pid(HWND window, LPDWORD pid)
{
    (void)window;
    MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_locked);
    *pid = mvdm_host_wow32_test_owner_pid;
    return 1;
}
DWORD WINAPI epoch_current_pid(void) { return 100; }
#include "compat/include/wow_clipboard_epoch.h"
void WINAPI W32EmptyClipboard(void)
{
    MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_locked);
    ++mvdm_host_wow32_test_clears;
    if (mvdm_host_wow32_test_reenter) {
        mvdm_host_wow32_test_reenter = FALSE;
        ++mvdm_host_wow32_test_sequence;
        wow_clipboard_opened(W32EmptyClipboard);
    }
}
static HWND mvdm_host_wow32_test_opened, mvdm_host_wow32_test_viewer, mvdm_host_wow32_test_next;
static unsigned mvdm_host_wow32_test_calls;
static BOOL WINAPI mvdm_host_wow32_test_fixture_open(HWND hwnd)
{
    mvdm_host_wow32_test_opened = hwnd; ++mvdm_host_wow32_test_calls;
    if (mvdm_host_wow32_test_native_accept) mvdm_host_wow32_test_locked = TRUE;
    return mvdm_host_wow32_test_native_accept;
}
static BOOL WINAPI mvdm_host_wow32_test_fixture_close(void) { mvdm_host_wow32_test_locked = FALSE; return TRUE; }
/* Decoded handle carrier only; this fixture does not test guest frame layout. */
typedef struct { WORD f1, f2; } OPENCLIPBOARD16, *POPENCLIPBOARD16,
    *PCHANGECLIPBOARDCHAIN16, *PSETCLIPBOARDVIEWER16;
typedef OPENCLIPBOARD16 *PVDMFRAME;
static HWND wow_user_window_public_handle(HWND guest)
{
    return LOWORD(guest) == 0x8123 ? (HWND)0x12348123 : NULL;
}
static HWND wow_user_window_public_guest_handle(HWND native)
{
    return native == (HWND)0x12348123 ? (HWND)0x8123 : NULL;
}
static HWND WINAPI mvdm_host_wow32_test_fixture_set(HWND window)
{
    ++mvdm_host_wow32_test_calls;
    mvdm_host_wow32_test_opened = window;
    return mvdm_host_wow32_test_viewer;
}
static BOOL WINAPI mvdm_host_wow32_test_fixture_chain(HWND window, HWND successor)
{
    ++mvdm_host_wow32_test_calls;
    mvdm_host_wow32_test_opened = window;
    mvdm_host_wow32_test_next = successor;
    return 7;
}
#define HWND32(value) ((HANDLE)(INT_PTR)(SHORT)(value))
#define GETHWND16(value) LOWORD(value)
#define ChangeClipboardChain mvdm_host_wow32_test_fixture_chain
#define GetClipboardViewer() mvdm_host_wow32_test_viewer
#define SetClipboardViewer mvdm_host_wow32_test_fixture_set
#undef GetClipboardOwner
#define GetClipboardOwner() mvdm_host_wow32_test_viewer
#define FASTCALL
#define GETARGPTR(frame,size,arg) ((arg)=(frame))
#define FREEARGPTR(arg) ((void)(arg))
#define GETBOOL16(value) (value)
#define RETURN(value) return (value)
#define OpenClipboard mvdm_host_wow32_test_fixture_open
#define CloseClipboard mvdm_host_wow32_test_fixture_close
#include "selected-clipboard-open-close.inc"

static void mvdm_host_wow32_test_cycle(void)
{
    OPENCLIPBOARD16 arg = {0};
    MVDM_HOST_WOW32_TEST_CHECK(WU32OpenClipboard(&arg));
    MVDM_HOST_WOW32_TEST_CHECK(WU32CloseClipboard(NULL));
}
int main(void)
{
    OPENCLIPBOARD16 arg = {0};
    mvdm_host_wow32_test_sequence = 42; mvdm_host_wow32_test_owner_pid = 200;
    mvdm_host_wow32_test_cycle(); MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_clears == 1);
    mvdm_host_wow32_test_cycle(); MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_clears == 1);
    /* Same process: Win16 handles remain valid across tasks and formats. */
    ++mvdm_host_wow32_test_sequence; mvdm_host_wow32_test_owner_pid = 100;
    mvdm_host_wow32_test_cycle(); MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_clears == 1);
    /* Writer after unlock: the next successful open retires the old cache. */
    ++mvdm_host_wow32_test_sequence; mvdm_host_wow32_test_owner_pid = 200;
    mvdm_host_wow32_test_cycle(); MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_clears == 2);
    /* Failed open must not read sequence, change association or clear cache. */
    ++mvdm_host_wow32_test_sequence; mvdm_host_wow32_test_native_accept = FALSE;
    MVDM_HOST_WOW32_TEST_CHECK(!WU32OpenClipboard(&arg)); MVDM_HOST_WOW32_TEST_CHECK(!mvdm_host_wow32_test_locked); MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_clears == 2);
    mvdm_host_wow32_test_native_accept = TRUE;
    mvdm_host_wow32_test_cycle(); MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_clears == 3);
    /* No owner uses original empty-client semantics after a serial change. */
    ++mvdm_host_wow32_test_sequence; mvdm_host_wow32_test_owner_pid = 0;
    mvdm_host_wow32_test_cycle(); MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_clears == 4);
    /* Original serial publication precedes the potentially reentrant clear. */
    ++mvdm_host_wow32_test_sequence; mvdm_host_wow32_test_owner_pid = 200; mvdm_host_wow32_test_reenter = TRUE;
    mvdm_host_wow32_test_cycle(); MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_clears == 6);
    mvdm_host_wow32_test_cycle(); MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_clears == 6);
    mvdm_host_wow32_test_calls = 0;
    arg.f1 = 0x9999;
    MVDM_HOST_WOW32_TEST_CHECK(!WU32OpenClipboard(&arg) && !mvdm_host_wow32_test_locked && !mvdm_host_wow32_test_calls);
    MVDM_HOST_WOW32_TEST_CHECK(!WU32SetClipboardViewer(&arg) && !mvdm_host_wow32_test_calls);
    MVDM_HOST_WOW32_TEST_CHECK(!WU32ChangeClipboardChain(&arg) && !mvdm_host_wow32_test_calls);
    arg.f1 = 0x8123;
    arg.f2 = 0x9999;
    MVDM_HOST_WOW32_TEST_CHECK(!WU32ChangeClipboardChain(&arg) && !mvdm_host_wow32_test_calls);
    arg.f2 = 0;
    MVDM_HOST_WOW32_TEST_CHECK(WU32ChangeClipboardChain(&arg) == 7 && mvdm_host_wow32_test_opened == (HWND)0x12348123 && !mvdm_host_wow32_test_next);
    arg.f2 = 0x8123;
    MVDM_HOST_WOW32_TEST_CHECK(WU32ChangeClipboardChain(&arg) == 7 && mvdm_host_wow32_test_next == (HWND)0x12348123);
    mvdm_host_wow32_test_viewer = (HWND)0x12348123;
    MVDM_HOST_WOW32_TEST_CHECK(WU32OpenClipboard(&arg) && mvdm_host_wow32_test_opened == mvdm_host_wow32_test_viewer);
    MVDM_HOST_WOW32_TEST_CHECK(WU32CloseClipboard(NULL));
    MVDM_HOST_WOW32_TEST_CHECK(WU32GetClipboardOwner(NULL) == 0x8123);
    MVDM_HOST_WOW32_TEST_CHECK(WU32GetClipboardViewer(NULL) == 0x8123);
    MVDM_HOST_WOW32_TEST_CHECK(WU32SetClipboardViewer(&arg) == 0x8123 && mvdm_host_wow32_test_opened == mvdm_host_wow32_test_viewer);
    mvdm_host_wow32_test_viewer = (HWND)0x43218123;
    MVDM_HOST_WOW32_TEST_CHECK(!WU32GetClipboardOwner(NULL));
    MVDM_HOST_WOW32_TEST_CHECK(!WU32GetClipboardViewer(NULL));
    MVDM_HOST_WOW32_TEST_CHECK(!WU32SetClipboardViewer(&arg));
    printf("clipboard-open assertions=%u failures=%u clears=%lu\n",
        mvdm_host_wow32_test_assertions, mvdm_host_wow32_test_failures, mvdm_host_wow32_test_clears);
    return mvdm_host_wow32_test_failures ? 1 : 0;
}
