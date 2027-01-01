#include <windows.h>
#include <insignia.h>
#undef NTVDM
#include <host_def.h>
#include <xt.h>
#include <ios.h>
#include <nt_vdd.h>

/* XP VDDs use stdcall in both directions. SoftPC owns the adapter and
 * port tables. Keep a copy of each driver's functions, not its table address. */
extern HANDLE VddAdapter[NUMBER_SPARE_ADAPTERS];
static struct {
    void (WINAPI *inb)(WORD, BYTE *);
    void (WINAPI *inw)(WORD, WORD *);
    void (WINAPI *insb)(WORD, BYTE *, WORD);
    void (WINAPI *insw)(WORD, WORD *, WORD);
    void (WINAPI *outb)(WORD, BYTE);
    void (WINAPI *outw)(WORD, WORD);
    void (WINAPI *outsb)(WORD, BYTE *, WORD);
    void (WINAPI *outsw)(WORD, WORD *, WORD);
} ntvdm_exe_callbacks[NUMBER_SPARE_ADAPTERS];

#define NTVDM_EXE_INPUT(port) ntvdm_exe_callbacks[Ios_in_adapter_table[port] - SPARE_ADAPTER1]
#define NTVDM_EXE_OUTPUT(port) ntvdm_exe_callbacks[Ios_out_adapter_table[port] - SPARE_ADAPTER1]
static void ntvdm_exe_read_byte(WORD p, BYTE *v) { NTVDM_EXE_INPUT(p).inb(p, v); }
static void ntvdm_exe_read_word(WORD p, WORD *v) { NTVDM_EXE_INPUT(p).inw(p, v); }
static void ntvdm_exe_read_bytes(WORD p, BYTE *v, WORD n) { NTVDM_EXE_INPUT(p).insb(p, v, n); }
static void ntvdm_exe_read_words(WORD p, WORD *v, WORD n) { NTVDM_EXE_INPUT(p).insw(p, v, n); }
static void ntvdm_exe_write_byte(WORD p, BYTE v) { NTVDM_EXE_OUTPUT(p).outb(p, v); }
static void ntvdm_exe_write_word(WORD p, WORD v) { NTVDM_EXE_OUTPUT(p).outw(p, v); }
static void ntvdm_exe_write_bytes(WORD p, BYTE *v, WORD n) { NTVDM_EXE_OUTPUT(p).outsb(p, v, n); }
static void ntvdm_exe_write_words(WORD p, WORD *v, WORD n) { NTVDM_EXE_OUTPUT(p).outsw(p, v, n); }

BOOL WINAPI ntvdm_exe_vdd_install_io_hook(HANDLE owner, WORD count,
    PVDD_IO_PORTRANGE ports, PVDD_IO_HANDLERS handlers)
{
    /* Register while the guest is stopped. Preserve XP's validation of
     * the original addresses and its generic operations for omitted hooks. */
    if (!VDDInstallIOHook(owner, count, ports, handlers)) return FALSE;
    for (unsigned i = 0; i < NUMBER_SPARE_ADAPTERS; ++i) {
        if (VddAdapter[i] != owner) continue;
        BYTE adapter = (BYTE)(SPARE_ADAPTER1 + i);
        C_ASSERT(sizeof(ntvdm_exe_callbacks[i]) == sizeof(*handlers));
        memcpy(&ntvdm_exe_callbacks[i], handlers, sizeof(*handlers));
        io_define_in_routines(adapter, ntvdm_exe_read_byte, ntvdm_exe_callbacks[i].inw ? ntvdm_exe_read_word : NULL,
            ntvdm_exe_callbacks[i].insb ? ntvdm_exe_read_bytes : NULL, ntvdm_exe_callbacks[i].insw ? ntvdm_exe_read_words : NULL);
        io_define_out_routines(adapter, ntvdm_exe_write_byte, ntvdm_exe_callbacks[i].outw ? ntvdm_exe_write_word : NULL,
            ntvdm_exe_callbacks[i].outsb ? ntvdm_exe_write_bytes : NULL, ntvdm_exe_callbacks[i].outsw ? ntvdm_exe_write_words : NULL);
        break;
    }
    return TRUE;
}

VOID WINAPI ntvdm_exe_vdd_deinstall_io_hook(HANDLE owner, WORD count, PVDD_IO_PORTRANGE ports)
{
    VDDDeInstallIOHook(owner, count, ports);
}

BOOL WINAPI ntvdm_exe_vdd_parameters_info(VDM_INFO_TYPE type, PVOID data, ULONG size)
{
    return VdmParametersInfo(type, data, size);
}
