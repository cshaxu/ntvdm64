#include <stdint.h>
#include <stdio.h>
#include <setjmp.h>
#include <string.h>
#include <stdlib.h>
#include <windows.h>
#undef CreateThread

#include "ntvdm-exe/softpc/mvdm_dpmi_binding.h"
#include "compat/guest-memory/mvdm_softpc_effective_address_interface.h"
#include "compat/include/physical_mapping_host.h"
#include "ntvdm-exe/softpc/mvdm_softpc_guest_memory.h"
extern int mvdm_softpc_guest_memory_range_valid(uint32_t, uint32_t, int);
#include "insignia.h"
#include "host_def.h"
#include "xt.h"
#include "ios.h"
#include "dma.h"
#include "ica.h"
#include "sas.h"
#include "c_page.h"
#include "c_tlb.h"

#include "compat/include/mvdm_softpc_termination.h"
#include "compat/include/mvdm_softpc_text_video.h"
#include "ntvdm-exe/win32/wow_hard_error_dialog.h"

/* Original SoftPC host spelling; its body remains in mvdm-host. */
extern void host_start_cpu(void);
extern void host_applClose(void);

/* The bounded execution fixture starts directly at host_start_cpu(), outside
 * the standalone worker's original host initialization path.  It therefore retains this original
 * close cohort after that fixture-only entry returns. */
static void mvdm_softpc_execution_close_original_host(void)
{
    host_applClose();
}
static int mvdm_softpc_execution_run_until_return(ntvdm_exe_session *owner)
{
    int did_bind = 0;
    int did_memory_bind = 0;

    if (owner == NULL || !ntvdm_exe_session_valid(owner) ||
        owner->host_context.state != NTVDM_EXE_SESSION_STATE_ACTIVE ||
        owner->machine_backend != NTVDM_EXE_SESSION_MACHINE_BACKEND_SOFTPC)
        return 0;

    if (!compat_console_softpc_text_video_bind(&mvdm_original_text_video_provider) ||
            !compat_wow_hard_error_bind(ntvdm_exe_present_hard_error) ||
            !compat_worker_termination_bind(host_applClose)) return 0;

    if (session_thread_current() != owner) {
        if (!ntvdm_exe_session_thread_bind_owned(owner,
                NTVDM_EXE_SESSION_THREAD_BINDING_SOFTPC_ENTRY)) return 0;
        did_bind = 1;
    }

    if (!ntvdm_exe_session_guest_memory_begin(owner)) {
        if (did_bind) (void)session_thread_unbind(owner);
        return 0;
    }
    did_memory_bind = 1;

    if (!ntvdm_exe_session_arm_termination_escape(owner)) {
        if (did_memory_bind) ntvdm_exe_session_guest_memory_end(owner);
        if (did_bind) (void)session_thread_unbind(owner);
        return 0;
    }
    if (setjmp(owner->termination_escape) != 0) {
        mvdm_softpc_execution_close_original_host();
        ntvdm_exe_session_disarm_termination_escape(owner);
        if (did_memory_bind) ntvdm_exe_session_guest_memory_end(owner);
        if (did_bind) (void)session_thread_unbind(owner);
        return 1;
    }

    /* The original host entry owns CPU execution and may return only at its
     * original CCPU boundary.  This bridge owns no CPU, BOP or BIOS meaning. */
    host_start_cpu();
    mvdm_softpc_execution_close_original_host();
    ntvdm_exe_session_disarm_termination_escape(owner);
    if (did_memory_bind) ntvdm_exe_session_guest_memory_end(owner);

    if (did_bind) (void)session_thread_unbind(owner);
    return 1;
} /* bounded host_start_cpu fixture bridge */

extern unsigned long DelayIrqLine;
#ifdef CCPU_BIT_MATRIX
static jmp_buf bit_fault_frame;
static int bit_fault_vector = -1;
static int run_bit_case(int which);
BOOL host_exint_hook(IS32 number, IS32 error)
{
    (void)error;
    bit_fault_vector = (int)number;
    longjmp(bit_fault_frame, 1);
    return FALSE;
}
#endif

static half_word port_bytes[4];
static unsigned port_writes;
static void fixture_port_outb(io_addr port, half_word value)
{
    port_bytes[port & 3] = value;
    ++port_writes;
}
static void fixture_port_inb(io_addr port, half_word *value)
{
    *value = port_bytes[port & 3];
}
static int fixture_word_port_layout(void)
{
    const half_word adapter = IO_MAX_NUMBER_ADAPTORS - 1;
    unsigned value, i;
    word observed, words[2] = {0x1234, 0xa5c7}, reads[2] = {0, 0};
    io_define_inb(adapter, fixture_port_inb);
    io_define_outb(adapter, fixture_port_outb);
    for (i = 0; i < 4; ++i)
        io_connect_port((io_addr)(0x2200 + i), adapter, IO_READ | IO_WRITE);
    /* Real ios.c scalar and repeated-word dispatch, mocked byte device only.
     * The original reg union must not reverse low/high on the x86 host. */
    for (value = 0; value <= 0xffff; ++value) {
        port_writes = 0;
        outw(0x2200, (word)value);
        inw(0x2200, &observed);
        if (port_writes != 2 || port_bytes[0] != (half_word)value ||
            port_bytes[1] != (half_word)(value >> 8) || observed != value)
            return 0;
    }
    port_writes = 0;
    Ios_outsw_function[adapter](0x2200, words, 2);
    Ios_insw_function[adapter](0x2200, reads, 2);
    if (port_writes != 4 || port_bytes[0] != 0xc7 || port_bytes[1] != 0xa5 ||
        reads[0] != 0xa5c7 || reads[1] != 0xa5c7)
        return 0;
    for (i = 0; i < 4; ++i)
        io_disconnect_port((io_addr)(0x2200 + i), adapter);
    fputs("SOFTPC_WORD_PORT_LAYOUT_OK scalar=65536 repeated=2\n", stderr);
    return 1;
}

static LONG WINAPI fixture_unhandled_exception(EXCEPTION_POINTERS *exception)
{
    uintptr_t address = (uintptr_t)exception->ExceptionRecord->ExceptionAddress;
    uintptr_t image = (uintptr_t)GetModuleHandleA(NULL);

    fprintf(stderr, "exception=%08lx address=%p rva=%#llx\n",
        (unsigned long)exception->ExceptionRecord->ExceptionCode,
        exception->ExceptionRecord->ExceptionAddress,
        (unsigned long long)(address - image));
    return EXCEPTION_EXECUTE_HANDLER;
}

static int fixture_breakpoint_filter(DWORD exception_code)
{
    return exception_code == EXCEPTION_BREAKPOINT ? EXCEPTION_EXECUTE_HANDLER :
        EXCEPTION_CONTINUE_SEARCH;
}

/* These are the original CCPU/SoftPC public spellings.  The fixture does not
 * provide an executor, memory implementation, BOP handler, or stop hook. */
extern void sas_init(PHY_ADDR size);
extern void sas_term(void);
extern void c_sas_store(IU32 address, IU8 value);
extern IU8 c_sas_hw_at(IU32 address);
extern IU16 c_sas_w_at(IU32 address);
extern IU32 c_sas_dw_at(IU32 address);
extern void c_sas_storedw(IU32 address, IU32 value);
extern void c_sas_loads(IU32 source, IU8 *destination, IU32 length);
extern void c_sas_stores(IU32 destination, IU8 *source, IU32 length);
extern void c_sas_move_bytes_forward(IU32 source, IU32 destination,
    IU32 length);
extern void c_sas_fills(IU32 destination, IU8 value, IU32 length);
extern void c_sas_fillsw(IU32 destination, IU16 value, IU32 length);
extern IU32 c_sas_memory_size(void);
extern void c_sas_connect_memory(IU32 low, IU32 high, SAS_MEM_TYPE type);
extern SAS_MEM_TYPE c_sas_memory_type(IU32 address);
extern IU8 *c_GetPhyAdd(IU32 address);
extern void c_cpu_init(void);
extern uint16_t c_getIP(void);
extern void c_setIP(uint16_t value);
extern uintptr_t c_setDS(uint16_t value);
extern uint16_t c_getAX(void);
extern void c_setAX(uint16_t value);
extern int32_t c_getCF(void);
extern void c_setCF(int32_t value);
extern void c_cpu_simulate(void);
extern void EDL_fast_bop(ULONG immed);
extern struct SasVector cSasPtrs;
extern void host_start_cpu(void);
extern void host_simulate(void);
extern jmp_buf *ccpu386ThrdExptnPtr(void);
extern NTSTATUS VdmAddVirtualMemory(ULONG host_address, ULONG size,
    PULONG intel_address);
extern NTSTATUS VdmRemoveVirtualMemory(ULONG intel_address);
extern unsigned fixture_eoi_hook_calls;
extern unsigned fixture_wow_idle_calls;
extern unsigned fixture_host_close_calls;

/* The linked legacy host CRT can own a different stdout stream. Emit the
 * acceptance markers through the actual inherited Windows handle. */
static int fixture_stdout(const char *message)
{
    DWORD written, length = (DWORD)strlen(message);
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    return output && output != INVALID_HANDLE_VALUE &&
        WriteFile(output, message, length, &written, NULL) && written == length;
}

extern IU32 c_getCR0(void);
extern IU32 c_getCR3(void);
extern void c_setCR0(IU32 value);
extern void c_setCR3(IU32 value);
extern ISM32 c_getCPL(void);
extern void c_setCPL(ISM32 value);
extern IU32 c_getEAX(void), c_getEBX(void), c_getECX(void);
extern void c_setEAX(IU32 value);
extern IU32 c_getEIP(void);
extern void c_setEIP(IU32 value);
extern void c_setAL(IU8 value);
extern void c_setAH(IU8 value);
extern IU32 CCPU_FLAGS[];

static int fixture_register_views(void)
{
    IU32 eax = c_getEAX(), ip = c_getEIP(), flags[19];
    unsigned i;
    int ok = 1;
    for (i=0;i<19;++i) flags[i]=CCPU_FLAGS[i];
    c_setEAX(0xa1b2c3d4u); c_setAX(0x5678);
    ok &= c_getEAX()==0xa1b25678u;
    c_setAL(0x9a); ok &= c_getEAX()==0xa1b2569au;
    c_setAH(0xbc); ok &= c_getEAX()==0xa1b2bc9au;
    c_setEIP(0x1234ffffu); ok &= c_getIP()==0xffff;
    c_setIP(0xffff); ok &= c_getEIP()==0xffff;
    c_setIP((IU16)(c_getIP()+1)); ok &= c_getEIP()==0;
    c_setEIP(0x89abcdefu); ok &= c_getEIP()==0x89abcdefu;
    c_setCF(2); ok &= c_getCF()==2 && CCPU_FLAGS[0]==2;
    for (i=1;i<19;++i) ok &= CCPU_FLAGS[i]==flags[i];
    c_setEAX(eax); c_setEIP(ip);
    for (i=0;i<19;++i) CCPU_FLAGS[i]=flags[i];
    if (!ok) return 0;
    return fixture_stdout("CCPU_REGISTER_VIEWS_AX_AL_AH_IP_EIP_CF_OK\n");
}

extern IU32 c_getGDT_BASE(void);
extern IU16 c_getGDT_LIMIT(void);
extern void c_setGDT_BASE_LIMIT(IU32 base, IU16 limit);
extern IU16 c_getCS(void);
extern IU16 c_getDS(void);
extern ISM32 c_setCS(IU16 value);
extern IU16 c_getMSW(void);
extern void c_setMSW(IU16 value);
extern void phy_w32(IU32 address, IU32 value);
extern NTSTATUS VdmAllocateVirtualMemory(PULONG address, ULONG size, BOOL commit);
extern NTSTATUS VdmFreeVirtualMemory(ULONG address);
extern IU16 c_getSS(void), c_getFS(void), c_getSP(void);
extern ISM32 c_setSS(IU16 value);
extern IUH c_setFS(IU16 value);
extern void c_setSP(IU16 value), c_setECX(IU32 value);

/* S40 feasibility proof only: original CCPU page walking can expose a high
 * guest-linear page backed by ordinary low physical RAM. This does not install
 * a product mapping or supply USER/TEB data. All page tables/payloads are local
 * fixture data; immutable guest media are neither loaded nor changed. */
static DWORD WINAPI fixture_native_clock_writer(void *context)
{
    LONG *page = (LONG *)context;
    DWORD attempt;
    /* Only access the thread's native-owned allocation. No CPU TLS, SAS,
     * guest lease or callback is used by this asynchronous publisher. */
    for (attempt = 0; attempt < 2000u; ++attempt) {
        if (InterlockedCompareExchange(&page[1024], 0, 0) == 1) {
            InterlockedExchange(&page[0], 0x056789ab);
            return 0;
        }
        Sleep(1);
    }
    return 1;
}

static int fixture_high_linear_page(ntvdm_exe_session *owner)
{
    ULONG allocation = 0;
    IU32 directory, table, first, second, pde, pte;
    const IU32 linear = 0x7ffe0000u;
    const IU32 old_cr0 = c_getCR0();
    const IU32 old_cr3 = c_getCR3();
    const ISM32 old_cpl = c_getCPL();
    const IU32 old_gdt = c_getGDT_BASE();
    const IU16 old_gdt_limit = c_getGDT_LIMIT();
    const IU16 old_cs = c_getCS(), old_ds = c_getDS(), old_ip = c_getIP();
    const IU16 old_ss = c_getSS(), old_fs = c_getFS(), old_sp = c_getSP();
    IU32 index;
    /* Self-authored bounded program using USER16's observed clock-reading
     * instruction forms, ending at CCPU's existing direct unsimulate opcode.
     * It is not a modified USER.EXE or a substitute Win16 acceptance app. */
    const IU8 clock_program[] = {
        0x66,0xba,0x00,0x00,0xfe,0x7f, /* mov edx,7ffe0000h */
        0x67,0x66,0x8b,0x02,           /* mov eax,[edx] */
        0x67,0x66,0xf7,0x62,0x04,      /* mul dword [edx+4] */
        0x66,0x0f,0xac,0xd0,0x18,      /* shrd eax,edx,24 */
        0xd6,0xfe
    };
    IU32 translated = 0;
    IU8 bytes[4] = {0};
    guest_memory_lease *lease = NULL;
    uint8_t *lease_bytes = NULL;
    int memory_bound = 0;
    ULONG external_address = 0;
    LONG *external_page = NULL;
    int external_registered = 0;
    HANDLE publisher = NULL;
    DWORD publisher_result = 1;
    const IU8 updated_tick[4] = {0x78, 0x56, 0x34, 0x02};
    int passed = 0;

    /* SAS reserves extended RAM but does not initially commit it. Use the
     * original allocator/commit contract rather than writing an arbitrary
     * address merely because it is below c_sas_memory_size(). */
    if (VdmAllocateVirtualMemory(&allocation, 6u * 4096u, TRUE) != STATUS_SUCCESS)
        return 0;
    directory = allocation;
    table = allocation + 4096u;
    first = allocation + 8192u;
    second = allocation + 5u * 4096u;
    pde = directory + ((linear >> 22) * 4u);
    pte = table + (((linear >> 12) & 1023u) * 4u);
    if (!ntvdm_exe_session_guest_memory_begin(owner)) goto done;
    memory_bound = 1;
    /* Start with empty tables, then one read-only user page and an adjacent
     * writable user page with deliberately noncontiguous physical backing. */
    c_sas_fills(directory, 0, 6u * 4096u);
    phy_w32(pde, table | 7u);
    phy_w32(pte, first | 5u);
    phy_w32(pte + 4u, second | 7u);
    phy_w32(first, 0x01234567u);
    phy_w32(first + 4u, 0x01000000u);
    phy_w32(first + 4092u, 0x44332211u);
    phy_w32(second, 0x88776655u);
    /* Identity-map the fixture's existing 2 MiB RAM for instruction fetch
     * and descriptor reads; the high page remains a distinct read-only alias. */
    phy_w32(directory, (allocation + 3u * 4096u) | 7u);
    for (index = 0; index < 512u; ++index)
        phy_w32(allocation + 3u * 4096u + index * 4u, (index * 4096u) | 7u);
    phy_w32(allocation + 4u * 4096u + 0x18u, 0x0000ffffu);
    phy_w32(allocation + 4u * 4096u + 0x1cu, 0x0000fa00u); /* 16-bit code */
    phy_w32(allocation + 4u * 4096u + 0x20u, 0x0000ffffu);
    phy_w32(allocation + 4u * 4096u + 0x24u, 0x00cff200u); /* flat data */
    for (index = 0; index < sizeof(clock_program); ++index)
        c_sas_store(0x8000u + index, clock_program[index]);
    c_setCR3(directory);
    c_setCR0(old_cr0 | 0x80000001u);
    c_setCPL(3);

    if (!xtrn2phy(linear, PG_U | PG_R, &translated) || translated != first ||
        xtrn2phy(linear, PG_U | PG_W, &translated) ||
        xtrn2phy(linear + 8192u, PG_U | PG_R, &translated)) {
        fputs("high-page mapping/protection/absence failed\n", stderr);
        goto done;
    }
    /* Exercise both CPU-owned access checking/translation and SAS external
     * scalar/bulk consumers, not a fixture implementation of page walking. */
    if (usr_chk_dword(linear, PG_R) != first ||
        spr_read_dword(linear) != 0x01234567u ||
        c_sas_dw_at(linear + 4u) != 0x01000000u ||
        c_sas_dw_at(linear + 4094u) != 0x66554433u) {
        fputs("high-page scalar/cross-page read failed\n", stderr);
        goto done;
    }
    c_sas_loads(linear + 4094u, bytes, sizeof(bytes));
    if (memcmp(bytes, "\x33\x44\x55\x66", 4u) != 0) {
        fputs("high-page SAS bulk read failed\n", stderr);
        goto done;
    }
    /* DOS DS:DX buffers can cross a page while remaining inside one segment.
     * Exercise the original SIM32 alias on low linear pages, not the high
     * Win16 clock address. This is an address-contract counterexample, not
     * a claim that a particular guest application has reproduced corruption. */
    {
        extern IU8 *Sim32pGetVDMPointer(IU32 address, IU8 protected_mode);
        IU32 low_table = allocation + 3u * 4096u;
        IU32 low_pte = low_table + 0x90u * 4u;
        IU8 alias_bytes[4];
        int low_ok;
        phy_w32(low_pte, first | 7u);
        phy_w32(low_pte + 4u, second | 7u);
        c_setCR3(directory);
        memcpy(alias_bytes, Sim32pGetVDMPointer(0x90000ffeu, 0), 4u);
        low_ok = memcmp(alias_bytes, "\x33\x44\x55\x66", 4u) != 0 &&
            mvdm_softpc_guest_memory_acquire(0x90ffeu, 4u,
                GUEST_MEMORY_ACCESS_READ, &lease, &lease_bytes);
        if (low_ok) {
            low_ok = memcmp(lease_bytes, "\x33\x44\x55\x66", 4u) == 0;
            if (!mvdm_softpc_guest_memory_release(lease, 0)) low_ok = 0;
            lease = NULL;
            lease_bytes = NULL;
        }
        phy_w32(low_pte, 0x90000u | 7u);
        phy_w32(low_pte + 4u, 0x91000u | 7u);
        c_setCR3(directory);
        if (!low_ok) {
            fputs("DOS low-page SIM32/lease comparison failed\n", stderr);
            goto done;
        }
        if (!fixture_stdout("DOS_LOW_PAGE_ALIAS_COUNTEREXAMPLE_OK original_wrong=1 lease_correct=1\r\n"))
            goto done;
    }
    c_setGDT_BASE_LIMIT(allocation + 4u * 4096u, 0x27u);
    (void)c_setCS(0x1bu);
    (void)c_setDS(0x23u);
    c_setIP(0x8000u);
    host_simulate();
    if (c_getIP() != 0x8000u + sizeof(clock_program) ||
        c_getEAX() != 0x01234567u) {
        fputs("high-page original instruction execution failed\n", stderr);
        goto done;
    }
    puts("CCPU_HIGH_LINEAR_CLOCK_INSTRUCTIONS_OK");
    /* Conditional control-flow matrix: real CCPU, explicit stop addresses. */
    {
        static const unsigned false_flags[16]={0,0x800,0,1,0,0x40,0,1,0,0x80,0,4,0,0x80,0,0x40};
        unsigned cs32, op32, addr32, taken, location, kind, direction, j, n, total=0, failures=0;
        char report[160];
        extern void c_setZF(int32_t), c_setOF(int32_t), c_setSF(int32_t), c_setPF(int32_t);
        extern int32_t c_getZF(void), c_getOF(void), c_getSF(void), c_getPF(void);
        for(cs32=0;cs32<2;cs32++) for(op32=0;op32<2;op32++)
        for(addr32=0;addr32<2;addr32++) for(taken=0;taken<2;taken++)
        for(location=0;location<6;location++) for(direction=0;direction<4;direction++) for(kind=0;kind<36;kind++) {
            static const IU32 starts[]={0x19000u,0xfffeu,0xfff4u,0x10008u,0x2200u,0u};
            static const IU32 offsets[]={16u,0xfffffff0u,127u,0xffffff80u};
            IU8 code[16]; IU32 start_ip=starts[location];
            IU32 next_ip, target, stops[4], count=0x12340001u, expected_count, flags;
            IU32 displacement=offsets[direction];
            unsigned op=kind<32 ? kind%16 : kind-32;
            n=0;
            if(op32!=cs32) code[n++]=0x66;
            if(addr32!=cs32) code[n++]=0x67;
            if(kind<16) code[n++]=(IU8)(0x70+op);
            else if(kind<32) {code[n++]=0x0f;code[n++]=(IU8)(0x80+op);}
            else code[n++]=(IU8)(0xe0+op);
            code[n++]=(IU8)displacement;
            if(kind>=16 && kind<32) {
                code[n++]=(IU8)(displacement>>8);
                if(op32) {code[n++]=(IU8)(displacement>>16);code[n++]=(IU8)(displacement>>24);}
            }
            flags=kind<32?false_flags[op^(taken?1:0)]:(op==1?0x40:0);
            if(kind>=32) {
                if(op==3) count=taken?0:1;
                else count=taken?2:1;
                if(!addr32) count|=0x12340000u;
            }
            expected_count=count;
            if(kind>=32 && op!=3) expected_count=addr32?count-1:(count&0xffff0000u)|((count-1)&0xffffu);
            /* Distinguish ending exactly at 64 KiB from fetching across it. */
            if(location==5) start_ip=0x10000u-n;
            next_ip=start_ip+n;
            target=taken?next_ip+displacement:next_ip;
            if(taken && !op32) target&=0xffffu;
            if(!taken && !cs32 && start_ip<0x10000u) target&=0xffffu;
            stops[0]=next_ip;stops[1]=next_ip+displacement;stops[2]=next_ip&0xffffu;stops[3]=(next_ip+displacement)&0xffffu;
            for(j=0;j<4;j++) {c_sas_store(stops[j],0xd6);c_sas_store(stops[j]+1,0xfe);}
            for(j=0;j<n;j++) c_sas_store(start_ip+j,code[j]);
            phy_w32(allocation+4u*4096u+0x1cu,cs32?0x00cffa00u:0x008ffa00u);
            (void)c_setCS(0x1bu);
            c_setCF(flags&1);c_setPF((flags>>2)&1);c_setZF((flags>>6)&1);
            c_setSF((flags>>7)&1);c_setOF((flags>>11)&1);
            c_setECX(count);c_setEIP(start_ip);host_simulate();
            if(c_getEIP()!=target+2 || c_getECX()!=expected_count ||
               c_getCF()!=(int)(flags&1) || c_getPF()!=(int)((flags>>2)&1) ||
               c_getZF()!=(int)((flags>>6)&1) || c_getSF()!=(int)((flags>>7)&1) ||
               c_getOF()!=(int)((flags>>11)&1)) {
                fprintf(stderr,"conditional matrix failed cs32=%u op32=%u addr32=%u taken=%u start=%08x direction=%u kind=%u eip=%08x expected=%08x ecx=%08x expected_ecx=%08x\n",
                    cs32,op32,addr32,taken,start_ip,direction,kind,c_getEIP(),target+2,c_getECX(),expected_count);failures++;
            }
            total++;
        }
        sprintf(report,"CCPU_CONDITIONAL_TRANSFER_MATRIX cases=%u failures=%u legacy_high_ip16_included=1\r\n",total,failures);
        if(!fixture_stdout(report) || failures) goto done;
        phy_w32(allocation + 4u * 4096u + 0x1cu, 0x0000fa00u);
        (void)c_setCS(0x1bu); c_setIP(0x8000u);
    }

    /* The current lease adapter accepts mapped high linear addresses and
     * enforces CPU page permissions. Keep the physical alias for publishing. */
    if (!mvdm_softpc_guest_memory_acquire(linear, 4u,
            GUEST_MEMORY_ACCESS_READ, &lease, &lease_bytes) ||
        lease == NULL || lease_bytes == NULL ||
        memcmp(lease_bytes, "\x67\x45\x23\x01", 4u) != 0 ||
        !mvdm_softpc_guest_memory_release(lease, 0)) {
        fputs("shared clock mapped read lease failed\n", stderr);
        goto done;
    }
    lease = NULL;
    lease_bytes = NULL;
    if (mvdm_softpc_guest_memory_copy_to(linear, updated_tick, 4u) ||
        c_sas_dw_at(linear) != 0x01234567u ||
        mvdm_softpc_guest_memory_acquire(linear + 8192u, 4u,
            GUEST_MEMORY_ACCESS_READ, &lease, &lease_bytes) ||
        lease != NULL || lease_bytes != NULL ||
        !mvdm_softpc_guest_memory_copy_to(first, updated_tick, 4u) ||
        !mvdm_softpc_guest_memory_copy_from(first, bytes, 4u) ||
        memcmp(bytes, updated_tick, 4u) != 0 ||
        c_sas_dw_at(linear) != 0x02345678u) {
        fputs("shared clock low-address lease publication failed\n", stderr);
        goto done;
    }
    c_setIP(0x8000u);
    host_simulate();
    if (c_getEAX() != 0x02345678u ||
        c_getIP() != 0x8000u + sizeof(clock_program)) {
        fputs("guest did not observe the published clock update\n", stderr);
        goto done;
    }
    /* Real CCPU provider negative controls: no mocked translation or SAS.
     * A missing second page must reject the whole four-byte write before
     * changing the two valid bytes at the end of the first page. */
    {
        IU8 sentinel[4] = {0x11, 0x22, 0x33, 0x44};
        phy_w32(pte, first | 7u);
        phy_w32(pte + 4u, second | 7u);
        c_setCR3(directory);
        if (!mvdm_softpc_guest_memory_copy_to(linear + 4094u, sentinel, 4u) ||
            c_sas_dw_at(first + 4092u) != 0x22112211u ||
            c_sas_dw_at(second) != 0x88774433u ||
            !mvdm_softpc_guest_memory_copy_from(linear + 4094u, bytes, 4u) ||
            memcmp(bytes, sentinel, 4u)) goto done;
        c_sas_connect_memory(second, second + 4095u, SAS_ROM);
        sentinel[0] = 0x33;
        sentinel[1] = 0x44;
        sentinel[2] = 0x55;
        sentinel[3] = 0x66;
        if (!mvdm_softpc_guest_memory_copy_to(linear + 4094u, sentinel, 4u) ||
            c_sas_dw_at(first + 4092u) != 0x44332211u ||
            c_sas_dw_at(second) != 0x88774433u) goto done;
        c_sas_connect_memory(second, second + 4095u, SAS_RAM);
        phy_w32(second, 0x88776655u);
        phy_w32(pte + 4u, 0u);
        c_setCR3(directory);
        if (mvdm_softpc_guest_memory_copy_to(linear + 4094u, sentinel, 4u) ||
            c_sas_dw_at(first + 4092u) != 0x44332211u ||
            mvdm_softpc_guest_memory_copy_from(0xfffffff0u, bytes, 32u) ||
            mvdm_softpc_guest_memory_range_valid(linear + 4094u, 4u, 1) ||
            c_sas_dw_at(first + 4092u) != 0x44332211u)
            goto done;
        /* A register-sized read must not publish a partial result across
         * a missing page or a supervisor-only second page at CPL 3. */
        {
            IU8 output[24], untouched[24];
            memset(untouched, 0x5a, sizeof(untouched));
            memcpy(output, untouched, sizeof(output));
            if (c_getCPL() != 3 ||
                mvdm_softpc_guest_memory_copy_from(linear + 4084u, output, sizeof(output)) ||
                memcmp(output, untouched, sizeof(output))) goto done;
            /* xtrn2phy combines U/S across directory and page entries.
             * Make the user denial explicit at both levels. */
            phy_w32(pde, table | 3u);
            phy_w32(pte + 4u, second | 3u);
            c_setCR3(directory);
            if (xtrn2phy(linear + 4096u, PG_U | PG_R, &translated) ||
                mvdm_softpc_guest_memory_copy_from(linear + 4084u, output, sizeof(output)) ||
                memcmp(output, untouched, sizeof(output))) goto done;
        }
        phy_w32(pde, table | 7u);
        phy_w32(pte, first | 5u);
        phy_w32(pte + 4u, second | 7u);
        c_setCR3(directory);
        if (!fixture_stdout("CCPU_SAS_PROVIDER_PREFLIGHT_NO_PARTIAL_WRITE_OK\n"))
            goto done;
    }
    /* Exercise actual C coordination over B resources, not installed test callbacks. */
    {
        guest_memory_lease *held[COMPAT_GUEST_MEMORY_LEASE_MAXIMUM];
        guest_memory_lease_context other = {0};
        compat_host_context foreign = {0};
        unsigned i;
        phy_w32(pte, first | 7u);
        c_setCR3(directory);
        if (!mvdm_softpc_guest_memory_acquire(linear, 4u,
            GUEST_MEMORY_ACCESS_WRITE, &lease, &lease_bytes) ||
            memcmp(lease_bytes, updated_tick, 4u) != 0) goto done;
        if (!compat_guest_memory_lease_begin(&other)) goto done;
        foreign.guest_memory = &other;
        foreign.state = COMPAT_WORKER_HOST_CONTEXT_ACTIVE;
        if (ccpu_guest_memory_release(&foreign, lease, 1)) {
            compat_guest_memory_lease_end(&other);
            goto done;
        }
        compat_guest_memory_lease_end(&other);
        /* Permission loss makes commit fail, but the borrowed slot is consumed. */
        phy_w32(pte, first | 5u);
        c_setCR3(directory);
        if (mvdm_softpc_guest_memory_release(lease, 1) || lease->epoch || lease->bounce ||
            mvdm_softpc_guest_memory_release(lease, 0)) goto done;
        lease = NULL;
        for (i = 0; i < COMPAT_GUEST_MEMORY_LEASE_MAXIMUM; ++i)
            if (!mvdm_softpc_guest_memory_acquire(linear, 1u,
                GUEST_MEMORY_ACCESS_READ, &held[i], &lease_bytes)) goto done;
        if (mvdm_softpc_guest_memory_acquire(linear, 1u,
            GUEST_MEMORY_ACCESS_READ, &lease, &lease_bytes) || lease || lease_bytes) goto done;
        for (i = 0; i < COMPAT_GUEST_MEMORY_LEASE_MAXIMUM; ++i)
            if (!mvdm_softpc_guest_memory_release(held[i], 0)) goto done;
        if (!fixture_stdout("CCPU_LEASE_RESOURCE_OWNERSHIP_OK\n")) goto done;
    }
    /* Original MOV_CR rejects PG=1/PE=0. A standalone mode boundary must
     * suspend PG before DOSX clears PE, then restore it after PE is set.
     * This proves only that order, not the product's DOSX frame handling. */
    c_setCR0(c_getCR0() & ~0x80000000u);
    c_setMSW((IU16)(c_getMSW() & ~1u));
    if ((c_getCR0() & 0x80000001u) != 0u ||
        !mvdm_softpc_guest_memory_copy_from(first, bytes, 4u) ||
        memcmp(bytes, updated_tick, 4u) != 0) {
        fputs("low-address lease changed when paging was suspended\n", stderr);
        goto done;
    }
    if (mvdm_softpc_guest_memory_copy_from(c_sas_memory_size(), bytes, 1u) ||
        mvdm_softpc_guest_memory_copy_from(0xfffffff0u, bytes, 32u) ||
        !mvdm_softpc_guest_memory_copy_from(c_sas_memory_size(), bytes, 0u))
        goto done;
    c_setMSW((IU16)(c_getMSW() | 1u));
    c_setCR3(directory);
    c_setCR0(c_getCR0() | 0x80000000u);
    c_setCPL(3);
    (void)c_setCS(0x1bu);
    (void)c_setDS(0x23u);
    c_setIP(0x8000u);
    host_simulate();
    if (c_getEAX() != 0x02345678u ||
        c_getIP() != 0x8000u + sizeof(clock_program)) {
        fputs("guest clock failed after protected-mode reentry\n", stderr);
        goto done;
    }
    puts("CCPU_SHARED_PAGE_EXISTING_LEASE_AND_MODE_ORDER_OK");
    /* Original nt_mem can register native-owned backing; the publisher need
     * not retain a guest lease or call the CPU from its own thread. This
     * checks the mapping, not asynchronous timer or worker teardown policy. */
    /* sas_init already establishes the native arena through InitIntelMemory. */
    external_page = (LONG *)VirtualAlloc(NULL, 8192u,
        MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (external_page == NULL) goto done;
    external_page[0] = 0x03456789;
    external_page[1] = 0x01000000;
    if (VdmAddVirtualMemory((ULONG)(uintptr_t)external_page, 8192u,
            &external_address) != STATUS_SUCCESS) goto done;
    external_registered = 1;
    phy_w32(pte, external_address | 5u);
    c_setCR3(directory);
    c_setIP(0x8000u);
    host_simulate();
    if (c_getEAX() != 0x03456789u) goto done;
    InterlockedExchange(&external_page[0], 0x0456789a);
    c_setIP(0x8000u);
    host_simulate();
    if (c_getEAX() != 0x0456789au ||
        xtrn2phy(linear, PG_U | PG_W, &translated)) goto done;
    puts("CCPU_SHARED_PAGE_NATIVE_BACKING_OK");
    {
        /* Announce entry through a separate writable page, then poll the
         * read-only clock without a BOP. The writer cannot publish early. */
        const IU8 poll_program[] = {
            0x66,0xba,0x00,0x00,0xfe,0x7f,
            0x67,0x66,0xc7,0x82,0x00,0x10,0x00,0x00,0x01,0x00,0x00,0x00,
            0x67,0x66,0x8b,0x02,
            0x66,0x3d,0xab,0x89,0x67,0x05,
            0x75,0xf4,
            0xd6,0xfe
        };
        phy_w32(pte + 4u, (external_address + 4096u) | 7u);
        c_setCR3(directory);
        for (index = 0; index < sizeof(poll_program); ++index)
            c_sas_store(0x8100u + index, poll_program[index]);
        publisher = CreateThread(NULL, 0, fixture_native_clock_writer,
            external_page, 0, NULL);
        if (publisher == NULL) goto done;
        c_setIP(0x8100u);
        host_simulate();
        if (WaitForSingleObject(publisher, 5000u) != WAIT_OBJECT_0 ||
            !GetExitCodeThread(publisher, &publisher_result) ||
            publisher_result != 0 || c_getEAX() != 0x056789abu ||
            c_getIP() != 0x8100u + sizeof(poll_program)) goto done;
        puts("CCPU_SHARED_CLOCK_WITHOUT_BOP_PROGRESS_OK");
    }
    /* Changing CR3 is the original TLB invalidation contract. Stale entries
     * must not retain the old object after a remap or unmap. */
    phy_w32(pte, second | 5u);
    c_setCR3(directory);
    if (usr_chk_dword(linear, PG_R) != second ||
        c_sas_dw_at(linear) != 0x88776655u) {
        fputs("high-page remap retained stale backing\n", stderr);
        goto done;
    }
    phy_w32(pte, 0u);
    c_setCR3(directory);
    if (xtrn2phy(linear, PG_U | PG_R, &translated)) {
        fputs("high-page unmap retained stale translation\n", stderr);
        goto done;
    }
    passed = 1;
done:
    if (publisher != NULL) {
        /* Its bounded wait touches backing until it returns. Join before
         * removing the mapping or freeing that backing, also on failure. */
        WaitForSingleObject(publisher, INFINITE);
        CloseHandle(publisher);
    }
    c_setCR0(old_cr0);
    c_setCR3(old_cr3);
    c_setCPL(old_cpl);
    c_setGDT_BASE_LIMIT(old_gdt, old_gdt_limit);
    (void)c_setCS(old_cs);
    (void)c_setDS(old_ds);
    (void)c_setSS(old_ss);
    (void)c_setFS(old_fs);
    c_setSP(old_sp);
    c_setIP(old_ip);
    if (external_registered &&
        VdmRemoveVirtualMemory(external_address) != STATUS_SUCCESS) passed = 0;
    if (external_page != NULL) VirtualFree(external_page, 0, MEM_RELEASE);
    if (memory_bound) ntvdm_exe_session_guest_memory_end(owner);
    if (VdmFreeVirtualMemory(allocation) != STATUS_SUCCESS) passed = 0;
    if (passed && !fixture_stdout("CCPU_HIGH_LINEAR_PAGE_BOUNDARY_OK\r\n")) passed = 0;
    return passed;
}

/* Contract probe of the linked original sim32.c, not a video-device test.
 * RAM backs the test aperture: this isolates the scratch-buffer writeback
 * rules that a direct-mapping WOW caller must not silently inherit. */
static int fixture_sim32_flush_contract(void)
{
    extern BOOL __cdecl Sim32FlushVDMPointer(IU32, IU16, IU8 *, BOOL);
    extern IU8 *__cdecl Sim32pGetVDMPointer(IU32, IU8);
    extern IU8 *ScratchVideoBuffer;
    extern void c_sas_overwrite_memory(IU32, IU32);
    TYPE_sas_overwrite_memory *saved = Sas.Sas_overwrite_memory;
    IU8 *scratch;
    int passed = 0;
    if (ScratchVideoBuffer) return 0;
    /* Same selected provider installed by setup_vga_globals. */
    Sas.Sas_overwrite_memory = c_sas_overwrite_memory;
    if (!Sim32FlushVDMPointer(0x70000000u, 1, NULL, FALSE) ||
        Sim32FlushVDMPointer(0xa0000000u, 1, NULL, FALSE)) goto done;
    c_sas_store(0xa0000u, 0x11);
    c_sas_store(0xa0001u, 0x22);
    scratch = Sim32pGetVDMPointer(0xa0000000u, FALSE);
    if (!scratch || scratch[0] != 0x11 || scratch[1] != 0x22) goto done;
    scratch[0] = 0x33;
    if (!Sim32FlushVDMPointer(0xa0000000u, 1, scratch, FALSE) ||
        c_sas_hw_at(0xa0000u) != 0x33) goto done;
    /* Direct writes do not update the SIM32 scratch snapshot. Even size=1
     * writes back the remaining aperture, and buff is not the source. */
    c_sas_store(0xa0000u, 0x44);
    c_sas_store(0xa0001u, 0x55);
    if (!Sim32FlushVDMPointer(0xa0000000u, 1, NULL, FALSE) ||
        c_sas_hw_at(0xa0000u) != 0x33 || c_sas_hw_at(0xa0001u) != 0x22) goto done;
    passed = fixture_stdout("SIM32_FLUSH_CONTRACT_OK ram=1 missing_scratch=1 paired_write=1 stale_overwrite=1 count_not_extent=1\n");
done:
    free(ScratchVideoBuffer);
    ScratchVideoBuffer = NULL;
    Sas.Sas_overwrite_memory = saved;
    return passed;
}

#ifdef CCPU_OPTION_ROM
extern void search_for_roms(void);
static int fixture_option_rom_entry(void)
{
    /* Valid synthetic ROM records its actual CS, then RETF to the BIOS BOP. */
    const IU8 rom[] = {0x55,0xaa,1,0x0e,0x58,0xa3,0,0x90,0xcb};
    IU8 saved_rom[512], saved_return[2], saved_guard[2];
    IU16 cs=c_getCS(), ip=c_getIP(), ss=c_getSS(), sp=c_getSP(), ds=c_getDS();
    unsigned i, sum=0; int ok;
    for(i=0;i<512;++i) { saved_rom[i]=c_sas_hw_at(0xc8000+i); c_sas_store(0xc8000+i,0); }
    for(i=0;i<sizeof(rom);++i) { c_sas_store(0xc8000+i,rom[i]); sum+=rom[i]; }
    c_sas_store(0xc81ff,(IU8)(0u-sum));
    for(i=0;i<2;++i) {
        saved_return[i]=c_sas_hw_at(0xfe95a+i); saved_guard[i]=c_sas_hw_at(0x8003+i);
        c_sas_store(0xfe95a+i,(IU8)(i?0xfe:0xd6));
        /* Old truncated CS must terminate rather than execute arbitrary RAM. */
        c_sas_store(0x8003+i,(IU8)(i?0xfe:0xd6));
    }
    c_sas_storew(0x9000,0xffff);
    (void)c_setSS(0); c_setSP(0x7000); (void)c_setDS(0);
    search_for_roms();
    ok=c_sas_w_at(0x9000)==0xc000 && c_getCS()==cs && c_getIP()==ip && c_getSP()==0x7000;
    fprintf(stderr,"OPTION_ROM_ENTRY cs=%04x caller_restored=%d stack_restored=%d\n",
        c_sas_w_at(0x9000),c_getCS()==cs && c_getIP()==ip,c_getSP()==0x7000);
    for(i=0;i<512;++i)c_sas_store(0xc8000+i,saved_rom[i]);
    for(i=0;i<2;++i) { c_sas_store(0xfe95a+i,saved_return[i]); c_sas_store(0x8003+i,saved_guard[i]); }
    (void)c_setCS(cs); c_setIP(ip); (void)c_setSS(ss); c_setSP(sp); (void)c_setDS(ds);
    return ok;
}

#endif

int main(void)
{
    ntvdm_exe_session physical_owner;
    if (!ntvdm_exe_dpmi_initialize()) return 1;
    /* The program uses ordinary original CCPU decode and SAS RAM access
     * before its `D6 FE` exit.  `c_main.c` advances IP before calling
     * c_cpu_unsimulate(), which returns through the original CCPU TLS
     * simulation frame. */
    SetUnhandledExceptionFilter(fixture_unhandled_exception);
    fputs("sas-init\n", stderr);
    ntvdm_exe_session_initialize(&physical_owner, 2u);
    if (!ntvdm_exe_session_select_machine_backend(&physical_owner, NTVDM_EXE_SESSION_MACHINE_BACKEND_SOFTPC) ||
        !ntvdm_exe_session_activate(&physical_owner) ||
        !ntvdm_exe_session_thread_bind(&physical_owner)) return 1;
    sas_init(UINT32_C(0x00200000));
    if (Sas.Sas_hw_at != cSasPtrs.Sas_hw_at ||
        Sas.Sas_store != cSasPtrs.Sas_store ||
        Sas.SasPtrToPhysAddrByte != cSasPtrs.SasPtrToPhysAddrByte ||
        Sas.Sas_overwrite_memory != NULL) {
        fputs("selected original SAS vector was not installed as expected\n", stderr);
        sas_term();
        return 1;
    }
    if (!fixture_sim32_flush_contract()) { sas_term(); return 1; }
    Sas.Sas_store(UINT32_C(0x00000123), UINT8_C(0xa6));
    if (Sas.Sas_hw_at(UINT32_C(0x00000123)) != UINT8_C(0xa6)) {
        fputs("selected original SAS vector did not dispatch RAM access\n", stderr);
        sas_term();
        return 1;
    }
    /* XMS retains the historical SAS A20 surface.  Its adapter only reaches
     * the selected original CCPU/SAS owner; it does not create a second RAM
     * implementation or a private mapping namespace. */
    sas_enable_20_bit_wrapping();
    if (!sas_twenty_bit_wrapping_enabled()) {
        fputs("XMS A20 enable did not reach original SAS state\n", stderr);
        sas_term();
        return 1;
    }
    sas_disable_20_bit_wrapping();
    if (sas_twenty_bit_wrapping_enabled()) {
        fputs("XMS A20 disable did not reach original SAS state\n", stderr);
        sas_term();
        return 1;
    }
    {
        IU8 sample[] = { 1, 2, 3, 4 };
        IU8 result[4], saved[4];
        const IU8 repeated[] = { 1, 1, 1, 1 };
        IU8 *alias = c_GetPhyAdd(0x2ffe);
        c_sas_stores(0x2ffe, sample, 4);
        c_sas_loads(0x2ffe, alias + 1, 3);
        if (memcmp(alias, repeated, 4)) return 96;
        c_sas_stores(0x2ffe, sample, 4);
        c_sas_stores(0x2fff, alias, 3);
        if (memcmp(alias, repeated, 4)) return 97;

        /* A20 wraps the second chunk to physical page zero. */
        sas_enable_20_bit_wrapping();
        c_sas_loads(0xffffe, saved, 4);
        c_sas_stores(0xffffe, sample, 4);
        c_sas_loads(0xffffe, result, 4);
        if (memcmp(sample, result, 4) || c_sas_w_at(0) != 0x0403) return 98;
        c_sas_stores(0xffffe, saved, 4);
        sas_disable_20_bit_wrapping();
    }
    {
        IU8 source_bytes[4] = { UINT8_C(0x19), UINT8_C(0x27),
            UINT8_C(0x35), UINT8_C(0x43) };
        IU8 loaded_bytes[4] = { 0u, 0u, 0u, 0u };

        /* This is the original CCPU SAS RAM algorithm, not a controller,
         * A20, EMS or external physical-page test. */
        if (c_sas_memory_size() != UINT32_C(0x00200000) ||
            c_sas_memory_type(UINT32_C(0x00000123)) != SAS_RAM) {
            fputs("original SAS RAM size/type contract was not installed\n", stderr);
            sas_term();
            return 1;
        }
        c_sas_stores(UINT32_C(0x00000200), source_bytes,
            (IU32)sizeof(source_bytes));
        c_sas_loads(UINT32_C(0x00000200), loaded_bytes,
            (IU32)sizeof(loaded_bytes));
        if (memcmp(source_bytes, loaded_bytes, sizeof(source_bytes)) != 0) {
            fputs("original SAS string load/store contract failed\n", stderr);
            sas_term();
            return 1;
        }
        c_sas_move_bytes_forward(UINT32_C(0x00000200), UINT32_C(0x00000210),
            (IU32)sizeof(source_bytes));
        c_sas_fills(UINT32_C(0x00000220), UINT8_C(0x5c), UINT32_C(3));
        c_sas_fillsw(UINT32_C(0x00000224), UINT16_C(0x9a7e), UINT32_C(2));
        c_sas_storedw(UINT32_C(0x00000230), UINT32_C(0xd4c3b2a1));
        if (c_sas_hw_at(UINT32_C(0x00000210)) != UINT8_C(0x19) ||
            c_sas_hw_at(UINT32_C(0x00000213)) != UINT8_C(0x43) ||
            c_sas_hw_at(UINT32_C(0x00000220)) != UINT8_C(0x5c) ||
            c_sas_hw_at(UINT32_C(0x00000222)) != UINT8_C(0x5c) ||
            c_sas_w_at(UINT32_C(0x00000224)) != UINT16_C(0x9a7e) ||
            c_sas_w_at(UINT32_C(0x00000226)) != UINT16_C(0x9a7e) ||
            c_sas_dw_at(UINT32_C(0x00000230)) != UINT32_C(0xd4c3b2a1)) {
            fputs("original SAS scalar/move/fill RAM contract failed\n", stderr);
            sas_term();
            return 1;
        }
        c_sas_connect_memory(UINT32_C(0x00000300), UINT32_C(0x000003ff),
            SAS_ROM);
        if (c_sas_memory_type(UINT32_C(0x00000300)) != SAS_ROM) {
            fputs("original SAS memory-type transition failed\n", stderr);
            sas_term();
            return 1;
        }
        c_sas_connect_memory(UINT32_C(0x00000300), UINT32_C(0x000003ff),
            SAS_RAM);
    }
    {
        uint8_t *external_page = (uint8_t *)VirtualAlloc(NULL,
            UINT32_C(4096), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        uint8_t *resolved_page = NULL;
        ULONG intel_address = 0u;

        if (external_page == NULL ||
            VdmAddVirtualMemory((ULONG)(uintptr_t)external_page, UINT32_C(4096),
                &intel_address) != STATUS_SUCCESS) {
            fputs("external physical-page binding setup failed\n", stderr);
            sas_term();
            if (external_page != NULL) (void)VirtualFree(external_page, 0u, MEM_RELEASE);
            return 1;
        }
        if (mvdm_softpc_physical_mapping_resolve(
                UINT32_C(0xffffffff), &resolved_page)) {
            fputs("external physical-page binding accepted invalid span\n", stderr);
            (void)session_thread_unbind(&physical_owner);
            (void)ntvdm_exe_session_dispose_with_reason(&physical_owner,NULL,NULL);
            sas_term();
            (void)VirtualFree(external_page, 0u, MEM_RELEASE);
            return 1;
        }
        /* `c_GetPhyAdd` is the selected original CCPU physical-access
         * operation.  `c_sas_store` is a linear BIOS/SAS entry and is not a
         * proof that the external physical page was selected. */
        *c_GetPhyAdd(intel_address) = UINT8_C(0x6d);
        /* External registration is independent of EMS. Original EMS callers
         * map four pages into low-memory windows; this is a 4KiB external page. */
        if (external_page[0] != UINT8_C(0x6d) ||
            VdmMapDosMemory(UINT32_C(0x100), intel_address >> 12,
                UINT32_C(1)) != (NTSTATUS)UINT32_C(0xc000000d) ||
            VdmRemoveVirtualMemory(intel_address) != STATUS_SUCCESS ||
            mvdm_softpc_physical_mapping_resolve(intel_address, &resolved_page)) {
            fputs("external physical-page binding contract failed\n", stderr);
            sas_term();
            (void)VirtualFree(external_page, 0u, MEM_RELEASE);
            return 1;
        }
        /* Keep the SAS arena owner alive through subsequent CPU execution. */
        (void)VirtualFree(external_page, 0u, MEM_RELEASE);
    }
    fputs("cpu-init\n", stderr);
    c_cpu_init();
    if (!fixture_register_views()) { sas_term(); return 1; }
    {
        int observed_default_breakpoint = 0;

        __try {
            EDL_fast_bop((ULONG)0x000003fe);
        }
        __except (fixture_breakpoint_filter(GetExceptionCode())) {
            observed_default_breakpoint = 1;
        }
        if (!observed_default_breakpoint) {
            fputs("EDL fast-BOP default did not preserve debug-break failure\n",
                stderr);
            sas_term();
            return 1;
        }
    }
    /* `c_effective_addr` is the selected CCPU external contract: its result
     * remains a fixed-width guest-linear number, never a host pointer. */
    if (c_effective_addr(UINT16_C(0x1234), UINT32_C(0x5678)) !=
        UINT32_C(0x000179b8) ||
        c_effective_addr(UINT16_C(0), UINT32_C(0x00008000)) !=
        UINT32_C(0x00008000)) {
        fputs("CCPU effective-address contract did not preserve guest numerics\n",
            stderr);
        sas_term();
        return 1;
    }
    /* Validate the generated CPU40 interface directly; no dispatch table. */
    c_setAX(UINT16_C(0x4a21));
    c_setCF(1);
    if (c_getAX() != UINT16_C(0x4a21) || c_getCF() == 0) {
        fputs("CCPU direct register/flag ABI failed\n", stderr);
        sas_term();
        return 1;
    }
    /* The selected machine owns the I/O fabric and DMA controller in their
     * original source files.  This is only an initialization and port-dispatch
     * proof: it does not manufacture a device DMA request or memory backend. */
    io_init();
    if (!fixture_word_port_layout()) {
        fputs("original word port byte layout failed\n", stderr);
        sas_term();
        return 1;
    }
    dma_init();
    dma_post();
    if (Ios_in_adapter_table[DMA_CH1_ADDRESS] != DMA_ADAPTOR ||
        Ios_out_adapter_table[DMA_CH1_ADDRESS] != DMA_ADAPTOR ||
        Ios_in_adapter_table[DMA_CH5_ADDRESS] != DMA_ADAPTOR ||
        Ios_out_adapter_table[DMA_CH5_ADDRESS] != DMA_ADAPTOR ||
        Ios_in_adapter_table[DMA_FLA_PAGE_REG] != DMA_PAGE_ADAPTOR ||
        Ios_out_adapter_table[DMA_FLA_PAGE_REG] != DMA_PAGE_ADAPTOR) {
        fputs("original DMA ports were not installed in original I/O tables\n", stderr);
        sas_term();
        return 1;
    }
    {
        half_word dma_value = 0u;

        outb(DMA_CH1_ADDRESS, UINT8_C(0x34));
        outb(DMA_CH1_ADDRESS, UINT8_C(0x12));
        outb(DMA_CLEAR_FLIP_FLOP, 0u);
        inb(DMA_CH1_ADDRESS, &dma_value);
        if (dma_value != UINT8_C(0x34)) {
            fputs("original DMA low address register did not round-trip\n", stderr);
            sas_term();
            return 1;
        }
        inb(DMA_CH1_ADDRESS, &dma_value);
        if (dma_value != UINT8_C(0x12)) {
            fputs("original DMA high address register did not round-trip\n", stderr);
            sas_term();
            return 1;
        }
        outb(DMA_FLA_PAGE_REG, UINT8_C(0x56));
        inb(DMA_FLA_PAGE_REG, &dma_value);
        if (dma_value != UINT8_C(0x56)) {
            fputs("original DMA page register did not round-trip\n", stderr);
            sas_term();
            return 1;
        }
    }
    {
        IU32 hook_address = 0u;
        IS32 interrupt_vector;

        /* Keep the original BIOS ICA initialization order, then make the
         * original timer IRQ request visible through original PIC INTACK. */
        ica0_init();
        ica0_post();
        ica1_init();
        ica1_post();
        /* Reproduce the original keyboard-ready prerequisite for IRQ0. */
        DelayIrqLine = 0;
        ica_hw_interrupt(ICA_MASTER, CPU_TIMER_INT, 1);
        interrupt_vector = ica_intack(&hook_address);
        if (interrupt_vector != 0x08 || fixture_eoi_hook_calls != 0u ||
            fixture_wow_idle_calls != 1u) {
            fprintf(stderr, "original timer IRQ did not traverse original PIC INTACK: vector=%ld eoi=%u wow=%u\n",
                (long)interrupt_vector, fixture_eoi_hook_calls, fixture_wow_idle_calls);
            sas_term();
            return 1;
        }
    }
    fputs("seed\n", stderr);
    (void)c_setDS(0u);
    /* mov al,5ah; mov [8000h],al; fld1; fstp dword [8004h]; d6 fe */
    c_sas_store(UINT32_C(0x000ffff0), UINT8_C(0xb0));
    c_sas_store(UINT32_C(0x000ffff1), UINT8_C(0x5a));
    c_sas_store(UINT32_C(0x000ffff2), UINT8_C(0xa2));
    c_sas_store(UINT32_C(0x000ffff3), UINT8_C(0x00));
    c_sas_store(UINT32_C(0x000ffff4), UINT8_C(0x80));
    c_sas_store(UINT32_C(0x000ffff5), UINT8_C(0xd9));
    c_sas_store(UINT32_C(0x000ffff6), UINT8_C(0xe8));
    c_sas_store(UINT32_C(0x000ffff7), UINT8_C(0xd9));
    c_sas_store(UINT32_C(0x000ffff8), UINT8_C(0x1e));
    c_sas_store(UINT32_C(0x000ffff9), UINT8_C(0x04));
    c_sas_store(UINT32_C(0x000ffffa), UINT8_C(0x80));
    c_sas_store(UINT32_C(0x000ffffb), UINT8_C(0xd6));
    c_sas_store(UINT32_C(0x000ffffc), UINT8_C(0xfe));
    fputs("start\n", stderr);
    /* Enter through the original host wrapper rather than directly calling
     * the CCPU executor.  Under CPU_40_STYLE+CCPU its untouched source body
     * resolves cpu_simulate to c_cpu_simulate. */
    {
        if (!mvdm_softpc_execution_run_until_return(&physical_owner)) {
            fputs("SoftPC outer return failed\n", stderr);
            sas_term();
            return 1;
        }
    }
    fputs("returned-start\n", stderr);
    if (c_getIP() != UINT16_C(0xfffd) ||
        c_sas_hw_at(UINT32_C(0x00008000)) != UINT8_C(0x5a) ||
        c_sas_hw_at(UINT32_C(0x00008004)) != UINT8_C(0x00) ||
        c_sas_hw_at(UINT32_C(0x00008005)) != UINT8_C(0x00) ||
        c_sas_hw_at(UINT32_C(0x00008006)) != UINT8_C(0x80) ||
        c_sas_hw_at(UINT32_C(0x00008007)) != UINT8_C(0x3f)) {
        fprintf(stderr, "CCPU host_start_cpu did not execute original RAM/FPU writes: IP=%04x\n",
            (unsigned)c_getIP());
        sas_term();
        return 1;
    }

    /* Re-enter through the original recursive SoftPC spelling.  The source
     * body preserves its historical lock/TEB guard, then invokes the same
     * CPU macro.  Reusing the direct exit keeps this a bounded mechanical
     * proof, not a BIOS callback claim. */
    c_setIP(UINT16_C(0xfff0));
    fputs("reenter\n", stderr);
    host_simulate();
    fputs("returned-recursive\n", stderr);
    if (c_getIP() != UINT16_C(0xfffd) ||
        c_sas_hw_at(UINT32_C(0x00008000)) != UINT8_C(0x5a) ||
        c_sas_hw_at(UINT32_C(0x00008004)) != UINT8_C(0x00) ||
        c_sas_hw_at(UINT32_C(0x00008005)) != UINT8_C(0x00) ||
        c_sas_hw_at(UINT32_C(0x00008006)) != UINT8_C(0x80) ||
        c_sas_hw_at(UINT32_C(0x00008007)) != UINT8_C(0x3f)) {
        fprintf(stderr, "CCPU host_simulate did not execute original RAM/FPU writes: IP=%04x\n",
            (unsigned)c_getIP());
        sas_term();
        return 1;
    }

    /* Execute actual CALLF/RETF through the production CCPU. */
#ifdef CCPU_OPTION_ROM
    {
        int passed = fixture_option_rom_entry();
        sas_term();
        return passed ? 0 : 1;
    }
#endif

    if (getenv("CCPU_CALLF_CHECK")) {
        unsigned i;
        const IU8 call[] = {0x9a,0x20,0x00,0x00,0x01,0xd6,0xfe};
        const IU8 target[] = {0xb0,0x33,0xcb};
        IU16 old_cs = c_getCS(), old_ss = c_getSS(), old_sp = c_getSP();
        for (i=0; i<sizeof(call); ++i) c_sas_store(0xffff0u+i, call[i]);
        for (i=0; i<sizeof(target); ++i) c_sas_store(0x1020u+i, target[i]);
        (void)c_setCS(0xf000); c_setIP(0xfff0);
        (void)c_setSS(0); c_setSP(0x7000); c_setAX(0);
        host_simulate();
        if (c_getIP()!=0xfff7 || c_getCS()!=0xf000 || c_getSP()!=0x7000 ||
                (c_getAX() & 0xffu)!=0x33u) {
            fprintf(stderr,"CCPU CALLF/RETF failed cs=%04x ip=%04x sp=%04x ax=%04x\n",
                c_getCS(),c_getIP(),c_getSP(),c_getAX());
            return 1;
        }
        (void)c_setCS(old_cs); (void)c_setSS(old_ss); c_setSP(old_sp);
        fputs("CCPU_CALLF_RETF_OK\n",stderr);
    }

#ifdef CCPU_BIT_MATRIX
    {
        /* Every passing variant returns normally through D6 FE. Restore the
         * complete operand range, code and registers between variants. Never
         * resume a simulation frame abandoned by the fault hook. */
        extern void c_setEBX(IU32);
        static IU8 ram[0x10002], code[32];
        IU32 flags[19], bx = c_getEBX(), cx = c_getECX();
        LARGE_INTEGER frequency, begin, end;
        const char *arg = getenv("CCPU_BIT_CASE");
        int result = 2;
        QueryPerformanceFrequency(&frequency);
        memcpy(flags, CCPU_FLAGS, sizeof(flags));
        c_sas_loads(0, ram, sizeof(ram));
        c_sas_loads(0x80000, code, sizeof(code));
        while (arg && *arg) {
            char *next;
            int which = (int)strtol(arg, &next, 10);
            if (next == arg || (*next && *next != ',')) { result = 2; break; }
            QueryPerformanceCounter(&begin);
            result = run_bit_case(which);
            if (result) break;
            QueryPerformanceCounter(&end);
            fprintf(stderr, "bit pass=%d us=%lld\n", which,
                (end.QuadPart - begin.QuadPart) * 1000000 / frequency.QuadPart);
            if (!*next) break;
            arg = next + 1;
            memcpy(CCPU_FLAGS, flags, sizeof(flags));
            c_setEBX(bx); c_setECX(cx);
            c_sas_stores(0, ram, sizeof(ram));
            c_sas_stores(0x80000, code, sizeof(code));
        }
        sas_term();
        return result;
    }
#endif
    {
        int passed = fixture_host_close_calls == 1u && fixture_high_linear_page(&physical_owner);
        sas_term();
        if (!session_thread_unbind(&physical_owner) || !ntvdm_exe_session_dispose_with_reason(&physical_owner,NULL,NULL)) return 1;
        return passed ? 0 : 1;
    }
}

#ifdef CCPU_BIT_MATRIX
static int run_bit_case(int which)
{
    const unsigned char neg16[] = {0xbb,0,0,0xb9,0xff,0xff,0x0f,0xa3,0x0f,0x0f,0x92,0x06,0,0x80,0xd6,0xfe};
    const unsigned char pos16[] = {0xbb,0xfe,0xff,0xb9,0x10,0,0x0f,0xa3,0x0f,0x0f,0x92,0x06,0,0x80,0xd6,0xfe};
    const unsigned char reg16[] = {0xbb,0,0x80,0xb9,0xff,0xff,0x0f,0xa3,0xcb,0x0f,0x92,0x06,0,0x80,0xd6,0xfe};
    const unsigned char imm16[] = {0xbb,0,0x20,0x0f,0xba,0x27,0xff,0x0f,0x92,0x06,0,0x80,0xd6,0xfe};
    const unsigned char neg32[] = {0x66,0xbb,0,0x20,0,0,0x66,0xb9,0xff,0xff,0xff,0xff,0x67,0x66,0x0f,0xa3,0x0b,0x0f,0x92,0x06,0,0x80,0xd6,0xfe};
    const unsigned char dword16addr[] = {0xbb,0,0x40,0x66,0xb9,0,0,0,0,0x66,0x0f,0xa3,0x0f,0x0f,0x92,0x06,0,0x80,0xd6,0xfe};
    const unsigned char *seq;
    unsigned i, len;
    int boundary_case = which, boundary_operation = 0;
    int boundary_address32 = 0;
    unsigned boundary_base32 = 0;
    static const int index16[] = {-32768,-17,-16,-15,-1,0,15,16,32767};
    static const int64_t index32[] = {-2147483648LL,-33,-32,-31,-1,0,31,32,2147483647LL};
    unsigned target = 0, mask = 0;
    /* Extend the same independent index/address matrix to BTS, BTR and
     * BTC. Keep case numbers stable for the existing baseline witness. */
    if (which >= 30 && which < 84) {
        boundary_case = 12 + (which - 30) % 18;
        boundary_operation = 1 + (which - 30) / 18;
    }
    if (which >= 84 && which < 120) {
        boundary_case = 21 + (which - 84) % 9;
        boundary_operation = (which - 84) / 9;
        boundary_address32 = 1;
    }
    if (boundary_case >= 21 && boundary_case <= 29) {
        int64_t n = index32[boundary_case - 21];
        int64_t displacement = n >= 0 ? n / 32 : -((-n + 31) / 32);
        if (boundary_address32) {
            /* Keep the translated operand mapped while the base and
             * signed index exercise all 32 address bits. */
            target = 0x4000u;
            boundary_base32 = (unsigned)(0x4000u - (uint32_t)(displacement * 4));
        } else target = (unsigned)(0x4000 + displacement * 4) & 0xffffu;
        mask = 1u << ((unsigned)n & 31u);
    }
    if (boundary_case >= 12 && boundary_case <= 20) {
        int n = index16[boundary_case - 12];
        int displacement = n >= 0 ? n / 16 : -((-n + 15) / 16);
        target = (unsigned)(0x4000 + displacement * 2) & 0xffffu;
        mask = 1u << ((unsigned)n & 15u);
    }
    switch (boundary_case) {
    case 0: case 7: case 8: case 9: case 12: case 13: case 14: case 15: case 16: case 17: case 18: case 19: case 20: seq = neg16; len = sizeof(neg16); break;
    case 2: case 6: seq = pos16; len = sizeof(pos16); break;
    case 3: seq = reg16; len = sizeof(reg16); break;
    case 4: seq = imm16; len = sizeof(imm16); break;
    case 10: case 11: seq = neg32; len = sizeof(neg32); break;
    case 21: case 22: case 23: case 24: case 25: case 26: case 27: case 28: case 29: seq = dword16addr; len = sizeof(dword16addr); break;
    default: return 2;
    }
    if (boundary_address32) { seq = neg32; len = sizeof(neg32); }
    for (i = 0; i < len; ++i) {
        unsigned char instruction = seq[i];
        if (boundary_case >= 12 && boundary_case <= 20) {
            unsigned raw = (unsigned)index16[boundary_case - 12] & 0xffffu;
            if (i == 1) instruction = 0;
            if (i == 2) instruction = 0x40;
            if (i == 4) instruction = (unsigned char)raw;
            if (i == 5) instruction = (unsigned char)(raw >> 8);
        }
        if (!boundary_address32 && boundary_case >= 21 && boundary_case <= 29 && i >= 5 && i <= 8) {
            unsigned raw = (unsigned)index32[boundary_case - 21];
            instruction = (unsigned char)(raw >> ((i - 5) * 8));
        }
        if (boundary_address32 && i >= 2 && i <= 5)
            instruction = (unsigned char)(boundary_base32 >> ((i - 2) * 8));
        if (boundary_address32 && i >= 8 && i <= 11) {
            unsigned raw = (unsigned)index32[boundary_case - 21];
            instruction = (unsigned char)(raw >> ((i - 8) * 8));
        }
        if (instruction == 0xa3) {
            if (boundary_operation == 1) instruction = 0xab; /* BTS */
            else if (boundary_operation == 2) instruction = 0xb3; /* BTR */
            else if (boundary_operation == 3) instruction = 0xbb; /* BTC */
            else if (which == 6 || which == 9 || which == 11) instruction = 0xbb; /* BTC */
            else if (which == 7) instruction = 0xb3; /* BTR */
            else if (which == 8) instruction = 0xab; /* BTS */
        }
        c_sas_store(0x80000 + i, instruction);
    }
    c_sas_store(0xfffe, 0); c_sas_store(0xffff, which == 8 ? 0 : 0x80);
    c_sas_store(0x1ffe, 0); c_sas_store(0x1fff, 0);
    if (which == 10 || which == 11) {
        c_sas_store(0x1ffc, 0); c_sas_store(0x1ffd, 0);
        c_sas_store(0x1ffe, 0); c_sas_store(0x1fff, 0x80);
    }
    c_sas_store(0, 1); c_sas_store(1, 0);
    c_sas_store(0x8000, 0xff); c_sas_store(0x10000, 0); c_sas_store(0x10001, 0);
    c_sas_store(0x2000, 0); c_sas_store(0x2001, 0x80);
    if (boundary_case >= 12 && boundary_case <= 20) {
        unsigned initial = boundary_operation == 1 ? 0 : mask;
        c_sas_store(target, (unsigned char)initial);
        c_sas_store(target + 1, (unsigned char)(initial >> 8));
        c_sas_store(target - 2, 0x5a); c_sas_store(target + 2, 0xa5);
    }
    if (boundary_case >= 21 && boundary_case <= 29) {
        unsigned initial = boundary_operation == 1 ? 0 : mask;
        c_sas_store(target, (unsigned char)initial);
        c_sas_store(target + 1, (unsigned char)(initial >> 8));
        c_sas_store(target + 2, (unsigned char)(initial >> 16));
        c_sas_store(target + 3, (unsigned char)(initial >> 24));
        c_sas_store(target - 2, 0x5a); c_sas_store(target + 4, 0xa5);
    }
    (void)c_setDS(0); (void)c_setCS(0x8000); c_setIP(0);
    if (!setjmp(bit_fault_frame)) host_simulate();
    fprintf(stderr, "bit case=%d fault=%d carry=%u zero=%04x plus64k=%04x\n",
        which, bit_fault_vector, (unsigned)c_sas_hw_at(0x8000),
        (unsigned)c_sas_w_at(0), (unsigned)c_sas_w_at(0x10000));
    if (boundary_case >= 12 && boundary_case <= 20 &&
            (c_sas_w_at(target) != (boundary_operation >= 2 ? 0u : mask) || c_sas_hw_at(target - 2) != 0x5a ||
             c_sas_hw_at(target + 2) != 0xa5)) return 1;
    if (boundary_case >= 21 && boundary_case <= 29 &&
            (c_sas_dw_at(target) != (boundary_operation >= 2 ? 0u : mask) || c_sas_hw_at(target - 2) != 0x5a ||
             c_sas_hw_at(target + 4) != 0xa5)) return 1;
    if (bit_fault_vector != -1 || c_sas_hw_at(0x8000) != (which == 8 || boundary_operation == 1 ? 0 : 1) ||
        ((which == 2 || which == 6) && c_sas_w_at(0x10000) != 0) ||
        (which == 2 && c_sas_w_at(0) != 1) ||
        (which == 6 && c_sas_w_at(0) != 0) ||
        ((which == 7 || which == 9) && c_sas_w_at(0xfffe) != 0) ||
        (which == 8 && c_sas_w_at(0xfffe) != 0x8000) ||
        (which == 10 && c_sas_dw_at(0x1ffc) != 0x80000000u) ||
        (which == 11 && c_sas_dw_at(0x1ffc) != 0)) return 1;
    return 0;
}
#endif
