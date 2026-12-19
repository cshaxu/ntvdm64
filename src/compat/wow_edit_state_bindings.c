#include <windows.h>
#include <winternl.h>
#include "wow_edit_entry_bindings.h"
#include "wow_control_resource_abi.h"

/* The Win16 directory messages require lowercase DOS names. Ordinary strings
 * go straight to USER32. Call the class procedure for internal insertion so
 * a guest subclass sees only the original directory request. */
static LRESULT insert_name(HWND w, WNDPROC proc, BOOL combo, const WIN32_FIND_DATAW *file)
{
    WCHAR name[MAX_PATH + 3];
    BOOL directory = (file->dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
    BOOLEAN spaces = FALSE;
    LPCWSTR source = file->cFileName;
    UNICODE_STRING value;
    RtlInitUnicodeString(&value, source);
    if (file->cAlternateFileName[0] &&
        (!RtlIsNameLegalDOS8Dot3(&value, NULL, &spaces) || spaces))
        source = file->cAlternateFileName;
    name[0] = L'[';
    lstrcpyW(name + directory, source);
    if (directory) lstrcatW(name, L"]");
    CharLowerBuffW(name, lstrlenW(name));
    return CallWindowProcW(proc, w, combo ? CB_ADDSTRING : LB_ADDSTRING, 0, (LPARAM)name);
}

static LRESULT directory(HWND w, WNDPROC proc, BOOL combo, UINT message, UINT attributes, LPCWSTR spec)
{
    WIN32_FIND_DATAW file;
    LRESULT result = LB_ERR;
    const DWORD optional = FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM;
    const DWORD normal = FILE_ATTRIBUTE_NORMAL | FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_ARCHIVE;
    DWORD include = attributes & (optional | normal);
    DWORD exclude = ~attributes & optional;
    HANDLE search = FindFirstFileW(spec, &file);
    if (!(attributes & DDL_EXCLUSIVE)) include |= normal;
    if (search != INVALID_HANDLE_VALUE) {
        __try {
            do {
                DWORD flags = file.dwFileAttributes;
                if (message != LB_ADDFILE) {
                    if (flags == FILE_ATTRIBUTE_COMPRESSED) flags = FILE_ATTRIBUTE_NORMAL;
                    if (!(flags & include) || (flags & exclude)) continue;
                    if (flags & FILE_ATTRIBUTE_DIRECTORY) {
                        if (!lstrcmpW(file.cFileName, L".")) continue;
                    } else if (attributes & DDL_NOFILES) continue;
                }
                result = insert_name(w, proc, combo, &file);
                if (!IsWindow(w)) return LB_ERR;
                if (message == LB_ADDFILE || result == LB_ERRSPACE) break;
            } while (FindNextFileW(search, &file));
        } __finally {
            FindClose(search);
        }
    }
    if (message == LB_ADDFILE || result == LB_ERRSPACE) return result;
    if (attributes & DDL_DRIVES) {
        WCHAR drive[] = L"[-a-]";
        DWORD mask = GetLogicalDrives();
        for (; mask; mask >>= 1, ++drive[2]) if (mask & 1) {
            result = CallWindowProcW(proc, w, combo ? CB_INSERTSTRING : LB_INSERTSTRING, -1, (LPARAM)drive);
            if (!IsWindow(w)) return LB_ERR;
            if (result == LB_ERRSPACE) return result;
        }
    }
    return CallWindowProcW(proc, w, combo ? CB_GETCOUNT : LB_GETCOUNT, 0, 0) - 1;
}

static LRESULT native_control(HWND w, UINT m, WPARAM a, LPARAM b, BOOL wide, LPCWSTR name, BOOL combo)
{
    WNDCLASSW native;
    if (!GetClassInfoW(NULL, name, &native)) return 0;
    if (b && (combo ? m == CB_DIR : m == LB_DIR || m == LB_ADDFILE)) {
        DWORD style = GetWindowLongW(w, GWL_STYLE);
        DWORD owner = combo ? CBS_OWNERDRAWFIXED | CBS_OWNERDRAWVARIABLE : LBS_OWNERDRAWFIXED | LBS_OWNERDRAWVARIABLE;
        /* Non-string owner draw requires native DIR to mark WM_MEASUREITEM
         * as MIFLAG_FLAT. Never store a pointer to local insertion text. */
        if (!(style & owner) || (style & (combo ? CBS_HASSTRINGS : LBS_HASSTRINGS))) {
            WCHAR spec[MAX_PATH];
            if (wide) {
                if (lstrlenW((LPCWSTR)b) >= MAX_PATH) return LB_ERR;
                lstrcpyW(spec, (LPCWSTR)b);
            } else if (!MultiByteToWideChar(CP_ACP, 0, (LPCSTR)b, -1, spec, MAX_PATH)) return LB_ERR;
            return directory(w, native.lpfnWndProc, combo, m, (UINT)a, spec);
        }
    }
    if (wide) return CallWindowProcW(native.lpfnWndProc, w, m, a, b);
    {
        WNDCLASSA ansi;
        if (!GetClassInfoA(NULL, combo ? "ComboBox" : name[0] == L'L' ? "ListBox" : "ComboLBox", &ansi)) return 0;
        return CallWindowProcA(ansi.lpfnWndProc, w, m, a, b);
    }
}

#define NATIVE_CONTROL(entry, name, combo) \
    static LRESULT CALLBACK entry##A(HWND w, UINT m, WPARAM a, LPARAM b) \
    { return native_control(w, m, a, b, FALSE, name, combo); } \
    static LRESULT CALLBACK entry##W(HWND w, UINT m, WPARAM a, LPARAM b) \
    { return native_control(w, m, a, b, TRUE, name, combo); }
NATIVE_CONTROL(combo_entry, L"ComboBox", TRUE)
NATIVE_CONTROL(list_entry, L"ListBox", FALSE)
NATIVE_CONTROL(combo_list_entry, L"ComboLBox", FALSE)

WNDPROC WINAPI wow_control_client_procedure(WORD fnid, BOOL unicode)
{
    const wow_control_entry_provider *provider = wow_control_original_provider();
    if (fnid == provider->edit_fnid) return unicode ? wow_edit_window_procW : wow_edit_window_procA;
    if (fnid == provider->combo_fnid) return unicode ? combo_entryW : combo_entryA;
    if (fnid == provider->list_fnid) return unicode ? list_entryW : list_entryA;
    if (fnid == provider->combo_list_fnid) return unicode ? combo_list_entryW : combo_list_entryA;
    return NULL;
}

BOOL WINAPI wow_control_finalize_window(HWND window)
{
    return wow_control_original_provider()->finalize(window);
}
