/* Test the worker's public calling convention and real SoftPC port routing.
 * No driver image, device or polling thread participates. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <insignia.h>
#undef NTVDM
#include <host_def.h>
#include <xt.h>
#include <ios.h>
#include <dma.h>
#include <nt_vdd.h>

BOOL WINAPI ntvdm_exe_vdd_install_io_hook(HANDLE, WORD, PVDD_IO_PORTRANGE, PVDD_IO_HANDLERS);
VOID WINAPI ntvdm_exe_vdd_deinstall_io_hook(HANDLE, WORD, PVDD_IO_PORTRANGE);
BOOL WINAPI ntvdm_exe_vdd_parameters_info(VDM_INFO_TYPE, PVOID, ULONG);

#define NTVDM_EXE_TEST_CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "VDD_GAMEPORT_FAIL line=%d %s\n", __LINE__, #expr); exit(1); \
} } while (0)

/* Unrelated dependencies of the original VDD and IOS objects. */
IU8 c_getAH(void) { abort(); }
IBOOL c_IOVirtualised(io_addr p, IU32 *v, LIN_ADDR a, IU8 w)
{ (void)p; (void)v; (void)a; (void)w; return 0; }
void host_ica_lock(void) { abort(); }
void host_ica_unlock(void) { abort(); }
DMA_ADAPT *dmaGetAdaptor(void) { abort(); }
int dma_request(half_word p, char *v, word n) { (void)p; (void)v; (void)n; abort(); }
void RcErrorDialogBox(UINT id, CHAR *a, CHAR *b) { (void)id; (void)a; (void)b; abort(); }

BOOL VdmParametersInfo(VDM_INFO_TYPE type, PVOID data, ULONG size)
{
    if (type == VDM_GET_TIMER0_INITIAL_COUNT && size == sizeof(LONG)) {
        *(LONG *)data = 100;
        return TRUE;
    }
    if (type == VDM_GET_LAST_UPDATED_TIMER0_COUNT && size == sizeof(WORD)) {
        *(WORD *)data = 3;
        return TRUE;
    }
    return type == VDM_SET_NEXT_TIMER0_COUNT && size == sizeof(WORD) && *(WORD *)data == 91;
}

static unsigned ntvdm_exe_test_writes;
static void WINAPI ntvdm_exe_test_read(WORD p, BYTE *v) { *v = p == 0x201 ? 0xad : 0; }
static void WINAPI ntvdm_exe_test_peer(WORD p, BYTE *v) { *v = p == 0x301 ? 0x37 : 0; }
static void WINAPI ntvdm_exe_test_word(WORD p, WORD *v) { *v = p; }
static void WINAPI ntvdm_exe_test_bytes(WORD p, BYTE *v, WORD n)
{ NTVDM_EXE_TEST_CHECK(p == 0x201 && n == 2); v[1] = 0xa4; }
static void WINAPI ntvdm_exe_test_words(WORD p, WORD *v, WORD n)
{ NTVDM_EXE_TEST_CHECK(p == 0x201 && n == 2); v[1] = 0xface; }
static void WINAPI ntvdm_exe_test_out(WORD p, BYTE v)
{ NTVDM_EXE_TEST_CHECK(p == 0x201 && v == 0xad); ntvdm_exe_test_writes |= 1; }
static void WINAPI ntvdm_exe_test_outw(WORD p, WORD v)
{ NTVDM_EXE_TEST_CHECK(p == 0x201 && v == p); ntvdm_exe_test_writes |= 2; }
static void WINAPI ntvdm_exe_test_outsb(WORD p, BYTE *v, WORD n)
{ NTVDM_EXE_TEST_CHECK(p == 0x201 && n == 2 && v[1] == 0xa4); ntvdm_exe_test_writes |= 4; }
static void WINAPI ntvdm_exe_test_outsw(WORD p, WORD *v, WORD n)
{ NTVDM_EXE_TEST_CHECK(p == 0x201 && n == 2 && v[1] == 0xface); ntvdm_exe_test_writes |= 8; }

int main(void)
{
    VDD_IO_PORTRANGE a = {0x201, 0x201}, b = {0x301, 0x301};
    HANDLE first = &a, second = &b;
    FARPROC hooks[] = {
        (FARPROC)ntvdm_exe_test_read, (FARPROC)ntvdm_exe_test_word,
        (FARPROC)ntvdm_exe_test_bytes, (FARPROC)ntvdm_exe_test_words,
        (FARPROC)ntvdm_exe_test_out, (FARPROC)ntvdm_exe_test_outw,
        (FARPROC)ntvdm_exe_test_outsb, (FARPROC)ntvdm_exe_test_outsw
    };
    LONG initial = 0;
    WORD last = 0, next = 91, words[2] = {0};
    BYTE bytes[2] = {0};
    C_ASSERT(sizeof(hooks) == sizeof(VDD_IO_HANDLERS));
    io_init();
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_vdd_install_io_hook(first, 1, &a, (PVDD_IO_HANDLERS)hooks));
    hooks[0] = (FARPROC)ntvdm_exe_test_peer;
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_vdd_install_io_hook(second, 1, &b, (PVDD_IO_HANDLERS)hooks));
    unsigned adapter = Ios_in_adapter_table[a.First];
    inb(a.First, bytes);
    outb(a.First, bytes[0]);
    Ios_inw_function[adapter](a.First, words);
    Ios_outw_function[adapter](a.First, words[0]);
    Ios_insb_function[adapter](a.First, bytes, 2);
    Ios_outsb_function[adapter](a.First, bytes, 2);
    Ios_insw_function[adapter](a.First, words, 2);
    Ios_outsw_function[adapter](a.First, words, 2);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_writes == 15);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_vdd_parameters_info(VDM_GET_TIMER0_INITIAL_COUNT, &initial, sizeof(initial)) && initial == 100);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_vdd_parameters_info(VDM_GET_LAST_UPDATED_TIMER0_COUNT, &last, sizeof(last)) && last == 3);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_vdd_parameters_info(VDM_SET_NEXT_TIMER0_COUNT, &next, sizeof(next)));
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_vdd_parameters_info(VDM_SET_NEXT_TIMER0_COUNT, &next, 0));
    ntvdm_exe_vdd_deinstall_io_hook(first, 1, &a);
    NTVDM_EXE_TEST_CHECK(Ios_in_adapter_table[a.First] == EMPTY_ADAPTOR && Ios_out_adapter_table[a.First] == EMPTY_ADAPTOR);
    inb(b.First, bytes);
    NTVDM_EXE_TEST_CHECK(bytes[0] == 0x37);
    ntvdm_exe_vdd_deinstall_io_hook(second, 1, &b);
    NTVDM_EXE_TEST_CHECK(Ios_in_adapter_table[b.First] == EMPTY_ADAPTOR && Ios_out_adapter_table[b.First] == EMPTY_ADAPTOR);
    puts("VDD_GAMEPORT_PASS");
    return 0;
}
