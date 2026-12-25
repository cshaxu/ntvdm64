#include "compat/vm/mvdm_vm_text_interface.h"
#include "ntvwm-exe/native_text.h"
#include <stdio.h>
#include <string.h>

static unsigned compat_vm_test_checks;
#define COMPAT_VM_TEST_CHECK(x) do { ++compat_vm_test_checks; if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); return 1; } } while (0)

static DWORD compat_vm_test_copy_application(compat_vm_text *text, void **bytes, uint32_t *size)
{
    compat_vm_text_publication view;
    DWORD error = compat_vm_text_candidate(text, &view);
    *bytes = NULL;
    *size = 0;
    return error ? error : compat_vm_text_pack(&view, bytes, size);
}

static int compat_vm_test_publication_video(void)
{
    struct { compat_vm_text_header h; uint8_t cells[2]; } initial = {
        {1, 1, 0, 0, 0x0607, 3, 0, 437, 16}, {'A', 7}
    };
    struct { compat_console_text_style style; uint8_t cells[2]; } frame = {0};
    compat_console_video_description description = {0};
    compat_console_io_request q = {0};
    compat_console_io_reply r = {0};
    compat_vm_text_publication view;
    void *application = NULL;
    uint32_t application_bytes;
    compat_vm_video_application trailer;
    compat_console_text_configuration configuration;
    BYTE tile[COMPAT_CONSOLE_IO_TILE_BYTES];
    compat_vm_text *text = NULL;
    ntvwm_exe_mouse mouse = {0};
    INPUT_RECORD input[2];
    compat_console_frame_mouse_input enter = {0};
    DWORD count = 0;
    frame.style.font_height = 16;
    frame.style.fonts[0][65][0] = 0x7e;
    frame.cells[0] = 'A'; frame.cells[1] = 7;
    description.kind = COMPAT_CONSOLE_VIDEO_TEXT_FRAME;
    description.width = description.height = 1; description.stride = 2;
    description.bytes = sizeof(compat_console_text_style) + 2;
    description.palette[7] = 0xaaaaaa;
    COMPAT_VM_TEST_CHECK(!ntvwm_exe_mouse_geometry(&mouse, (SMALL_RECT){0, 0, 0, 0}, 16));
    enter.action = CONSOLE_MOUSE_ENTER; enter.width = 8; enter.height = 16;
    COMPAT_VM_TEST_CHECK(!ntvwm_exe_mouse_input(&mouse, &enter, input, &count));
    COMPAT_VM_TEST_CHECK(mouse.visible);
    ntvwm_exe_mouse_compose(ntvwm_exe_pointer_cell(&mouse), &description, (BYTE *)&frame);
    COMPAT_VM_TEST_CHECK(frame.cells[0] == 'A' && frame.cells[1] == (7 ^ 0x77));
    COMPAT_VM_TEST_CHECK(!compat_vm_text_create(&initial, sizeof(initial.h) + 2, &text));
    q.operation = COMPAT_CONSOLE_IO_READ_TEXT_CONFIGURATION; r.data = tile;
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &q, &r) == ERROR_NOT_FOUND);
    q.operation = COMPAT_CONSOLE_IO_VIDEO_BEGIN; q.state.mode = 1;
    q.bytes = sizeof(description); q.data = (uint8_t *)&description;
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &q, &r) == ERROR_INVALID_STATE);
    q.operation = COMPAT_CONSOLE_IO_PUBLICATION_BEGIN;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
    q.operation = COMPAT_CONSOLE_IO_VIDEO_BEGIN;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
    COMPAT_VM_TEST_CHECK(compat_vm_text_candidate(text, &view) == ERROR_INVALID_STATE);
    COMPAT_VM_TEST_CHECK(compat_vm_text_finish(text, 0) == ERROR_INVALID_STATE);
    COMPAT_VM_TEST_CHECK(compat_vm_test_copy_application(text, &application, &application_bytes) == ERROR_INVALID_STATE);
    COMPAT_VM_TEST_CHECK(!application && !application_bytes);
    q.operation = COMPAT_CONSOLE_IO_VIDEO_DATA; q.bytes = sizeof(compat_console_text_style);
    q.data = (uint8_t *)&frame;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
    COMPAT_VM_TEST_CHECK(compat_vm_text_candidate(text, &view) == ERROR_INVALID_STATE);
    q.state.count = sizeof(compat_console_text_style); q.bytes = 2; q.data = frame.cells;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
    COMPAT_VM_TEST_CHECK(!compat_vm_text_candidate(text, &view));
    COMPAT_VM_TEST_CHECK(view.video_serial == 1 && view.video->palette[7] == 0xaaaaaa &&
        ((const compat_console_text_style *)view.video_bytes)->fonts[0][65][0] == 0x7e);
    COMPAT_VM_TEST_CHECK(!compat_vm_test_copy_application(text, &application, &application_bytes));
    COMPAT_VM_TEST_CHECK(application_bytes == sizeof(initial.h) + 2 + sizeof(trailer) + description.bytes);
    memcpy(&trailer, (uint8_t *)application + sizeof(initial.h) + 2, sizeof(trailer));
    COMPAT_VM_TEST_CHECK(trailer.signature == COMPAT_VM_VIDEO_SIGNATURE &&
        trailer.version == COMPAT_VM_VIDEO_VERSION &&
        !memcmp(&trailer.description, &description, sizeof(description)));
    COMPAT_VM_TEST_CHECK(!memcmp((uint8_t *)application + sizeof(initial.h) + 2 + sizeof(trailer),
        &frame, description.bytes));
    COMPAT_VM_TEST_CHECK(((uint8_t *)application)[sizeof(initial.h) + 2 + sizeof(trailer) +
        sizeof(compat_console_text_style) + 1] == (7 ^ 0x77));
    frame.style.fonts[0][65][0] = 0; description.palette[7] = 0;
    COMPAT_VM_TEST_CHECK(((const compat_console_text_style *)view.video_bytes)->fonts[0][65][0] == 0x7e &&
        view.video->palette[7] == 0xaaaaaa); /* Owned copies, not publisher buffers. */
    q.operation = COMPAT_CONSOLE_IO_PRESENT_BARRIER;
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &q, &r) == ERROR_BUSY);
    COMPAT_VM_TEST_CHECK(compat_vm_text_finish(text, ERROR_WRITE_FAULT) == ERROR_WRITE_FAULT);
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &q, &r) == ERROR_NOT_FOUND);
    COMPAT_VM_TEST_CHECK(((uint8_t *)application)[sizeof(initial.h)] == 'A');
    COMPAT_VM_TEST_CHECK(((uint8_t *)application)[sizeof(initial.h) + 2 + sizeof(trailer) +
        offsetof(compat_console_text_style, fonts) + 65 * 32] == 0x7e);
    HeapFree(GetProcessHeap(), 0, application); application = NULL;
    q.operation = COMPAT_CONSOLE_IO_PUBLICATION_BEGIN;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
    q.operation = COMPAT_CONSOLE_IO_VIDEO_BEGIN; q.state.mode = 2;
    q.data = (uint8_t *)&description; q.bytes = sizeof(description);
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
    q.operation = COMPAT_CONSOLE_IO_VIDEO_DATA; q.state.count = 0;
    q.data = (uint8_t *)&frame; q.bytes = description.bytes;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
    COMPAT_VM_TEST_CHECK(!compat_vm_text_candidate(text, &view));
    COMPAT_VM_TEST_CHECK(!compat_vm_text_finish(text, 0)); /* Application owner's success only. */
    {
        uint32_t offset = 0, revision = 0;
        q.operation = COMPAT_CONSOLE_IO_SNAPSHOT_BEGIN;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
        while (offset < sizeof(configuration)) {
            q.operation = COMPAT_CONSOLE_IO_READ_TEXT_CONFIGURATION;
            q.state.count = offset; q.state.mode = revision;
            COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
            COMPAT_VM_TEST_CHECK(r.state.mode == 2 && r.state.count == sizeof(configuration));
            COMPAT_VM_TEST_CHECK(r.bytes == min(sizeof(configuration) - offset, COMPAT_CONSOLE_IO_TILE_BYTES));
            memcpy((BYTE *)&configuration + offset, tile, r.bytes);
            offset += r.bytes; revision = r.state.mode;
        }
        COMPAT_VM_TEST_CHECK(!memcmp(&configuration.style, &frame.style, sizeof(frame.style)));
        COMPAT_VM_TEST_CHECK(!memcmp(configuration.palette, description.palette, sizeof(configuration.palette)));
        /* A caller may resume inside either range, including the split. */
        {
            const uint32_t offsets[] = {1, sizeof(frame.style) - 1, sizeof(frame.style),
                sizeof(frame.style) + 1, sizeof(configuration) - 1};
            for (unsigned i = 0; i < ARRAYSIZE(offsets); ++i) {
                q.state.count = offsets[i];
                COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
                COMPAT_VM_TEST_CHECK(r.bytes == min(sizeof(configuration) - offsets[i], COMPAT_CONSOLE_IO_TILE_BYTES));
                COMPAT_VM_TEST_CHECK(!memcmp(tile, (BYTE *)&configuration + offsets[i], r.bytes));
            }
        }
        q.state.count = 0; q.state.mode = 1;
        COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &q, &r) == ERROR_RETRY);
        q.state.count = sizeof(configuration); q.state.mode = 2;
        COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &q, &r) == ERROR_INVALID_PARAMETER);
        q.state.count = 1; q.state.mode = 0;
        COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &q, &r) == ERROR_INVALID_PARAMETER);
        q.operation = COMPAT_CONSOLE_IO_SNAPSHOT_END;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
        q.state.mode = 2; q.state.count = 0;
    }
    q.operation = COMPAT_CONSOLE_IO_PRESENT_BARRIER;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
    q.state.mode = 1;
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &q, &r) == ERROR_NOT_FOUND);
    q.state.mode = 3;
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &q, &r) == ERROR_NOT_FOUND);
    q.operation = COMPAT_CONSOLE_IO_PUBLICATION_BEGIN;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
    q.operation = COMPAT_CONSOLE_IO_VIDEO_BEGIN; q.data = (uint8_t *)&description;
    q.bytes = sizeof(description);
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
    q.operation = COMPAT_CONSOLE_IO_VIDEO_DATA; q.state.count = 1;
    q.data = (uint8_t *)&frame; q.bytes = description.bytes;
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &q, &r) == ERROR_INVALID_DATA);
    COMPAT_VM_TEST_CHECK(compat_vm_text_candidate(text, &view) == ERROR_INVALID_STATE);
    COMPAT_VM_TEST_CHECK(compat_vm_text_finish(text, 0) == ERROR_INVALID_STATE);
    q.operation = COMPAT_CONSOLE_IO_PUBLICATION_ABORT;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
    q.operation = COMPAT_CONSOLE_IO_PRESENT_BARRIER; q.state.mode = 2;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r)); /* Failed batch preserves last applied serial. */
    compat_vm_text_disconnect(text);
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &q, &r) == ERROR_NOT_FOUND);
    q.operation = COMPAT_CONSOLE_IO_READ_TEXT_CONFIGURATION; q.state.count = 0; q.state.mode = 2;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r) && r.state.mode == 2);
    COMPAT_VM_TEST_CHECK(!compat_vm_text_begin(text, TRUE) && compat_vm_text_pending(text) == 2);
    frame.cells[0] = 'Z';
    q.operation = COMPAT_CONSOLE_IO_VIDEO_BEGIN; q.state.mode = 1;
    q.data = (BYTE *)&description; q.bytes = sizeof(description);
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
    COMPAT_VM_TEST_CHECK(!compat_vm_text_ready(text));
    q.operation = COMPAT_CONSOLE_IO_VIDEO_DATA; q.state.count = 0;
    q.data = (BYTE *)&frame; q.bytes = description.bytes;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r) && compat_vm_text_ready(text));
    COMPAT_VM_TEST_CHECK(!compat_vm_text_finish(text, 0) && !compat_vm_text_pending(text));
    q.operation = COMPAT_CONSOLE_IO_PRESENT_BARRIER;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
    q.operation = COMPAT_CONSOLE_IO_READ_TEXT_CONFIGURATION; q.state.mode = 2;
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &q, &r) == ERROR_RETRY);
    q.state.mode = 0;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r) && r.state.mode == 3);
    ZeroMemory(&q, sizeof(q));
    q.operation = COMPAT_CONSOLE_IO_READ_CELLS_A; q.state.width = q.state.height = 1;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
    COMPAT_VM_TEST_CHECK(((const compat_console_io_cell *)r.data)->character == 'Z');
    compat_vm_text_destroy(text);
    return 0;
}

static int compat_vm_test_fill_transaction(void)
{
    struct { compat_vm_text_header h; uint8_t cells[12]; } initial = {
        {3, 2, 1, 1, 0x0607, 3, 0, 437, 16},
        {'A', 1, 'B', 2, 'C', 3, 'D', 4, 'E', 5, 'F', 6}
    };
    const uint8_t expected[] = {'A', 1, 'B', 2, 'Z', 3, 'Z', 4, 'Z', 5, 'F', 6};
    compat_vm_text *text = NULL;
    compat_vm_text_publication view;
    compat_console_io_request q = {0};
    compat_console_io_reply r = {0};
    const compat_vm_text_header *h;
    const uint8_t *cells;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_create(&initial, sizeof(initial), &text));
    q.operation = COMPAT_CONSOLE_IO_FILL_CHARACTER;
    q.state.x = 2; q.state.count = 3; q.state.character = 'Z';
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &q, &r) == ERROR_INVALID_STATE);
    COMPAT_VM_TEST_CHECK(!compat_vm_text_begin(text, FALSE));
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r) && r.state.count == 3);
    COMPAT_VM_TEST_CHECK(!compat_vm_text_candidate(text, &view));
    h = view.text; cells = (const uint8_t *)(h + 1);
    COMPAT_VM_TEST_CHECK(!memcmp(cells, expected, sizeof(expected)));
    COMPAT_VM_TEST_CHECK(h->x == 1 && h->y == 1);
    COMPAT_VM_TEST_CHECK(compat_vm_text_finish(text, ERROR_OPERATION_ABORTED) == ERROR_OPERATION_ABORTED);
    COMPAT_VM_TEST_CHECK(!compat_vm_text_begin(text, FALSE));
    COMPAT_VM_TEST_CHECK(!compat_vm_text_candidate(text, &view));
    COMPAT_VM_TEST_CHECK(!memcmp((const uint8_t *)view.text + sizeof(initial.h), initial.cells, sizeof(initial.cells)));
    q.operation = COMPAT_CONSOLE_IO_FILL_ATTRIBUTE;
    q.state.x = 1; q.state.y = 1; q.state.count = UINT32_MAX; q.state.attribute = 0x1e;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r) && r.state.count == 2);
    COMPAT_VM_TEST_CHECK(!compat_vm_text_candidate(text, &view));
    cells = (const uint8_t *)view.text + sizeof(initial.h);
    COMPAT_VM_TEST_CHECK(!memcmp(cells, initial.cells, 8));
    COMPAT_VM_TEST_CHECK(cells[8] == 'E' && cells[9] == 0x1e && cells[10] == 'F' && cells[11] == 0x1e);
    q.state.count = 0; q.state.attribute = 7;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r) && !r.state.count);
    q.state.count = 1; q.state.attribute = 0x100;
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &q, &r) == ERROR_NOT_SUPPORTED);
    q.state.attribute = 7; q.state.x = 3;
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &q, &r) == ERROR_INVALID_PARAMETER);
    q.state.x = -1;
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &q, &r) == ERROR_INVALID_PARAMETER);
    COMPAT_VM_TEST_CHECK(!compat_vm_text_finish(text, 0));
    COMPAT_VM_TEST_CHECK(!compat_vm_text_begin(text, FALSE));
    COMPAT_VM_TEST_CHECK(!compat_vm_text_candidate(text, &view));
    cells = (const uint8_t *)view.text + sizeof(initial.h);
    COMPAT_VM_TEST_CHECK(cells[9] == 0x1e && cells[11] == 0x1e);
    compat_vm_text_destroy(text);
    return 0;
}

/* The same byte means cent in437 and o-slash in850. Independent VM
 * snapshots must retain their guest codepage across Unicode transactions. */
static int compat_vm_test_codepage_isolation(void)
{
    struct { compat_vm_text_header h; uint8_t cells[2]; } initial = {
        {1, 1, 0, 0, 0x0607, 3, 0, 437, 16}, {0x9b, 7}
    };
    const UINT pages[2] = {437, 850};
    const WORD characters[2] = {0x00a2, 0x00f8};
    compat_vm_text *text[2] = {NULL, NULL};
    compat_console_io_request q = {0};
    compat_console_io_reply r = {0};
    compat_console_io_cell cell;
    unsigned i, round;
    for (i = 0; i < 2; ++i) {
        initial.h.codepage = pages[i];
        COMPAT_VM_TEST_CHECK(!compat_vm_text_create(&initial, sizeof(initial.h) + 2, &text[i]));
    }
    for (round = 0; round < 2; ++round) for (i = 0; i < 2; ++i) {
        ZeroMemory(&q, sizeof(q)); ZeroMemory(&r, sizeof(r));
        q.operation = COMPAT_CONSOLE_IO_CODE_PAGE;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text[i], &q, &r) && r.state.count == pages[i]);
        q.operation = COMPAT_CONSOLE_IO_READ_CELLS_W;
        q.state.width = q.state.height = 1; r.data = (BYTE *)&cell;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text[i], &q, &r));
        COMPAT_VM_TEST_CHECK(cell.character == characters[i] && cell.attribute == 7);
        q.operation = COMPAT_CONSOLE_IO_PUBLICATION_BEGIN;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text[i], &q, &r));
        q.operation = COMPAT_CONSOLE_IO_WRITE_CELLS_W;
        q.data = (BYTE *)&cell; q.bytes = sizeof(cell);
        cell.character = 0x4e00; /* Neither admitted SBCS can represent this. */
        COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text[i], &q, &r) == ERROR_NO_UNICODE_TRANSLATION);
        q.operation = COMPAT_CONSOLE_IO_PUBLICATION_ABORT;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text[i], &q, &r));
        q.operation = COMPAT_CONSOLE_IO_PUBLICATION_BEGIN;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text[i], &q, &r));
        q.operation = COMPAT_CONSOLE_IO_WRITE_CELLS_W;
        cell.character = characters[i];
        COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text[i], &q, &r));
        COMPAT_VM_TEST_CHECK(!compat_vm_text_finish(text[i], ERROR_SUCCESS));
        q.operation = COMPAT_CONSOLE_IO_READ_CELLS_A; q.data = NULL; q.bytes = 0;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text[i], &q, &r));
        COMPAT_VM_TEST_CHECK(cell.character == 0x9b && cell.attribute == 7);
    }
    for (i = 0; i < 2; ++i) compat_vm_text_destroy(text[i]);
    return 0;
}

static int compat_vm_test_region_transaction(void)
{
    struct { compat_vm_text_header h; uint8_t cells[8]; } initial = {
        {2, 2, 1, 1, 0x0607, 3, 0, 437, 16},
        {'A', 7, 'B', 7, 'C', 7, 'D', 7}
    };
    compat_vm_text *text = NULL;
    compat_console_io_request q = {0};
    compat_console_io_reply r = {0};
    void *copy = NULL;
    uint32_t size;
    compat_vm_text_header *h;
    BYTE *cells;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_create(&initial, sizeof(initial), &text));
    q.operation = COMPAT_CONSOLE_IO_PREPARE_TEXT_REGION;
    q.state.width = q.state.height = 3;
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &q, &r) == ERROR_INVALID_STATE);
    COMPAT_VM_TEST_CHECK(!compat_vm_text_begin(text, FALSE));
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
    COMPAT_VM_TEST_CHECK(!compat_vm_test_copy_application(text, &copy, &size));
    COMPAT_VM_TEST_CHECK(size == sizeof(*h) + 18);
    h = copy; cells = (BYTE *)(h + 1);
    COMPAT_VM_TEST_CHECK(h->columns == 3 && h->rows == 3 && h->x == 1 && h->y == 1);
    COMPAT_VM_TEST_CHECK(cells[0] == 'A' && cells[2] == 'B' && cells[6] == 'C' && cells[8] == 'D');
    COMPAT_VM_TEST_CHECK(cells[4] == ' ' && cells[5] == 7 && cells[16] == ' ');
    HeapFree(GetProcessHeap(), 0, copy);
    COMPAT_VM_TEST_CHECK(compat_vm_text_finish(text, ERROR_NOT_SUPPORTED) == ERROR_NOT_SUPPORTED);
    q.operation = COMPAT_CONSOLE_IO_SCREEN_INFO;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
    COMPAT_VM_TEST_CHECK(r.state.width == 2 && r.state.height == 2);
    COMPAT_VM_TEST_CHECK(!compat_vm_text_begin(text, FALSE));
    q.operation = COMPAT_CONSOLE_IO_PREPARE_TEXT_REGION;
    q.state.width = 256;
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &q, &r) == ERROR_INVALID_PARAMETER);
    q.state.width = q.state.height = 1;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
    COMPAT_VM_TEST_CHECK(!compat_vm_test_copy_application(text, &copy, &size));
    h = copy;
    COMPAT_VM_TEST_CHECK(size == sizeof(*h) + 2 && h->x == 0 && h->y == 0);
    COMPAT_VM_TEST_CHECK(((BYTE *)(h + 1))[0] == 'A');
    HeapFree(GetProcessHeap(), 0, copy);
    /* This unit models the acknowledgement, not a real BIOS application. */
    COMPAT_VM_TEST_CHECK(!compat_vm_text_finish(text, ERROR_SUCCESS));
    q.operation = COMPAT_CONSOLE_IO_SCREEN_INFO;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
    COMPAT_VM_TEST_CHECK(r.state.width == 1 && r.state.height == 1);
    COMPAT_VM_TEST_CHECK(!compat_vm_text_begin(text, FALSE));
    q.operation = COMPAT_CONSOLE_IO_PREPARE_TEXT_REGION;
    q.state.width = q.state.height = 3;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
    compat_vm_text_disconnect(text);
    q.operation = COMPAT_CONSOLE_IO_SCREEN_INFO;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
    COMPAT_VM_TEST_CHECK(r.state.width == 1 && r.state.height == 1);
    compat_vm_text_destroy(text);
    return 0;
}

static int compat_vm_test_multibyte_pages(void)
{
    const struct { UINT page; BYTE first, second; WCHAR character; } cases[] = {
        {932, 0x82, 0xa0, 0x3042}, {936, 0xd6, 0xd0, 0x4e2d},
        {949, 0xb0, 0xa1, 0xac00}, {950, 0xa4, 0xa4, 0x4e2d}
    };
    unsigned i;
    for (i = 0; i < ARRAYSIZE(cases); ++i) {
        struct { compat_vm_text_header h; BYTE cells[8]; } initial = {
            {4, 1, 0, 0, 0x0607, 3, 0, 437, 16}, {'A',7,0,2,0,3,'B',4}
        };
        compat_vm_text *text = NULL;
        compat_console_io_request q = {0}; compat_console_io_reply r = {0};
        compat_console_io_cell cells[4], raw[4], clipped;
        initial.h.codepage = cases[i].page;
        initial.cells[2] = cases[i].first; initial.cells[4] = cases[i].second;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_create(&initial, sizeof(initial), &text));
        q.operation = COMPAT_CONSOLE_IO_READ_CELLS_W;
        q.state.width = 4; q.state.height = 1; q.state.right = 3; r.data = (BYTE *)cells;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
        COMPAT_VM_TEST_CHECK(cells[0].character == 'A' && cells[0].attribute == 7);
        COMPAT_VM_TEST_CHECK(cells[1].character == cases[i].character && cells[1].attribute == (2|COMMON_LVB_LEADING_BYTE));
        COMPAT_VM_TEST_CHECK(cells[2].character == cases[i].character && cells[2].attribute == (3|COMMON_LVB_TRAILING_BYTE));
        COMPAT_VM_TEST_CHECK(cells[3].character == 'B' && cells[3].attribute == 4);
        q.state.width = 1; q.state.left = q.state.right = 2; r.data = (BYTE *)&clipped;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
        COMPAT_VM_TEST_CHECK(clipped.character == cases[i].character && (clipped.attribute & COMMON_LVB_TRAILING_BYTE));
        q.operation = COMPAT_CONSOLE_IO_PUBLICATION_BEGIN;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
        q.operation = COMPAT_CONSOLE_IO_WRITE_CELLS_W;
        q.state.width = 4; q.state.left = 0; q.state.right = 3;
        q.data = (BYTE *)cells; q.bytes = sizeof(cells);
        cells[0].character = 'Z'; cells[2].attribute = COMMON_LVB_LEADING_BYTE | 3;
        COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &q, &r) == ERROR_NO_UNICODE_TRANSLATION);
        q.operation = COMPAT_CONSOLE_IO_READ_CELLS_A; r.data = (BYTE *)raw;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
        COMPAT_VM_TEST_CHECK(raw[0].character == 'A' && raw[1].character == cases[i].first && raw[2].character == cases[i].second);
        cells[2].attribute = COMMON_LVB_TRAILING_BYTE | 3;
        q.operation = COMPAT_CONSOLE_IO_WRITE_CELLS_W;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
        COMPAT_VM_TEST_CHECK(!compat_vm_text_finish(text, ERROR_SUCCESS));
        q.operation = COMPAT_CONSOLE_IO_READ_CELLS_A;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
        COMPAT_VM_TEST_CHECK(raw[0].character == 'Z' && raw[1].character == cases[i].first && raw[2].character == cases[i].second);
        compat_vm_text_destroy(text);
        initial.cells[6] = cases[i].first;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_create(&initial, sizeof(initial), &text));
        q.operation = COMPAT_CONSOLE_IO_READ_CELLS_W;
        COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &q, &r) == ERROR_NO_UNICODE_TRANSLATION);
        compat_vm_text_destroy(text);
    }
    return 0;
}

static int compat_vm_test_cursor_sizes(void)
{
    const unsigned heights[] = {8, 14, 16, 32};
    struct { compat_vm_text_header h; BYTE cells[4]; } seed = {{2,1,0,0,0,3,0,437,0}};
    compat_vm_text *text;
    compat_vm_text_publication view;
    compat_console_io_reply r = {0};
    for (unsigned i = 0; i < ARRAYSIZE(heights); ++i) {
        unsigned h = seed.h.font_height = heights[i];
        COMPAT_VM_TEST_CHECK(!compat_vm_text_create(&seed, sizeof seed, &text));
        COMPAT_VM_TEST_CHECK(!compat_vm_text_begin(text, FALSE));
        for (unsigned size = 1; size <= 100; ++size) for (unsigned visible = 0; visible <= 1; ++visible) {
            unsigned lines = (h * size + 99) / 100;
            compat_console_io_request q = {.operation=COMPAT_CONSOLE_IO_CURSOR_INFO};
            q.state.cursor_size = size;
            q.state.cursor_visible = visible;
            COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
            COMPAT_VM_TEST_CHECK(!compat_vm_text_candidate(text, &view));
            const compat_vm_text_header *page = view.text;
            COMPAT_VM_TEST_CHECK(page->shape == ((visible ? 0 : 0x2000) | ((h-lines)<<8) | (h-1)));
            q.operation = COMPAT_CONSOLE_IO_GET_CURSOR_INFO;
            COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
            COMPAT_VM_TEST_CHECK(r.state.cursor_size == lines*100/h && r.state.cursor_visible == visible);
        }
        compat_vm_text_destroy(text);
    }
    return 0;
}

static int compat_vm_test_split_cursor(void)
{
    struct { compat_vm_text_header h; BYTE cells[4]; } seed = {{2,1,0,0,0x2e01,3,0,437,16}};
    compat_vm_text *text;
    compat_vm_text_publication view;
    compat_console_io_reply r = {0};
    COMPAT_VM_TEST_CHECK(!compat_vm_text_create(&seed, sizeof seed, &text));
    for (unsigned i = 0; i < 3; ++i) {
        compat_console_io_request q = {.operation=COMPAT_CONSOLE_IO_CURSOR_INFO};
        q.state.cursor_size = i == 2 ? 50 : 25;
        q.state.cursor_visible = i != 0;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_begin(text, FALSE));
        COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
        COMPAT_VM_TEST_CHECK(!compat_vm_text_finish(text, 0));
        COMPAT_VM_TEST_CHECK(!compat_vm_text_begin(text, FALSE));
        COMPAT_VM_TEST_CHECK(!compat_vm_text_candidate(text, &view));
        COMPAT_VM_TEST_CHECK(((const compat_vm_text_header *)view.text)->shape == (i == 0 ? 0x2e01u : i == 1 ? 0x0e01u : 0x080fu));
        q.state.cursor_size = 100;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
        COMPAT_VM_TEST_CHECK(compat_vm_text_finish(text, ERROR_WRITE_FAULT) == ERROR_WRITE_FAULT);
        q.operation = COMPAT_CONSOLE_IO_GET_CURSOR_INFO;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
        COMPAT_VM_TEST_CHECK(r.state.cursor_size == (i == 2 ? 50u : 25u) && r.state.cursor_visible == (unsigned)(i != 0));
    }
    compat_vm_text_destroy(text);
    return 0;
}

static int compat_vm_test_bios_rows(BOOL video)
{
    struct { compat_vm_text_header h; BYTE cells[80*25*2]; } seed = {{80,25,3,24,0x0607,3,0,437,16},{'A',7}};
    struct { compat_console_text_style style; BYTE cells[80*50*2]; } frame = {0};
    compat_vm_text *text;
    compat_vm_text_publication view;
    compat_console_io_reply r = {0};
    compat_console_dos_snapshot snap;
    r.data = (BYTE *)&snap;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_create(&seed, sizeof seed, &text));
    for (unsigned i = 0; i < 4; ++i) {
        unsigned rows = i == 1 ? 25 : 50, height = 400 / rows;
        compat_console_io_request q = {.operation=COMPAT_CONSOLE_IO_PREPARE_TEXT_REGION};
        q.state.width = 80; q.state.height = rows;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_begin(text, FALSE));
        if (video) {
            compat_console_video_description d = {.width=80,.height=rows,.stride=160,
                .bytes=sizeof(frame.style)+160*rows,.kind=COMPAT_CONSOLE_VIDEO_TEXT_FRAME};
            frame.style = (compat_console_text_style){.font_height=height,.cursor_column=i==3 ? -1 : 5,
                .cursor_row=rows-1,.cursor_start=5,.cursor_height=2,.cursor_visible=i!=1,.cursor_height1=i==2};
            frame.cells[0] = 'B'; frame.cells[1] = 0x1e;
            q.operation = COMPAT_CONSOLE_IO_VIDEO_BEGIN; q.state.mode = i+1;
            q.data = (BYTE *)&d; q.bytes = sizeof d;
            COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
            q.operation = COMPAT_CONSOLE_IO_VIDEO_DATA; q.data = (BYTE *)&frame; q.bytes = d.bytes;
        }
        COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
        COMPAT_VM_TEST_CHECK(!compat_vm_text_candidate(text, &view));
        const compat_vm_text_header *page = view.text;
        COMPAT_VM_TEST_CHECK(page->rows == rows && page->font_height == height && page->page == 0 && page->mode == 3);
        if (video && i < 2) COMPAT_VM_TEST_CHECK(page->shape == (i ? 0x2000u : 0x0506u));
        /* MLTITASK rejects visible split VIDEO and out-of-frame coordinates. */
        DWORD status = i < 2 ? 0 : ERROR_NOT_SUPPORTED;
        COMPAT_VM_TEST_CHECK(compat_vm_text_finish(text, status) == status);
        q.operation = COMPAT_CONSOLE_IO_DOS_SNAPSHOT;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
        COMPAT_VM_TEST_CHECK(r.state.height == (i ? 25 : 50) && r.state.pointer_y == (i ? 16 : 8));
        COMPAT_VM_TEST_CHECK(snap.cells[0].character == (video ? 'B' : 'A') && snap.cells[0].attribute == (video ? 0x1e : 7));
        COMPAT_VM_TEST_CHECK(r.state.x == (video ? 5 : 3) && r.state.y == (video && !i ? 49 : 24));
        COMPAT_VM_TEST_CHECK(r.state.cursor_visible == (unsigned)(!video || !i));
        q.operation = COMPAT_CONSOLE_IO_SNAPSHOT_BEGIN;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r) && r.state.pointer_y == (i ? 16 : 8));
        q.operation = COMPAT_CONSOLE_IO_SNAPSHOT_END;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r) && r.state.pointer_y == (i ? 16 : 8));
        if (!video && i) break;
    }
    if (video) {
        BYTE tile[COMPAT_CONSOLE_IO_TILE_BYTES];
        r.data = tile;
        compat_console_io_request q = {.operation=COMPAT_CONSOLE_IO_READ_TEXT_CONFIGURATION};
        COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
        COMPAT_VM_TEST_CHECK(((const compat_console_text_style *)tile)->font_height == 16);
        COMPAT_VM_TEST_CHECK(!compat_vm_text_begin(text, FALSE));
        q.operation = COMPAT_CONSOLE_IO_PREPARE_TEXT_REGION;
        q.state.width = 80; q.state.height = 50;
        COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &q, &r));
        COMPAT_VM_TEST_CHECK(!compat_vm_text_finish(text, 0));
        q.operation = COMPAT_CONSOLE_IO_READ_TEXT_CONFIGURATION;
        COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &q, &r) == ERROR_NOT_FOUND);
    }
    compat_vm_text_destroy(text);
    return 0;
}

static int compat_vm_test_boundaries(void)
{
    static struct { compat_vm_text_header h; BYTE cells[161*97*2]; } seed = {{160,96,0,0,0x0607,3,7,437,16}};
    compat_vm_text *s=NULL;
    compat_console_io_request q = {0};
    compat_console_io_reply r = {0};
    int bad = 0;
    for (unsigned i=0;i<6;i++) {
        compat_vm_text_header h=seed.h;
        switch (i) {
        case 0: h.columns++; break;
        case 1: h.rows++; break;
        case 2: h.mode=4; break;
        case 3: h.page=8; break;
        case 4: h.shape=65536; break;
        case 5: h.mode=7; break;
        }
        seed.h=h;
        DWORD e=compat_vm_text_create(&seed,sizeof h+2*h.columns*h.rows,&s);
        if (i==5) { COMPAT_VM_TEST_CHECK(!e); break; }
        if (e!=ERROR_INVALID_DATA) { fprintf(stderr,"descriptor %u accepted\n",i); bad++; }
        compat_vm_text_destroy(s);
        seed.h=(compat_vm_text_header){160,96,0,0,0x0607,3,7,437,16};
    }
    q.operation=COMPAT_CONSOLE_IO_SNAPSHOT_END;
    if (compat_vm_text_dispatch(s,&q,&r)!=ERROR_INVALID_STATE) { fprintf(stderr,"unpaired snapshot end\n"); bad++; }
    q.operation=COMPAT_CONSOLE_IO_SNAPSHOT_BEGIN;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(s,&q,&r));
    q.operation=COMPAT_CONSOLE_IO_SNAPSHOT_END;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(s,&q,&r));
    bad+=compat_vm_text_dispatch(s,&q,&r)!=ERROR_INVALID_STATE;
    q.operation=COMPAT_CONSOLE_IO_PUBLICATION_ABORT;
    bad+=compat_vm_text_dispatch(s,&q,&r)!=ERROR_INVALID_STATE;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_begin(s,FALSE));
    q.operation=COMPAT_CONSOLE_IO_CURSOR_INFO;
    q.state.cursor_size=25; q.state.cursor_visible=2;
    bad+=compat_vm_text_dispatch(s,&q,&r)!=ERROR_INVALID_PARAMETER;
    compat_console_io_cell cells[]={{'A',7},{256,7}};
    q.state=(compat_console_io_state){.width=2,.height=1,.right=1};
    q.data=(BYTE *)cells; q.bytes=sizeof cells;
    q.operation=COMPAT_CONSOLE_IO_WRITE_CELLS_A;
    bad+=compat_vm_text_dispatch(s,&q,&r)!=ERROR_NOT_SUPPORTED;
    cells[1]=(compat_console_io_cell){'B',0x4000};
    bad+=compat_vm_text_dispatch(s,&q,&r)!=ERROR_NOT_SUPPORTED;
    q.operation=COMPAT_CONSOLE_IO_WRITE_CELLS_W;
    bad+=compat_vm_text_dispatch(s,&q,&r)!=ERROR_NOT_SUPPORTED;
    compat_vm_text_publication v;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_candidate(s,&v));
    bad+=memcmp(v.text,&seed,v.text_bytes)!=0;
    q.operation=COMPAT_CONSOLE_IO_PUBLICATION_ABORT;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(s,&q,&r));
    bad+=compat_vm_text_dispatch(s,&q,&r)!=ERROR_INVALID_STATE;
    compat_vm_text_destroy(s);
    COMPAT_VM_TEST_CHECK(!bad);
    return 0;
}

int main(void)
{
    struct { compat_vm_text_header h; uint8_t cells[8]; } frame = {
        {2, 2, 0, 0, 0x0607, 3, 0, 437, 16},
        {'A', 7, 'B', 7, 'C', 7, 'D', 7}
    };
    compat_vm_text *text = NULL;
    compat_console_io_cell cell = {'Z', 0x2f}, result[4];
    compat_console_io_request request = {0};
    compat_console_io_reply reply = {0};
    compat_vm_text_publication candidate;
    void *application;
    uint32_t application_bytes;
    COMPAT_VM_TEST_CHECK(!(compat_vm_test_boundaries() | compat_vm_test_cursor_sizes() | compat_vm_test_split_cursor() | compat_vm_test_bios_rows(FALSE) | compat_vm_test_bios_rows(TRUE)));
    COMPAT_VM_TEST_CHECK(!compat_vm_test_codepage_isolation());
    COMPAT_VM_TEST_CHECK(!compat_vm_test_multibyte_pages());
    COMPAT_VM_TEST_CHECK(!compat_vm_test_region_transaction());
    COMPAT_VM_TEST_CHECK(!compat_vm_test_publication_video());
    COMPAT_VM_TEST_CHECK(!compat_vm_test_fill_transaction());
    COMPAT_VM_TEST_CHECK(compat_vm_text_create(&frame, sizeof(frame) - 1, &text) == ERROR_INVALID_DATA);
    COMPAT_VM_TEST_CHECK(!text);
    struct { compat_vm_text_header h; uint8_t cells[160]; } wide={{80,1,0,0,0x0607,3,0,437,16},{'A',7}};
    COMPAT_VM_TEST_CHECK(!compat_vm_text_create(&wide,sizeof wide,&text));
    request.operation = COMPAT_CONSOLE_IO_DOS_SNAPSHOT;
    compat_console_dos_snapshot dos;
    reply.data=(uint8_t *)&dos;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text,&request,&reply) && reply.bytes==COMPAT_CONSOLE_DOS_SNAPSHOT_BYTES(1));
    COMPAT_VM_TEST_CHECK(reply.state.mode==437 && reply.state.count==437 && reply.state.pointer_x==1 && reply.state.pointer_y==16);
    COMPAT_VM_TEST_CHECK(dos.cells[0].character=='A' && dos.cells[0].attribute==7 && !dos.hwnd && dos.layout_error==ERROR_NOT_SUPPORTED);
    compat_vm_text_destroy(text);
    COMPAT_VM_TEST_CHECK(!compat_vm_text_create(&frame, sizeof(frame), &text));
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text,&request,&reply)==ERROR_INVALID_DATA); /* Not VGA width. */
    request.state.width=80;
    request.operation = COMPAT_CONSOLE_IO_BARRIER;
    request.state.x=1;request.state.cursor_size=25;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_apply(text,&request,&reply));
    COMPAT_VM_TEST_CHECK(!compat_vm_text_candidate(text,&candidate));
    COMPAT_VM_TEST_CHECK(((const compat_vm_text_header *)candidate.text)->x==1 &&
        (((const compat_vm_text_header *)candidate.text)->shape&0x2000));
    COMPAT_VM_TEST_CHECK(compat_vm_text_finish(text,ERROR_OPERATION_ABORTED)==ERROR_OPERATION_ABORTED);
    request=(compat_console_io_request){0};
    frame.cells[0] = 'X'; /* Creation owns its copy. */
    request.operation = COMPAT_CONSOLE_IO_READ_CELLS_W;
    request.state.width = request.state.height = 1;
    reply.data = (uint8_t *)result;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    COMPAT_VM_TEST_CHECK(result[0].character == 'A' && result[0].attribute == 7);
    request.operation = COMPAT_CONSOLE_IO_SNAPSHOT_BEGIN;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    COMPAT_VM_TEST_CHECK(reply.state.mode==1 && reply.state.width && reply.state.cursor_visible && reply.state.cursor_size==12);
    /* Individual Console APIs must still agree with the atomic snapshot. */
    request.operation = COMPAT_CONSOLE_IO_SCREEN_INFO;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    request.operation = COMPAT_CONSOLE_IO_GET_CURSOR_INFO;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    COMPAT_VM_TEST_CHECK(reply.state.cursor_visible && reply.state.cursor_size == 12);
    request.operation = COMPAT_CONSOLE_IO_READ_CELLS_W;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    COMPAT_VM_TEST_CHECK(result[0].character == 'A' && result[0].attribute == 7);
    request.operation = COMPAT_CONSOLE_IO_PUBLICATION_BEGIN;
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &request, &reply) == ERROR_BUSY);
    request.operation = COMPAT_CONSOLE_IO_SNAPSHOT_END;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    request.operation = COMPAT_CONSOLE_IO_PUBLICATION_BEGIN;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &request, &reply) == ERROR_BUSY);
    request.operation = COMPAT_CONSOLE_IO_WRITE_CELLS_W;
    request.data = (uint8_t *)&cell; request.bytes = sizeof(cell);
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    COMPAT_VM_TEST_CHECK(!compat_vm_text_candidate(text, &candidate));
    COMPAT_VM_TEST_CHECK(candidate.text_bytes == sizeof(frame) && !candidate.video && ((const uint8_t *)candidate.text)[sizeof(frame.h)] == 'Z');
    COMPAT_VM_TEST_CHECK(!compat_vm_test_copy_application(text, &application, &application_bytes));
    COMPAT_VM_TEST_CHECK(application_bytes == candidate.text_bytes && !memcmp(application, candidate.text, application_bytes));
    HeapFree(GetProcessHeap(), 0, application);
    COMPAT_VM_TEST_CHECK(compat_vm_text_finish(text, ERROR_OPERATION_ABORTED) == ERROR_OPERATION_ABORTED);
    request.operation = COMPAT_CONSOLE_IO_READ_CELLS_W;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    COMPAT_VM_TEST_CHECK(result[0].character == 'A'); /* Failed guest application cannot commit. */
    request.operation = COMPAT_CONSOLE_IO_PUBLICATION_BEGIN;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    request.operation = COMPAT_CONSOLE_IO_WRITE_CELLS_W;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    COMPAT_VM_TEST_CHECK(!compat_vm_text_finish(text, ERROR_SUCCESS));
    COMPAT_VM_TEST_CHECK(compat_vm_text_finish(text, ERROR_SUCCESS) == ERROR_INVALID_STATE);
    request.operation = COMPAT_CONSOLE_IO_READ_CELLS_W;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    COMPAT_VM_TEST_CHECK(result[0].character == 'Z' && result[0].attribute == 0x2f);
    /* Follow NTVWM's publication order: cell writes, cursor, viewport,
     * cursor shape, then default attribute. Only guest application commits. */
    request.operation = COMPAT_CONSOLE_IO_SCREEN_INFO;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    COMPAT_VM_TEST_CHECK(reply.state.attribute == 7); /* A cell write is not a default change. */
    request.operation = COMPAT_CONSOLE_IO_ATTRIBUTE; request.state.attribute = 0x1e;
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &request, &reply) == ERROR_INVALID_STATE);
    request.operation = COMPAT_CONSOLE_IO_WINDOW_RECT;
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &request, &reply) == ERROR_INVALID_STATE);
    request.operation = COMPAT_CONSOLE_IO_PUBLICATION_BEGIN;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    request.operation = COMPAT_CONSOLE_IO_CURSOR_POSITION; request.state.x = 1;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    request.operation = COMPAT_CONSOLE_IO_WINDOW_RECT;
    request.state.mode = 1; request.state.right = request.state.bottom = 1;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    request.state.mode = 0; request.state.right = request.state.bottom = 0;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    request.state.right = 1;
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &request, &reply) == ERROR_NOT_SUPPORTED);
    request.state.mode = 1; request.state.right = 0;
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &request, &reply) == ERROR_NOT_SUPPORTED);
    request.state.mode = 2;
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &request, &reply) == ERROR_INVALID_PARAMETER);
    request.operation = COMPAT_CONSOLE_IO_CURSOR_INFO;
    request.state.cursor_visible = 1; request.state.cursor_size = 25;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    request.operation = COMPAT_CONSOLE_IO_ATTRIBUTE;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    request.state.attribute = 256;
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &request, &reply) == ERROR_NOT_SUPPORTED);
    request.operation = COMPAT_CONSOLE_IO_SCREEN_INFO;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    COMPAT_VM_TEST_CHECK(reply.state.attribute == 0x1e && reply.state.x == 1);
    COMPAT_VM_TEST_CHECK(compat_vm_text_finish(text, ERROR_OPERATION_ABORTED) == ERROR_OPERATION_ABORTED);
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    COMPAT_VM_TEST_CHECK(reply.state.attribute == 7 && reply.state.x == 0);
    request.operation = COMPAT_CONSOLE_IO_PUBLICATION_BEGIN;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    request.operation = COMPAT_CONSOLE_IO_ATTRIBUTE; request.state.attribute = 0x1e;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    COMPAT_VM_TEST_CHECK(!compat_vm_text_finish(text, ERROR_SUCCESS));
    request.operation = COMPAT_CONSOLE_IO_SCREEN_INFO;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    COMPAT_VM_TEST_CHECK(reply.state.attribute == 0x1e);
    request.operation = COMPAT_CONSOLE_IO_PUBLICATION_BEGIN;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    request.operation = COMPAT_CONSOLE_IO_ATTRIBUTE; request.state.attribute = 0x70;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    request.operation = COMPAT_CONSOLE_IO_PUBLICATION_ABORT;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    request.operation = COMPAT_CONSOLE_IO_SCREEN_INFO;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    COMPAT_VM_TEST_CHECK(reply.state.attribute == 0x1e);
    request.operation = COMPAT_CONSOLE_IO_READ_CELLS_W;
    request.state.bottom = 0;
    request.state.right = 2; request.state.width = 3;
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &request, &reply) == ERROR_INVALID_PARAMETER);
    request.operation = COMPAT_CONSOLE_IO_BARRIER;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    /* The nested DOS startup repeats its current extent. It must not resize,
     * lose cells/cursor, or claim a different guest mode has been applied. */
    request.operation = COMPAT_CONSOLE_IO_BUFFER_SIZE;
    request.state.width = frame.h.columns; request.state.height = frame.h.rows;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    ++request.state.width;
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &request, &reply) == ERROR_NOT_SUPPORTED);
    request.state.width = 0;
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &request, &reply) == ERROR_INVALID_PARAMETER);
    request.operation = COMPAT_CONSOLE_IO_SCREEN_INFO;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    COMPAT_VM_TEST_CHECK(reply.state.width == (int32_t)frame.h.columns &&
        reply.state.height == (int32_t)frame.h.rows && reply.state.attribute == 0x1e);
    request.operation = COMPAT_CONSOLE_IO_PREPARE_TEXT_REGION;
    request.state.width = frame.h.columns; request.state.height = frame.h.rows;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    ++request.state.width;
    /* Changed visible geometry now requires an explicit candidate/guest ack. */
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &request, &reply) == ERROR_INVALID_STATE);
    request.state.width = 1; request.state.height = 1;
    request.operation = COMPAT_CONSOLE_IO_CODE_PAGE;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply) && reply.state.count == 437);
    request.operation = 22; /* Retired window queries. */
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &request, &reply) == ERROR_INVALID_STATE);
    request.operation = COMPAT_CONSOLE_IO_PUBLICATION_BEGIN;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    request.operation = COMPAT_CONSOLE_IO_BARRIER;
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &request, &reply) == ERROR_BUSY);
    request.operation = COMPAT_CONSOLE_IO_WRITE_CELLS_W;
    request.state.right = 0; request.state.width = 1;
    cell.character = 0x4e00;
    COMPAT_VM_TEST_CHECK(compat_vm_text_dispatch(text, &request, &reply) == ERROR_NO_UNICODE_TRANSLATION);
    request.operation = COMPAT_CONSOLE_IO_PUBLICATION_ABORT;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    request.operation = COMPAT_CONSOLE_IO_PUBLICATION_BEGIN;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    request.operation = COMPAT_CONSOLE_IO_ATTRIBUTE; request.state.attribute = 0x70;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    compat_vm_text_disconnect(text);
    request.operation = COMPAT_CONSOLE_IO_SCREEN_INFO;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    COMPAT_VM_TEST_CHECK(reply.state.attribute == 0x1e);
    request.operation = COMPAT_CONSOLE_IO_SNAPSHOT_BEGIN;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    compat_vm_text_disconnect(text);
    compat_vm_text_disconnect(text);
    request.operation = COMPAT_CONSOLE_IO_PUBLICATION_BEGIN;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    request.operation = COMPAT_CONSOLE_IO_PUBLICATION_ABORT;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    compat_vm_text_destroy(text);
    frame.h.shape = 0x2e01; /* hidden, scanlines 14..15 and 0..1 */
    COMPAT_VM_TEST_CHECK(!compat_vm_text_create(&frame, sizeof(frame), &text));
    request.operation = COMPAT_CONSOLE_IO_GET_CURSOR_INFO;
    COMPAT_VM_TEST_CHECK(!compat_vm_text_dispatch(text, &request, &reply));
    COMPAT_VM_TEST_CHECK(!reply.state.cursor_visible && reply.state.cursor_size == 25);
    compat_vm_text_destroy(text);
    frame.h.codepage = CP_OEMCP;
    COMPAT_VM_TEST_CHECK(compat_vm_text_create(&frame, sizeof(frame), &text) == ERROR_INVALID_DATA);
    COMPAT_VM_TEST_CHECK(!text);
    frame.h.codepage = CP_UTF8;
    COMPAT_VM_TEST_CHECK(compat_vm_text_create(&frame, sizeof(frame), &text) == ERROR_NOT_SUPPORTED);
    COMPAT_VM_TEST_CHECK(!text);
    printf("PASS %u VM text ownership/publication assertions\n", compat_vm_test_checks);
    return 0;
}
