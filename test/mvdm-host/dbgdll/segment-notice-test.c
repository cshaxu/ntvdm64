#include <precomp.h>
#include <stdlib.h>

void WINAPI xxxDbgSegmentNotice(WORD type, WORD module_segment, WORD old_segment, WORD new_segment,
    LPSTR module_name, LPSTR module_path, DWORD image_length);

#define CHECK(condition) do { \
    if (!(condition)) { fprintf(stderr, "line %d: %s\n", __LINE__, #condition); exit(1); } \
} while (0)

BOOL fDebugged;
DWORD EventParams[4];
static SEGMENT_NOTE note;
static WORD event;
static unsigned events, contexts;

VOID DbgGetContext(VOID)
{
    ++contexts;
}

BOOL SendVDMEvent(WORD type)
{
    CHECK(EventParams[2]);
    CHECK(contexts == events + 1);
    memcpy(&note, (const void *)(ULONG_PTR)EventParams[2], sizeof(note));
    event = type;
    ++events;
    return TRUE;
}

int main(void)
{
    char module[] = "MODULE", file[MAX_PATH16 + 12];
    char full_module[] = "MODULE08";
    memset(file, 'P', sizeof(file) - 1);
    file[sizeof(file) - 1] = 0;

    xxxDbgSegmentNotice(DBG_MODLOAD, 0, 0x1234, 0, module, file, 0x89abcdef);
    CHECK(!events && !contexts);
    fDebugged = TRUE;
    xxxDbgSegmentNotice(0xffff, 0, 0, 0, module, file, 0);
    CHECK(!events && !contexts);

    xxxDbgSegmentNotice(DBG_MODLOAD, 0, 0x1234, 0, module, file, 0x89abcdef);
    CHECK(event == DBG_MODLOAD && events == 1 && contexts == 1);
    CHECK(note.Selector1 == 0x1234 && !note.Selector2 && !note.Segment);
    CHECK(note.Length == 0x89abcdef);
    CHECK(!strcmp(note.Module, module));
    CHECK(!memcmp(note.FileName, file, MAX_PATH16 - 1) && note.FileName[MAX_PATH16 - 1] == 0);

    xxxDbgSegmentNotice(DBG_SEGMOVE, 7, 0x1234, 0x5678, full_module, file, 321);
    CHECK(event == DBG_SEGMOVE && events == 2 && contexts == 2);
    CHECK(note.Segment == 7 && note.Selector1 == 0x1234 && note.Selector2 == 0x5678);
    CHECK(note.Type == SN_V86 && note.Length == 321);
    CHECK(!memcmp(note.Module, full_module, sizeof(full_module)));
    CHECK(!memcmp(note.FileName, file, MAX_PATH16 - 1) && note.FileName[MAX_PATH16 - 1] == 0);

    xxxDbgSegmentNotice(DBG_MODFREE, 0, 0, 0, "MODULE", "FILE.EXE", 0);
    CHECK(event == DBG_MODFREE && events == 3 && contexts == 3);
    CHECK(!note.Selector1 && !note.Selector2 && !note.Segment && !note.Type && !note.Length);
    CHECK(!strcmp(note.Module, "MODULE") && !strcmp(note.FileName, "FILE.EXE"));
    puts("PASS NTVDMD original debugger segment-notice routing and bounded payload");
    return 0;
}
