#include <windows.h>
#include <stdio.h>
#include <string.h>

int compat_wow_test_wow_edit_reconcile_fixture(void);

static HANDLE compat_wow_test_instance = (HANDLE)(ULONG_PTR)0x23450001;
static BOOL compat_wow_test_reject;
static int compat_wow_test_failures, compat_wow_test_releases, compat_wow_test_locks;

#define COMPAT_WOW_TEST_CHECK(x) do { if (!(x)) { printf("line %d: %s\n", __LINE__, #x); ++compat_wow_test_failures; } } while (0)

static HLOCAL WINAPI compat_wow_test_allocate(UINT flags, UINT size, HANDLE owner)
{
    COMPAT_WOW_TEST_CHECK(owner == compat_wow_test_instance && flags == LHND && size == 32);
    return LocalAlloc(flags, size);
}

static HLOCAL WINAPI compat_wow_test_resize(HLOCAL block, UINT size, UINT flags, HANDLE owner, PVOID *alias)
{
    COMPAT_WOW_TEST_CHECK(owner == compat_wow_test_instance && !alias && !compat_wow_test_locks);
    return compat_wow_test_reject ? NULL : LocalReAlloc(block, size, flags);
}

static LPVOID WINAPI compat_wow_test_lock_block(HLOCAL block, HANDLE owner)
{
    COMPAT_WOW_TEST_CHECK(owner == compat_wow_test_instance && !compat_wow_test_locks);
    ++compat_wow_test_locks;
    return LocalLock(block);
}

static BOOL WINAPI compat_wow_test_unlock_block(HLOCAL block, HANDLE owner)
{
    COMPAT_WOW_TEST_CHECK(owner == compat_wow_test_instance && compat_wow_test_locks == 1);
    --compat_wow_test_locks;
    return LocalUnlock(block);
}

static DWORD WINAPI compat_wow_test_block_size(HLOCAL block, HANDLE owner)
{
    COMPAT_WOW_TEST_CHECK(owner == compat_wow_test_instance && !compat_wow_test_locks);
    return (UINT)LocalSize(block);
}

static HLOCAL WINAPI compat_wow_test_release(HLOCAL block, HANDLE owner)
{
    COMPAT_WOW_TEST_CHECK(owner == compat_wow_test_instance && !compat_wow_test_locks);
    ++compat_wow_test_releases;
    return LocalFree(block);
}

static int WINAPI compat_wow_test_next_word(LPSTR text, int start, int count, int action, DWORD proc)
{
    COMPAT_WOW_TEST_CHECK(!compat_wow_test_locks && !strcmp(text, "abc") && start == 0 && count == 3);
    COMPAT_WOW_TEST_CHECK(action == WB_RIGHT && proc == 0xc1230001);
    return 3;
}

typedef struct {int (WINAPI *pfnWowEditNextWord)(LPSTR,int,int,int,DWORD);
 HLOCAL (*pfnLocalAlloc)(UINT,UINT,HANDLE);
 HLOCAL (*pfnLocalReAlloc)(HLOCAL,UINT,UINT,HANDLE,void**);
 LPVOID (*pfnLocalLock)(HLOCAL,HANDLE);
 BOOL (*pfnLocalUnlock)(HLOCAL,HANDLE);
 DWORD (*pfnLocalSize)(HLOCAL,HANDLE);
 HLOCAL (*pfnLocalFree)(HLOCAL,HANDLE); DWORD (*pfnGetExpWinVer)(HANDLE);
} compat_wow_test_callbacks;
static struct compat_wow_test_state {compat_wow_test_callbacks callbacks;} compat_wow_test_state={{compat_wow_test_next_word,compat_wow_test_allocate,compat_wow_test_resize,compat_wow_test_lock_block,compat_wow_test_unlock_block,compat_wow_test_block_size,compat_wow_test_release,NULL}};
static struct compat_wow_test_state *compat_wow_active(void){return &compat_wow_test_state;}

#include "storage.inc"

static void compat_wow_test_expect_bytes(compat_wow_edit_storage *store, const char *bytes, UINT length)
{
    char copy[518];
    BOOL same = FALSE;
    COMPAT_WOW_TEST_CHECK(length < sizeof copy / 2 && compat_wow_edit_storage_read(store, copy, length, &same) &&
          !same && !memcmp(copy, bytes, length) && !copy[length]);
    char *native = store->seed ? copy + length + 1 : copy;
    memcpy(native, bytes, length);
    same = TRUE;
    COMPAT_WOW_TEST_CHECK(compat_wow_edit_storage_read(store, copy, length, &same) && same);
    native[length - 1] ^= 1;
    COMPAT_WOW_TEST_CHECK(compat_wow_edit_storage_read(store, copy, length, &same) && !same && !memcmp(copy, bytes, length));
    COMPAT_WOW_TEST_CHECK(!compat_wow_test_locks && store->length == length);
}

int __cdecl main(void)
{
    compat_wow_edit_storage store;
    char large[258];
    HLOCAL old, supplied;
    memset(large, 'Q', sizeof(large));
    if (!compat_wow_edit_storage_init(&store, compat_wow_test_instance)) return 1;
    compat_wow_native_edit edit = {0};
    edit.word = 0xc1230001;
    compat_wow_current_edit = &edit;
    COMPAT_WOW_TEST_CHECK(compat_wow_edit_word("abc", 0, 3, WB_RIGHT) == 3);
    compat_wow_current_edit = NULL;
    COMPAT_WOW_TEST_CHECK(compat_wow_edit_storage_write(&store, "abc", 3));
    old = store.text;
    compat_wow_test_reject = TRUE;
    COMPAT_WOW_TEST_CHECK(!compat_wow_edit_storage_write(&store, large, sizeof(large)));
    COMPAT_WOW_TEST_CHECK(store.text == old);
    compat_wow_test_expect_bytes(&store, "abc", 3);
    /* EM_SETHANDLE transfers ownership even when the optional growth fails. */
    supplied = LocalAlloc(LHND, 16);
    if (!supplied) return 2;
    memcpy(LocalLock(supplied), "Hi", 3);
    LocalUnlock(supplied);
    COMPAT_WOW_TEST_CHECK(compat_wow_edit_storage_adopt(&store, supplied));
    COMPAT_WOW_TEST_CHECK(store.text == supplied && !compat_wow_test_releases && LocalFree(old) == NULL);
    compat_wow_test_expect_bytes(&store, "Hi", 2);
    compat_wow_test_reject = FALSE;
    COMPAT_WOW_TEST_CHECK(compat_wow_edit_storage_write(&store, large, sizeof(large)));
    compat_wow_test_expect_bytes(&store, large, sizeof(large));
    /* A direct guest write does not change the stored count. */
    memcpy(LocalLock(store.text), "X\0Y", 3);
    LocalUnlock(store.text);
    memcpy(large, "X\0Y", 3);
    compat_wow_test_expect_bytes(&store, large, sizeof(large));
    store.password = TRUE;
    COMPAT_WOW_TEST_CHECK(compat_wow_edit_storage_write(&store, "abc", 3));
    COMPAT_WOW_TEST_CHECK(memcmp(LocalLock(store.text), "abc", 3) != 0);
    LocalUnlock(store.text);
    compat_wow_test_expect_bytes(&store, "abc", 3);
    store.password = FALSE;
    COMPAT_WOW_TEST_CHECK(compat_wow_edit_storage_write(&store, "xyz", 3));
    compat_wow_test_expect_bytes(&store, "xyz", 3);
    compat_wow_edit_storage_free(&store);
    compat_wow_edit_storage_free(&store);
    COMPAT_WOW_TEST_CHECK(!compat_wow_test_locks && compat_wow_test_releases == 1);
    compat_wow_test_failures += compat_wow_test_wow_edit_reconcile_fixture();
    printf("WOW_EDIT_STORAGE failures=%d\n", compat_wow_test_failures);
    return compat_wow_test_failures != 0;
}
