/* Raw Console content is buffer-relative. Only cursor movement follows the caret. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "kvm/base/publisher_interface.h"
#include "kvm/session/session_interface.h"
#include "lib/console-broker/console_interface.h"

static HANDLE done;
static volatile LONG fault;

static void failure(void *unused, lib_u64 source, lib_status status)
{
    (void)unused;
    (void)source;
    InterlockedExchange(&fault, status);
    SetEvent(done);
}

static lib_bool input(void *unused, const kvm_types_input_event *event)
{
    (void)unused;
    if (event->type != KVM_TYPES_EVENT_ACK) return LIB_TRUE;
    if (event->data.ack.status) InterlockedExchange(&fault, event->data.ack.status);
    return SetEvent(done) != 0;
}

typedef struct sample {
    WCHAR marker;
    int row;
} sample;

static lib_status fill(void *context, kvm_types_window_frame_storage *slot, lib_bool *produced)
{
    const sample *page = context;
    lib_status status = kvm_base_window_frame_prepare_text(slot, 80, 28, 80, LIB_FALSE);
    if (status) return status;
    kvm_types_text_frame *frame = slot->data.text;
    frame->text_palette[7] = 0xcccccc;
    for (unsigned i = 0; i < 80 * 28; ++i)
        frame->cells[i] = kvm_base_text_character(i == 1 ? page->marker : '.', 7, KVM_TYPES_TEXT_NARROW);
    frame->cursor_mode = KVM_TYPES_CURSOR_HOST;
    frame->cursor[0] = (kvm_types_text_cursor_span){14, 2};
    frame->cursor_column = 7;
    frame->cursor_row = page->row;
    *produced = LIB_TRUE;
    return LIB_STATUS_OK;
}

static BOOL publish(kvm_session *session, kvm_types_frame_output output, sample page)
{
    const kvm_types_window_frame *frame;
    return !output.capture(output.context, 1, fill, &page, &frame) && frame &&
        !kvm_session_publish_frame(session, (kvm_session_frame_publication){frame->sequence, LIB_FALSE, LIB_TRUE}) &&
        !kvm_session_request_ack(session, KVM_TYPES_SESSION_CONSOLE) &&
        WaitForSingleObject(done, 10000) == WAIT_OBJECT_0 && !fault;
}

#define CHECK(test) do { if (!(test)) { fprintf(report, "failure line=%d %s\n", __LINE__, #test); goto cleanup; } } while (0)

int wmain(int argc, wchar_t **argv)
{
    FILE *report;
    if (argc != 2 || _wfopen_s(&report, argv[1], L"wx")) return 2;
    int result = 1;
    char desktop[64];
    DWORD members[2];
    lib_console_broker *broker = NULL;
    kvm_session *session = NULL;
    kvm_base_publisher publisher;
    kvm_session_options options = { .delivery = { .input_sink = input, .failure_sink = failure } };
    HANDLE raw = INVALID_HANDLE_VALUE;
    BOOL ready = FALSE;
    CHECK(GetUserObjectInformationA(GetThreadDesktop(GetCurrentThreadId()), UOI_NAME, desktop, sizeof(desktop), NULL));
    CHECK(!strncmp(desktop, "NTVDMConsoleTest-", sizeof("NTVDMConsoleTest-") - 1));
    CHECK(GetConsoleProcessList(members, 2) == 2);
    done = CreateEventW(NULL, FALSE, FALSE, NULL);
    CHECK(done && !kvm_base_publisher_initialize(&publisher));
    ready = TRUE;
    CHECK(!kvm_session_create(&options, &session));
    CHECK(!kvm_session_bind_publisher(session, &publisher));
    CHECK(!kvm_session_create_console(session));
    CHECK(!lib_console_broker_create(kvm_session_console(session), LIB_CONSOLE_RAW_EVENTS, &broker));
    raw = CreateFileW(L"CONOUT$", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                      NULL, OPEN_EXISTING, 0, NULL);
    CHECK(raw != INVALID_HANDLE_VALUE);
    kvm_types_frame_output output = kvm_base_publisher_output(&publisher);
    CHECK(publish(session, output, ((sample){L'A', 8})));
    CONSOLE_SCREEN_BUFFER_INFO info;
    CHECK(GetConsoleScreenBufferInfo(raw, &info));
    COORD extent = {(SHORT)max(info.dwSize.X, 100), (SHORT)max(info.dwSize.Y, 40)};
    SMALL_RECT view = {3, 4, 62, 23};
    CHECK(SetConsoleScreenBufferSize(raw, extent));
    CHECK(SetConsoleWindowInfo(raw, TRUE, &view));
    CHECK(GetConsoleScreenBufferInfo(raw, &info) && !memcmp(&info.srWindow, &view, sizeof(view)));
    for (int pass = 0; pass < 3; ++pass) {
        sample page = {(WCHAR)(L'K' + pass), pass ? 27 : 8};
        if (pass == 2) {
            /* Scroll back manually. A different frame with an unchanged cursor must not undo this. */
            CHECK(SetConsoleWindowInfo(raw, TRUE, &view));
            CHECK(GetConsoleScreenBufferInfo(raw, &info) && info.srWindow.Top == 4 && info.dwCursorPosition.Y == 27);
        }
        CHECK(publish(session, output, page));
        WCHAR origin, projected;
        DWORD n;
        CONSOLE_CURSOR_INFO cursor;
        CHECK(ReadConsoleOutputCharacterW(raw, &origin, 1, ((COORD){1, 0}), &n) && n == 1);
        CHECK(ReadConsoleOutputCharacterW(raw, &projected, 1, ((COORD){4, 4}), &n) && n == 1);
        CHECK(GetConsoleScreenBufferInfo(raw, &info) && GetConsoleCursorInfo(raw, &cursor));
        COORD pos = info.dwCursorPosition;
        fprintf(report, "row=%d origin=%04x projected=%04x viewport=%d,%d cursor=%d,%d visible=%d\n",
            page.row, (unsigned)origin, (unsigned)projected, info.srWindow.Left, info.srWindow.Top,
            pos.X, pos.Y, cursor.bVisible);
        CHECK(origin == page.marker && projected == L'.');
        CHECK(cursor.bVisible && pos.X == 7 && pos.Y == page.row);
        CHECK(info.srWindow.Left == view.Left && info.srWindow.Top == (pass == 1 ? 8 : 4));
    }
    result = 0;
cleanup:
    if (raw != INVALID_HANDLE_VALUE) CloseHandle(raw);
    if (broker && lib_console_broker_destroy(broker)) result = 2;
    if (session && kvm_session_destroy(session)) result = 2;
    if (ready) kvm_base_publisher_dispose(&publisher);
    if (done) CloseHandle(done);
    return fclose(report) || fault ? 2 : result;
}
