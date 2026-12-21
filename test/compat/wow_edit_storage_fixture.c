#include <windows.h>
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

static DWORD WINAPI block_size(HLOCAL block, HANDLE owner)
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

typedef struct {int (WINAPI *pfnWowEditNextWord)(LPSTR,int,int,int,DWORD);
 HLOCAL (*pfnLocalAlloc)(UINT,UINT,HANDLE);
 HLOCAL (*pfnLocalReAlloc)(HLOCAL,UINT,UINT,HANDLE,void**);
 LPVOID (*pfnLocalLock)(HLOCAL,HANDLE);
 BOOL (*pfnLocalUnlock)(HLOCAL,HANDLE);
 DWORD (*pfnLocalSize)(HLOCAL,HANDLE);
 HLOCAL (*pfnLocalFree)(HLOCAL,HANDLE); DWORD (*pfnGetExpWinVer)(HANDLE);
} callbacks;
static struct State {callbacks callbacks;} state={{next_word,allocate,resize,lock_block,unlock_block,block_size,release,NULL}};
static struct State *active(void){return &state;}

#include "storage.inc"

static void expect_bytes(wow_edit_storage *store, const char *bytes, UINT length)
{
    char copy[518];
    BOOL same = FALSE;
    CHECK(length < sizeof copy / 2 && wow_edit_storage_read(store, copy, length, &same) &&
          !same && !memcmp(copy, bytes, length) && !copy[length]);
    char *native = store->seed ? copy + length + 1 : copy;
    memcpy(native, bytes, length);
    same = TRUE;
    CHECK(wow_edit_storage_read(store, copy, length, &same) && same);
    native[length - 1] ^= 1;
    CHECK(wow_edit_storage_read(store, copy, length, &same) && !same && !memcmp(copy, bytes, length));
    CHECK(!locks && store->length == length);
}

int __cdecl main(void)
{
    wow_edit_storage store;
    char large[258];
    HLOCAL old, supplied;
    memset(large, 'Q', sizeof(large));
    if (!wow_edit_storage_init(&store, instance)) return 1;
    wow_native_edit edit = {0};
    edit.word = 0xc1230001;
    current_edit = &edit;
    CHECK(edit_word("abc", 0, 3, WB_RIGHT) == 3);
    current_edit = NULL;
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
