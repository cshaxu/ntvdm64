#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <windows.h>

#include "common/base-srv/base_rpc_client_interface.h"
#include "conapi.h"
#include "conroute.h"
#include "compat/include/console_input.h"
#include "ntvdm-exe/session/session.h"
#include "compat/include/mvdm_softpc_text_video.h"

/* This fixture owns a native Console surface, not a guest VGA surface.
 * Only the route query is expected; guest painting must remain unreachable. */
static unsigned route_queries;
static int native_console_route(void) { ++route_queries; return 0; }
static int unexpected_copy(mvdm_softpc_text_video *copy) { (void)copy; abort(); return 0; }
static void unexpected_paint(void) { abort(); }
static const mvdm_text_video_provider text_route = {
    unexpected_copy, unexpected_paint, native_console_route
};

/* No frontend is selected. The shared worker fixture owns broker seams;
 * Console operations and services remain actual product providers. */


/* Match the original non-MONITOR nt_cga.c TEXT_INCVAL, not host width.
 * The source-contract verifier checks this against the selected painter. */
enum { SOFTPC_TEXT_CELL_BYTES = 4 };

static int verify_text_plane(ntvdm_exe_session *owner, HANDLE output)
{
    COORD size = { 80, 50 };
    SMALL_RECT rect = { 78, 48, 79, 49 };
    SMALL_RECT bad_rect = { 79, 49, 80, 49 };
    COORD read_size = { 2, 2 }, read_origin = { 0, 0 };
    CHAR_INFO result[4];
    CONSOLE_SCREEN_BUFFER_INFO info;
    DWORD state_length = 1u;
    PVOID state = (PVOID)1, buffer = NULL, repeated = NULL;
    uint32_t columns, rows, capacity, row, column;
    uint8_t short_copy[1];
    HANDLE error_event = CreateEventW(NULL, TRUE, FALSE, NULL);
    BOOL registered;
    if (!error_event) return 30;
    registered = RegisterConsoleVDM(CONSOLE_REGISTER_VDM, NULL, NULL, error_event, 0u,
        &state_length, &state, NULL, 0u, size, &buffer);
    if (!CloseHandle(error_event) || !registered ||
        state_length != 0u || state != NULL || buffer == NULL ||
        !compat_worker_host_text_describe(&owner->host_context, &columns, &rows, &capacity) ||
        columns != 80u || rows != 50u ||
        capacity != 80u * 50u * SOFTPC_TEXT_CELL_BYTES) return 30;
    /* Check capacity before touching the last row: the old two-byte
     * allocation must fail deterministically, not corrupt fixture memory. */
    for (row = 0u; row < rows; ++row) {
        for (column = 0u; column < columns; ++column) {
            uint8_t *cell = (uint8_t *)buffer +
                (row * columns + column) * SOFTPC_TEXT_CELL_BYTES;
            cell[0] = (uint8_t)('A' + (row + column) % 26u);
            cell[1] = (uint8_t)(0x10u + column % 16u);
            cell[2] = 0xdeu;
            cell[3] = 0xadu;
        }
    }
    if (compat_worker_host_text_snapshot(&owner->host_context, short_copy,
            sizeof(short_copy), NULL, NULL, NULL)) return 31;
    if (!GetConsoleScreenBufferInfo(output, &info)) return 32;
    /* Keep the existing window within the resized test backing buffer. */
    if (info.dwSize.X < size.X) info.dwSize.X = size.X;
    if (info.dwSize.Y < size.Y) info.dwSize.Y = size.Y;
    if (info.dwSize.X <= info.srWindow.Right) info.dwSize.X = info.srWindow.Right + 1;
    if (info.dwSize.Y <= info.srWindow.Bottom) info.dwSize.Y = info.srWindow.Bottom + 1;
    if (!SetConsoleScreenBufferSize(output, info.dwSize)) {
        fprintf(stderr, "text plane resize failed: %lu size=%d,%d window=%d,%d,%d,%d\n",
            GetLastError(), info.dwSize.X, info.dwSize.Y, info.srWindow.Left,
            info.srWindow.Top, info.srWindow.Right, info.srWindow.Bottom);
        return 33;
    }
    if (!InvalidateConsoleDIBits(output, &rect)) {
        fprintf(stderr, "text plane presentation failed: %lu\n", GetLastError());
        return 49;
    }
    if (!ReadConsoleOutputA(output, result, read_size, read_origin, &rect) ||
        rect.Left != 78 || rect.Top != 48 || rect.Right != 79 ||
        rect.Bottom != 49) {
        fprintf(stderr, "text plane read failed: %lu rect=%d,%d,%d,%d size=%d,%d\n",
            GetLastError(), rect.Left, rect.Top, rect.Right, rect.Bottom,
            info.dwSize.X, info.dwSize.Y);
        return 50;
    }
    for (row = 0u; row < 2u; ++row) {
        for (column = 0u; column < 2u; ++column) {
            CHAR_INFO *cell = &result[row * 2u + column];
            if ((unsigned char)cell->Char.AsciiChar != (unsigned char)('A' + (48u + row + 78u + column) % 26u) ||
                cell->Attributes != 0x10u + (78u + column) % 16u) return 34;
        }
    }
    if (InvalidateConsoleDIBits(output, &bad_rect) ||
        GetLastError() != ERROR_INVALID_PARAMETER) return 35;
    bad_rect = (SMALL_RECT){1, 1, 0, 1};
    if (InvalidateConsoleDIBits(output, &bad_rect) ||
        GetLastError() != ERROR_INVALID_PARAMETER) return 35;
    if (!RegisterConsoleVDM(CONSOLE_UNREGISTER_VDM, NULL, NULL, NULL, 0u,
            &state_length, &state, NULL, 0u, size, &repeated) ||
        !RegisterConsoleVDM(CONSOLE_REGISTER_VDM, NULL, NULL, NULL, 0u,
            &state_length, &state, NULL, 0u, size, &repeated) ||
        repeated != buffer) return 36;
    return 0;
}


int main(void)
{
    DWORD count = 0u;
    BOOL state = FALSE;
    SMALL_RECT rect = { 1, 2, 3, 4 };
    ntvdm_exe_session instance;
    HANDLE saved_output;
    HANDLE text_output;
    HANDLE input;
    DWORD input_mode;
    CONSOLE_CURSOR_INFO cursor_before;
    CONSOLE_CURSOR_INFO cursor_after;
    DWORD text_state_length = 0u;
    PVOID text_state = NULL;
    PVOID text_buffer = NULL;
    COORD text_size = { 2, 1 };
    SMALL_RECT text_rect = { 0, 0, 1, 0 };
    char text_result[2] = { 0, 0 };
    DWORD text_read = 0u;
    INPUT_RECORD queued[NTVDM_PC_INPUT_RECORDS];
    uint32_t text_columns, text_rows, text_capacity;
    int text_check;

    if (!compat_console_softpc_text_video_bind(&text_route)) return 48;

    /* Own the Console used for queue injection and buffer resizing; never
     * consume input from an inherited user/PTY Console. */
    (void)FreeConsole();
    if (!AllocConsole()) return 18;

    {
        HWND window=GetConsoleWindow();
        BOOL iconic=FALSE;
        RECT actual,before,after;
        DWORD attempt;
        DWORD native_error;
        BOOL native_result,facade_result;
        POINT point={40000,-40000},expected=point;
        if (!window || !VDMConsoleOperation(VDM_IS_ICONIC,&iconic) ||
            iconic!=IsIconic(window)) return 41;
        for (attempt=0;attempt<10;++attempt) {
            SetLastError(0);
            native_result=GetClientRect(window,&before);native_error=GetLastError();
            facade_result=VDMConsoleOperation(VDM_CLIENT_RECT,&actual);
            if (facade_result!=native_result) return 42;
            if (!native_result) {
                if (GetLastError()!=native_error) return 47;
                break;
            }
            if (!GetClientRect(window,&after)) continue;
            if (memcmp(&before,&after,sizeof(before))) continue;
            if (memcmp(&actual,&before,sizeof(before))) return 45;
            break;
        }
        if (attempt==10) return 46;
        SetLastError(0);
        native_result=ClientToScreen(window,&expected);native_error=GetLastError();
        facade_result=VDMConsoleOperation(VDM_CLIENT_TO_SCREEN,&point);
        if (facade_result!=native_result ||
            (native_result && (point.x!=expected.x || point.y!=expected.y)) ||
            (!native_result && GetLastError()!=native_error)) return 43;
        if (VDMConsoleOperation(VDM_CLIENT_RECT,NULL) ||
            GetLastError()!=ERROR_CALL_NOT_IMPLEMENTED) return 44;
    }

    if (ntvdm_console_read_pc_input(INVALID_HANDLE_VALUE, queued, ARRAYSIZE(queued), &count, 0x8000u) ||
        GetLastError() != ERROR_INVALID_PARAMETER) return 1;
    if (VDMConsoleOperation(0xffffffffu, &state) ||
        GetLastError() != ERROR_CALL_NOT_IMPLEMENTED) return 2;
    if (ShowConsoleCursor(INVALID_HANDLE_VALUE, TRUE) != -1) return 3;
    /* The DIB provider implements palette changes only on its own surface.
     * Reject an unrelated handle without entering GDI or touching LastError. */
    SetLastError(ERROR_BAD_ARGUMENTS);
    if (SetConsolePalette(INVALID_HANDLE_VALUE, NULL, 7u) ||
        GetLastError() != ERROR_BAD_ARGUMENTS) return 8;
    input = GetStdHandle(STD_INPUT_HANDLE);
    if (input == NULL || input == INVALID_HANDLE_VALUE ||
        !GetConsoleMode(input, &input_mode)) {
        input = CreateFileA("CONIN$", GENERIC_READ | GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0u,
            NULL);
        if (input == INVALID_HANDLE_VALUE) {
            (void)FreeConsole();
            if (!AllocConsole()) return 18;
            input = CreateFileA("CONIN$", GENERIC_READ | GENERIC_WRITE,
                FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0u,
                NULL);
        }
        if (input == INVALID_HANDLE_VALUE ||
            !SetStdHandle(STD_INPUT_HANDLE, input) ||
            !GetConsoleMode(input, &input_mode)) return 18;
    }
    if (GetConsoleInputWaitHandle() != input || !FlushConsoleInputBuffer(input))
        return 18;
    /* A native handle is not a worker input endpoint. The paired positive
     * delivery checks live with the connected client in console_client_test. */
    queued[0] = (INPUT_RECORD){ .EventType = KEY_EVENT };
    if (WriteConsoleInputVDMW(input, queued, 1, &count) ||
        GetLastError() != ERROR_INVALID_HANDLE || count ||
        compat_console_read_input(input, queued, 1, &count) ||
        GetLastError() != ERROR_INVALID_HANDLE || count ||
        WaitForSingleObject(GetConsoleInputWaitHandle(), 0u) != WAIT_TIMEOUT) return 19;
    SetLastError(ERROR_SUCCESS);
    if (InvalidateConsoleDIBits(INVALID_HANDLE_VALUE, &rect) ||
        GetLastError() != ERROR_INVALID_HANDLE) return 5;
    ntvdm_exe_session_initialize(&instance, 31027u);
    if (!ntvdm_exe_session_activate(&instance) || !ntvdm_exe_session_thread_bind(&instance)) return 6;
    if (InvalidateConsoleDIBits(INVALID_HANDLE_VALUE, &rect) ||
        GetLastError() != ERROR_CALL_NOT_IMPLEMENTED) return 7;
    /* The original nt_text path fills the RegisterConsoleVDM text plane,
     * then invalidates a character rectangle.  The public Console adapter
     * must make that exact copied plane visible without a guest-memory read. */
    saved_output = GetStdHandle(STD_OUTPUT_HANDLE);
    text_output = CreateConsoleScreenBuffer(GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, CONSOLE_TEXTMODE_BUFFER,
        NULL);
    /* Keep this backing buffer inactive: the host terminal may resize its
     * active buffer to the viewport. Readback tests the exact native cell
     * writes without racing an unrelated presentation-window resize. */
    if (text_output == INVALID_HANDLE_VALUE ||
        !SetStdHandle(STD_OUTPUT_HANDLE, text_output) ||
        !GetConsoleCursorInfo(text_output, &cursor_before) ||
        ShowConsoleCursor(text_output, FALSE) != -1 ||
        ShowConsoleCursor(text_output, TRUE) != 0 ||
        !GetConsoleCursorInfo(text_output, &cursor_after) ||
        cursor_before.bVisible != cursor_after.bVisible ||
        !RegisterConsoleVDM(CONSOLE_REGISTER_VDM, NULL, NULL, NULL, 0u,
            &text_state_length, &text_state, NULL, 0u, text_size,
            &text_buffer) || text_state_length != 0u || text_state != NULL ||
        text_buffer == NULL) return 15;
    if (!compat_worker_host_text_describe(&instance.host_context, &text_columns,
            &text_rows, &text_capacity) || text_columns != 2u ||
        text_rows != 1u || text_capacity != 2u * SOFTPC_TEXT_CELL_BYTES) return 24;
    ((uint8_t *)text_buffer)[0] = 'O';
    ((uint8_t *)text_buffer)[1] = 0x07u;
    ((uint8_t *)text_buffer)[2] = 0xdeu;
    ((uint8_t *)text_buffer)[3] = 0xadu;
    ((uint8_t *)text_buffer)[4] = 'K';
    ((uint8_t *)text_buffer)[5] = 0x07u;
    ((uint8_t *)text_buffer)[6] = 0xdeu;
    ((uint8_t *)text_buffer)[7] = 0xadu;
    route_queries = 0;
    if (!InvalidateConsoleDIBits(text_output, &text_rect) || route_queries != 1) return 16;
    if (!ReadConsoleOutputCharacterA(text_output, text_result, 2u,
            (COORD){ 0, 0 }, &text_read)) return 17;
    if (text_read != 2u) return 21;
    if (memcmp(text_result, "OK", 2u) != 0) return 22;
    text_check = verify_text_plane(&instance, text_output);
    if (text_check != 0) return text_check;
    (void)RegisterConsoleVDM(CONSOLE_UNREGISTER_VDM, NULL, NULL, NULL, 0u,
        &text_state_length, &text_state, NULL, 0u, text_size, &text_buffer);
    (void)SetStdHandle(STD_OUTPUT_HANDLE, saved_output);
    CloseHandle(text_output);
    SetLastError(ERROR_SUCCESS);
    SetLastConsoleEventActive();
    if (GetLastError() != ERROR_CALL_NOT_IMPLEMENTED) return 10;
    if (!session_thread_unbind(&instance) || !ntvdm_exe_session_dispose_with_reason(&instance,NULL,NULL)) return 13;

    puts("PASS: console compatibility input and video contracts");
    (void)FreeConsole();
    return 0;
}
