#include "wow_edit_storage.h"
#include "wow_registration_provider.h"
#include <stdio.h>
#include <string.h>

int wow_edit_reconcile_fixture(void);

static HANDLE instance = (HANDLE)(ULONG_PTR)0x23450001;
static BOOL reject;
static int failures, releases, locks;

#define CHECK(x) do { if (!(x)) { printf("line %d: %s\n", __LINE__, #x); ++failures; } } while (0)

static HLOCAL WINAPI allocate(UINT flags, UINT size, HANDLE owner)
{
    CHECK(owner == instance && flags == LHND && size == 32);
    return LocalAlloc(flags, size);
}

static HLOCAL WINAPI resize(HLOCAL block, UINT size, UINT flags, HANDLE owner, PVOID *alias)
{
    CHECK(owner == instance && !alias && !locks);
    return reject ? NULL : LocalReAlloc(block, size, flags);
}

static LPVOID WINAPI lock_block(HLOCAL block, HANDLE owner)
{
    CHECK(owner == instance && !locks);
    ++locks;
    return LocalLock(block);
}

static BOOL WINAPI unlock_block(HLOCAL block, HANDLE owner)
{
    CHECK(owner == instance && locks == 1);
    --locks;
    return LocalUnlock(block);
}

static UINT WINAPI block_size(HLOCAL block, HANDLE owner)
{
    CHECK(owner == instance && !locks);
    return (UINT)LocalSize(block);
}

static HLOCAL WINAPI release(HLOCAL block, HANDLE owner)
{
    CHECK(owner == instance && !locks);
    ++releases;
    return LocalFree(block);
}

static int WINAPI next_word(LPSTR text, int start, int count, int action, DWORD proc)
{
    CHECK(!locks && !strcmp(text, "abc") && start == 0 && count == 3);
    CHECK(action == WB_RIGHT && proc == 0xc1230001);
    return 3;
}

static BOOL WINAPI bind_edit(wow_edit_callbacks *calls)
{
    const wow_edit_callbacks callbacks = {
        allocate, resize, lock_block, unlock_block, block_size, release, next_word
    };
    *calls = callbacks;
    return TRUE;
}

const wow_registration_provider *WINAPI wow_registration_provider_current(void)
{
    static const wow_registration_provider provider = {
        NULL, NULL, NULL, NULL, NULL, bind_edit, NULL, NULL
    };
    return &provider;
}

static void expect_bytes(wow_edit_storage *store, const char *bytes, UINT length)
{
    char *copy = wow_edit_storage_read(store);
    CHECK(!locks && store->length == length);
    CHECK(copy && !memcmp(copy, bytes, length) && !copy[length]);
    if (copy) HeapFree(GetProcessHeap(), 0, copy);
}

int __cdecl main(void)
{
    wow_edit_storage store;
    char large[258];
    HLOCAL old, supplied;
    memset(large, 'Q', sizeof(large));
    if (!wow_edit_storage_init(&store, instance)) return 1;
    CHECK(wow_edit_next_word(&store, "abc", 0, 3, WB_RIGHT, 0xc1230001) == 3);
    CHECK(wow_edit_storage_write(&store, "abc", 3));
    old = store.text;
    reject = TRUE;
    CHECK(!wow_edit_storage_write(&store, large, sizeof(large)));
    CHECK(store.text == old);
    expect_bytes(&store, "abc", 3);
    /* EM_SETHANDLE transfers ownership even when the optional growth fails. */
    supplied = LocalAlloc(LHND, 16);
    if (!supplied) return 2;
    memcpy(LocalLock(supplied), "Hi", 3);
    LocalUnlock(supplied);
    CHECK(wow_edit_storage_adopt(&store, supplied));
    CHECK(store.text == supplied && !releases && LocalFree(old) == NULL);
    expect_bytes(&store, "Hi", 2);
    reject = FALSE;
    CHECK(wow_edit_storage_write(&store, large, sizeof(large)));
    expect_bytes(&store, large, sizeof(large));
    /* A direct guest write does not change the stored count. */
    memcpy(LocalLock(store.text), "X\0Y", 3);
    LocalUnlock(store.text);
    memcpy(large, "X\0Y", 3);
    expect_bytes(&store, large, sizeof(large));
    store.password = TRUE;
    CHECK(wow_edit_storage_write(&store, "abc", 3));
    CHECK(memcmp(LocalLock(store.text), "abc", 3) != 0);
    LocalUnlock(store.text);
    expect_bytes(&store, "abc", 3);
    store.password = FALSE;
    CHECK(wow_edit_storage_write(&store, "xyz", 3));
    expect_bytes(&store, "xyz", 3);
    wow_edit_storage_free(&store);
    wow_edit_storage_free(&store);
    CHECK(!locks && releases == 1);
    failures += wow_edit_reconcile_fixture();
    printf("WOW_EDIT_STORAGE failures=%d\n", failures);
    return failures != 0;
}
