/* The x86 redirector requests these XP RAP layouts only. Windows NetAPI
 * owns the native objects. The packed wire fields need unaligned access. */
#include <windows.h>
#include <lm.h>
#include <lmsvc.h>
#include <string.h>

/* Bind only the selected cdecl x86 ABI without importing private C1 headers. */
C_ASSERT(sizeof(void *) == 4);
enum
{
    NativeToRap,
    RapToNative
};
#pragma pack(push, 1)
typedef struct
{
    char local[9];
    BYTE pad;
    DWORD remote, password;
    WORD status, type, refs, uses;
} USE_RAP;
typedef struct
{
    char name[16];
    BYTE major, minor;
    DWORD type, comment;
} SERVER_RAP;
typedef struct
{
    char name[16];
    WORD status;
    DWORD code;
    WORD pid;
    char text[64];
} SERVICE_RAP;
#pragma pack(pop)

typedef struct
{
    const char *wire, *native;
    DWORD size, nativeSize, last;
} LAYOUT;
enum
{
    Use0,
    Use1,
    Server0,
    Server1
};
static const LAYOUT layouts[] = {
    {"B9Bz", "zQz", offsetof(USE_RAP, password), sizeof(USE_INFO_0), offsetof(USE_RAP, remote)},
    {"B9BzzWWWW", "zQzzDDDD", sizeof(USE_RAP), sizeof(USE_INFO_1), offsetof(USE_RAP, password)},
    {"QB16", "Dz", 16, sizeof(SERVER_INFO_100), MAXDWORD},
    {"QB16BBDz", "DzDDDz", sizeof(SERVER_RAP), sizeof(SERVER_INFO_101), offsetof(SERVER_RAP, comment)},
    {"B16WDWB64QQ", "zDDDzDz", sizeof(SERVICE_RAP), sizeof(SERVICE_INFO_2), MAXDWORD},
    /* Wksta responses are filled in place by XsNetWkstaGetInfo. */
    {"QWDzzzzQBBQQDWDWWWWWWWWWWWWWWWWWWWzzW", NULL, 82, 0, 76},
    {"QWDzzzzQBBQQDWDWWWWWWWWWWWWWWWWWWWzzWzzW", NULL, 92, 0, 86},
    {"QzzzQBBzz", NULL, 22, 0, 18}};

static const LAYOUT *lookup(const char *desc, BOOL native)
{
    for (size_t i = 0; i < ARRAYSIZE(layouts); ++i)
    {
        const char *name = native ? layouts[i].native : layouts[i].wire;
        if (name && strcmp(desc, name) == 0) return layouts + i;
    }
    return NULL;
}

DWORD RapStructureSize(char *desc, int transmission, BOOL native)
{
    const LAYOUT *layout = lookup(desc, native);
    (void)transmission;
    return layout ? (native ? layout->nativeSize : layout->size) : 0;
}

DWORD RapLastPointerOffset(char *desc, int transmission, BOOL native)
{
    const LAYOUT *layout = lookup(desc, native);
    (void)transmission;
    return layout ? layout->last : MAXDWORD;
}

static BOOL fixed(char *dest, int capacity, LPCWSTR value)
{
    int bytes = value ? WideCharToMultiByte(CP_OEMCP, 0, value, -1, NULL, 0, NULL, NULL) : 0;
    if (bytes > capacity) return FALSE;
    if (dest)
    {
        memset(dest, 0, capacity);
        if (bytes) WideCharToMultiByte(CP_OEMCP, 0, value, -1, dest, bytes, NULL, NULL);
    }
    return TRUE;
}

/* Strings grow backwards. XP counts all strings even after space runs
 * out and returns a null offset for each field that did not fit. */
static DWORD pack(LPCWSTR value, BYTE *base, BYTE *limit, BYTE **end, DWORD *required)
{
    if (!value) return 0;
    int bytes = WideCharToMultiByte(CP_OEMCP, 0, value, -1, NULL, 0, NULL, NULL);
    *required += bytes;
    if (!limit || *end - limit < bytes) return 0;
    *end -= bytes;
    WideCharToMultiByte(CP_OEMCP, 0, value, -1, (char *)*end, bytes, NULL, NULL);
    return (DWORD)(*end - base);
}

static LPWSTR unpack(const char *value, BYTE *limit, BYTE **end, DWORD *required)
{
    if (!value) return NULL;
    /* XP reserves one WCHAR per input byte, including the terminator. */
    DWORD bytes = (DWORD)(strlen(value) + 1) * sizeof(WCHAR);
    *required += bytes;
    if (!limit || *end - limit < (LONG)bytes) return NULL;
    *end -= bytes;
    MultiByteToWideChar(CP_OEMCP, 0, value, -1, (LPWSTR)*end, bytes / sizeof(WCHAR));
    return (LPWSTR)*end;
}

DWORD RapConvertSingleEntry(BYTE *input, char *from, BOOL packed, BYTE *base, BYTE *output, char *to,
                            BOOL offsets, BYTE **end, DWORD *required, int transmission, int mode)
{
    const LAYOUT *layout = lookup(from, mode == NativeToRap);
    if (!input || !layout || !layout->native || (mode != NativeToRap && mode != RapToNative) ||
        strcmp(to, mode == NativeToRap ? layout->wire : layout->native) ||
        (mode == RapToNative && (layout != &layouts[Use1] || !packed || offsets)) ||
        (mode == NativeToRap && (packed || !offsets)))
        return ERROR_INVALID_PARAMETER;
    (void)transmission;
    DWORD size = mode == NativeToRap ? layout->size : layout->nativeSize;
    *required += size;
    BYTE *limit = output && *end - output >= (LONG)size ? output + size : NULL;
    if (!limit) output = NULL;

    if (mode == RapToNative)
    {
        const USE_RAP *u = (const USE_RAP *)input;
        USE_INFO_1 *out = (USE_INFO_1 *)output;
        const char *tail = (const char *)(u + 1);
        const char *remote = u->remote ? tail : NULL;
        if (remote) tail += strlen(remote) + 1;
        LPWSTR local = unpack(u->local, limit, end, required);
        LPWSTR share = unpack(remote, limit, end, required);
        LPWSTR password = unpack(u->password ? tail : NULL, limit, end, required);
        if (out)
        {
            out->ui1_local = local;
            out->ui1_remote = share;
            out->ui1_password = password;
            out->ui1_status = u->status;
            out->ui1_asg_type = u->type;
            out->ui1_refcount = u->refs;
            out->ui1_usecount = u->uses;
        }
    }
    else if (layout == &layouts[Use0] || layout == &layouts[Use1])
    {
        const USE_INFO_1 *u = (const USE_INFO_1 *)input;
        USE_RAP *out = (USE_RAP *)output;
        if (!fixed((char *)output, 9, u->ui1_local)) return ERROR_INVALID_PARAMETER;
        DWORD remote = pack(u->ui1_remote, base, limit, end, required);
        if (out) out->remote = remote;
        if (layout == &layouts[Use1])
        {
            DWORD password = pack(u->ui1_password, base, limit, end, required);
            if (out)
            {
                out->password = password;
                out->status = (WORD)u->ui1_status;
                out->type = (WORD)u->ui1_asg_type;
                out->refs = (WORD)u->ui1_refcount;
                out->uses = (WORD)u->ui1_usecount;
            }
        }
    }
    else if (layout == &layouts[Server0] || layout == &layouts[Server1])
    {
        const SERVER_INFO_101 *s = (const SERVER_INFO_101 *)input;
        SERVER_RAP *out = (SERVER_RAP *)output;
        if (!fixed((char *)output, 16, s->sv101_name)) return ERROR_INVALID_PARAMETER;
        if (layout == &layouts[Server1])
        {
            DWORD comment = pack(s->sv101_comment, base, limit, end, required);
            if (out)
            {
                out->major = (BYTE)s->sv101_version_major;
                out->minor = (BYTE)s->sv101_version_minor;
                out->type = s->sv101_type;
                out->comment = comment;
            }
        }
    }
    else
    {
        const SERVICE_INFO_2 *s = (const SERVICE_INFO_2 *)input;
        SERVICE_RAP *out = (SERVICE_RAP *)output;
        if (!fixed((char *)output, 16, s->svci2_name)) return ERROR_INVALID_PARAMETER;
        if (out)
        {
            out->status = (WORD)s->svci2_status;
            out->code = s->svci2_code;
            out->pid = (WORD)s->svci2_pid;
        }
        if (!fixed(out ? out->text : NULL, 64, s->svci2_text)) return ERROR_INVALID_PARAMETER;
    }
    return NO_ERROR;
}
