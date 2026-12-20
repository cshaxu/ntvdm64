#include "wow_edit_storage.h"
#include "wow_registration_provider.h"
#include <winternl.h>
#include <string.h>

NTSYSAPI VOID NTAPI RtlRunEncodeUnicodeString(PUCHAR, PUNICODE_STRING);
NTSYSAPI VOID NTAPI RtlRunDecodeUnicodeString(UCHAR, PUNICODE_STRING);

int WINAPI wow_edit_next_word(wow_edit_storage *store, LPSTR text, int start,
    int count, int action, DWORD procedure)
{
    return store->calls.next_word(text, start, count, action, procedure);
}

enum { edit_extra = 32 }; /* XP CCHALLOCEXTRA for ANSI edits */

BOOL wow_edit_storage_init(wow_edit_storage *store, HANDLE instance)
{
    ZeroMemory(store, sizeof(*store));
    if (!wow_registration_provider_current()->edit_callbacks_ready(&store->calls))
        return FALSE;
    store->instance = instance;
    store->capacity = edit_extra;
    store->text = store->calls.alloc(LHND, edit_extra, instance);
    return store->text != NULL;
}

void wow_edit_storage_free(wow_edit_storage *store)
{
    HLOCAL text = store->text;
    store->text = NULL;
    if (text)
        store->calls.release(text, store->instance);
}

static BOOL resize_text(wow_edit_storage *store, UINT bytes, UINT flags)
{
    HLOCAL text = store->calls.resize(store->text, bytes, flags, store->instance, NULL);
    if (!text)
        return FALSE;
    store->text = text;
    store->capacity = store->calls.size(text, store->instance);
    return TRUE;
}

BOOL wow_edit_storage_reserve(wow_edit_storage *store, UINT length)
{
    if (length < store->capacity)
        return TRUE;
    /* LocalReAlloc16 takes a WORD. Input is already a host snapshot,
     * so there is no movable guest pointer to update via ParamMap. */
    return length <= MAXWORD - edit_extra &&
           resize_text(store, length + edit_extra, LHND) && length < store->capacity;
}

BOOL wow_edit_storage_adopt(wow_edit_storage *store, HANDLE text)
{
    UINT capacity, length = 0;
    if (!text)
        return FALSE;
    capacity = store->calls.size(text, store->instance);
    if (capacity) {
        const char *bytes = store->calls.lock(text, store->instance);
        if (!bytes)
            return FALSE;
        length = (UINT)strnlen(bytes, capacity);
        store->calls.unlock(text, store->instance);
    }
    /* MLSetHandle hands the old block back to the application. A discarded
     * block is a legal empty edit. Extending the new block is optional. */
    store->text = text;
    store->capacity = capacity;
    store->length = length;
    store->seed = 0;
    if (length <= MAXWORD - edit_extra)
        resize_text(store, length + edit_extra, 0);
    return TRUE;
}

char *wow_edit_storage_read(wow_edit_storage *store)
{
    UINT length = store->length;
    char *copy;
    if (!store->text || length > store->capacity)
        return NULL;
    copy = HeapAlloc(GetProcessHeap(), 0, length + 1);
    if (!copy)
        return NULL;
    if (length) {
        const char *bytes = store->calls.lock(store->text, store->instance);
        if (!bytes) {
            HeapFree(GetProcessHeap(), 0, copy);
            return NULL;
        }
        memcpy(copy, bytes, length);
        store->calls.unlock(store->text, store->instance);
        if (store->seed) {
            UNICODE_STRING span = { (USHORT)length, (USHORT)length, (PWSTR)copy };
            RtlRunDecodeUnicodeString(store->seed, &span);
        }
    }
    copy[length] = 0;
    return copy;
}

BOOL wow_edit_storage_write(wow_edit_storage *store, const char *bytes, UINT length)
{
    char *dest;
    UINT previous = store->length;
    if (!store->text || !wow_edit_storage_reserve(store, length))
        return FALSE;
    dest = store->calls.lock(store->text, store->instance);
    if (!dest)
        return FALSE;
    if (length)
        memcpy(dest, bytes, length);
    dest[length] = 0;
    store->length = length;
    /* XP encodes the ANSI byte count, including odd lengths. Only the
     * temporary host copy needs decoding when USER32 reads the text. */
    if (store->password && length) {
        UNICODE_STRING span = { (USHORT)length, (USHORT)length, (PWSTR)dest };
        RtlRunEncodeUnicodeString(&store->seed, &span);
    } else {
        store->seed = 0;
    }
    store->calls.unlock(store->text, store->instance);
    if (length < previous && store->capacity - previous > edit_extra)
        resize_text(store, previous + edit_extra / 2, LHND);
    return TRUE;
}
