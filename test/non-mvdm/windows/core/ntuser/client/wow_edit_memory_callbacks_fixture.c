#include "control-client/precomp.h"
#include "edit-memory-original.inc"
#include <stdio.h>

/* Supplemental argument-boundary fixture. The real W32 callbacks and guest
 * memory remain required by the production EDIT group; these mocks prove
 * only that original macros reach the existing registration unchanged. */
static unsigned failures, calls;
static BYTE text[8];
static BOOL reject;
static HANDLE seen_module;
static unsigned native_word_calls, wow_word_calls;
#define INSTANCE ((HANDLE)(ULONG_PTR)0x45671234)
#define MEMORY ((HLOCAL)(ULONG_PTR)0x56782345)
#define RESIZED ((HLOCAL)(ULONG_PTR)0x56783456)
#define CHECK(x) do { if (!(x)) { ++failures; printf("FAIL line=%d\n", __LINE__); } } while (0)

#define SLCalcXOffsetSpecial(p, dc, pos) (failures++, 0)
#include "edit-caret.inc"
#undef SLCalcXOffsetSpecial

static void exercise_caret(void)
{
    ED edit = {0};
    HDC dc = CreateCompatibleDC(NULL);
    SIZE size;
    edit.hInstance = INSTANCE;
    edit.hText = MEMORY;
    edit.ichScreenStart = 1;
    edit.charOverhang = 2;
    edit.rcFmt.left = 100;
    for (int bytes = 1; bytes <= 2; ++bytes) {
        edit.fAnsi = bytes == 1;
        edit.cbChar = bytes;
        memcpy(text, edit.fAnsi ? (const void *)"iW" : (const void *)L"iW", 2 * bytes);
        CHECK(GetTextExtentPointW(dc, L"i", 1, &size));
        CHECK(SLIchToLeftXPos(&edit, dc, 0) == 98 - size.cx);
        CHECK(SLIchToLeftXPos(&edit, dc, 1) == 100);
        CHECK(GetTextExtentPointW(dc, L"W", 1, &size));
        CHECK(SLIchToLeftXPos(&edit, dc, 2) == 98 + size.cx);
        CHECK(edit.iLockLevel == 0);
    }
    CHECK(DeleteDC(dc));
}

/* Exercise the production paste path without touching the host clipboard. */
#undef USERGLOBALLOCK
#undef USERGLOBALUNLOCK
#define OpenClipboard(window) TRUE
#define GetClipboardData(format) ((HANDLE)((format) == CF_TEXT ? (void *)"a\nb\rx" : (void *)L"a\nb\rx"))
#define GlobalFlags(data) 0
#define USERGLOBALLOCK(data, p) ((p) = (LPSTR)(data))
#define USERGLOBALUNLOCK(data) ((void)0)
#undef NtUserCloseClipboard
#define NtUserCloseClipboard() ((void)0)
#define SLInsertText(edit, p, length) (length)
#include "edit-paste.inc"
#undef OpenClipboard
#undef GetClipboardData
#undef GlobalFlags
#undef USERGLOBALLOCK
#undef USERGLOBALUNLOCK
#undef NtUserCloseClipboard
#undef SLInsertText

static int CALLBACK native_word_break(LPSTR buffer, int start, int count, int action)
{
    ++calls; ++native_word_calls;
    CHECK(buffer == (LPSTR)text && start == 2 && count == 7 && action == WB_LEFT);
    return -27;
}

static void exercise_original_macros(void)
{
    PVOID pointer = NULL;
    EDITWORDBREAKPROCA native_proc = native_word_break;
    EDITWORDBREAKPROCA wow_proc = (EDITWORDBREAKPROCA)(ULONG_PTR)0xC1234567;
    CHECK(LOCALALLOC(LHND, 123, INSTANCE) == MEMORY);
    CHECK(LOCALREALLOC(MEMORY, 456, LMEM_MOVEABLE, INSTANCE, &pointer) == RESIZED);
    CHECK(pointer == text);
    CHECK(LOCALLOCK(MEMORY, INSTANCE) == text);
    CHECK(LOCALUNLOCK(MEMORY, INSTANCE));
    CHECK(LOCALSIZE(MEMORY, INSTANCE) == 789);
    CHECK(LOCALFREE(MEMORY, INSTANCE) == NULL);
    reject = TRUE;
    CHECK(LOCALALLOC(LHND, 123, INSTANCE) == NULL);
    CHECK(LOCALREALLOC(MEMORY, 456, LMEM_MOVEABLE, INSTANCE, NULL) == NULL);
    CHECK(LOCALLOCK(MEMORY, INSTANCE) == NULL);
    CHECK(!LOCALUNLOCK(MEMORY, INSTANCE));
    CHECK(LOCALSIZE(MEMORY, INSTANCE) == 0);
    CHECK(LOCALFREE(MEMORY, INSTANCE) == MEMORY);
    CHECK(GETEXPWINVER(INSTANCE) == 0x1234030a);
    CHECK(seen_module == INSTANCE);
    CHECK(GETEXPWINVER(NULL) == 0x1234030a);
    CHECK(seen_module == GetModuleHandle(NULL));
    CHECK(!IsWOWProc(native_proc));
    if (!IsWOWProc(native_proc)) {
        CHECK(CALLWORDBREAKPROC(native_proc, (LPSTR)text, 2, 7, WB_LEFT) == -27);
        CHECK(native_word_calls == 1 && wow_word_calls == 0);
    }
    CHECK(CALLWORDBREAKPROC(wow_proc, (LPSTR)text, 3, 6, WB_RIGHT) == 31);
    CHECK(native_word_calls == 1 && wow_word_calls == 1);
}

static void exercise_dbcs(void)
{
    ED edit = {0};
    edit.hInstance = INSTANCE;
    edit.hText = MEMORY;
    edit.fAnsi = edit.fDBCS = TRUE;
    edit.dbcsCodePage = 932;
    reject = FALSE;
    /* Index navigation can cross embedded NULs. A1 leads in CP936 only. */
    text[2] = 0x81; text[3] = 0x40;
    text[4] = 0xa1; text[5] = 0x40;
    CHECK(ECNextIch(&edit, (LPSTR)text, 2) == 4);
    CHECK(ECPrevIch(&edit, NULL, 4) == 2 && edit.iLockLevel == 0);
    CHECK(ECPrevIch(&edit, (LPSTR)text, 6) == 5);
    edit.dbcsCodePage = 936;
    CHECK(ECPrevIch(&edit, (LPSTR)text, 6) == 4);
    /* A truncated lead byte keeps XP's backward-step rule. */
    CHECK(ECPrevIch(&edit, (LPSTR)text, 3) == 1);
    text[3] = 0x81;
    CHECK(ECPrevIch(&edit, (LPSTR)text, 4) == 2);
    edit.fAnsi = FALSE;
    CHECK(ECPrevIch(&edit, (LPSTR)text, 6) == 5);
    CHECK(calls == 18);
}

/* The consumer above expands the original variable-name bindings. Below,
 * refer to actual table members without those private consumer macros. */
#undef pfnLocalAlloc
#undef pfnLocalReAlloc
#undef pfnLocalLock
#undef pfnLocalUnlock
#undef pfnLocalSize
#undef pfnLocalFree
#undef pfnGetExpWinVer
#undef pfnWowEditNextWord
#undef pfn16GlobalAlloc
#undef pfn16GlobalFree
#undef pfnWOWTellWOWThehDlg
static PFNWOWHANDLERSIN callbacks;
static unsigned dialog_calls;
const struct tagAPFNWOWHANDLERSIN *WINAPI wow_user_registered_callbacks(void)
{
    return &callbacks;
}
static HLOCAL WINAPI allocate(UINT flags, UINT bytes, HANDLE instance)
{
    ++calls;
    CHECK(flags == LHND && bytes == 123 && instance == INSTANCE);
    return reject ? NULL : MEMORY;
}
static HLOCAL WINAPI reallocate(HLOCAL memory, UINT bytes, UINT flags,
    HANDLE instance, PVOID *pointer)
{
    ++calls;
    CHECK(memory == MEMORY && bytes == 456 && flags == LMEM_MOVEABLE && instance == INSTANCE);
    CHECK(reject ? pointer == NULL : pointer != NULL);
    if (pointer) *pointer = text;
    return reject ? NULL : RESIZED;
}
static LPVOID WINAPI lock_memory(HLOCAL memory, HANDLE instance)
{
    ++calls; CHECK(memory == MEMORY && instance == INSTANCE);
    return reject ? NULL : text;
}
static BOOL WINAPI unlock_memory(HLOCAL memory, HANDLE instance)
{
    ++calls; CHECK(memory == MEMORY && instance == INSTANCE);
    return !reject;
}
static UINT WINAPI size_memory(HLOCAL memory, HANDLE instance)
{
    ++calls; CHECK(memory == MEMORY && instance == INSTANCE);
    return reject ? 0 : 789;
}
static HLOCAL WINAPI free_memory(HLOCAL memory, HANDLE instance)
{
    ++calls; CHECK(memory == MEMORY && instance == INSTANCE);
    return reject ? MEMORY : NULL;
}
static DWORD WINAPI module_version(HANDLE module)
{
    ++calls;
    seen_module = module;
    return 0x1234030a;
}
static int WINAPI wow_word_break(LPSTR buffer, int start, int count, int action,
    DWORD procedure)
{
    ++calls; ++wow_word_calls;
    CHECK(buffer == (LPSTR)text && start == 3 && count == 6 && action == WB_RIGHT);
    CHECK(procedure == 0xC1234567);
    return 31;
}
static WORD WINAPI allocate_dialog_ds(UINT flags, DWORD bytes)
{
    ++dialog_calls;
    CHECK(flags == (GHND | GMEM_SHARE) && bytes == 256);
    SetLastError(44731);
    return reject ? 0 : 0x4321;
}
static VOID WINAPI free_dialog_ds(WORD memory)
{
    ++dialog_calls;
    CHECK(memory == 0x4321);
    SetLastError(44732);
}
/* wow_shared_user_abi.h selects WINAPI for the CCPU callback table. */
static VOID WINAPI initialize_dialog(HWND window)
{
    ++dialog_calls;
    CHECK(window == (HWND)(ULONG_PTR)0x1234);
    SetLastError(44733);
}
static void exercise_original_dialog_callbacks(void)
{
    HANDLE memory;
    callbacks.pfn16GlobalAlloc = allocate_dialog_ds;
    callbacks.pfn16GlobalFree = free_dialog_ds;
    callbacks.pfnWOWTellWOWThehDlg = initialize_dialog;
    reject = FALSE;
    memory = GetEditDS();
    CHECK((ULONG_PTR)memory == 0x4321 && GetLastError() == 44731);
    ReleaseEditDS(memory);
    CHECK(GetLastError() == 44732);
    /* Original ReleaseEditDS passes LOWORD, not a native HGLOBAL/pointer. */
    ReleaseEditDS((HANDLE)(ULONG_PTR)0x98764321);
    CHECK(GetLastError() == 44732);
    TellWOWThehDlg((HWND)(ULONG_PTR)0x1234);
    CHECK(GetLastError() == 44733);
    reject = TRUE;
    CHECK(GetEditDS() == NULL && GetLastError() == 44731);
    TellWOWThehDlg((HWND)(ULONG_PTR)0x1234);
    CHECK(GetLastError() == 44733 && dialog_calls == 6);
}
int __cdecl main(void)
{
    callbacks.pfnLocalAlloc = allocate;
    callbacks.pfnLocalReAlloc = reallocate;
    callbacks.pfnLocalLock = lock_memory;
    callbacks.pfnLocalUnlock = unlock_memory;
    callbacks.pfnLocalSize = size_memory;
    callbacks.pfnLocalFree = free_memory;
    callbacks.pfnGetExpWinVer = module_version;
    callbacks.pfnWowEditNextWord = wow_word_break;
    exercise_original_macros();
    CHECK(calls == 16);
    exercise_dbcs();
    exercise_caret();
    ED paste = {0};
    CHECK(SLPasteText(&paste) == 3);
    paste.fAnsi = TRUE;
    CHECK(SLPasteText(&paste) == 3);
    exercise_original_dialog_callbacks();
    printf("WOW_EDIT_ORIGINAL_MEMORY_MACROS failures=%u calls=%u\n", failures, calls);
    return failures ? 3 : 0;
}
