/* Instrument the immutable entry before the first callback. */
static LRESULT WINAPI compat_wow_enter_guest(compat_wow_entry *entry, HWND w, UINT m, WPARAM p, LPARAM l)
{
    LONG slot = callback_cost_begin(w, m), previous = callback_cost_active;
    LRESULT result = 0;
    BOOL normal = FALSE;
    callback_cost_active = slot;
    __try {
        result = callback_cost_body(entry, w, m, p, l);
        normal = TRUE;
    } __finally {
        callback_cost_end(slot, normal, normal, result, GetLastError());
        callback_cost_active = previous;
    }
    return result;
}
