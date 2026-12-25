#include <windows.h>
#include "nt.h"
#include "ntexapi.h"
#include "wow_hard_error_dialog.h"

typedef struct {
    WCHAR *title, *message;
    LPCWSTR labels[3];
    ntvdm_exe_mvdm_wow_hard_error_buttons buttons;
} ntvdm_exe_error_form;

static INT_PTR CALLBACK ntvdm_exe_handle_dialog(HWND wnd, UINT message, WPARAM wp, LPARAM lp)
{
    if (message == WM_INITDIALOG) {
        const ntvdm_exe_error_form *form = (const ntvdm_exe_error_form *)lp;
        const ntvdm_exe_mvdm_wow_hard_error_buttons *b = &form->buttons;
        UINT focus = 41000;
        SetWindowLongPtrW(wnd, DWLP_USER, (LONG_PTR)b);
        SetWindowTextW(wnd, form->title);
        SetDlgItemTextW(wnd, 40999, form->message);
        for (UINT i = 0; i < 3; ++i) {
            if (i >= b->count) ShowWindow(GetDlgItem(wnd, 41000 + i), SW_HIDE);
            else {
                SetDlgItemTextW(wnd, 41000 + i, form->labels[i]);
                if (b->source_slots[i] == b->default_slot) focus += i;
            }
        }
        SendMessageW(wnd, DM_SETDEFID, focus, 0);
        SetFocus(GetDlgItem(wnd, focus));
        return FALSE;
    }
    const ntvdm_exe_mvdm_wow_hard_error_buttons *b = (const void *)GetWindowLongPtrW(wnd, DWLP_USER);
    if (!b || (message != WM_COMMAND && message != WM_CLOSE)) return FALSE;
    UINT id = message == WM_CLOSE ? IDCANCEL : LOWORD(wp);
    if (id == IDCANCEL) {
        if (b->cancel_slot) EndDialog(wnd, b->cancel_slot);
    } else if (id >= 41000 && id - 41000 < b->count)
        EndDialog(wnd, b->source_slots[id - 41000]);
    else return FALSE;
    return TRUE;
}

NTSTATUS ntvdm_exe_mvdm_wow_hard_error_present(NTSTATUS code, ULONG count, ULONG mask,
    PULONG_PTR args, ULONG options, PULONG reply, int *handled)
{
    static LPCWSTR const names[] = {NULL,L"OK",L"Cancel",L"Yes",L"No",L"Retry",L"Abort",L"Ignore",L"Close"};
    if (reply) *reply = 0;
    if (handled) *handled = 0;
    if (code != (NTSTATUS)(STATUS_VDM_HARD_ERROR | 0x10000000) || count != MAXIMUM_HARDERROR_PARAMETERS ||
        mask != 12 || !args || options || !reply) return STATUS_NOT_IMPLEMENTED;
    if (handled) *handled = 1;
    WORD slots[] = { LOWORD(args[0]), HIWORD(args[1]), LOWORD(args[1]) };
    ntvdm_exe_error_form form;
    if (HIWORD(args[0]) != TRUE || !ntvdm_exe_mvdm_wow_hard_error_decode_buttons(slots, &form.buttons))
        return STATUS_INVALID_PARAMETER;
    for (UINT i = 0; i < form.buttons.count; ++i)
        form.labels[i] = names[form.buttons.descriptors[i] & 0x7fff];

    const UNICODE_STRING *s[] = {(const void *)args[2], (const void *)args[3]};
    for (int i = 0; i < 2; ++i)
        if (!s[i] || s[i]->Length % 2 || s[i]->Length > s[i]->MaximumLength ||
            (s[i]->Length && !s[i]->Buffer)) return STATUS_NO_MEMORY;
    form.title = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, s[0]->Length + s[1]->Length + 2 * sizeof(WCHAR));
    if (!form.title) return STATUS_NO_MEMORY;
    form.message = form.title + s[0]->Length / sizeof(WCHAR) + 1;
    if (s[0]->Length) memcpy(form.title, s[0]->Buffer, s[0]->Length);
    if (s[1]->Length) memcpy(form.message, s[1]->Buffer, s[1]->Length);
    INT_PTR choice = DialogBoxParamW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(40998),
        GetDesktopWindow(), ntvdm_exe_handle_dialog, (LPARAM)&form);
    HeapFree(GetProcessHeap(), 0, form.title);
    if (choice < 1 || choice > 3) return STATUS_UNSUCCESSFUL;
    *reply = (ULONG)choice;
    return STATUS_SUCCESS;
}
