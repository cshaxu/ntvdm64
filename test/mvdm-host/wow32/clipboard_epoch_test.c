#include <windows.h>
#include <stdio.h>

static DWORD sequence, owner_pid, clears;
static BOOL locked, native_accept = TRUE, reenter;
static unsigned failures, assertions;
#define CHECK(x) do { ++assertions; if (!(x)) { ++failures; \
    printf("failed line %d: %s\n", __LINE__, #x); } } while (0)

DWORD WINAPI epoch_sequence(void) { CHECK(locked); return sequence; }
HWND WINAPI epoch_owner(void) { CHECK(locked); return (HWND)1; }
DWORD WINAPI epoch_owner_pid(HWND window, LPDWORD pid)
{
    (void)window;
    CHECK(locked);
    *pid = owner_pid;
    return 1;
}
DWORD WINAPI epoch_current_pid(void) { return 100; }
#include "compat/include/wow_clipboard_epoch.h"
void WINAPI W32EmptyClipboard(void)
{
    CHECK(locked);
    ++clears;
    if (reenter) {
        reenter = FALSE;
        ++sequence;
        wow_clipboard_opened(W32EmptyClipboard);
    }
}
static HWND opened, viewer, next;
static unsigned calls;
static BOOL WINAPI fixture_open(HWND hwnd)
{
    opened = hwnd; ++calls;
    if (native_accept) locked = TRUE;
    return native_accept;
}
static BOOL WINAPI fixture_close(void) { locked = FALSE; return TRUE; }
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
static HWND WINAPI fixture_set(HWND window)
{
    ++calls;
    opened = window;
    return viewer;
}
static BOOL WINAPI fixture_chain(HWND window, HWND successor)
{
    ++calls;
    opened = window;
    next = successor;
    return 7;
}
#define HWND32(value) ((HANDLE)(INT_PTR)(SHORT)(value))
#define GETHWND16(value) LOWORD(value)
#define ChangeClipboardChain fixture_chain
#define GetClipboardViewer() viewer
#define SetClipboardViewer fixture_set
#undef GetClipboardOwner
#define GetClipboardOwner() viewer
#define FASTCALL
#define GETARGPTR(frame,size,arg) ((arg)=(frame))
#define FREEARGPTR(arg) ((void)(arg))
#define GETBOOL16(value) (value)
#define RETURN(value) return (value)
#define OpenClipboard fixture_open
#define CloseClipboard fixture_close
#include "selected-clipboard-open-close.inc"

static void cycle(void)
{
    OPENCLIPBOARD16 arg = {0};
    CHECK(WU32OpenClipboard(&arg));
    CHECK(WU32CloseClipboard(NULL));
}
int main(void)
{
    OPENCLIPBOARD16 arg = {0};
    sequence = 42; owner_pid = 200;
    cycle(); CHECK(clears == 1);
    cycle(); CHECK(clears == 1);
    /* Same process: Win16 handles remain valid across tasks and formats. */
    ++sequence; owner_pid = 100;
    cycle(); CHECK(clears == 1);
    /* Writer after unlock: the next successful open retires the old cache. */
    ++sequence; owner_pid = 200;
    cycle(); CHECK(clears == 2);
    /* Failed open must not read sequence, change association or clear cache. */
    ++sequence; native_accept = FALSE;
    CHECK(!WU32OpenClipboard(&arg)); CHECK(!locked); CHECK(clears == 2);
    native_accept = TRUE;
    cycle(); CHECK(clears == 3);
    /* No owner uses original empty-client semantics after a serial change. */
    ++sequence; owner_pid = 0;
    cycle(); CHECK(clears == 4);
    /* Original serial publication precedes the potentially reentrant clear. */
    ++sequence; owner_pid = 200; reenter = TRUE;
    cycle(); CHECK(clears == 6);
    cycle(); CHECK(clears == 6);
    calls = 0;
    arg.f1 = 0x9999;
    CHECK(!WU32OpenClipboard(&arg) && !locked && !calls);
    CHECK(!WU32SetClipboardViewer(&arg) && !calls);
    CHECK(!WU32ChangeClipboardChain(&arg) && !calls);
    arg.f1 = 0x8123;
    arg.f2 = 0x9999;
    CHECK(!WU32ChangeClipboardChain(&arg) && !calls);
    arg.f2 = 0;
    CHECK(WU32ChangeClipboardChain(&arg) == 7 && opened == (HWND)0x12348123 && !next);
    arg.f2 = 0x8123;
    CHECK(WU32ChangeClipboardChain(&arg) == 7 && next == (HWND)0x12348123);
    viewer = (HWND)0x12348123;
    CHECK(WU32OpenClipboard(&arg) && opened == viewer);
    CHECK(WU32CloseClipboard(NULL));
    CHECK(WU32GetClipboardOwner(NULL) == 0x8123);
    CHECK(WU32GetClipboardViewer(NULL) == 0x8123);
    CHECK(WU32SetClipboardViewer(&arg) == 0x8123 && opened == viewer);
    viewer = (HWND)0x43218123;
    CHECK(!WU32GetClipboardOwner(NULL));
    CHECK(!WU32GetClipboardViewer(NULL));
    CHECK(!WU32SetClipboardViewer(&arg));
    printf("clipboard-open assertions=%u failures=%u clears=%lu\n",
        assertions, failures, clears);
    return failures ? 1 : 0;
}
