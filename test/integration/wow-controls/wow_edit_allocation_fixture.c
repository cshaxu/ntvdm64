#define WOW_ORIGINAL_EDIT_CLIENT
#include "control-client/precomp.h"
#include <stdio.h>

/* Exercise EditWndProcWorker's actual host allocation fragment. Substitute
 * only the HWND owner, failure injection and the publication boundary. */
static unsigned errors, published, cleaned, destroyed;
static BOOL fail;
#define CHECK(x) do { if (!(x)) { ++errors; printf("FAIL line=%d\n", __LINE__); } } while (0)
#undef NtUserSetWindowLongPtr
#undef NtUserSetWindowFNID
#undef NtUserDestroyWindow
#undef UserLocalAlloc
#define NtUserSetWindowLongPtr(w,i,v,a) (published++, ((PEDITWND)pwnd)->ped = (PED)(v))
#define NtUserSetWindowFNID(w,f) CHECK((f) == FNID_CLEANEDUP_BIT && ++cleaned == 1)
#define NtUserDestroyWindow(w) CHECK(cleaned == 1 && ++destroyed == 1)
#define UserLocalAlloc(flags,n) (fail ? NULL : HeapAlloc(GetProcessHeap(), flags, n))

static BOOL allocate(PWND pwnd)
{
    PED ped;
#include "edit-allocate.inc"
    return TRUE;
}

int __cdecl main(void)
{
    EDITWND windows[5] = {0};
    ED zero;
    unsigned i, j;
    ZeroMemory(&zero, sizeof(zero));
    fail = TRUE;
    CHECK(!allocate(&windows[0].wnd));
    CHECK(!windows[0].ped && cleaned == 1 && destroyed == 1 && !published);
    fail = FALSE;
    for (i = 0; i < ARRAYSIZE(windows); ++i) {
        PWND window = &windows[i].wnd;
        PED entry;
        CHECK(allocate(window));
        entry = windows[i].ped;
        if (!entry) return 3;
        zero.pwnd = window;
        CHECK(!memcmp(entry, &zero, sizeof(ED)));
        CHECK(allocate(window) && entry == windows[i].ped && published == i + 1);
        for (j = 0; j < i; ++j) CHECK(windows[j].ped != entry);
    }
    for (i = 0; i < ARRAYSIZE(windows); ++i) CHECK(UserLocalFree(windows[i].ped));
    printf("WOW_EDIT_ALLOCATION errors=%u published=%u\n", errors, published);
    return errors ? 3 : 0;
}
