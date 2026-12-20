/* Windows supplies the native rows. Only the x86 redirector wire format
 * belongs here. Strings are OEM bytes and references are DWORD offsets. */
#include <windows.h>
#include <lm.h>
#include <lmsvc.h>
#include <string.h>
#include "include/local_rap.h"

C_ASSERT(sizeof(void *) == 4);
#pragma pack(push, 1)
typedef struct {
    char local[9];
    BYTE pad;
    DWORD remote, password;
    WORD status, type, refs, uses;
} USE_RAP;
typedef struct {
    char name[16];
    BYTE major, minor;
    DWORD type, comment;
} SERVER_RAP;
typedef struct {
    char name[16];
    WORD status;
    DWORD code;
    WORD pid;
    char text[64];
} SERVICE_RAP;
#pragma pack(pop)

C_ASSERT(sizeof(USE_RAP) == RAP_USE_1_SIZE);
C_ASSERT(sizeof(SERVICE_RAP) == RAP_SERVICE_2_SIZE);

static BOOL fixed(char *dest, int capacity, LPCWSTR value)
{
    int bytes = value ? WideCharToMultiByte(CP_OEMCP, 0, value, -1, NULL, 0, NULL, NULL) : 0;
    if (bytes > capacity) return FALSE;
    if (dest) {
        memset(dest, 0, capacity);
        if (bytes) WideCharToMultiByte(CP_OEMCP, 0, value, -1, dest, bytes, NULL, NULL);
    }
    return TRUE;
}

typedef struct {
    BYTE *base;
    DWORD used, end, required;
} RAP_OUTPUT;

/* Count missing strings too. Their offsets stay zero. */
static DWORD pack(RAP_OUTPUT *out, LPCWSTR value)
{
    if (!value) return 0;
    int bytes = WideCharToMultiByte(CP_OEMCP, 0, value, -1, NULL, 0, NULL, NULL);
    out->required += bytes;
    if (!bytes || out->used + bytes > out->end) return 0;
    out->end -= bytes;
    WideCharToMultiByte(CP_OEMCP, 0, value, -1, (char *)out->base + out->end, bytes, NULL, NULL);
    return out->end;
}

/* XP compacts only when the last variable field is present and the gap
 * exceeds 100. The redirector subtracts Converter from the original offsets. */
static WORD compact(RAP_OUTPUT *out, WORD capacity, DWORD last)
{
    if (last <= out->used + 100) return 0;
    memmove(out->base + out->used, out->base + last, capacity - last);
    return (WORD)(last - out->used);
}

static BOOL share_name(const char *name)
{
    if (name[0] != '\\' || name[1] != '\\') return FALSE;
    const char *end = strchr(name + 2, '\\');
    if (!end || end == name + 2 || end - (name + 2) > MAX_PATH) return FALSE;
    return end[1] && !strchr(end + 1, '\\') && strlen(end + 1) <= MAX_PATH;
}

static DWORD use_size(DWORD level)
{
    return level ? sizeof(USE_RAP) : offsetof(USE_RAP, password);
}

static BOOL put_use(RAP_OUTPUT *out, DWORD level, const void *entry, BOOL validate, DWORD *last)
{
    USE_RAP *row = (USE_RAP *)(out->base + out->used);
    const USE_INFO_0 *u0 = entry;
    const USE_INFO_1 *u1 = entry;
    out->used += use_size(level);
    out->required += use_size(level);
    if (out->used > out->end) row = NULL;
    if (!fixed((char *)row, 9, level ? u1->ui1_local : u0->ui0_local)) return FALSE;
    *last = pack(out, level ? u1->ui1_remote : u0->ui0_remote);
    if (row) row->remote = *last;
    if (validate && *last && !share_name((const char *)out->base + *last)) return FALSE;
    if (level) {
        *last = pack(out, u1->ui1_password);
        if (row) {
            row->password = *last;
            row->status = (WORD)u1->ui1_status;
            row->type = (WORD)u1->ui1_asg_type;
            row->refs = (WORD)u1->ui1_refcount;
            row->uses = (WORD)u1->ui1_usecount;
        }
    }
    return TRUE;
}

WORD __cdecl rap_use_get(DWORD level, const void *entry, BYTE *buffer, WORD capacity,
                 WORD *available, WORD *converter)
{
    RAP_OUTPUT out = {buffer, 0, capacity, 0};
    DWORD last;
    if (!entry || !put_use(&out, level, entry, FALSE, &last)) return NERR_InternalError;
    *available = (WORD)out.required;
    if (capacity < out.used) return NERR_BufTooSmall;
    *converter = 0;
    if (capacity < out.required) return ERROR_MORE_DATA;
    *converter = compact(&out, capacity, last);
    return NERR_Success;
}

WORD __cdecl rap_use_enum(DWORD level, const void *rows, DWORD read, DWORD total, BYTE *buffer,
                  WORD capacity, WORD *entries, WORD *available, WORD *converter)
{
    RAP_OUTPUT out = {buffer, 0, capacity, 0};
    DWORD stride = level ? sizeof(USE_INFO_1) : sizeof(USE_INFO_0);
    DWORD count = 0, last = 0;
    for (DWORD i = 0; i < read && capacity >= stride && out.used + use_size(level) <= out.end; ++i) {
        RAP_OUTPUT next = out;
        DWORD offset;
        if (!put_use(&next, level, (const BYTE *)rows + stride * i, TRUE, &offset)) {
            --total;
            continue;
        }
        last = offset;
        out = next;
        ++count;
    }
    *entries = (WORD)count;
    *available = (WORD)total;
    *converter = count < total ? 0 : compact(&out, capacity, last);
    return count < total ? ERROR_MORE_DATA : NERR_Success;
}

WORD __cdecl rap_server_enum(DWORD level, const void *rows, DWORD read, DWORD total, BYTE *buffer,
                     WORD capacity, WORD *entries, WORD *available, WORD *converter)
{
    RAP_OUTPUT out = {buffer, 0, capacity, 0};
    DWORD size = level ? sizeof(SERVER_RAP) : offsetof(SERVER_RAP, major);
    DWORD count = 0, last = 0;
    for (DWORD i = 0; i < read && out.used + size <= out.end; ++i) {
        SERVER_RAP *row = (SERVER_RAP *)(buffer + out.used);
        const SERVER_INFO_101 *s = level ? (const SERVER_INFO_101 *)rows + i : NULL;
        LPCWSTR name = level ? s->sv101_name : ((const SERVER_INFO_100 *)rows)[i].sv100_name;
        if (!fixed(row->name, sizeof(row->name), name)) {
            --total;
            continue;
        }
        out.used += size;
        out.required += size;
        if (level) {
            row->major = (BYTE)s->sv101_version_major;
            row->minor = (BYTE)s->sv101_version_minor;
            row->type = s->sv101_type;
            row->comment = last = pack(&out, s->sv101_comment);
        }
        ++count;
    }
    *entries = (WORD)count;
    *available = (WORD)total;
    *converter = compact(&out, capacity, last);
    return count < total || out.required > capacity ? ERROR_MORE_DATA : NERR_Success;
}

WORD __cdecl rap_service(const SERVICE_INFO_2 *info, BYTE *buffer, WORD capacity)
{
    SERVICE_RAP *row = (SERVICE_RAP *)buffer;
    if (capacity < sizeof(*row)) return NERR_BufTooSmall;
    if (!fixed(row->name, sizeof(row->name), info->svci2_name) ||
        !fixed(row->text, sizeof(row->text), info->svci2_text)) return NERR_InternalError;
    row->status = (WORD)info->svci2_status;
    row->code = info->svci2_code;
    row->pid = (WORD)info->svci2_pid;
    return NERR_Success;
}

/* A packed USE_ADD stores presence flags, not dereferenceable pointers.
 * The caller reserves a WCHAR per input byte after USE_INFO_1. */
static LPWSTR unpack(const char **cursor, const char *end, LPWSTR *dest)
{
    const char *nul = memchr(*cursor, 0, end - *cursor);
    if (!nul) return NULL;
    int bytes = (int)(nul + 1 - *cursor);
    LPWSTR value = *dest;
    int chars = MultiByteToWideChar(CP_OEMCP, 0, *cursor, bytes, value, bytes);
    if (!chars) return NULL;
    *cursor = nul + 1;
    *dest += chars;
    return value;
}

WORD __cdecl rap_decode_use(const BYTE *buffer, WORD capacity, USE_INFO_1 *out)
{
    const USE_RAP *u = (const USE_RAP *)buffer;
    const char *cursor = u->local, *end = (const char *)buffer + capacity;
    LPWSTR dest = (LPWSTR)(out + 1);
    out->ui1_local = unpack(&cursor, u->local + sizeof(u->local), &dest);
    cursor = (const char *)(u + 1);
    out->ui1_remote = u->remote ? unpack(&cursor, end, &dest) : NULL;
    out->ui1_password = u->password ? unpack(&cursor, end, &dest) : NULL;
    if (!out->ui1_local || (u->remote && !out->ui1_remote) || (u->password && !out->ui1_password))
        return NERR_InternalError;
    out->ui1_status = u->status;
    out->ui1_asg_type = u->type;
    out->ui1_refcount = u->refs;
    out->ui1_usecount = u->uses;
    return NERR_Success;
}
