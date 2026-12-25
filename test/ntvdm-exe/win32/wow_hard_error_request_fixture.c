/* Exercise the production request gate and template/response path without UI. */
#include <stdio.h>
#include <windows.h>
#include "nt.h"

static unsigned ntvdm_exe_test_modal_calls;
static INT_PTR ntvdm_exe_test_modal_result;
static int ntvdm_exe_test_modal_valid;
static INT_PTR WINAPI ntvdm_exe_test_fixture_dialog(HINSTANCE, LPCWSTR, HWND, DLGPROC, LPARAM);
static int ntvdm_exe_test_visible, ntvdm_exe_test_hidden;
static UINT ntvdm_exe_test_default_button;
#undef SetWindowLongPtrW
#define DialogBoxParamW ntvdm_exe_test_fixture_dialog
#define SetWindowLongPtrW(w,i,l) ((void)(l))
#define SetWindowTextW(w,t) ((void)(t))
#define SetDlgItemTextW(w,i,t) (++ntvdm_exe_test_visible)
#define GetDlgItem(w,i) ((HWND)(UINT_PTR)(i))
#define ShowWindow(w,s) (ntvdm_exe_test_hidden = (int)(UINT_PTR)(w))
#define SendMessageW(w,m,i,l) (ntvdm_exe_test_default_button = (i))
#define SetFocus(w) ((void)(w))
#include "ntvdm-exe/win32/wow_hard_error_dialog.c"
#undef DialogBoxParamW
#undef SetWindowLongPtrW
#undef SetWindowTextW
#undef SetDlgItemTextW
#undef GetDlgItem
#undef ShowWindow
#undef SendMessageW
#undef SetFocus

static INT_PTR WINAPI ntvdm_exe_test_fixture_dialog(HINSTANCE instance, LPCWSTR form,
    HWND parent, DLGPROC procedure, LPARAM parameter)
{
    const ntvdm_exe_error_form *data = (const void *)parameter;
    (void)instance; (void)parent;
    ++ntvdm_exe_test_modal_calls;
    ntvdm_exe_test_visible = ntvdm_exe_test_hidden = ntvdm_exe_test_default_button = 0;
    procedure(NULL, WM_INITDIALOG, 0, parameter);
    ntvdm_exe_test_modal_valid = form == MAKEINTRESOURCEW(40998) && procedure == ntvdm_exe_handle_dialog &&
        ntvdm_exe_test_visible == 3 && ntvdm_exe_test_hidden == 41002 && ntvdm_exe_test_default_button == 41001 &&
        !lstrcmpW(data->title, L"File Error") &&
        !lstrcmpW(data->message, L"Missing test driver") &&
        data->buttons.count == 2 && data->buttons.source_slots[0] == 1 &&
        data->buttons.source_slots[1] == 3 && data->buttons.default_slot == 3 &&
        data->buttons.cancel_slot == 1 && !lstrcmpW(data->labels[0], L"Cancel") &&
        !lstrcmpW(data->labels[1], L"Retry");
    return ntvdm_exe_test_modal_result;
}

#define NTVDM_EXE_TEST_CHECK(x) do { if (!(x)) { printf("FAIL hard-error request line=%d\n", __LINE__); return 0; } } while (0)
int ntvdm_exe_test_check_hard_error_request(void)
{
    WCHAR title_text[] = L"File Error", message_text[] = L"Missing test driver";
    UNICODE_STRING title = {sizeof(title_text)-sizeof(WCHAR), sizeof(title_text), title_text};
    UNICODE_STRING message = {sizeof(message_text)-sizeof(WCHAR), sizeof(message_text), message_text};
    ULONG_PTR parameters[MAXIMUM_HARDERROR_PARAMETERS] = {0};
    const NTSTATUS request = STATUS_VDM_HARD_ERROR | 0x10000000;
    ULONG response, count;
    NTSTATUS status;
    int recognized;
    parameters[0] = MAKELONG(2, TRUE);
    parameters[1] = MAKELONG(5 | 0x8000, 0);
    parameters[2] = (ULONG_PTR)&title;
    parameters[3] = (ULONG_PTR)&message;
    for (count = 0; count < 2; ++count) {
        parameters[HARDERROR_PARAMETERS_FLAGSPOS] = count ? HARDERROR_FLAGS_DEFDESKTOPONLY : 0;
        ntvdm_exe_test_modal_calls = 0; ntvdm_exe_test_modal_result = 3; ntvdm_exe_test_modal_valid = 0;
        status = ntvdm_exe_mvdm_wow_hard_error_present(request, MAXIMUM_HARDERROR_PARAMETERS,
            12, parameters, 0, &response, &recognized);
        NTVDM_EXE_TEST_CHECK(status == STATUS_SUCCESS && recognized == 1 && response == 3 && ntvdm_exe_test_modal_calls == 1 && ntvdm_exe_test_modal_valid);
    }
    ntvdm_exe_test_modal_calls = 0; ntvdm_exe_test_modal_result = -1;
    status = ntvdm_exe_mvdm_wow_hard_error_present(request, MAXIMUM_HARDERROR_PARAMETERS,
        12, parameters, 0, &response, &recognized);
    NTVDM_EXE_TEST_CHECK(status == STATUS_UNSUCCESSFUL && recognized == 1 && response == 0 && ntvdm_exe_test_modal_calls == 1);
    ntvdm_exe_test_modal_calls = 0;
    for (count = 0; count <= MAXIMUM_HARDERROR_PARAMETERS + 1; ++count) {
        if (count == MAXIMUM_HARDERROR_PARAMETERS) continue;
        status = ntvdm_exe_mvdm_wow_hard_error_present(request, count, 12, parameters, 0, &response, &recognized);
        NTVDM_EXE_TEST_CHECK(status == STATUS_NOT_IMPLEMENTED && !recognized && !response && !ntvdm_exe_test_modal_calls);
    }
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_mvdm_wow_hard_error_present(request, 5, 0, parameters, 0, &response, &recognized) == STATUS_NOT_IMPLEMENTED && !recognized);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_mvdm_wow_hard_error_present(request, 5, 12, NULL, 0, &response, &recognized) == STATUS_NOT_IMPLEMENTED && !recognized);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_mvdm_wow_hard_error_present(request, 5, 12, parameters, 0, NULL, &recognized) == STATUS_NOT_IMPLEMENTED && !recognized);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_mvdm_wow_hard_error_present(request, 5, 12, parameters, 1, &response, &recognized) == STATUS_NOT_IMPLEMENTED && !recognized);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_mvdm_wow_hard_error_present(STATUS_UNSUCCESSFUL, 5, 12, parameters, 0, &response, &recognized) == STATUS_NOT_IMPLEMENTED && !recognized);
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_modal_calls);
    puts("PASS XP five-parameter request, response and rejection contract");
    return 1;
}
