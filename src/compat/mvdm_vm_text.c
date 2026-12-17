#include "include/mvdm_vm_text.h"
#include "compat/include/console_video_buffer.h"
#include <string.h>

struct ntvdm_vm_text {
    uint8_t *committed, *staged;
    uint16_t attribute, staged_attribute;
    BOOL snapshot, video_started, implicit;
    uint32_t configuration_revision;
    frontend_video video;
};

static ntvdm_vm_text_header *header(ntvdm_vm_text *text)
{ return (ntvdm_vm_text_header *)(text->staged ? text->staged : text->committed); }

static uint32_t text_bytes(const void *bytes)
{
    const ntvdm_vm_text_header *h = bytes;
    return sizeof(*h) + h->columns * h->rows * 2;
}

/* Only the visible frame changes here, never native Console scrollback.
 * The guest still owns acceptance; abort leaves the committed grid intact. */
static DWORD prepare_region(ntvdm_vm_text *text, int32_t columns, int32_t rows)
{
    ntvdm_vm_text_header *old = header(text), *next;
    uint8_t *cells;
    uint32_t i, y;
    if (text->snapshot) return ERROR_BUSY;
    if (columns <= 0 || columns > 255 || rows <= 0 || rows > 256)
        return ERROR_INVALID_PARAMETER;
    if ((uint32_t)columns == old->columns && (uint32_t)rows == old->rows)
        return ERROR_SUCCESS;
    if (!text->staged || text->video_started)
        return ERROR_INVALID_STATE;
    next = HeapAlloc(GetProcessHeap(), 0, sizeof(*next) + (uint32_t)columns * rows * 2);
    if (!next) return ERROR_NOT_ENOUGH_MEMORY;
    *next = *old;
    next->columns = columns; next->rows = rows;
    if (next->columns == old->columns && next->rows != old->rows) {
        uint32_t scanlines = old->rows * old->font_height;
        uint32_t height = scanlines / next->rows;
        /* Candidate only. The virtual BIOS must independently verify the
         * resulting rows/height before this projection can be committed. */
        if (height && height <= 32 && (scanlines + 1) / height == next->rows)
            next->font_height = height;
    }
    next->x = min(next->x, next->columns - 1);
    next->y = min(next->y, next->rows - 1);
    cells = (uint8_t *)(next + 1);
    for (i = 0; i < next->columns * next->rows; ++i) {
        cells[i * 2] = ' '; cells[i * 2 + 1] = (uint8_t)text->staged_attribute;
    }
    for (y = 0; y < min(old->rows, next->rows); ++y)
        memcpy(cells + y * next->columns * 2,
            (uint8_t *)(old + 1) + y * old->columns * 2,
            min(old->columns, next->columns) * 2);
    HeapFree(GetProcessHeap(), 0, text->staged);
    text->staged = (uint8_t *)next;
    return ERROR_SUCCESS;
}

static void cursor(const ntvdm_vm_text_header *h, console_io_state *state)
{
    uint32_t start = (h->shape >> 8) & 31, end = h->shape & 31;
    uint32_t lines = end >= start ? end - start + 1 : h->font_height - min(start, h->font_height) + end + 1;
    state->cursor_visible = !(h->shape & 0x2000);
    state->cursor_size = max(1u, min(100u, lines * 100 / h->font_height));
}

DWORD ntvdm_vm_text_begin(ntvdm_vm_text *text, BOOL implicit)
{
    if (!text) return ERROR_INVALID_PARAMETER;
    if (text->snapshot || text->staged) return ERROR_BUSY;
    text->staged = HeapAlloc(GetProcessHeap(), 0, text_bytes(text->committed));
    if (!text->staged) return ERROR_NOT_ENOUGH_MEMORY;
    text->video_started = FALSE;
    text->implicit = implicit;
    text->staged_attribute = text->attribute;
    memcpy(text->staged, text->committed, text_bytes(text->committed));
    return ERROR_SUCCESS;
}
unsigned ntvdm_vm_text_pending(const ntvdm_vm_text *text)
{ return text && text->staged ? (text->implicit ? 2u : 1u) : 0u; }
BOOL ntvdm_vm_text_ready(const ntvdm_vm_text *text)
{ return text && text->staged && (!text->video_started || text->video.pending_validated); }

DWORD ntvdm_vm_text_create(const void *bytes, uint32_t count, ntvdm_vm_text **output)
{
    ntvdm_vm_text_header h;
    ntvdm_vm_text *text;
    CPINFO cp;
    if (!output) return ERROR_INVALID_PARAMETER;
    *output = NULL;
    if (!bytes || count < sizeof(h)) return ERROR_INVALID_DATA;
    memcpy(&h, bytes, sizeof(h));
    if (!h.columns || h.columns > 255 || !h.rows || h.rows > 256 ||
        h.x >= h.columns || h.y >= h.rows || h.page > 7 ||
        (h.mode > 3 && h.mode != 7) || !h.font_height || h.font_height > 32 ||
        h.shape > UINT16_MAX || h.codepage <= CP_THREAD_ACP ||
        count != sizeof(h) + h.columns * h.rows * 2)
        return ERROR_INVALID_DATA;
    if (!GetCPInfo(h.codepage, &cp)) return GetLastError();
    /* This BIOS contract carries SBCS/DBCS byte cells, not a variable-width
     * Unicode terminal. Keep the actual page; determine each character from
     * its bytes below, never from MaxCharSize alone. */
    if (cp.MaxCharSize > 2) return ERROR_NOT_SUPPORTED;
    text = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*text));
    if (!text) return ERROR_NOT_ENOUGH_MEMORY;
    text->committed = HeapAlloc(GetProcessHeap(), 0, count);
    if (!text->committed) { HeapFree(GetProcessHeap(), 0, text); return ERROR_NOT_ENOUGH_MEMORY; }
    memcpy(text->committed, bytes, count);
    /* BIOS cells carry attributes, but there is no BIOS-wide default for a
     * native Console writer. Seed that frontend-owned value once; subsequent
     * cursor movement must not replace SetConsoleTextAttribute's value. */
    text->attribute = text->committed[sizeof(h) + 2 * (h.y * h.columns + h.x) + 1];
    *output = text; return ERROR_SUCCESS;
}

void ntvdm_vm_text_destroy(ntvdm_vm_text *text)
{
    if (!text) return;
    if (text->staged) HeapFree(GetProcessHeap(), 0, text->staged);
    frontend_video_dispose(&text->video);
    HeapFree(GetProcessHeap(), 0, text->committed);
    HeapFree(GetProcessHeap(), 0, text);
}

/* Decode from the start of the physical row, so a clipped read beginning on
 * a trail cell does not reinterpret that byte as an independent character. */
static DWORD read_wide_cell(UINT page, const BYTE *row, unsigned columns,
    unsigned wanted, unsigned *position, console_io_cell *out)
{
    unsigned x = *position;
    while (x <= wanted) {
        char bytes[2]; WCHAR character; unsigned length = 1;
        bytes[0] = (char)row[x * 2];
        if (IsDBCSLeadByteEx(page, (BYTE)bytes[0])) {
            if (x + 1 >= columns) return ERROR_NO_UNICODE_TRANSLATION;
            bytes[1] = (char)row[(x + 1) * 2]; length = 2;
        }
        if (MultiByteToWideChar(page, MB_ERR_INVALID_CHARS, bytes, length,
                &character, 1) != 1) return ERROR_NO_UNICODE_TRANSLATION;
        if (wanted < x + length) {
            *position = x;
            out->character = character;
            out->attribute = row[wanted * 2 + 1];
            if (length == 2) out->attribute |= wanted == x ?
                COMMON_LVB_LEADING_BYTE : COMMON_LVB_TRAILING_BYTE;
            return ERROR_SUCCESS;
        }
        x += length;
    }
    return ERROR_INVALID_DATA;
}

/* One Unicode cell may occupy one or two OEM cells. Console lead/trail flags
 * describe occupancy; the conversion API determines the actual encoded length.
 * Validate the whole request before modifying the staged snapshot. */
static DWORD write_row(UINT page, const console_io_cell *source, unsigned count,
    BOOL wide, BYTE *destination)
{
    unsigned i;
    for (i = 0; i < count; ++i) {
        console_io_cell wire = source[i];
        char bytes[2]; WCHAR character = wire.character;
        BOOL substituted = FALSE; int length = 1;
        if (!wide) {
            if (wire.attribute > 255 || wire.character > 255) return ERROR_INVALID_DATA;
            bytes[0] = (char)wire.character;
        } else {
            if (wire.attribute & ~(255 | COMMON_LVB_LEADING_BYTE | COMMON_LVB_TRAILING_BYTE))
                return ERROR_INVALID_DATA;
            if (wire.attribute & COMMON_LVB_TRAILING_BYTE) return ERROR_NO_UNICODE_TRANSLATION;
            length = WideCharToMultiByte(page, WC_NO_BEST_FIT_CHARS, &character, 1,
                bytes, sizeof(bytes), NULL, &substituted);
            if (!length || substituted) return ERROR_NO_UNICODE_TRANSLATION;
            if (length == 2) {
                if (i + 1 >= count || !(wire.attribute & COMMON_LVB_LEADING_BYTE) ||
                    source[i + 1].character != wire.character ||
                    (source[i + 1].attribute & ~255) != COMMON_LVB_TRAILING_BYTE)
                    return ERROR_NO_UNICODE_TRANSLATION;
            } else if (wire.attribute & COMMON_LVB_LEADING_BYTE)
                return ERROR_NO_UNICODE_TRANSLATION;
        }
        if (destination) {
            destination[i * 2] = (BYTE)bytes[0];
            destination[i * 2 + 1] = (BYTE)wire.attribute;
            if (length == 2) {
                destination[(i + 1) * 2] = (BYTE)bytes[1];
                destination[(i + 1) * 2 + 1] = (BYTE)source[i + 1].attribute;
            }
        }
        i += (unsigned)length - 1;
    }
    return ERROR_SUCCESS;
}

static DWORD cells(ntvdm_vm_text *text, const console_io_request *request, console_io_reply *reply)
{
    ntvdm_vm_text_header *h = header(text);
    const console_io_state *s = &request->state;
    BOOL write = request->operation == CONSOLE_IO_WRITE_CELLS_W || request->operation == CONSOLE_IO_WRITE_CELLS_A;
    BOOL wide = request->operation == CONSOLE_IO_WRITE_CELLS_W || request->operation == CONSOLE_IO_READ_CELLS_W;
    uint32_t count, row, column, index = 0;
    unsigned position = 0;
    uint8_t *data = (uint8_t *)(h + 1);
    DWORD error;
    if (s->left < 0 || s->top < 0 || s->right < s->left || s->bottom < s->top ||
        (uint32_t)s->right >= h->columns || (uint32_t)s->bottom >= h->rows ||
        s->width != s->right - s->left + 1 || s->height != s->bottom - s->top + 1)
        return ERROR_INVALID_PARAMETER;
    count = (uint32_t)s->width * (uint32_t)s->height;
    if (count > CONSOLE_IO_TILE_BYTES / sizeof(console_io_cell)) return ERROR_INVALID_PARAMETER;
    if (write && (!text->staged || request->bytes != count * sizeof(console_io_cell) || !request->data))
        return ERROR_INVALID_STATE;
    if (!write && !reply->data) return ERROR_INVALID_PARAMETER;
    if (write) {
        for (row = 0; row < (uint32_t)s->height; ++row) {
            error = write_row(h->codepage, (const console_io_cell *)request->data + row * s->width,
                s->width, wide, NULL);
            if (error) return error;
        }
        for (row = (uint32_t)s->top; row <= (uint32_t)s->bottom; ++row) {
            error = write_row(h->codepage, (const console_io_cell *)request->data + index,
                s->width, wide, data + 2 * (row * h->columns + s->left));
            if (error) return error;
            index += s->width;
        }
    } else for (row = (uint32_t)s->top; row <= (uint32_t)s->bottom; ++row)
        for (column = (uint32_t)s->left; column <= (uint32_t)s->right; ++column, ++index) {
            console_io_cell wire;
            if (column == (uint32_t)s->left) position = 0;
            if (wide) {
                error = read_wide_cell(h->codepage, data + 2 * row * h->columns,
                    h->columns, column, &position, &wire);
                if (error) return error;
            } else {
                wire.character = data[2 * (row * h->columns + column)];
                wire.attribute = data[2 * (row * h->columns + column) + 1];
            }
            memcpy(reply->data + index * sizeof(wire), &wire, sizeof(wire));
        }
    reply->state = request->state;
    reply->bytes = write ? 0 : count * sizeof(console_io_cell);
    return ERROR_SUCCESS;
}

static DWORD read_configuration(const ntvdm_vm_text *text, const console_io_request *request,
    console_io_reply *reply)
{
    const uint32_t total = sizeof(console_text_configuration);
    const uint32_t split = sizeof(console_text_style);
    uint32_t offset = request->state.count, revision = request->state.mode;
    uint32_t count, style;
    if (offset >= total || (!revision && offset) || !reply->data)
        return ERROR_INVALID_PARAMETER;
    if (text->staged) return ERROR_BUSY;
    if (!text->configuration_revision || !text->video.pixels ||
        text->video.description.kind != CONSOLE_VIDEO_TEXT_FRAME)
        return ERROR_NOT_FOUND;
    if (revision && revision != text->configuration_revision) return ERROR_RETRY;
    /* The wire layout joins the published style and the first 16 palette entries. */
    count = min(total - offset, CONSOLE_IO_TILE_BYTES);
    style = offset < split ? min(split - offset, count) : 0;
    if (style) memcpy(reply->data, text->video.pixels + offset, style);
    if (count > style)
        memcpy((BYTE *)reply->data + style,
            (const BYTE *)text->video.description.palette + (offset + style - split), count - style);
    reply->bytes = count;
    reply->state.count = total;
    reply->state.mode = text->configuration_revision;
    return ERROR_SUCCESS;
}

DWORD ntvdm_vm_text_dispatch(ntvdm_vm_text *text, const console_io_request *request, console_io_reply *reply)
{
    ntvdm_vm_text_header *h;
    if (!text || !request || !reply) return ERROR_INVALID_PARAMETER;
    h = header(text);
    switch (request->operation) {
    case CONSOLE_IO_PREPARE_TEXT_REGION:
        return prepare_region(text, request->state.width, request->state.height);
    case CONSOLE_IO_BUFFER_SIZE:
        if (text->snapshot || text->staged) return ERROR_BUSY;
        if (request->state.width <= 0 || request->state.height <= 0)
            return ERROR_INVALID_PARAMETER;
        /* The copied BIOS page already has a zero-origin full-grid viewport.
         * A different size needs the guest mode owner, not a host-only resize. */
        return request->state.width == (int32_t)h->columns && request->state.height == (int32_t)h->rows ?
            ERROR_SUCCESS : ERROR_NOT_SUPPORTED;
    case CONSOLE_IO_BARRIER:
        /* Every completed application is synchronous. An unfinished explicit
         * batch or split VIDEO packet is not an acknowledged publication. */
        return text->staged ? ERROR_BUSY : ERROR_SUCCESS;
    case CONSOLE_IO_CODE_PAGE:
        reply->state.count = h->codepage; return ERROR_SUCCESS;
    case CONSOLE_IO_WINDOW_QUERY:
        if (request->state.mode != CONSOLE_WINDOW_TEXT_FRAME_REQUIRED &&
            request->state.mode != CONSOLE_WINDOW_PRESENTATION_ONLY) return ERROR_NOT_SUPPORTED;
        reply->state.left = TRUE; return ERROR_SUCCESS;
    case CONSOLE_IO_SNAPSHOT_BEGIN:
        if (text->snapshot || text->staged) return ERROR_BUSY;
        text->snapshot = TRUE; return ERROR_SUCCESS;
    case CONSOLE_IO_SNAPSHOT_END:
        if (!text->snapshot) return ERROR_INVALID_STATE;
        text->snapshot = FALSE; return ERROR_SUCCESS;
    case CONSOLE_IO_PUBLICATION_BEGIN:
        return ntvdm_vm_text_begin(text, FALSE);
    case CONSOLE_IO_PUBLICATION_ABORT:
        return ntvdm_vm_text_finish(text, ERROR_OPERATION_ABORTED) == ERROR_OPERATION_ABORTED ?
            ERROR_SUCCESS : ERROR_INVALID_STATE;
    case CONSOLE_IO_VIDEO_BEGIN: {
        console_video_description description;
        DWORD error;
        if (!text->staged) return ERROR_INVALID_STATE;
        if (text->configuration_revision == UINT32_MAX) return ERROR_ARITHMETIC_OVERFLOW;
        if (!request->data || request->bytes != sizeof(description)) return ERROR_INVALID_DATA;
        memcpy(&description, request->data, sizeof(description));
        /* A text publication cannot switch this VM into a graphics mode.
         * Geometry changes require the guest geometry owner, not this cache. */
        if (description.kind != CONSOLE_VIDEO_TEXT_FRAME ||
            description.width != h->columns || description.height != h->rows)
            return ERROR_NOT_SUPPORTED;
        error = frontend_video_begin(&text->video, request->state.mode, &description);
        if (!error) text->video_started = TRUE;
        return error;
    }
    case CONSOLE_IO_VIDEO_DATA:
        if (!text->staged || !text->video_started) return ERROR_INVALID_STATE;
        return frontend_video_stage_data(&text->video, request->state.mode,
            request->state.count, request->data, request->bytes);
    case CONSOLE_IO_READ_TEXT_CONFIGURATION:
        return read_configuration(text, request, reply);
    case CONSOLE_IO_PRESENT_BARRIER:
        if (!request->state.mode) return ERROR_INVALID_DATA;
        if (text->staged) return ERROR_BUSY;
        return text->video.published_serial == request->state.mode ?
            ERROR_SUCCESS : ERROR_NOT_FOUND;
    case CONSOLE_IO_SCREEN_INFO:
        ZeroMemory(&reply->state, sizeof(reply->state));
        reply->state.width = h->columns; reply->state.height = h->rows;
        reply->state.max_width = h->columns; reply->state.max_height = h->rows;
        reply->state.x = h->x; reply->state.y = h->y;
        reply->state.right = h->columns - 1; reply->state.bottom = h->rows - 1;
        reply->state.attribute = text->staged ? text->staged_attribute : text->attribute;
        return ERROR_SUCCESS;
    case CONSOLE_IO_FILL_CHARACTER: case CONSOLE_IO_FILL_ATTRIBUTE: {
        const console_io_state *s = &request->state;
        uint32_t first, count, i;
        BOOL attribute = request->operation == CONSOLE_IO_FILL_ATTRIBUTE;
        uint8_t *data = (uint8_t *)(h + 1);
        if (!text->staged) return ERROR_INVALID_STATE;
        if (request->bytes || s->x < 0 || s->y < 0 ||
            (uint32_t)s->x >= h->columns || (uint32_t)s->y >= h->rows)
            return ERROR_INVALID_PARAMETER;
        if (attribute && s->attribute > UINT8_MAX) return ERROR_NOT_SUPPORTED;
        first = (uint32_t)s->y * h->columns + (uint32_t)s->x;
        count = min(s->count, h->columns * h->rows - first);
        /* Console fill crosses rows, clips at the grid end, preserves the
         * other cell component and does not move the cursor. Commit remains
         * the application's guest-acknowledged transaction. */
        for (i = 0; i < count; ++i)
            data[2 * (first + i) + (attribute ? 1 : 0)] =
                (uint8_t)(attribute ? s->attribute : s->character);
        reply->state.count = count;
        return ERROR_SUCCESS;
    }
    case CONSOLE_IO_ATTRIBUTE:
        if (!text->staged) return ERROR_INVALID_STATE;
        if (request->state.attribute > UINT8_MAX) return ERROR_NOT_SUPPORTED;
        text->staged_attribute = (uint16_t)request->state.attribute;
        return ERROR_SUCCESS;
    case CONSOLE_IO_WINDOW_RECT: {
        const console_io_state *s = &request->state;
        if (!text->staged) return ERROR_INVALID_STATE;
        if (s->mode > 1) return ERROR_INVALID_PARAMETER;
        /* This guest snapshot has one physical viewport and no scrollback.
         * Absolute full-grid and relative zero-delta requests preserve it;
         * other viewports require an actual guest geometry provider. */
        if (s->left || s->top ||
            s->right != (s->mode ? (int32_t)h->columns - 1 : 0) ||
            s->bottom != (s->mode ? (int32_t)h->rows - 1 : 0))
            return ERROR_NOT_SUPPORTED;
        return ERROR_SUCCESS;
    }
    case CONSOLE_IO_GET_CURSOR_INFO:
        cursor(h, &reply->state); return ERROR_SUCCESS;
    case CONSOLE_IO_CURSOR_POSITION:
        if (!text->staged) return ERROR_INVALID_STATE;
        if (request->state.x < 0 || request->state.y < 0 ||
            (uint32_t)request->state.x >= h->columns || (uint32_t)request->state.y >= h->rows)
            return ERROR_INVALID_PARAMETER;
        h->x = request->state.x; h->y = request->state.y; return ERROR_SUCCESS;
    case CONSOLE_IO_CURSOR_INFO: {
        console_io_state previous = {0};
        uint32_t lines;
        if (!text->staged) return ERROR_INVALID_STATE;
        if (!request->state.cursor_size || request->state.cursor_size > 100 || request->state.cursor_visible > 1)
            return ERROR_INVALID_PARAMETER;
        cursor(h, &previous);
        if (previous.cursor_size == request->state.cursor_size &&
            previous.cursor_visible == request->state.cursor_visible) return ERROR_SUCCESS;
        lines = (request->state.cursor_size * h->font_height + 99) / 100;
        h->shape = ((h->font_height - lines) << 8) | (h->font_height - 1);
        if (!request->state.cursor_visible) h->shape |= 0x2000;
        return ERROR_SUCCESS;
    }
    case CONSOLE_IO_READ_CELLS_W: case CONSOLE_IO_WRITE_CELLS_W:
    case CONSOLE_IO_READ_CELLS_A: case CONSOLE_IO_WRITE_CELLS_A:
        return cells(text, request, reply);
    default: return ERROR_NOT_SUPPORTED;
    }
}

DWORD ntvdm_vm_text_candidate(ntvdm_vm_text *text, ntvdm_vm_text_publication *view)
{
    if (!text || !view) return ERROR_INVALID_PARAMETER;
    ZeroMemory(view, sizeof(*view));
    if (!text->staged) return ERROR_INVALID_STATE;
    if (text->video_started) {
        if (!text->video.pending || !text->video.pending_validated)
            return ERROR_INVALID_STATE;
        view->video = &text->video.pending_description;
        view->video_bytes = text->video.pending;
        view->video_serial = text->video.pending_serial;
    }
    view->text = text->staged; view->text_bytes = text_bytes(text->staged);
    return ERROR_SUCCESS;
}

DWORD ntvdm_vm_text_pack(const ntvdm_vm_text_publication *view, size_t prefix,
    void **block, uint32_t *size)
{
    ntvdm_vm_video_application trailer;
    uint32_t total;
    BYTE *copy;
    if (!view || !view->text || !view->text_bytes ||
        view->text_bytes > CONSOLE_IO_MAX_DATA_BYTES) return ERROR_INVALID_PARAMETER;
    total = view->text_bytes;
    if (view->video) {
        if (total > CONSOLE_IO_MAX_DATA_BYTES - sizeof(trailer) ||
            view->video->bytes > CONSOLE_IO_MAX_DATA_BYTES - sizeof(trailer) - total)
            return ERROR_BUFFER_OVERFLOW;
        total += sizeof(trailer) + view->video->bytes;
    }
    if (prefix > SIZE_MAX - total) return ERROR_BUFFER_OVERFLOW;
    *block = HeapAlloc(GetProcessHeap(), 0, prefix + total);
    if (!*block) return ERROR_NOT_ENOUGH_MEMORY;
    ZeroMemory(*block, prefix);
    copy = (BYTE *)*block + prefix;
    memcpy(copy, view->text, view->text_bytes);
    if (view->video) {
        trailer.signature = NTVDM_VM_VIDEO_SIGNATURE;
        trailer.version = NTVDM_VM_VIDEO_VERSION;
        trailer.description = *view->video;
        memcpy(copy + view->text_bytes, &trailer, sizeof(trailer));
        memcpy(copy + view->text_bytes + sizeof(trailer), view->video_bytes, view->video->bytes);
    }
    *size = total;
    return ERROR_SUCCESS;
}

DWORD ntvdm_vm_text_finish(ntvdm_vm_text *text, DWORD application_error)
{
    if (!text || !text->staged) return ERROR_INVALID_STATE;
    if (!application_error && text->video_started) {
        DWORD error = frontend_video_commit_pending(&text->video);
        if (error) return error; /* Incomplete or rejected frame cannot commit cells. */
        {
            ntvdm_vm_text_header *h = (ntvdm_vm_text_header *)text->staged;
            const console_text_style *style = (const console_text_style *)text->video.pixels;
            const BYTE *cells = text->video.pixels + sizeof(*style);
            BYTE *destination = (BYTE *)(h + 1);
            uint32_t i, stride = text->video.description.stride / h->columns;
            /* The guest application uses VIDEO cells/cursor when present.
             * Project those acknowledged values, not the older BIOS snapshot,
             * into the next carrier's screen seed. */
            for (i = 0; i < h->columns * h->rows; ++i)
                memcpy(destination + i * 2, cells + i * stride, 2);
            h->x = style->cursor_column; h->y = style->cursor_row;
            h->shape = style->cursor_visible && style->cursor_height ?
                ((uint32_t)style->cursor_start << 8) |
                (uint32_t)(style->cursor_start + style->cursor_height - 1) : 0x2000;
            text->configuration_revision = max(text->configuration_revision + 1,
                text->video.published_serial);
        }
    }
    if (!application_error) {
        const ntvdm_vm_text_header *old = (const ntvdm_vm_text_header *)text->committed;
        const ntvdm_vm_text_header *next = (const ntvdm_vm_text_header *)text->staged;
        if (!text->video_started &&
            (old->columns != next->columns || old->rows != next->rows)) {
            frontend_video_dispose(&text->video);
            text->configuration_revision = 0;
        }
        HeapFree(GetProcessHeap(), 0, text->committed);
        text->committed = text->staged;
        text->attribute = text->staged_attribute;
    } else HeapFree(GetProcessHeap(), 0, text->staged);
    frontend_video_abort_pending(&text->video);
    text->video_started = FALSE;
    text->implicit = FALSE;
    text->staged = NULL;
    return application_error;
}

void ntvdm_vm_text_disconnect(ntvdm_vm_text *text)
{
    if (!text) return;
    if (text->staged) ntvdm_vm_text_finish(text, ERROR_OPERATION_ABORTED);
    text->snapshot = FALSE;
    /* Frame serials belong to one channel, while acknowledged font/cells
     * survive handoff. A new carrier may legitimately start again at 1. */
    text->video.serial = text->video.published_serial = 0;
}
