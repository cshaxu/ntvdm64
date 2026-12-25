#include <precomp.h>
#include <stdlib.h>

void WINAPI xxxDbgSegmentNotice(WORD type, WORD module_segment, WORD old_segment, WORD new_segment,
    LPSTR module_name, LPSTR module_path, DWORD image_length);

#define MVDM_HOST_DBGDLL_TEST_CHECK(condition) do { \
    if (!(condition)) { fprintf(stderr, "line %d: %s\n", __LINE__, #condition); exit(1); } \
} while (0)

BOOL fDebugged;
DWORD EventParams[4];
static SEGMENT_NOTE mvdm_host_dbgdll_test_note;
static WORD mvdm_host_dbgdll_test_event;
static unsigned mvdm_host_dbgdll_test_events, mvdm_host_dbgdll_test_contexts;

VOID DbgGetContext(VOID)
{
    ++mvdm_host_dbgdll_test_contexts;
}

BOOL SendVDMEvent(WORD type)
{
    MVDM_HOST_DBGDLL_TEST_CHECK(EventParams[2]);
    MVDM_HOST_DBGDLL_TEST_CHECK(mvdm_host_dbgdll_test_contexts == mvdm_host_dbgdll_test_events + 1);
    memcpy(&mvdm_host_dbgdll_test_note, (const void *)(ULONG_PTR)EventParams[2], sizeof(mvdm_host_dbgdll_test_note));
    mvdm_host_dbgdll_test_event = type;
    ++mvdm_host_dbgdll_test_events;
    return TRUE;
}

int main(void)
{
    char module[] = "MODULE", file[MAX_PATH16 + 12];
    char full_module[] = "MODULE08";
    memset(file, 'P', sizeof(file) - 1);
    file[sizeof(file) - 1] = 0;

    xxxDbgSegmentNotice(DBG_MODLOAD, 0, 0x1234, 0, module, file, 0x89abcdef);
    MVDM_HOST_DBGDLL_TEST_CHECK(!mvdm_host_dbgdll_test_events && !mvdm_host_dbgdll_test_contexts);
    fDebugged = TRUE;
    xxxDbgSegmentNotice(0xffff, 0, 0, 0, module, file, 0);
    MVDM_HOST_DBGDLL_TEST_CHECK(!mvdm_host_dbgdll_test_events && !mvdm_host_dbgdll_test_contexts);

    xxxDbgSegmentNotice(DBG_MODLOAD, 0, 0x1234, 0, module, file, 0x89abcdef);
    MVDM_HOST_DBGDLL_TEST_CHECK(mvdm_host_dbgdll_test_event == DBG_MODLOAD && mvdm_host_dbgdll_test_events == 1 && mvdm_host_dbgdll_test_contexts == 1);
    MVDM_HOST_DBGDLL_TEST_CHECK(mvdm_host_dbgdll_test_note.Selector1 == 0x1234 && !mvdm_host_dbgdll_test_note.Selector2 && !mvdm_host_dbgdll_test_note.Segment);
    MVDM_HOST_DBGDLL_TEST_CHECK(mvdm_host_dbgdll_test_note.Length == 0x89abcdef);
    MVDM_HOST_DBGDLL_TEST_CHECK(!strcmp(mvdm_host_dbgdll_test_note.Module, module));
    MVDM_HOST_DBGDLL_TEST_CHECK(!memcmp(mvdm_host_dbgdll_test_note.FileName, file, MAX_PATH16 - 1) && mvdm_host_dbgdll_test_note.FileName[MAX_PATH16 - 1] == 0);

    xxxDbgSegmentNotice(DBG_SEGMOVE, 7, 0x1234, 0x5678, full_module, file, 321);
    MVDM_HOST_DBGDLL_TEST_CHECK(mvdm_host_dbgdll_test_event == DBG_SEGMOVE && mvdm_host_dbgdll_test_events == 2 && mvdm_host_dbgdll_test_contexts == 2);
    MVDM_HOST_DBGDLL_TEST_CHECK(mvdm_host_dbgdll_test_note.Segment == 7 && mvdm_host_dbgdll_test_note.Selector1 == 0x1234 && mvdm_host_dbgdll_test_note.Selector2 == 0x5678);
    MVDM_HOST_DBGDLL_TEST_CHECK(mvdm_host_dbgdll_test_note.Type == SN_V86 && mvdm_host_dbgdll_test_note.Length == 321);
    MVDM_HOST_DBGDLL_TEST_CHECK(!memcmp(mvdm_host_dbgdll_test_note.Module, full_module, sizeof(full_module)));
    MVDM_HOST_DBGDLL_TEST_CHECK(!memcmp(mvdm_host_dbgdll_test_note.FileName, file, MAX_PATH16 - 1) && mvdm_host_dbgdll_test_note.FileName[MAX_PATH16 - 1] == 0);

    xxxDbgSegmentNotice(DBG_MODFREE, 0, 0, 0, "MODULE", "FILE.EXE", 0);
    MVDM_HOST_DBGDLL_TEST_CHECK(mvdm_host_dbgdll_test_event == DBG_MODFREE && mvdm_host_dbgdll_test_events == 3 && mvdm_host_dbgdll_test_contexts == 3);
    MVDM_HOST_DBGDLL_TEST_CHECK(!mvdm_host_dbgdll_test_note.Selector1 && !mvdm_host_dbgdll_test_note.Selector2 && !mvdm_host_dbgdll_test_note.Segment && !mvdm_host_dbgdll_test_note.Type && !mvdm_host_dbgdll_test_note.Length);
    MVDM_HOST_DBGDLL_TEST_CHECK(!strcmp(mvdm_host_dbgdll_test_note.Module, "MODULE") && !strcmp(mvdm_host_dbgdll_test_note.FileName, "FILE.EXE"));
    puts("PASS NTVDMD original debugger segment-notice routing and bounded payload");
    return 0;
}
