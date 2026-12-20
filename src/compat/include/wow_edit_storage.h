#ifndef WOW_EDIT_STORAGE_H
#define WOW_EDIT_STORAGE_H

#include <windows.h>

typedef struct wow_edit_callbacks {
    HLOCAL (WINAPI *alloc)(UINT, UINT, HANDLE);
    HLOCAL (WINAPI *resize)(HLOCAL, UINT, UINT, HANDLE, PVOID *);
    LPVOID (WINAPI *lock)(HLOCAL, HANDLE);
    BOOL (WINAPI *unlock)(HLOCAL, HANDLE);
    UINT (WINAPI *size)(HLOCAL, HANDLE);
    HLOCAL (WINAPI *release)(HLOCAL, HANDLE);
    int (WINAPI *next_word)(LPSTR, int, int, int, DWORD);
} wow_edit_callbacks;

/* The application can access the ANSI bytes directly, even for single-line
 * controls. Only EM_SETHANDLE remeasures the logical character count. */
typedef struct wow_edit_storage {
    wow_edit_callbacks calls;
    HANDLE instance;
    HLOCAL text;
    UINT length;
    UINT capacity;
    BOOL password;
    UCHAR seed;
} wow_edit_storage;

BOOL wow_edit_storage_init(wow_edit_storage *store, HANDLE instance);
void wow_edit_storage_free(wow_edit_storage *store);
BOOL wow_edit_storage_adopt(wow_edit_storage *store, HANDLE text);
BOOL wow_edit_storage_reserve(wow_edit_storage *store, UINT length);
/* Writes take stable host bytes. Reads return a process heap snapshot. */
BOOL wow_edit_storage_write(wow_edit_storage *store, const char *bytes, UINT length);
char *wow_edit_storage_read(wow_edit_storage *store);
int WINAPI wow_edit_next_word(wow_edit_storage *store, LPSTR text, int start,
    int count, int action, DWORD procedure);

#endif
