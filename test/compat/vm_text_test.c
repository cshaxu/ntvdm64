#include "compat/include/mvdm_vm_text.h"
#include "ntvwm-exe/native_console_text_frame.h"
#include <stdio.h>
#include <string.h>

static unsigned checks;
#define CHECK(x) do { ++checks; if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); return 1; } } while (0)

static DWORD copy_application(ntvdm_vm_text *text, void **bytes, uint32_t *size)
{
    ntvdm_vm_text_publication view;
    DWORD error = ntvdm_vm_text_candidate(text, &view);
    *bytes = NULL;
    *size = 0;
    return error ? error : ntvdm_vm_text_pack(&view, bytes, size);
}

static int publication_video(void)
{
    struct { ntvdm_vm_text_header h; uint8_t cells[2]; } initial = {
        {1, 1, 0, 0, 0x0607, 3, 0, 437, 16}, {'A', 7}
    };
    struct { console_text_style style; uint8_t cells[2]; } frame = {0};
    console_video_description description = {0};
    console_io_request q = {0};
    console_io_reply r = {0};
    ntvdm_vm_text_publication view;
    void *application = NULL;
    uint32_t application_bytes;
    ntvdm_vm_video_application trailer;
    console_text_configuration configuration;
    BYTE tile[CONSOLE_IO_TILE_BYTES];
    ntvdm_vm_text *text = NULL;
    ntvwm_mouse mouse = {0};
    INPUT_RECORD input[2];
    console_frame_mouse_input enter = {0};
    DWORD count = 0;
    frame.style.font_height = 16;
    frame.style.fonts[0][65][0] = 0x7e;
    frame.cells[0] = 'A'; frame.cells[1] = 7;
    description.kind = CONSOLE_VIDEO_TEXT_FRAME;
    description.width = description.height = 1; description.stride = 2;
    description.bytes = sizeof(console_text_style) + 2;
    description.palette[7] = 0xaaaaaa;
    CHECK(!ntvwm_mouse_geometry(&mouse, (SMALL_RECT){0, 0, 0, 0}, 16));
    enter.action = CONSOLE_MOUSE_ENTER; enter.width = 8; enter.height = 16;
    CHECK(!ntvwm_mouse_input(&mouse, &enter, input, &count));
    CHECK(mouse.visible);
    ntvwm_mouse_compose(ntvwm_pointer_cell(&mouse), &description, (BYTE *)&frame);
    CHECK(frame.cells[0] == 'A' && frame.cells[1] == (7 ^ 0x77));
    CHECK(!ntvdm_vm_text_create(&initial, sizeof(initial.h) + 2, &text));
    q.operation = CONSOLE_IO_READ_TEXT_CONFIGURATION; r.data = tile;
    CHECK(ntvdm_vm_text_dispatch(text, &q, &r) == ERROR_NOT_FOUND);
    q.operation = CONSOLE_IO_VIDEO_BEGIN; q.state.mode = 1;
    q.bytes = sizeof(description); q.data = (uint8_t *)&description;
    CHECK(ntvdm_vm_text_dispatch(text, &q, &r) == ERROR_INVALID_STATE);
    q.operation = CONSOLE_IO_PUBLICATION_BEGIN;
    CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
    q.operation = CONSOLE_IO_VIDEO_BEGIN;
    CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
    CHECK(ntvdm_vm_text_candidate(text, &view) == ERROR_INVALID_STATE);
    CHECK(ntvdm_vm_text_finish(text, 0) == ERROR_INVALID_STATE);
    CHECK(copy_application(text, &application, &application_bytes) == ERROR_INVALID_STATE);
    CHECK(!application && !application_bytes);
    q.operation = CONSOLE_IO_VIDEO_DATA; q.bytes = sizeof(console_text_style);
    q.data = (uint8_t *)&frame;
    CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
    CHECK(ntvdm_vm_text_candidate(text, &view) == ERROR_INVALID_STATE);
    q.state.count = sizeof(console_text_style); q.bytes = 2; q.data = frame.cells;
    CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
    CHECK(!ntvdm_vm_text_candidate(text, &view));
    CHECK(view.video_serial == 1 && view.video->palette[7] == 0xaaaaaa &&
        ((const console_text_style *)view.video_bytes)->fonts[0][65][0] == 0x7e);
    CHECK(!copy_application(text, &application, &application_bytes));
    CHECK(application_bytes == sizeof(initial.h) + 2 + sizeof(trailer) + description.bytes);
    memcpy(&trailer, (uint8_t *)application + sizeof(initial.h) + 2, sizeof(trailer));
    CHECK(trailer.signature == NTVDM_VM_VIDEO_SIGNATURE &&
        trailer.version == NTVDM_VM_VIDEO_VERSION &&
        !memcmp(&trailer.description, &description, sizeof(description)));
    CHECK(!memcmp((uint8_t *)application + sizeof(initial.h) + 2 + sizeof(trailer),
        &frame, description.bytes));
    CHECK(((uint8_t *)application)[sizeof(initial.h) + 2 + sizeof(trailer) +
        sizeof(console_text_style) + 1] == (7 ^ 0x77));
    frame.style.fonts[0][65][0] = 0; description.palette[7] = 0;
    CHECK(((const console_text_style *)view.video_bytes)->fonts[0][65][0] == 0x7e &&
        view.video->palette[7] == 0xaaaaaa); /* Owned copies, not publisher buffers. */
    q.operation = CONSOLE_IO_PRESENT_BARRIER;
    CHECK(ntvdm_vm_text_dispatch(text, &q, &r) == ERROR_BUSY);
    CHECK(ntvdm_vm_text_finish(text, ERROR_WRITE_FAULT) == ERROR_WRITE_FAULT);
    CHECK(ntvdm_vm_text_dispatch(text, &q, &r) == ERROR_NOT_FOUND);
    CHECK(((uint8_t *)application)[sizeof(initial.h)] == 'A');
    CHECK(((uint8_t *)application)[sizeof(initial.h) + 2 + sizeof(trailer) +
        offsetof(console_text_style, fonts) + 65 * 32] == 0x7e);
    HeapFree(GetProcessHeap(), 0, application); application = NULL;
    q.operation = CONSOLE_IO_PUBLICATION_BEGIN;
    CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
    q.operation = CONSOLE_IO_VIDEO_BEGIN; q.state.mode = 2;
    q.data = (uint8_t *)&description; q.bytes = sizeof(description);
    CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
    q.operation = CONSOLE_IO_VIDEO_DATA; q.state.count = 0;
    q.data = (uint8_t *)&frame; q.bytes = description.bytes;
    CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
    CHECK(!ntvdm_vm_text_candidate(text, &view));
    CHECK(!ntvdm_vm_text_finish(text, 0)); /* Application owner's success only. */
    {
        uint32_t offset = 0, revision = 0;
        q.operation = CONSOLE_IO_SNAPSHOT_BEGIN;
        CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
        while (offset < sizeof(configuration)) {
            q.operation = CONSOLE_IO_READ_TEXT_CONFIGURATION;
            q.state.count = offset; q.state.mode = revision;
            CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
            CHECK(r.state.mode == 2 && r.state.count == sizeof(configuration));
            CHECK(r.bytes == min(sizeof(configuration) - offset, CONSOLE_IO_TILE_BYTES));
            memcpy((BYTE *)&configuration + offset, tile, r.bytes);
            offset += r.bytes; revision = r.state.mode;
        }
        CHECK(!memcmp(&configuration.style, &frame.style, sizeof(frame.style)));
        CHECK(!memcmp(configuration.palette, description.palette, sizeof(configuration.palette)));
        /* A caller may resume inside either range, including the split. */
        {
            const uint32_t offsets[] = {1, sizeof(frame.style) - 1, sizeof(frame.style),
                sizeof(frame.style) + 1, sizeof(configuration) - 1};
            for (unsigned i = 0; i < ARRAYSIZE(offsets); ++i) {
                q.state.count = offsets[i];
                CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
                CHECK(r.bytes == min(sizeof(configuration) - offsets[i], CONSOLE_IO_TILE_BYTES));
                CHECK(!memcmp(tile, (BYTE *)&configuration + offsets[i], r.bytes));
            }
        }
        q.state.count = 0; q.state.mode = 1;
        CHECK(ntvdm_vm_text_dispatch(text, &q, &r) == ERROR_RETRY);
        q.state.count = sizeof(configuration); q.state.mode = 2;
        CHECK(ntvdm_vm_text_dispatch(text, &q, &r) == ERROR_INVALID_PARAMETER);
        q.state.count = 1; q.state.mode = 0;
        CHECK(ntvdm_vm_text_dispatch(text, &q, &r) == ERROR_INVALID_PARAMETER);
        q.operation = CONSOLE_IO_SNAPSHOT_END;
        CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
        q.state.mode = 2; q.state.count = 0;
    }
    q.operation = CONSOLE_IO_PRESENT_BARRIER;
    CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
    q.state.mode = 1;
    CHECK(ntvdm_vm_text_dispatch(text, &q, &r) == ERROR_NOT_FOUND);
    q.state.mode = 3;
    CHECK(ntvdm_vm_text_dispatch(text, &q, &r) == ERROR_NOT_FOUND);
    q.operation = CONSOLE_IO_PUBLICATION_BEGIN;
    CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
    q.operation = CONSOLE_IO_VIDEO_BEGIN; q.data = (uint8_t *)&description;
    q.bytes = sizeof(description);
    CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
    q.operation = CONSOLE_IO_VIDEO_DATA; q.state.count = 1;
    q.data = (uint8_t *)&frame; q.bytes = description.bytes;
    CHECK(ntvdm_vm_text_dispatch(text, &q, &r) == ERROR_INVALID_DATA);
    CHECK(ntvdm_vm_text_candidate(text, &view) == ERROR_INVALID_STATE);
    CHECK(ntvdm_vm_text_finish(text, 0) == ERROR_INVALID_STATE);
    q.operation = CONSOLE_IO_PUBLICATION_ABORT;
    CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
    q.operation = CONSOLE_IO_PRESENT_BARRIER; q.state.mode = 2;
    CHECK(!ntvdm_vm_text_dispatch(text, &q, &r)); /* Failed batch preserves last applied serial. */
    ntvdm_vm_text_disconnect(text);
    CHECK(ntvdm_vm_text_dispatch(text, &q, &r) == ERROR_NOT_FOUND);
    q.operation = CONSOLE_IO_READ_TEXT_CONFIGURATION; q.state.count = 0; q.state.mode = 2;
    CHECK(!ntvdm_vm_text_dispatch(text, &q, &r) && r.state.mode == 2);
    CHECK(!ntvdm_vm_text_begin(text, TRUE) && ntvdm_vm_text_pending(text) == 2);
    frame.cells[0] = 'Z';
    q.operation = CONSOLE_IO_VIDEO_BEGIN; q.state.mode = 1;
    q.data = (BYTE *)&description; q.bytes = sizeof(description);
    CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
    CHECK(!ntvdm_vm_text_ready(text));
    q.operation = CONSOLE_IO_VIDEO_DATA; q.state.count = 0;
    q.data = (BYTE *)&frame; q.bytes = description.bytes;
    CHECK(!ntvdm_vm_text_dispatch(text, &q, &r) && ntvdm_vm_text_ready(text));
    CHECK(!ntvdm_vm_text_finish(text, 0) && !ntvdm_vm_text_pending(text));
    q.operation = CONSOLE_IO_PRESENT_BARRIER;
    CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
    q.operation = CONSOLE_IO_READ_TEXT_CONFIGURATION; q.state.mode = 2;
    CHECK(ntvdm_vm_text_dispatch(text, &q, &r) == ERROR_RETRY);
    q.state.mode = 0;
    CHECK(!ntvdm_vm_text_dispatch(text, &q, &r) && r.state.mode == 3);
    ZeroMemory(&q, sizeof(q));
    q.operation = CONSOLE_IO_READ_CELLS_A; q.state.width = q.state.height = 1;
    CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
    CHECK(((const console_io_cell *)r.data)->character == 'Z');
    ntvdm_vm_text_destroy(text);
    return 0;
}

static int fill_transaction(void)
{
    struct { ntvdm_vm_text_header h; uint8_t cells[12]; } initial = {
        {3, 2, 1, 1, 0x0607, 3, 0, 437, 16},
        {'A', 1, 'B', 2, 'C', 3, 'D', 4, 'E', 5, 'F', 6}
    };
    const uint8_t expected[] = {'A', 1, 'B', 2, 'Z', 3, 'Z', 4, 'Z', 5, 'F', 6};
    ntvdm_vm_text *text = NULL;
    ntvdm_vm_text_publication view;
    console_io_request q = {0};
    console_io_reply r = {0};
    const ntvdm_vm_text_header *h;
    const uint8_t *cells;
    CHECK(!ntvdm_vm_text_create(&initial, sizeof(initial), &text));
    q.operation = CONSOLE_IO_FILL_CHARACTER;
    q.state.x = 2; q.state.count = 3; q.state.character = 'Z';
    CHECK(ntvdm_vm_text_dispatch(text, &q, &r) == ERROR_INVALID_STATE);
    CHECK(!ntvdm_vm_text_begin(text, FALSE));
    CHECK(!ntvdm_vm_text_dispatch(text, &q, &r) && r.state.count == 3);
    CHECK(!ntvdm_vm_text_candidate(text, &view));
    h = view.text; cells = (const uint8_t *)(h + 1);
    CHECK(!memcmp(cells, expected, sizeof(expected)));
    CHECK(h->x == 1 && h->y == 1);
    CHECK(ntvdm_vm_text_finish(text, ERROR_OPERATION_ABORTED) == ERROR_OPERATION_ABORTED);
    CHECK(!ntvdm_vm_text_begin(text, FALSE));
    CHECK(!ntvdm_vm_text_candidate(text, &view));
    CHECK(!memcmp((const uint8_t *)view.text + sizeof(initial.h), initial.cells, sizeof(initial.cells)));
    q.operation = CONSOLE_IO_FILL_ATTRIBUTE;
    q.state.x = 1; q.state.y = 1; q.state.count = UINT32_MAX; q.state.attribute = 0x1e;
    CHECK(!ntvdm_vm_text_dispatch(text, &q, &r) && r.state.count == 2);
    CHECK(!ntvdm_vm_text_candidate(text, &view));
    cells = (const uint8_t *)view.text + sizeof(initial.h);
    CHECK(!memcmp(cells, initial.cells, 8));
    CHECK(cells[8] == 'E' && cells[9] == 0x1e && cells[10] == 'F' && cells[11] == 0x1e);
    q.state.count = 0; q.state.attribute = 7;
    CHECK(!ntvdm_vm_text_dispatch(text, &q, &r) && !r.state.count);
    q.state.count = 1; q.state.attribute = 0x100;
    CHECK(ntvdm_vm_text_dispatch(text, &q, &r) == ERROR_NOT_SUPPORTED);
    q.state.attribute = 7; q.state.x = 3;
    CHECK(ntvdm_vm_text_dispatch(text, &q, &r) == ERROR_INVALID_PARAMETER);
    q.state.x = -1;
    CHECK(ntvdm_vm_text_dispatch(text, &q, &r) == ERROR_INVALID_PARAMETER);
    CHECK(!ntvdm_vm_text_finish(text, 0));
    CHECK(!ntvdm_vm_text_begin(text, FALSE));
    CHECK(!ntvdm_vm_text_candidate(text, &view));
    cells = (const uint8_t *)view.text + sizeof(initial.h);
    CHECK(cells[9] == 0x1e && cells[11] == 0x1e);
    ntvdm_vm_text_destroy(text);
    return 0;
}

/* The same byte means cent in437 and o-slash in850. Independent VM
 * snapshots must retain their guest codepage across Unicode transactions. */
static int codepage_isolation(void)
{
    struct { ntvdm_vm_text_header h; uint8_t cells[2]; } initial = {
        {1, 1, 0, 0, 0x0607, 3, 0, 437, 16}, {0x9b, 7}
    };
    const UINT pages[2] = {437, 850};
    const WORD characters[2] = {0x00a2, 0x00f8};
    ntvdm_vm_text *text[2] = {NULL, NULL};
    console_io_request q = {0};
    console_io_reply r = {0};
    console_io_cell cell;
    unsigned i, round;
    for (i = 0; i < 2; ++i) {
        initial.h.codepage = pages[i];
        CHECK(!ntvdm_vm_text_create(&initial, sizeof(initial.h) + 2, &text[i]));
    }
    for (round = 0; round < 2; ++round) for (i = 0; i < 2; ++i) {
        ZeroMemory(&q, sizeof(q)); ZeroMemory(&r, sizeof(r));
        q.operation = CONSOLE_IO_CODE_PAGE;
        CHECK(!ntvdm_vm_text_dispatch(text[i], &q, &r) && r.state.count == pages[i]);
        q.operation = CONSOLE_IO_READ_CELLS_W;
        q.state.width = q.state.height = 1; r.data = (BYTE *)&cell;
        CHECK(!ntvdm_vm_text_dispatch(text[i], &q, &r));
        CHECK(cell.character == characters[i] && cell.attribute == 7);
        q.operation = CONSOLE_IO_PUBLICATION_BEGIN;
        CHECK(!ntvdm_vm_text_dispatch(text[i], &q, &r));
        q.operation = CONSOLE_IO_WRITE_CELLS_W;
        q.data = (BYTE *)&cell; q.bytes = sizeof(cell);
        cell.character = 0x4e00; /* Neither admitted SBCS can represent this. */
        CHECK(ntvdm_vm_text_dispatch(text[i], &q, &r) == ERROR_NO_UNICODE_TRANSLATION);
        q.operation = CONSOLE_IO_PUBLICATION_ABORT;
        CHECK(!ntvdm_vm_text_dispatch(text[i], &q, &r));
        q.operation = CONSOLE_IO_PUBLICATION_BEGIN;
        CHECK(!ntvdm_vm_text_dispatch(text[i], &q, &r));
        q.operation = CONSOLE_IO_WRITE_CELLS_W;
        cell.character = characters[i];
        CHECK(!ntvdm_vm_text_dispatch(text[i], &q, &r));
        CHECK(!ntvdm_vm_text_finish(text[i], ERROR_SUCCESS));
        q.operation = CONSOLE_IO_READ_CELLS_A; q.data = NULL; q.bytes = 0;
        CHECK(!ntvdm_vm_text_dispatch(text[i], &q, &r));
        CHECK(cell.character == 0x9b && cell.attribute == 7);
    }
    for (i = 0; i < 2; ++i) ntvdm_vm_text_destroy(text[i]);
    return 0;
}

static int region_transaction(void)
{
    struct { ntvdm_vm_text_header h; uint8_t cells[8]; } initial = {
        {2, 2, 1, 1, 0x0607, 3, 0, 437, 16},
        {'A', 7, 'B', 7, 'C', 7, 'D', 7}
    };
    ntvdm_vm_text *text = NULL;
    console_io_request q = {0};
    console_io_reply r = {0};
    void *copy = NULL;
    uint32_t size;
    ntvdm_vm_text_header *h;
    BYTE *cells;
    CHECK(!ntvdm_vm_text_create(&initial, sizeof(initial), &text));
    q.operation = CONSOLE_IO_PREPARE_TEXT_REGION;
    q.state.width = q.state.height = 3;
    CHECK(ntvdm_vm_text_dispatch(text, &q, &r) == ERROR_INVALID_STATE);
    CHECK(!ntvdm_vm_text_begin(text, FALSE));
    CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
    CHECK(!copy_application(text, &copy, &size));
    CHECK(size == sizeof(*h) + 18);
    h = copy; cells = (BYTE *)(h + 1);
    CHECK(h->columns == 3 && h->rows == 3 && h->x == 1 && h->y == 1);
    CHECK(cells[0] == 'A' && cells[2] == 'B' && cells[6] == 'C' && cells[8] == 'D');
    CHECK(cells[4] == ' ' && cells[5] == 7 && cells[16] == ' ');
    HeapFree(GetProcessHeap(), 0, copy);
    CHECK(ntvdm_vm_text_finish(text, ERROR_NOT_SUPPORTED) == ERROR_NOT_SUPPORTED);
    q.operation = CONSOLE_IO_SCREEN_INFO;
    CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
    CHECK(r.state.width == 2 && r.state.height == 2);
    CHECK(!ntvdm_vm_text_begin(text, FALSE));
    q.operation = CONSOLE_IO_PREPARE_TEXT_REGION;
    q.state.width = 256;
    CHECK(ntvdm_vm_text_dispatch(text, &q, &r) == ERROR_INVALID_PARAMETER);
    q.state.width = q.state.height = 1;
    CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
    CHECK(!copy_application(text, &copy, &size));
    h = copy;
    CHECK(size == sizeof(*h) + 2 && h->x == 0 && h->y == 0);
    CHECK(((BYTE *)(h + 1))[0] == 'A');
    HeapFree(GetProcessHeap(), 0, copy);
    /* This unit models the acknowledgement, not a real BIOS application. */
    CHECK(!ntvdm_vm_text_finish(text, ERROR_SUCCESS));
    q.operation = CONSOLE_IO_SCREEN_INFO;
    CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
    CHECK(r.state.width == 1 && r.state.height == 1);
    CHECK(!ntvdm_vm_text_begin(text, FALSE));
    q.operation = CONSOLE_IO_PREPARE_TEXT_REGION;
    q.state.width = q.state.height = 3;
    CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
    ntvdm_vm_text_disconnect(text);
    q.operation = CONSOLE_IO_SCREEN_INFO;
    CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
    CHECK(r.state.width == 1 && r.state.height == 1);
    ntvdm_vm_text_destroy(text);
    return 0;
}

static int multibyte_pages(void)
{
    const struct { UINT page; BYTE first, second; WCHAR character; } cases[] = {
        {932, 0x82, 0xa0, 0x3042}, {936, 0xd6, 0xd0, 0x4e2d},
        {949, 0xb0, 0xa1, 0xac00}, {950, 0xa4, 0xa4, 0x4e2d}
    };
    unsigned i;
    for (i = 0; i < ARRAYSIZE(cases); ++i) {
        struct { ntvdm_vm_text_header h; BYTE cells[8]; } initial = {
            {4, 1, 0, 0, 0x0607, 3, 0, 437, 16}, {'A',7,0,2,0,3,'B',4}
        };
        ntvdm_vm_text *text = NULL;
        console_io_request q = {0}; console_io_reply r = {0};
        console_io_cell cells[4], raw[4], clipped;
        initial.h.codepage = cases[i].page;
        initial.cells[2] = cases[i].first; initial.cells[4] = cases[i].second;
        CHECK(!ntvdm_vm_text_create(&initial, sizeof(initial), &text));
        q.operation = CONSOLE_IO_READ_CELLS_W;
        q.state.width = 4; q.state.height = 1; q.state.right = 3; r.data = (BYTE *)cells;
        CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
        CHECK(cells[0].character == 'A' && cells[0].attribute == 7);
        CHECK(cells[1].character == cases[i].character && cells[1].attribute == (2|COMMON_LVB_LEADING_BYTE));
        CHECK(cells[2].character == cases[i].character && cells[2].attribute == (3|COMMON_LVB_TRAILING_BYTE));
        CHECK(cells[3].character == 'B' && cells[3].attribute == 4);
        q.state.width = 1; q.state.left = q.state.right = 2; r.data = (BYTE *)&clipped;
        CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
        CHECK(clipped.character == cases[i].character && (clipped.attribute & COMMON_LVB_TRAILING_BYTE));
        q.operation = CONSOLE_IO_PUBLICATION_BEGIN;
        CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
        q.operation = CONSOLE_IO_WRITE_CELLS_W;
        q.state.width = 4; q.state.left = 0; q.state.right = 3;
        q.data = (BYTE *)cells; q.bytes = sizeof(cells);
        cells[0].character = 'Z'; cells[2].attribute = COMMON_LVB_LEADING_BYTE | 3;
        CHECK(ntvdm_vm_text_dispatch(text, &q, &r) == ERROR_NO_UNICODE_TRANSLATION);
        q.operation = CONSOLE_IO_READ_CELLS_A; r.data = (BYTE *)raw;
        CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
        CHECK(raw[0].character == 'A' && raw[1].character == cases[i].first && raw[2].character == cases[i].second);
        cells[2].attribute = COMMON_LVB_TRAILING_BYTE | 3;
        q.operation = CONSOLE_IO_WRITE_CELLS_W;
        CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
        CHECK(!ntvdm_vm_text_finish(text, ERROR_SUCCESS));
        q.operation = CONSOLE_IO_READ_CELLS_A;
        CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
        CHECK(raw[0].character == 'Z' && raw[1].character == cases[i].first && raw[2].character == cases[i].second);
        ntvdm_vm_text_destroy(text);
        initial.cells[6] = cases[i].first;
        CHECK(!ntvdm_vm_text_create(&initial, sizeof(initial), &text));
        q.operation = CONSOLE_IO_READ_CELLS_W;
        CHECK(ntvdm_vm_text_dispatch(text, &q, &r) == ERROR_NO_UNICODE_TRANSLATION);
        ntvdm_vm_text_destroy(text);
    }
    return 0;
}

static int cursor_sizes(void)
{
    const unsigned heights[] = {8, 14, 16, 32};
    struct { ntvdm_vm_text_header h; BYTE cells[4]; } seed = {{2,1,0,0,0,3,0,437,0}};
    ntvdm_vm_text *text;
    ntvdm_vm_text_publication view;
    console_io_reply r = {0};
    for (unsigned i = 0; i < ARRAYSIZE(heights); ++i) {
        unsigned h = seed.h.font_height = heights[i];
        CHECK(!ntvdm_vm_text_create(&seed, sizeof seed, &text));
        CHECK(!ntvdm_vm_text_begin(text, FALSE));
        for (unsigned size = 1; size <= 100; ++size) for (unsigned visible = 0; visible <= 1; ++visible) {
            unsigned lines = (h * size + 99) / 100;
            console_io_request q = {.operation=CONSOLE_IO_CURSOR_INFO};
            q.state.cursor_size = size;
            q.state.cursor_visible = visible;
            CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
            CHECK(!ntvdm_vm_text_candidate(text, &view));
            const ntvdm_vm_text_header *page = view.text;
            CHECK(page->shape == ((visible ? 0 : 0x2000) | ((h-lines)<<8) | (h-1)));
            q.operation = CONSOLE_IO_GET_CURSOR_INFO;
            CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
            CHECK(r.state.cursor_size == lines*100/h && r.state.cursor_visible == visible);
        }
        ntvdm_vm_text_destroy(text);
    }
    return 0;
}

static int split_cursor(void)
{
    struct { ntvdm_vm_text_header h; BYTE cells[4]; } seed = {{2,1,0,0,0x2e01,3,0,437,16}};
    ntvdm_vm_text *text;
    ntvdm_vm_text_publication view;
    console_io_reply r = {0};
    CHECK(!ntvdm_vm_text_create(&seed, sizeof seed, &text));
    for (unsigned i = 0; i < 3; ++i) {
        console_io_request q = {.operation=CONSOLE_IO_CURSOR_INFO};
        q.state.cursor_size = i == 2 ? 50 : 25;
        q.state.cursor_visible = i != 0;
        CHECK(!ntvdm_vm_text_begin(text, FALSE));
        CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
        CHECK(!ntvdm_vm_text_finish(text, 0));
        CHECK(!ntvdm_vm_text_begin(text, FALSE));
        CHECK(!ntvdm_vm_text_candidate(text, &view));
        CHECK(((const ntvdm_vm_text_header *)view.text)->shape == (i == 0 ? 0x2e01u : i == 1 ? 0x0e01u : 0x080fu));
        q.state.cursor_size = 100;
        CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
        CHECK(ntvdm_vm_text_finish(text, ERROR_WRITE_FAULT) == ERROR_WRITE_FAULT);
        q.operation = CONSOLE_IO_GET_CURSOR_INFO;
        CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
        CHECK(r.state.cursor_size == (i == 2 ? 50u : 25u) && r.state.cursor_visible == (unsigned)(i != 0));
    }
    ntvdm_vm_text_destroy(text);
    return 0;
}

static int bios_rows(BOOL video)
{
    struct { ntvdm_vm_text_header h; BYTE cells[80*25*2]; } seed = {{80,25,3,24,0x0607,3,0,437,16},{'A',7}};
    struct { console_text_style style; BYTE cells[80*50*2]; } frame = {0};
    ntvdm_vm_text *text;
    ntvdm_vm_text_publication view;
    console_io_reply r = {0};
    console_dos_snapshot snap;
    r.data = (BYTE *)&snap;
    CHECK(!ntvdm_vm_text_create(&seed, sizeof seed, &text));
    for (unsigned i = 0; i < 4; ++i) {
        unsigned rows = i == 1 ? 25 : 50, height = 400 / rows;
        console_io_request q = {.operation=CONSOLE_IO_PREPARE_TEXT_REGION};
        q.state.width = 80; q.state.height = rows;
        CHECK(!ntvdm_vm_text_begin(text, FALSE));
        if (video) {
            console_video_description d = {.width=80,.height=rows,.stride=160,
                .bytes=sizeof(frame.style)+160*rows,.kind=CONSOLE_VIDEO_TEXT_FRAME};
            frame.style = (console_text_style){.font_height=height,.cursor_column=i==3 ? -1 : 5,
                .cursor_row=rows-1,.cursor_start=5,.cursor_height=2,.cursor_visible=i!=1,.cursor_height1=i==2};
            frame.cells[0] = 'B'; frame.cells[1] = 0x1e;
            q.operation = CONSOLE_IO_VIDEO_BEGIN; q.state.mode = i+1;
            q.data = (BYTE *)&d; q.bytes = sizeof d;
            CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
            q.operation = CONSOLE_IO_VIDEO_DATA; q.data = (BYTE *)&frame; q.bytes = d.bytes;
        }
        CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
        CHECK(!ntvdm_vm_text_candidate(text, &view));
        const ntvdm_vm_text_header *page = view.text;
        CHECK(page->rows == rows && page->font_height == height && page->page == 0 && page->mode == 3);
        if (video && i < 2) CHECK(page->shape == (i ? 0x2000u : 0x0506u));
        /* MLTITASK rejects visible split VIDEO and out-of-frame coordinates. */
        DWORD status = i < 2 ? 0 : ERROR_NOT_SUPPORTED;
        CHECK(ntvdm_vm_text_finish(text, status) == status);
        q.operation = CONSOLE_IO_DOS_SNAPSHOT;
        CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
        CHECK(r.state.height == (i ? 25 : 50) && r.state.pointer_y == (i ? 16 : 8));
        CHECK(snap.cells[0].character == (video ? 'B' : 'A') && snap.cells[0].attribute == (video ? 0x1e : 7));
        CHECK(r.state.x == (video ? 5 : 3) && r.state.y == (video && !i ? 49 : 24));
        CHECK(r.state.cursor_visible == (unsigned)(!video || !i));
        q.operation = CONSOLE_IO_SNAPSHOT_BEGIN;
        CHECK(!ntvdm_vm_text_dispatch(text, &q, &r) && r.state.pointer_y == (i ? 16 : 8));
        q.operation = CONSOLE_IO_SNAPSHOT_END;
        CHECK(!ntvdm_vm_text_dispatch(text, &q, &r) && r.state.pointer_y == (i ? 16 : 8));
        if (!video && i) break;
    }
    if (video) {
        BYTE tile[CONSOLE_IO_TILE_BYTES];
        r.data = tile;
        console_io_request q = {.operation=CONSOLE_IO_READ_TEXT_CONFIGURATION};
        CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
        CHECK(((const console_text_style *)tile)->font_height == 16);
        CHECK(!ntvdm_vm_text_begin(text, FALSE));
        q.operation = CONSOLE_IO_PREPARE_TEXT_REGION;
        q.state.width = 80; q.state.height = 50;
        CHECK(!ntvdm_vm_text_dispatch(text, &q, &r));
        CHECK(!ntvdm_vm_text_finish(text, 0));
        q.operation = CONSOLE_IO_READ_TEXT_CONFIGURATION;
        CHECK(ntvdm_vm_text_dispatch(text, &q, &r) == ERROR_NOT_FOUND);
    }
    ntvdm_vm_text_destroy(text);
    return 0;
}

static int boundaries(void)
{
    static struct { ntvdm_vm_text_header h; BYTE cells[161*97*2]; } seed = {{160,96,0,0,0x0607,3,7,437,16}};
    ntvdm_vm_text *s=NULL;
    console_io_request q = {0};
    console_io_reply r = {0};
    int bad = 0;
    for (unsigned i=0;i<6;i++) {
        ntvdm_vm_text_header h=seed.h;
        switch (i) {
        case 0: h.columns++; break;
        case 1: h.rows++; break;
        case 2: h.mode=4; break;
        case 3: h.page=8; break;
        case 4: h.shape=65536; break;
        case 5: h.mode=7; break;
        }
        seed.h=h;
        DWORD e=ntvdm_vm_text_create(&seed,sizeof h+2*h.columns*h.rows,&s);
        if (i==5) { CHECK(!e); break; }
        if (e!=ERROR_INVALID_DATA) { fprintf(stderr,"descriptor %u accepted\n",i); bad++; }
        ntvdm_vm_text_destroy(s);
        seed.h=(ntvdm_vm_text_header){160,96,0,0,0x0607,3,7,437,16};
    }
    q.operation=CONSOLE_IO_SNAPSHOT_END;
    if (ntvdm_vm_text_dispatch(s,&q,&r)!=ERROR_INVALID_STATE) { fprintf(stderr,"unpaired snapshot end\n"); bad++; }
    q.operation=CONSOLE_IO_SNAPSHOT_BEGIN;
    CHECK(!ntvdm_vm_text_dispatch(s,&q,&r));
    q.operation=CONSOLE_IO_SNAPSHOT_END;
    CHECK(!ntvdm_vm_text_dispatch(s,&q,&r));
    bad+=ntvdm_vm_text_dispatch(s,&q,&r)!=ERROR_INVALID_STATE;
    q.operation=CONSOLE_IO_PUBLICATION_ABORT;
    bad+=ntvdm_vm_text_dispatch(s,&q,&r)!=ERROR_INVALID_STATE;
    CHECK(!ntvdm_vm_text_begin(s,FALSE));
    q.operation=CONSOLE_IO_CURSOR_INFO;
    q.state.cursor_size=25; q.state.cursor_visible=2;
    bad+=ntvdm_vm_text_dispatch(s,&q,&r)!=ERROR_INVALID_PARAMETER;
    console_io_cell cells[]={{'A',7},{256,7}};
    q.state=(console_io_state){.width=2,.height=1,.right=1};
    q.data=(BYTE *)cells; q.bytes=sizeof cells;
    q.operation=CONSOLE_IO_WRITE_CELLS_A;
    bad+=ntvdm_vm_text_dispatch(s,&q,&r)!=ERROR_NOT_SUPPORTED;
    cells[1]=(console_io_cell){'B',0x4000};
    bad+=ntvdm_vm_text_dispatch(s,&q,&r)!=ERROR_NOT_SUPPORTED;
    q.operation=CONSOLE_IO_WRITE_CELLS_W;
    bad+=ntvdm_vm_text_dispatch(s,&q,&r)!=ERROR_NOT_SUPPORTED;
    ntvdm_vm_text_publication v;
    CHECK(!ntvdm_vm_text_candidate(s,&v));
    bad+=memcmp(v.text,&seed,v.text_bytes)!=0;
    q.operation=CONSOLE_IO_PUBLICATION_ABORT;
    CHECK(!ntvdm_vm_text_dispatch(s,&q,&r));
    bad+=ntvdm_vm_text_dispatch(s,&q,&r)!=ERROR_INVALID_STATE;
    ntvdm_vm_text_destroy(s);
    CHECK(!bad);
    return 0;
}

int main(void)
{
    struct { ntvdm_vm_text_header h; uint8_t cells[8]; } frame = {
        {2, 2, 0, 0, 0x0607, 3, 0, 437, 16},
        {'A', 7, 'B', 7, 'C', 7, 'D', 7}
    };
    ntvdm_vm_text *text = NULL;
    console_io_cell cell = {'Z', 0x2f}, result[4];
    console_io_request request = {0};
    console_io_reply reply = {0};
    ntvdm_vm_text_publication candidate;
    void *application;
    uint32_t application_bytes;
    CHECK(!(boundaries() | cursor_sizes() | split_cursor() | bios_rows(FALSE) | bios_rows(TRUE)));
    CHECK(!codepage_isolation());
    CHECK(!multibyte_pages());
    CHECK(!region_transaction());
    CHECK(!publication_video());
    CHECK(!fill_transaction());
    CHECK(ntvdm_vm_text_create(&frame, sizeof(frame) - 1, &text) == ERROR_INVALID_DATA);
    CHECK(!text);
    struct { ntvdm_vm_text_header h; uint8_t cells[160]; } wide={{80,1,0,0,0x0607,3,0,437,16},{'A',7}};
    CHECK(!ntvdm_vm_text_create(&wide,sizeof wide,&text));
    request.operation = CONSOLE_IO_DOS_SNAPSHOT;
    console_dos_snapshot dos;
    reply.data=(uint8_t *)&dos;
    CHECK(!ntvdm_vm_text_dispatch(text,&request,&reply) && reply.bytes==DOS_SNAPSHOT_BYTES(1));
    CHECK(reply.state.mode==437 && reply.state.count==437 && reply.state.pointer_x==1 && reply.state.pointer_y==16);
    CHECK(dos.cells[0].character=='A' && dos.cells[0].attribute==7 && !dos.hwnd && dos.layout_error==ERROR_NOT_SUPPORTED);
    ntvdm_vm_text_destroy(text);
    CHECK(!ntvdm_vm_text_create(&frame, sizeof(frame), &text));
    CHECK(ntvdm_vm_text_dispatch(text,&request,&reply)==ERROR_INVALID_DATA); /* Not VGA width. */
    request.state.width=80;
    request.operation = CONSOLE_IO_BARRIER;
    request.state.x=1;request.state.cursor_size=25;
    CHECK(!mvdm_vm_text_apply(text,&request,&reply));
    CHECK(!ntvdm_vm_text_candidate(text,&candidate));
    CHECK(((const ntvdm_vm_text_header *)candidate.text)->x==1 &&
        (((const ntvdm_vm_text_header *)candidate.text)->shape&0x2000));
    CHECK(ntvdm_vm_text_finish(text,ERROR_OPERATION_ABORTED)==ERROR_OPERATION_ABORTED);
    request=(console_io_request){0};
    frame.cells[0] = 'X'; /* Creation owns its copy. */
    request.operation = CONSOLE_IO_READ_CELLS_W;
    request.state.width = request.state.height = 1;
    reply.data = (uint8_t *)result;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    CHECK(result[0].character == 'A' && result[0].attribute == 7);
    request.operation = CONSOLE_IO_SNAPSHOT_BEGIN;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    CHECK(reply.state.mode==1 && reply.state.width && reply.state.cursor_visible && reply.state.cursor_size==12);
    /* Individual Console APIs must still agree with the atomic snapshot. */
    request.operation = CONSOLE_IO_SCREEN_INFO;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    request.operation = CONSOLE_IO_GET_CURSOR_INFO;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    CHECK(reply.state.cursor_visible && reply.state.cursor_size == 12);
    request.operation = CONSOLE_IO_READ_CELLS_W;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    CHECK(result[0].character == 'A' && result[0].attribute == 7);
    request.operation = CONSOLE_IO_PUBLICATION_BEGIN;
    CHECK(ntvdm_vm_text_dispatch(text, &request, &reply) == ERROR_BUSY);
    request.operation = CONSOLE_IO_SNAPSHOT_END;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    request.operation = CONSOLE_IO_PUBLICATION_BEGIN;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    CHECK(ntvdm_vm_text_dispatch(text, &request, &reply) == ERROR_BUSY);
    request.operation = CONSOLE_IO_WRITE_CELLS_W;
    request.data = (uint8_t *)&cell; request.bytes = sizeof(cell);
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    CHECK(!ntvdm_vm_text_candidate(text, &candidate));
    CHECK(candidate.text_bytes == sizeof(frame) && !candidate.video && ((const uint8_t *)candidate.text)[sizeof(frame.h)] == 'Z');
    CHECK(!copy_application(text, &application, &application_bytes));
    CHECK(application_bytes == candidate.text_bytes && !memcmp(application, candidate.text, application_bytes));
    HeapFree(GetProcessHeap(), 0, application);
    CHECK(ntvdm_vm_text_finish(text, ERROR_OPERATION_ABORTED) == ERROR_OPERATION_ABORTED);
    request.operation = CONSOLE_IO_READ_CELLS_W;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    CHECK(result[0].character == 'A'); /* Failed guest application cannot commit. */
    request.operation = CONSOLE_IO_PUBLICATION_BEGIN;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    request.operation = CONSOLE_IO_WRITE_CELLS_W;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    CHECK(!ntvdm_vm_text_finish(text, ERROR_SUCCESS));
    CHECK(ntvdm_vm_text_finish(text, ERROR_SUCCESS) == ERROR_INVALID_STATE);
    request.operation = CONSOLE_IO_READ_CELLS_W;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    CHECK(result[0].character == 'Z' && result[0].attribute == 0x2f);
    /* Follow NTVWM's publication order: cell writes, cursor, viewport,
     * cursor shape, then default attribute. Only guest application commits. */
    request.operation = CONSOLE_IO_SCREEN_INFO;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    CHECK(reply.state.attribute == 7); /* A cell write is not a default change. */
    request.operation = CONSOLE_IO_ATTRIBUTE; request.state.attribute = 0x1e;
    CHECK(ntvdm_vm_text_dispatch(text, &request, &reply) == ERROR_INVALID_STATE);
    request.operation = CONSOLE_IO_WINDOW_RECT;
    CHECK(ntvdm_vm_text_dispatch(text, &request, &reply) == ERROR_INVALID_STATE);
    request.operation = CONSOLE_IO_PUBLICATION_BEGIN;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    request.operation = CONSOLE_IO_CURSOR_POSITION; request.state.x = 1;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    request.operation = CONSOLE_IO_WINDOW_RECT;
    request.state.mode = 1; request.state.right = request.state.bottom = 1;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    request.state.mode = 0; request.state.right = request.state.bottom = 0;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    request.state.right = 1;
    CHECK(ntvdm_vm_text_dispatch(text, &request, &reply) == ERROR_NOT_SUPPORTED);
    request.state.mode = 1; request.state.right = 0;
    CHECK(ntvdm_vm_text_dispatch(text, &request, &reply) == ERROR_NOT_SUPPORTED);
    request.state.mode = 2;
    CHECK(ntvdm_vm_text_dispatch(text, &request, &reply) == ERROR_INVALID_PARAMETER);
    request.operation = CONSOLE_IO_CURSOR_INFO;
    request.state.cursor_visible = 1; request.state.cursor_size = 25;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    request.operation = CONSOLE_IO_ATTRIBUTE;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    request.state.attribute = 256;
    CHECK(ntvdm_vm_text_dispatch(text, &request, &reply) == ERROR_NOT_SUPPORTED);
    request.operation = CONSOLE_IO_SCREEN_INFO;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    CHECK(reply.state.attribute == 0x1e && reply.state.x == 1);
    CHECK(ntvdm_vm_text_finish(text, ERROR_OPERATION_ABORTED) == ERROR_OPERATION_ABORTED);
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    CHECK(reply.state.attribute == 7 && reply.state.x == 0);
    request.operation = CONSOLE_IO_PUBLICATION_BEGIN;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    request.operation = CONSOLE_IO_ATTRIBUTE; request.state.attribute = 0x1e;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    CHECK(!ntvdm_vm_text_finish(text, ERROR_SUCCESS));
    request.operation = CONSOLE_IO_SCREEN_INFO;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    CHECK(reply.state.attribute == 0x1e);
    request.operation = CONSOLE_IO_PUBLICATION_BEGIN;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    request.operation = CONSOLE_IO_ATTRIBUTE; request.state.attribute = 0x70;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    request.operation = CONSOLE_IO_PUBLICATION_ABORT;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    request.operation = CONSOLE_IO_SCREEN_INFO;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    CHECK(reply.state.attribute == 0x1e);
    request.operation = CONSOLE_IO_READ_CELLS_W;
    request.state.bottom = 0;
    request.state.right = 2; request.state.width = 3;
    CHECK(ntvdm_vm_text_dispatch(text, &request, &reply) == ERROR_INVALID_PARAMETER);
    request.operation = CONSOLE_IO_BARRIER;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    /* The nested DOS startup repeats its current extent. It must not resize,
     * lose cells/cursor, or claim a different guest mode has been applied. */
    request.operation = CONSOLE_IO_BUFFER_SIZE;
    request.state.width = frame.h.columns; request.state.height = frame.h.rows;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    ++request.state.width;
    CHECK(ntvdm_vm_text_dispatch(text, &request, &reply) == ERROR_NOT_SUPPORTED);
    request.state.width = 0;
    CHECK(ntvdm_vm_text_dispatch(text, &request, &reply) == ERROR_INVALID_PARAMETER);
    request.operation = CONSOLE_IO_SCREEN_INFO;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    CHECK(reply.state.width == (int32_t)frame.h.columns &&
        reply.state.height == (int32_t)frame.h.rows && reply.state.attribute == 0x1e);
    request.operation = CONSOLE_IO_PREPARE_TEXT_REGION;
    request.state.width = frame.h.columns; request.state.height = frame.h.rows;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    ++request.state.width;
    /* Changed visible geometry now requires an explicit candidate/guest ack. */
    CHECK(ntvdm_vm_text_dispatch(text, &request, &reply) == ERROR_INVALID_STATE);
    request.state.width = 1; request.state.height = 1;
    request.operation = CONSOLE_IO_CODE_PAGE;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply) && reply.state.count == 437);
    request.operation = 22; /* Retired window queries. */
    CHECK(ntvdm_vm_text_dispatch(text, &request, &reply) == ERROR_INVALID_STATE);
    request.operation = CONSOLE_IO_PUBLICATION_BEGIN;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    request.operation = CONSOLE_IO_BARRIER;
    CHECK(ntvdm_vm_text_dispatch(text, &request, &reply) == ERROR_BUSY);
    request.operation = CONSOLE_IO_WRITE_CELLS_W;
    request.state.right = 0; request.state.width = 1;
    cell.character = 0x4e00;
    CHECK(ntvdm_vm_text_dispatch(text, &request, &reply) == ERROR_NO_UNICODE_TRANSLATION);
    request.operation = CONSOLE_IO_PUBLICATION_ABORT;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    request.operation = CONSOLE_IO_PUBLICATION_BEGIN;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    request.operation = CONSOLE_IO_ATTRIBUTE; request.state.attribute = 0x70;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    ntvdm_vm_text_disconnect(text);
    request.operation = CONSOLE_IO_SCREEN_INFO;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    CHECK(reply.state.attribute == 0x1e);
    request.operation = CONSOLE_IO_SNAPSHOT_BEGIN;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    ntvdm_vm_text_disconnect(text);
    ntvdm_vm_text_disconnect(text);
    request.operation = CONSOLE_IO_PUBLICATION_BEGIN;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    request.operation = CONSOLE_IO_PUBLICATION_ABORT;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    ntvdm_vm_text_destroy(text);
    frame.h.shape = 0x2e01; /* hidden, scanlines 14..15 and 0..1 */
    CHECK(!ntvdm_vm_text_create(&frame, sizeof(frame), &text));
    request.operation = CONSOLE_IO_GET_CURSOR_INFO;
    CHECK(!ntvdm_vm_text_dispatch(text, &request, &reply));
    CHECK(!reply.state.cursor_visible && reply.state.cursor_size == 25);
    ntvdm_vm_text_destroy(text);
    frame.h.codepage = CP_OEMCP;
    CHECK(ntvdm_vm_text_create(&frame, sizeof(frame), &text) == ERROR_INVALID_DATA);
    CHECK(!text);
    frame.h.codepage = CP_UTF8;
    CHECK(ntvdm_vm_text_create(&frame, sizeof(frame), &text) == ERROR_NOT_SUPPORTED);
    CHECK(!text);
    printf("PASS %u VM text ownership/publication assertions\n", checks);
    return 0;
}
