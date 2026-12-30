/* Exercise original mirror setup and actual production libraries.
 * No fixture calls or links a private overlay directly. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "insignia.h"
#include "host_def.h"
#include "ios.h"
#include "mouse.h"
#include "egacpu.h"
#include "egaread.h"
#include "egaports.h"
#define CPU_PRIVATE
#include "cpu4.h"
#include "sas.h"
#include "Evid_c.h"
#include "gdpvar.h"
#include "j_c_lang.h"
#include "cpu_vid.h"
#include "ga_mark.h"
#include "evidfunc.h"

extern int cvidc_sas_fixture_begin(void);
extern void cvidc_sas_fixture_end(void);
extern struct VideoVector C_Video;
extern struct SasVector Sas;
extern IHP Gdp;
extern ULONG sr_lookup[16];
extern IHP setup_global_data_ptr(void);
extern void setup_vga_globals(void);
extern void screen_refresh_required(void);
extern ISM32 c_getCPL(void);
extern void setReadPointers(IUH);
extern void setWritePointers(void);
extern void setMarkPointers(IUH);
extern void c_sas_overwrite_memory(PHY_ADDR, PHY_ADDR);
extern EVID_READ_POINTERS c_ev_read_ptr;
extern EVID_WRT_POINTERS c_ev_write_ptr;
extern IU32 gvi_pc_low_regen;
extern void write_byte_ev_glue(IU32, IU8);
extern IU32 read_byte_ev_glue(IU32);
extern void write_word_ev_glue(IU32, IU16);
extern void write_dword_ev_glue(IU32, IU32);
extern IU32 read_word_ev_glue(IU32);
extern READ_POINTERS read_pointers, Glue_reads;
extern void vga_gc_compare(io_addr, half_word);
extern void vga_gc_dont_care(io_addr, half_word);
extern void vga_mask_register_changed(BOOL);
extern int cvidc_gc8_ports(void);
extern int check_cursor_erase(void);
static unsigned char expected[65536];
static IUH *scratch[] = { &r0,&r1,&r2,&r3,&r4,&r5,&r6,&r7,
    &r8,&r9,&r10,&r11,&r12,&r13,&r14,&r15,&r16,&r17,&r18,&r19,
    &r20,&r21,&r22,&r23,&r24,&r25,&r26,&r27,&r28,&r29,&r30,&r31 };
#define CHECK(x) do { if (!(x)) { char message[1024]; DWORD count; int length=wsprintfA(message,"FAIL line %d: %s\r\n",__LINE__,#x); WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),message,(DWORD)length,&count,NULL); return 1; } } while (0)
#define CHECK_BOUND_FIELD(name,type,offset) do { \
    type value=(type)values[test]; \
    memset(Gdp,0xa5,65536); memcpy(expected,Gdp,65536); \
    memcpy(expected+(offset),&value,sizeof(value)); \
    setVideo##name(value); \
    CHECK(getVideo##name()==value); \
    CHECK(memcmp(Gdp,expected,65536)==0); \
    for(i=0;i<32;i++) CHECK(*scratch[i]==100+i); \
} while(0)
#define CHECK_FIELD CHECK_BOUND_FIELD
#define CHECK_READ_SELECTION() do { \
    CHECK(c_ev_read_ptr.b_read != 0 && c_ev_read_ptr.w_read != 0 && \
          c_ev_read_ptr.d_read != 0 && c_ev_read_ptr.str_fwd_read != 0 && \
          c_ev_read_ptr.str_bwd_read != 0); \
} while (0)
#define CHECK_WRITE_SELECTION() do { \
    CHECK(c_ev_write_ptr.b_write != 0 && c_ev_write_ptr.w_write != 0 && \
          c_ev_write_ptr.d_write != 0 && c_ev_write_ptr.b_fill != 0 && \
          c_ev_write_ptr.w_fill != 0 && c_ev_write_ptr.d_fill != 0 && \
          c_ev_write_ptr.b_fwd_move != 0 && c_ev_write_ptr.b_bwd_move != 0 && \
          c_ev_write_ptr.w_fwd_move != 0 && c_ev_write_ptr.w_bwd_move != 0 && \
          c_ev_write_ptr.d_fwd_move != 0 && c_ev_write_ptr.d_bwd_move != 0); \
} while (0)
#define CHECK_WRITE_TABLE(expected) do { \
    EVID_WRT_POINTERS *e=(expected); \
    CHECK(c_ev_write_ptr.b_write==e->b_write && c_ev_write_ptr.w_write==e->w_write && \
          c_ev_write_ptr.d_write==e->d_write && c_ev_write_ptr.b_fill==e->b_fill && \
          c_ev_write_ptr.w_fill==e->w_fill && c_ev_write_ptr.d_fill==e->d_fill && \
          c_ev_write_ptr.b_fwd_move==e->b_fwd_move && c_ev_write_ptr.b_bwd_move==e->b_bwd_move && \
          c_ev_write_ptr.w_fwd_move==e->w_fwd_move && c_ev_write_ptr.w_bwd_move==e->w_bwd_move && \
          c_ev_write_ptr.d_fwd_move==e->d_fwd_move && c_ev_write_ptr.d_bwd_move==e->d_bwd_move); \
} while (0)
#define CHECK_READ_TABLE(expected) do { \
    EVID_READ_POINTERS *e=(expected); \
    CHECK(c_ev_read_ptr.b_read==e->b_read && c_ev_read_ptr.w_read==e->w_read && \
          c_ev_read_ptr.d_read==e->d_read && c_ev_read_ptr.str_fwd_read==e->str_fwd_read && \
          c_ev_read_ptr.str_bwd_read==e->str_bwd_read && getVideoread_byte_addr()==(IHP)e->b_read); \
} while (0)

/* Compare pixels, not a copied selector table: mask changes must take effect
 * on the next real generated VGA write in both directions. */
static int check_mask_transitions(IU8 *planes)
{
    unsigned mask;
    IU32 actual, expanded;
    EGA_CPU.chain=UNCHAINED; EGA_CPU.write_mode=MODE_0;
    EGA_CPU.saved_mode_chain=0;
    setVideochain(UNCHAINED); setVideowrmode(MODE_0);
    setVideodither(0); setVideorotate(0);
    setVideosr_nmask(0); setVideosr_masked_val(0xffffffffu);
    setVideodata_and_mask(0xffffffffu); setVideodata_xor_mask(0xffffffffu);
    for(mask=0;mask<256;mask++) {
        /* Set/reset enabled, XOR, initially no bit protection. */
        EGA_CPU.ega_state.mode_0.lookup=22;
        setVideowrstate(22);
        setVideobit_prot_mask(0xffffffffu);
        setVideolatch_xor_mask(0xffffffffu);
        setWritePointers();
        expanded=mask*0x01010101u;
        setVideobit_prot_mask(expanded); setVideolatch_xor_mask(expanded);
        vga_mask_register_changed(mask!=255);
        memset(planes,0xff,4); setVideolatches(0xffffffffu);
        write_byte_ev_glue(0xa0000,255);
        memcpy(&actual,planes,4); CHECK(actual==~expanded);
        /* Returning to an unmasked write must also update dispatch. */
        setVideobit_prot_mask(0xffffffffu); setVideolatch_xor_mask(0xffffffffu);
        vga_mask_register_changed(FALSE);
        memset(planes,0xff,4); setVideolatches(0xffffffffu);
        write_byte_ev_glue(0xa0000,255);
        memcpy(&actual,planes,4); CHECK(actual==0);
    }
    /* Rotation is outside the cached mode/state key. Returning to zero must
     * leave the generic rotation provider and restore the normal selection. */
    EGA_CPU.saved_state=EGA_CPU.ega_state.mode_0.lookup;
    EGA_CPU.saved_mode_chain=0;
    setVideorotate(1); ega_write_routines_update(ROTATION);
    CHECK_WRITE_TABLE(&gricvid_evid);
    setVideorotate(0); ega_write_routines_update(ROTATION);
    CHECK_WRITE_TABLE(&unchained_evid[6]);
    return 0;
}

/* Exercise the original sinit getters/setters, not the selected direct adapter.
 * Original rules update the GDP diagnostic word; other bytes retain their
 * field-width contract. This reaches all 39 accessor pairs through C_Video. */
static int check_original_accessors(void)
{
    static const IUH values[]={0,0x5a,0x80000000,0xffffffff};
    unsigned test;
#undef CHECK_FIELD
#define CHECK_FIELD(name,type,offset) do { \
    type value=(type)values[test]; \
    memset(Gdp,0xa5,65536); memcpy(expected,Gdp,65536); \
    memcpy(expected+(offset),&value,sizeof(value)); \
    C_Video.SetVideo##name(value); \
    CHECK(C_Video.GetVideo##name()==value); \
    CHECK(memcmp((IU8 *)Gdp+sizeof(IUH),expected+sizeof(IUH),65536-sizeof(IUH))==0); \
} while(0)
    for(test=0;test<4;test++) {
#include "cvidc_accessor_cases.inc"
        CHECK_FIELD(latches, IU32, 1280);
    }
#undef CHECK_FIELD
#define CHECK_FIELD CHECK_BOUND_FIELD
    return 0;
}

static DWORD WINAPI refresh(void *unused)
{
    unsigned i;
    (void)unused;
    for(i=0;i<100000;i++) screen_refresh_required();
    return 0;
}

static int check_chain2_marks(void)
{
    static IU8 marks[65536];
    static const IU32 offsets[] = {0, 1, 2, 3, 7, 0xfffe, 0xffff};
    IUH trace[8];
    unsigned entry, count, i;
    memset(trace, 0, sizeof(trace));
    ((IUH *)Gdp)[2]=(IUH)&trace[0];
    ((IUH *)Gdp)[3]=(IUH)&trace[0];
    ((IUH *)Gdp)[4]=(IUH)&trace[7];
    setVideovideo_copy(marks);
    setVideov7_bank_vid_copy_off(0);
    setMarkPointers(2);
    CHECK(getVideomark_byte()==(IHP)unchained_mark_evid.b_mark);
    CHECK(getVideomark_word()==(IHP)unchained_mark_evid.w_mark);
    for(entry=0;entry<sizeof(offsets)/sizeof(offsets[0]);++entry)
    for(count=0;count<=16 && offsets[entry]+count<=65536;++count) {
        IU32 offset=offsets[entry];
        memset(marks,0,sizeof(marks));
        setVideodirty_total(0); setVideodirty_low(0x80001); setVideodirty_high(-1);
        /* Aggregate the same per-byte marker selected by scalar writes. */
        for (i=0; i<count; ++i) {
            jccc_gdp=(IUH)Gdp; jccc_parm1=offset+i; jccc_parm2=count;
            ((IUH (*)())getVideomark_byte())(0,0,0,0);
            CHECK(jccc_parm1==offset+i && jccc_parm2==count);
        }
        CHECK(getVideodirty_total()==count);
        /* Independent byte-span oracle: only cells containing written bytes
         * are dirty, including an odd last byte and the final aperture byte. */
        for(i=0;i<sizeof(marks);++i)
            CHECK(marks[i]==(count && i>=offset/4 && i<=(offset+count-1)/4));
        if(count) {
            CHECK(getVideodirty_low()==offset/4);
            CHECK(getVideodirty_high()==(offset+count-1)/4);
        } else CHECK(getVideodirty_total()==0 && getVideodirty_low()==0x80001);
    }
    return 0;
}

/* Adapted from SoftPC 1ec0d551 chain2_rule_smoke.c: same rule matrix,
 * local C-VID setup and Win32-visible failure reporting. */
static unsigned rule_mode, rule_parity, rule_slot, rule_flag;
static LONG report_rule_exception(EXCEPTION_POINTERS *exception)
{
    char message[256]; DWORD count;
    int length=wsprintfA(message,"CHAIN2 exception mode=%u parity=%u slot=%u flag=%u address=%p code=%08lx\r\n",
        rule_mode,rule_parity,rule_slot,rule_flag,
        exception->ExceptionRecord->ExceptionAddress,exception->ExceptionRecord->ExceptionCode);
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),message,(DWORD)length,&count,NULL);
    return EXCEPTION_EXECUTE_HANDLER;
}
/* SoftPC 8c27a3b6 independent plane oracle, bound to local real providers. */
extern int cvidc_bios_pixel_checks(IU8 *planes);
extern int cvidc_cursor_checks(void);
extern int cvidc_v7_pointer_checks(void);
extern int cvidc_vga_select_checks(void);
extern int cvidc_bios_store_checks(IU8 *planes);
extern int cvidc_legacy_plane_enable(IU8 *planes);
static int check_chain2_dword_reads(IU8 *planes)
{
    const IU32 offsets[] = { 0x100, 0x101, 0x103, 0x107, 0x3fff, 0xfff9 };
    const IU8 bytes[] = { 0x11, 0x22, 0x33, 0x44, 0x55, 0x66 };
    IU32 compare = getVideocolour_comp(), care = getVideodont_care();
    IU32 mode, entry, i, plane, chain, failures = 0, cases = 0;
    for (chain = 0; chain < 2; ++chain)
    for (mode = 0; mode < 2; ++mode)
    for (entry = 0; entry < sizeof(offsets) / sizeof(offsets[0]); ++entry) {
        IU32 offset = offsets[entry];
        IU32 value = mode ? 0x40302010u : 0x44332211u;
        setVideorplane(planes);
        setVideocolour_comp(0); setVideodont_care(0);
        for (i = 0; i < sizeof(bytes); ++i) {
            IU32 address = offset + i;
            if (chain) {
                IU32 physical = 4u * (address & ~1u) + (address & 1u);
                planes[physical] = bytes[i]; planes[physical + 2u] = 0xf0;
            } else {
                for (plane = 0; plane < 4; ++plane)
                    planes[4u * address + plane] = mode ? (IU8)(bytes[i] & ~(1u << plane)) : bytes[i];
            }
        }
        setVideochain(chain ? CHAIN_2 : UNCHAINED);
        setReadPointers(mode ? READ_MODE_1 : READ_MODE_0);
        r1 = (IUH)Gdp; r2 = 0xa5a5a5a5u; r3 = offset;
        r2 = Sas.Sas_dw_at(0xa0000 + offset);
        if ((IU32)r2 != value) {
            ++failures;
            fprintf(stderr, "DWORD SAS chain=%u mode=%u offset=%x expected=%08x actual=%08x\n",
                chain, mode, offset, value, (IU32)r2);
        }
        ++cases;
    }
    setVideocolour_comp(compare); setVideodont_care(care);
    fprintf(stderr, "DWORD_RULE_ORACLE cases=%u failures=%u\n", cases, failures);
    CHECK(failures == 0);
    return 0;
}
static int check_chain4_mode2_writes(IU8 *planes)
{
    const IU8 latch[4] = {0x12, 0x34, 0x56, 0x78};
    unsigned op, mask, enabled, lane, width, data, i, via_sas, cases = 0, failures = 0;
    unsigned bad[4] = {0}, covered = 0, failed_sites = 0;
    EGA_CPU.chain = CHAIN4; EGA_CPU.write_mode = MODE_2;
    setVideochain(CHAIN_4); setVideowrmode(MODE_2);
    setVideodither(0); setVideorotate(0); setMarkPointers(0);
    for (op = 0; op < 4; ++op)
    for (mask = 15; mask <= 255; mask += 240)
    for (enabled = 7; enabled <= 15; enabled += 8) {
        IU32 bits = mask * 0x01010101u;
        unsigned slot = (op ? 2 : 0) + (enabled == 15);
        setVideoplane_enable(enabled);
        setVideoplane_enable_mask(sr_lookup[enabled]);
        setVideobit_prot_mask(bits);
        setVideodata_and_mask(op == 2 ? 0 : 0xffffffffu);
        setVideodata_xor_mask(op < 2 ? ~bits : 0xffffffffu);
        setVideolatch_xor_mask(op == 1 ? 0 : bits);
        setVideowrstate((op ? 14 : 8) + (enabled == 15));
        setWritePointers();
        CHECK_WRITE_TABLE(&chain4_evid[13 + slot]);
        for (via_sas = 0; via_sas < 2; ++via_sas)
        for (lane = 0; lane < 4; ++lane)
        for (data = 0; data < 16; ++data)
        for (width = 1; width <= 4; width *= 2) {
            unsigned start = 0x100 + lane;
            IU32 value = 0;
            for (i = 0; i < width; ++i)
                value |= ((data + i) & 15u) << (8 * i);
            memset(planes + 0xff, 0x5a, 10);
            setVideolatches(0x78563412u);
            if (width == 4) {
                if (!via_sas) continue;
                Sas.Sas_storedw(0xa0000 + start, value);
            } else if (via_sas) {
                if (width == 1) Sas.Sas_store(0xa0000 + start, (IU8)value);
                else Sas.Sas_storew(0xa0000 + start, (IU16)value);
            } else {
                if (width == 1) write_byte_ev_glue(0xa0000 + start, (IU8)value);
                else write_word_ev_glue(0xa0000 + start, (IU16)value);
            }
            ++cases;
            /* Derive each pixel from the input nibble, independent of sr_lookup. */
            for (i = 0xff; i < 0x109; ++i) {
                unsigned p = i & 3, expected = 0x5a;
                if (i >= start && i < start + width && (enabled & (1u << p))) {
                    expected = ((data + i - start) & (1u << p)) ? 255 : 0;
                    if (op == 1) expected &= latch[p];
                    if (op == 2) expected |= latch[p];
                    if (op == 3) expected ^= latch[p];
                    expected = (expected & mask) | (latch[p] & ~mask);
                    if (width <= 2) covered |= 1u << (slot * 3 + width - 1 + i - start);
                }
                if (planes[i] != expected) {
                    if (width <= 2 && i >= start && i < start + width)
                        failed_sites |= 1u << (slot * 3 + width - 1 + i - start);
                    if (!bad[slot]++) fprintf(stderr, "slot=%u width=%u start=%x data=%x address=%x expected=%x got=%x\n",
                        slot, width, start, data, i, expected, planes[i]);
                    ++failures;
                }
            }
        }
    }
    fprintf(stderr, "CHAIN4_MODE2 cases=%u sites=%03x failures=%u failed_sites=%03x slots=%u/%u/%u/%u\n",
        cases, covered, failures, failed_sites, bad[0], bad[1], bad[2], bad[3]);
    CHECK(covered == 0xfff && failures == 0);
    return 0;
}

static int check_chain4_reads(IU8 *planes)
{
    READ_STATE saved_read = read_state;
    IU8 *saved_planes = EGA_planes;
    IU8 saved_chain = EGA_CPU.chain, saved_video_chain = getVideochain();
    ULONG saved_ram = EGA_CPU.ram_enabled;
    unsigned prior, compare, care, offset, i, bwd, dest, cases = 0;
    unsigned bad[7] = {0};
    EGA_planes = planes; EGA_CPU.ram_enabled = 1;
    for (i=0; i<32; ++i) planes[0x100+i]=(IU8)(i*47u+9u);
    for (prior=0; prior<3; ++prior)
    for (compare=0; compare<16; ++compare)
    for (care=0; care<16; ++care) {
        EGA_CPU.chain = prior==0 ? UNCHAINED : prior==1 ? CHAIN2 : CHAIN4;
        setVideochain(prior==0 ? UNCHAINED : prior==1 ? CHAIN_2 : CHAIN_4);
        read_state.mode = prior==2 ? 0 : 1;
        ega_read_routines_update();
        vga_gc_compare(0x3cf,compare^15u);
        vga_gc_dont_care(0x3cf,care^15u);
        EGA_CPU.chain = CHAIN4; setVideochain(CHAIN_4);
        read_state.mode = 1;
        ega_read_routines_update();
        if (getVideocolour_comp()!=((compare&1u) ? 0xffffffffu : 0) ||
            getVideodont_care()!=((care&1u) ? 0xffffffffu : 0)) ++bad[0];
        vga_gc_compare(0x3cf,compare);
        vga_gc_dont_care(0x3cf,care);
        CHECK(getVideorplane()==planes && c_ev_read_ptr.b_read==read_mode1_evid[2].b_read);
        if (getVideocolour_comp()!=((compare&1u) ? 0 : 0xffffffffu) ||
            getVideodont_care()!=((care&1u) ? 0 : 0xffffffffu)) ++bad[0];
        for (offset=0x100; offset<0x108; ++offset) {
            IU8 output[16], expected[16];
            IU32 want=0;
            for (i=0; i<4; ++i) {
                IU32 source=planes[offset+i];
                IU32 result=!(care&1u) ? 0xffu : (compare&1u) ? source : (source^0xffu);
                want |= (IU32)result << (8*i);
            }
            r1=(IUH)Gdp; r3=offset; c_ev_read_ptr.b_read(offset);
            if ((IU8)r2!=(IU8)want) ++bad[1];
            r1=(IUH)Gdp; r3=offset; c_ev_read_ptr.w_read(offset);
            if ((IU16)r2!=(IU16)want) ++bad[2];
            if ((IU16)read_word_ev_glue(0xa0000+offset)!=(IU16)want ||
                (IU16)read_word_ev_glue(0xa0002+offset)!=(IU16)(want>>16)) ++bad[3];
            for (bwd=0; bwd<2; ++bwd)
            for (dest=0; dest<2; ++dest) {
                memset(expected,0xcc,sizeof(expected)); memset(output,0xcc,sizeof(output));
                for (i=0; i<4; ++i)
                    expected[dest==bwd ? 8+i : 8-i]=(IU8)(want >> (8*(bwd ? 3-i : i)));
                r1=(IUH)Gdp; r2=(IUH)(output+8); r3=offset+3*bwd; r4=4; r5=dest;
                if (bwd) c_ev_read_ptr.str_bwd_read(output+8,offset+3,4);
                else c_ev_read_ptr.str_fwd_read(output+8,offset,4);
                if (memcmp(expected,output,sizeof(output))) ++bad[4+bwd];
            }
            if (Sas.Sas_hw_at(0xa0000+offset)!=(IU8)want ||
                Sas.Sas_w_at(0xa0000+offset)!=(IU16)want ||
                Sas.Sas_dw_at(0xa0000+offset)!=want) ++bad[6];
            ++cases;
        }
    }
    vga_gc_compare(0x3cf,saved_read.colour_compare);
    vga_gc_dont_care(0x3cf,saved_read.colour_dont_care);
    read_state=saved_read; EGA_CPU.chain=saved_chain; EGA_CPU.ram_enabled=saved_ram;
    setVideochain(saved_video_chain); EGA_planes=saved_planes;
    ega_read_routines_update();
    fprintf(stderr,"CHAIN4 reads=%u errors mask/byte/word/dword/fwd/bwd/sas=%u/%u/%u/%u/%u/%u/%u\n",
        cases,bad[0],bad[1],bad[2],bad[3],bad[4],bad[5],bad[6]);
    CHECK(cases==6144);
    for (i=0;i<7;++i) CHECK(!bad[i]);
    return 0;
}
static IU8 chain2_compare_expected(const IU8 *planes, IU32 address,
                                  unsigned compare, unsigned care)
{
    unsigned plane, parity = address & 1u;
    IU8 result = 0xff;
    IU32 cell = 4u * (address & ~1u);
    for (plane = parity; plane < 4; plane += 2)
        if (care & (1u << plane))
            result &= (IU8)(planes[cell + plane] ^
                           ((compare & (1u << plane)) ? 0 : 0xff));
    return result;
}
static int check_chain2_mode1_registers(IU8 *planes)
{
    READ_STATE saved_read = read_state;
    IU8 *saved_planes = EGA_planes;
    IU8 saved_chain = EGA_CPU.chain, saved_video_chain = getVideochain();
    ULONG saved_ram = EGA_CPU.ram_enabled;
    unsigned compare, care, offset, prior;
    EGA_planes = planes; EGA_CPU.ram_enabled = 1;
    for (prior = 0; prior < 2; ++prior) {
        EGA_CPU.chain = prior ? CHAIN4 : UNCHAINED;
        setVideochain(prior ? CHAIN_4 : UNCHAINED);
        read_state.mode = 1; read_state.colour_compare = 5;
        read_state.colour_dont_care = 10; ega_read_routines_update();
        EGA_CPU.chain = CHAIN2; setVideochain(CHAIN_2);
        ega_read_routines_update();
        for (compare = 0; compare < 16; ++compare)
        for (care = 0; care < 16; ++care) {
            /* Force a genuine register transition even for the first value. */
            vga_gc_compare(0x3cf, (half_word)(compare ^ 15));
            vga_gc_compare(0x3cf, (half_word)compare);
            vga_gc_dont_care(0x3cf, (half_word)(care ^ 15));
            vga_gc_dont_care(0x3cf, (half_word)care);
            for (offset = 0x100; offset < 0x108; ++offset) {
                IU32 value = 0;
                unsigned byte_index, plane;
                for (byte_index = 0; byte_index < 4; ++byte_index) {
                    IU32 cell = 4u * ((offset + byte_index) & ~1u);
                    for (plane = 0; plane < 4; ++plane)
                        planes[cell + plane] = (IU8)(0x11u * (plane + 1u) + cell);
                }
                for (byte_index = 0; byte_index < 4; ++byte_index)
                    value |= (IU32)chain2_compare_expected(planes, offset + byte_index,
                                                         compare, care) << (8u * byte_index);
                CHECK(Sas.Sas_hw_at(0xa0000 + offset) == (IU8)value);
                CHECK(Sas.Sas_w_at(0xa0000 + offset) == (IU16)value);
                CHECK(Sas.Sas_dw_at(0xa0000 + offset) == value);
            }
        }
    }
    vga_gc_compare(0x3cf, saved_read.colour_compare);
    vga_gc_dont_care(0x3cf, saved_read.colour_dont_care);
    read_state = saved_read; EGA_CPU.chain = saved_chain;
    EGA_CPU.ram_enabled = saved_ram; EGA_planes = saved_planes;
    setVideochain(saved_video_chain); ega_read_routines_update();
    setVideorplane(planes);
    return 0;
}
/* SAS has forward bulk entries only. For descending spans the addresses
 * identify the last byte, so issue each element at its low guest address. */
static void move_span(IU32 src, IU32 dst, unsigned lane, unsigned count, unsigned backward)
{
    if (!backward) {
        if (!lane) Sas.Sas_move_bytes_forward(src,dst,count);
        else if (lane==1) Sas.Sas_move_words_forward(src,dst,count);
        else Sas.Sas_move_doubles_forward(src,dst,count);
    } else {
        unsigned width = 1u << lane;
        src -= width-1; dst -= width-1;
        for (; count; --count, src-=width, dst-=width) {
            if (!lane) Sas.Sas_store(dst,Sas.Sas_hw_at(src));
            else if (lane==1) Sas.Sas_storew(dst,Sas.Sas_w_at(src));
            else Sas.Sas_storedw(dst,Sas.Sas_dw_at(src));
        }
    }
}

static int check_chain2_rules(IU8 *planes)
{
    static IU8 expected[4u * 65536u];
    IU8 input[128], output[64], first[64];
    EVID_WRT_POINTERS saved = c_ev_write_ptr;
    IU32 mode, parity, slot, pass, flag, i, offset;
    CHECK(check_chain2_mode1_registers(planes) == 0);
    /* Mode 0, assign, full plane/bit masks: rotate 0x81 right by 1..7. */
    {
        IU32 rotate=getVideorotate(); IU8 wrmode=getVideowrmode(), chain=getVideochain();
        setVideochain(UNCHAINED); setVideowrmode(MODE_0); setVideowrstate(0);
        setVideosr_nmask(0xffffffffu); setVideosr_masked_val(0);
        setVideodata_and_mask(0xffffffffu); setVideodata_xor_mask(0);
        setVideolatch_xor_mask(0xffffffffu); setVideoplane_enable_mask(0xffffffffu);
        setVideobit_prot_mask(0xffffffffu); setVideolatches(0);
        for (i=1;i<8;++i) {
            IU32 byte=((0x81u>>i)|(0x81u<<(8u-i)))&0xffu;
            setVideorotate(i); memset(planes,0,0x1000); setWritePointers();
            Sas.Sas_store(0xa0100,0x81);
            if (*(IU32 *)(planes+0x400)!=byte*0x01010101u)
                fprintf(stderr,"generic rotate=%u result=%08lx\n",i,(unsigned long)*(IU32 *)(planes+0x400));
            CHECK(*(IU32 *)(planes+0x400)==byte*0x01010101u);
            memset(planes,0,0x1000);
            Sas.Sas_storew(0xa0100,0x1281);
            CHECK(*(IU32 *)(planes+0x400)==byte*0x01010101u);
            byte=((0x12u>>i)|(0x12u<<(8u-i)))&0xffu;
            CHECK(*(IU32 *)(planes+0x404)==byte*0x01010101u);
        }
        setVideorotate(rotate); setVideowrmode(wrmode); setVideochain(chain);
    }
    /* Unchained DWORD must read the same four consecutive guest bytes as
       four independent byte reads, including the second word's offset. */
    for (i = 0; i < 256; ++i) planes[4u * i] = (IU8)(i * 17u + 3u);
    for (offset = 0x20; offset < 0x28; ++offset) {
        IU32 value = 0;
        for (i = 0; i < 4; ++i) {
            r1 = (IUH)Gdp; r3 = offset + i;
            read_mode0_evid[0].b_read(offset + i);
            value |= ((IU32)r2 & 0xffu) << (i * 8u);
        }
        r1 = (IUH)Gdp; r3 = offset;
        setVideochain(UNCHAINED); setReadPointers(READ_MODE_0);
        r2 = Sas.Sas_dw_at(0xa0000 + offset);
        CHECK((IU32)r2 == value);
    }
    CHECK(check_chain2_dword_reads(planes) == 0);
    CHECK(cvidc_legacy_plane_enable(planes) == 0);
    /* Odd/even selects a plane without compacting its address. Independent
       physical offsets distinguish adjacent cells and preserve font planes. */
    memset(planes, 0x5a, sizeof(expected));
    c_ev_write_ptr = chain2_evid[4];
    for (i = 0; i < 8; ++i) {
        r1 = (IUH)Gdp; r2 = 0x100u + i; r3 = 0x30u + i;
        c_ev_write_ptr.b_write(0x100u + i, 0x30u + i);
    }
    for (i = 0; i < 4; ++i) {
        CHECK(planes[0x400u + i * 8u] == 0x30u + i * 2u);
        CHECK(planes[0x401u + i * 8u] == 0x31u + i * 2u);
        CHECK(planes[0x402u + i * 8u] == 0x5a);
        CHECK(planes[0x404u + i * 8u] == 0x5a);
        r1 = (IUH)Gdp; r3 = 0x100u + i * 2u;
        read_mode0_evid[1].w_read(0x100u + i * 2u);
        CHECK((IU16)r2 == (IU16)((0x31u + i * 2u) * 256u + 0x30u + i * 2u));
    }
    for (i = 0; i < 7; ++i) {
        r1 = (IUH)Gdp; r3 = 0x100u + i;
        read_mode0_evid[1].w_read(0x100u + i);
        CHECK((IU16)r2 == (IU16)((0x31u + i) * 256u + 0x30u + i));
    }
    for (i = 0; i < 5; ++i) {
        r1 = (IUH)Gdp; r3 = 0x100u + i;
        setVideochain(CHAIN_2); setReadPointers(READ_MODE_0);
        r2 = Sas.Sas_dw_at(0xa0100u + i);
        CHECK((IU32)r2 == ((0x33u+i)<<24 | (0x32u+i)<<16 | (0x31u+i)<<8 | (0x30u+i)));
    }
    /* Actual SAS bulk loads use the same guest-address scalar readers. */
    for (mode = 0; mode < 2; ++mode)
    for (parity = 0; parity < 2; ++parity) {
        EVID_READ_POINTERS reader = mode ? read_mode1_evid[1] : read_mode0_evid[1];
        offset = 0x100u + parity;
        setVideochain(CHAIN_2); setReadPointers(mode ? READ_MODE_1 : READ_MODE_0);
        for (i = 0; i < 4; ++i) {
            r1 = (IUH)Gdp; r3 = offset + i; reader.b_read(offset + i);
            first[i] = (IU8)r2;
        }
        memset(output, 0xcc, sizeof(output));
        Sas.Sas_loads(0xa0000 + offset, output + 24, 4);
        CHECK(memcmp(first, output + 24, 4) == 0);
        for (i = 0; i < sizeof(output); ++i)
            if (i < 24 || i >= 28) CHECK(output[i] == 0xcc);
    }
    /* Exercise both destination directions and all unchained read maps. */
    {
        IU8 seed[0x800];
        unsigned mask, k, map, dest, chain, count, failures=0,cases=0;
        IU32 saved_plane=getVideoread_mapped_plane();
        IU32 orig_comp=getVideocolour_comp(), orig_care=getVideodont_care();
        for (i=0;i<sizeof(seed);++i) seed[i]=(IU8)(i*23+(i>>1));
        for (chain=0; chain<3; ++chain)
        for (mode=0; mode<2; ++mode)
        for (mask=0; mask<(!chain && mode ? 256u:1u); ++mask)
        for (parity=0; parity<4; ++parity)
        for (map=0; map<(chain==0 && mode ? 4u:1u); ++map)
        for (dest=0; dest<2; ++dest)
        for (flag=0; flag<2; ++flag)
        for (count=(chain==1 && !flag) ? 1u : 6u; count<=6; ++count) {
            EVID_READ_POINTERS reader=mode?read_mode1_evid[chain]:read_mode0_evid[chain];
            setVideorplane(planes);
            setVideoread_mapped_plane(map);
            setVideocolour_comp(chain==2 ? 0xffffffffu : 0x00ff00ffu);
            setVideodont_care(chain==2 ? 0 : 0xff000000u);
            if (!chain && mode) {
                IU32 cc=0,dc=0;
                for(k=0;k<4;++k) {
                    if(mask & (1u<<k)) cc|=0xffu<<(8*k);
                    if(mask & (16u<<k)) dc|=0xffu<<(8*k);
                }
                setVideocolour_comp(cc);
                setVideodont_care(dc);
            }
            memcpy(planes,seed,sizeof(seed));
            offset=0x100+parity+(flag?5:0);
            for(i=0;i<count;++i) {
                IU32 a=flag?offset-i:offset+i;
                r1=(IUH)Gdp; r3=a; reader.b_read(a); first[i]=(IU8)r2;
                if (!chain && mode) {
                    IU8 want=255; for(k=0;k<4;++k) if(!(mask & (16u<<k))) want &= planes[4*a+k] ^ ((mask & (1u<<k)) ? 255:0);
                    CHECK(first[i]==want);
                }
            }
            memset(output,0xcc,sizeof(output));
            if (chain==1 || (!chain && mode)) {
                /* CHAIN2 and unchained compare use the guest scalar readers.
                 * SAS loads a contiguous ascending span, never a descending one. */
                setVideochain(chain ? CHAIN_2 : UNCHAINED);
                setReadPointers(mode ? READ_MODE_1 : READ_MODE_0);
                if (!flag && !dest) Sas.Sas_loads(0xa0000+offset,output+24,count);
                else for (i=0; i<count; ++i)
                    output[flag==dest ? 24+i : 24-i] =
                        Sas.Sas_hw_at(0xa0000+(flag ? offset-i : offset+i));
            } else {
                r1=(IUH)Gdp; r2=(IUH)(output+24); r3=offset; r4=count; r5=dest;
                if(flag) reader.str_bwd_read(output+24,offset,count);
                else reader.str_fwd_read(output+24,offset,count);
            }
            /* The last guest byte selects the latch consumed by a Mode 1 write. */
            if (chain == 1) {
                unsigned word;
                for (word = 0; word < 2; ++word) {
                    IU32 last = flag ? offset - 5 : offset + count - 1;
                    IU32 expected;
                    if (word) {
                        r1=(IUH)Gdp; r3=offset;
                        reader.w_read(offset);
                        last = offset + 1;
                    }
                    expected = *(IU32 *)(planes + 4 * (last & ~1u));
                    planes[0x1800] = 0;
                    r1=(IUH)Gdp; r2=0x600; r3=0x5a;
                    chain2_evid[1].b_write(0x600, 0x5a);
                    CHECK(planes[0x1800] == (IU8)expected);
                    CHECK(getVideolatches() == expected);
                }
            }
            ++cases;
            for(i=0; i<count; ++i)
                if (first[i]!=output[(flag==dest) ? 24+i : 24-i]) break;
            if(i<count || output[24-count]!=0xcc || output[24+count]!=0xcc) {
                fprintf(stderr,"string chain=%u m=%u offset=%x bwd=%u want=%02x got=%02x\n",chain,mode,offset,flag,first[0],output[24]);
                ++failures;
            }
        }
        setVideoread_mapped_plane(saved_plane);
        setVideocolour_comp(orig_comp); setVideodont_care(orig_care);
        fprintf(stderr,"strings=%u failures=%u\n",cases,failures);
        CHECK(!failures);
    }
    /* Both addresses are guest addresses, with ascending native RAM layout. */
    for (i=0; i<sizeof(input); ++i) input[i]=(IU8)(i*13u+5u);
    Sas.Sas_stores(0x80000,input,sizeof(input));
    for (flag=0; flag<2; ++flag)
    for (parity=0; parity<4; ++parity)
    for (pass=1; pass<=8; ++pass) {
        offset=0x100+parity;
        memset(expected,0x5a,sizeof(expected));
        memset(planes,0x5a,sizeof(expected));
        for (i=0; i<pass; ++i) {
            IU32 a=flag ? offset-i : offset+i;
            expected[4u*(a&~1u)+(a&1u)]=input[flag ? 32-i : 32+i];
        }
        move_span(0x80020,0xa0000+offset,0,pass,flag);
        CHECK(!memcmp(planes,expected,sizeof(expected)));
    }
    /* Verify the full destination of forward word and dword copies. */
    for (slot=1; slot<=2; ++slot)
    for (parity=0; parity<2; ++parity)
    for (pass=1; pass<=6; ++pass) {
        offset=0x100+parity;
        memset(planes,0x5a,sizeof(expected));
        memset(expected,0x5a,sizeof(expected));
        for (i=0; i<(pass<<slot); ++i) {
            IU32 a=offset+i;
            expected[4u*(a&~1u)+(a&1u)]=input[32+i];
        }
        move_span(0x80020,0xa0000+offset,slot,pass,0);
        CHECK(!memcmp(planes,expected,sizeof(expected)));
    }
    /* Read and write through the video aperture, checking physical bytes.
       A0 selects the plane. Crossing each pair consumes eight physical bytes. */
    {
        static IU8 copy_image[4 * 65536];
        static IU8 copy_marks[65536];
        setVideovideo_copy(copy_marks);
        setVideov7_bank_vid_copy_off(0);
        setMarkPointers(2);
        unsigned misses[2] = {0, 0};
        setVideochain(CHAIN_2); setReadPointers(READ_MODE_0);
        for (flag=0; flag<2; ++flag)
        for (parity=0; parity<2; ++parity)
        for (slot=0; slot<2; ++slot)
        for (unsigned lane=0; lane<=2u; ++lane)
        for (unsigned count=0; count<=8; ++count) {
            pass=count<<lane;
            IU32 source=0x1c0u+slot;
            offset=0x108u+parity;
            memset(copy_image, 0x5a, sizeof(copy_image));
            memset(planes, 0x5a, sizeof(copy_image));
            for (i=0; i<pass; ++i) {
                IU32 dst=flag ? offset-i : offset+i;
                IU32 cell=flag ? 0x1c0u+slot-i : 0x1c0u+slot+i;
                IU32 from=(cell/2u)*8u+cell%2u;
                copy_image[from]=planes[from]=(IU8)(0x30u+i);
                copy_image[4u*(dst&~1u)+(dst&1u)]=copy_image[from];
            }
            memset(copy_marks,0,sizeof(copy_marks));
            setVideodirty_total(0); setVideodirty_low(0x80001); setVideodirty_high(-1);
            move_span(0xa0000+source,0xa0000+offset,lane,count,flag);
            for (i=0;i<sizeof(copy_marks);++i) {
                IU32 start = flag ? offset + 1 - pass : offset;
                CHECK(copy_marks[i] == (pass && i >= start/4 && i <= (start+pass-1)/4));
            }
            CHECK(getVideodirty_total()==pass);
            if (memcmp(planes,copy_image,sizeof(copy_image))) ++misses[flag];
        }
        fprintf(stderr,"CHAIN2 video copies: forward=%u backward=%u mismatches\n",misses[0],misses[1]);
        CHECK(!misses[0] && !misses[1]);
        setMarkPointers(0);
    }
    /* CCPU moves use guest RAM addresses, not descending native pointers. */
    for (parity = 0; parity < 2; ++parity) {
        for (i = 0; i < sizeof(input); ++i) input[i] = (IU8)(0x31u + i);
        memset(planes, 0x5a, sizeof(expected));
        c_ev_write_ptr = chain2_evid[4];
        offset = 0x100u + parity;
        Sas.Sas_stores(0x80000, input, sizeof(input));
        Sas.Sas_move_words_forward(0x80020, 0xa0000 + offset, 4);
        for (i = 0; i < 8; ++i) {
            IU32 address = offset + i;
            IU8 actual = planes[4u * (address & ~1u) + (address & 1u)];
            if (actual != input[32+i])
                fprintf(stderr, "copy RAM word move parity=%u byte=%u expected=%02x actual=%02x\n", parity, i, input[32+i], actual);
            CHECK(actual == input[32+i]);
        }
    }
    /* Independent physical-plane oracle for the registered byte/word Copy fills. */
    for (parity = 0; parity < 2; ++parity)
    for (slot = 0; slot < 2; ++slot) {
        IU32 width = 1u << slot;
        memset(planes, 0x5a, sizeof(expected));
        r1 = (IUH)Gdp; r2 = 0x100u + parity; r3 = 0x11111111u; r4 = 8u / width;
        if (slot == 0) Sas.Sas_fills(0xa0100u + parity, 0x11, 8);
        else Sas.Sas_fillsw(0xa0100u + parity, 0x1111, 4);
        for (i = 0; i < 8; ++i) {
            IU32 address = 0x100u + parity + i;
            if (planes[4u * (address & ~1u) + (address & 1u)] != (IU8)(0x11111111u >> ((i % width) * 8u)))
                fprintf(stderr, "copy fill parity=%u width=%u byte=%u actual=%02x\n", parity, width, i, planes[4u * (address & ~1u) + (address & 1u)]);
            CHECK(planes[4u * (address & ~1u) + (address & 1u)] ==
                (IU8)(0x11111111u >> ((i % width) * 8u)));
        }
    }
    /* SoftPC 19a68782: verify the complete plane, including untouched bytes,
       so odd heads and short tails cannot silently corrupt adjacent cells. */
    {
        const IU32 starts[] = {0x101, 0x100, 0x103, 0x107, 0x3fff, 0xffe1};
        const IU32 values[] = {0x44332211u, 0x89abcdefu, 0, 0xffffffffu};
        const IU32 counts[] = {1, 2, 7, 0};
        IU32 start, value, count;
        memset(planes, 0x5a, sizeof(expected));
        memset(expected, 0x5a, sizeof(expected));
        r1=(IUH)Gdp; r2=0x101; r3=0x1234; r4=0;
        Sas.Sas_fills(0xa0101, 0x34, 0);
        /* Zero-length CCPU fills stop at SAS, before EVID dispatch. */
        Sas.Sas_fillsw(0xa0101, 0x1234, 0);
        CHECK(memcmp(planes, expected, sizeof(expected)) == 0);
        for (start = 0; start < sizeof(starts)/sizeof(starts[0]); ++start)
        for (value = 0; value < sizeof(values)/sizeof(values[0]); ++value)
        for (count = 0; count < sizeof(counts)/sizeof(counts[0]); ++count) {
            memset(planes, 0x5a, sizeof(expected));
            memset(expected, 0x5a, sizeof(expected));
            for (i = 0; i < counts[count] * 4u; ++i) {
                IU32 address = starts[start] + i;
                expected[4u * (address & ~1u) + (address & 1u)] =
                    (IU8)(values[value] >> ((i % 4u) * 8u));
            }
            r1=(IUH)Gdp; r2=starts[start]; r3=values[value]; r4=counts[count];
            Sas.Sas_fillsdw(0xa0000 + starts[start], values[value], counts[count]);
            CHECK(memcmp(planes, expected, sizeof(expected)) == 0);
        }
    }
    for (i = 0; i < sizeof(input); ++i) input[i] = (IU8)(i * 17u + 0x35u);

    /* Compare compound entries with byte transactions over the entire aperture.
       For Copy, derive the physical plane independently of every writer. */
    {
        static IU8 image[4 * 65536], marks[65536], bitmap[65536];
        static const IU32 bases[] = {0x100, 0x3fe0, 0x7fe0, 0xbfe0, 0xffd0};
        unsigned group, width, count, bytes, bank, j;
        unsigned bad = 0, dirty = 0, cases = 0;
        static const IU32 patterns[] = {0x89abcdefu, 0x89ab00efu, 0x89abffefu};
        unsigned variant;
        setVideovideo_copy(marks);
        c_ev_write_ptr=chain2_evid[4];setMarkPointers(2);setVideov7_bank_vid_copy_off(0);
        for (parity=0; parity<4; ++parity)
        for (slot=0; slot<6; ++slot) {
            offset=0x100+parity;
            memset(planes,0x5a,sizeof(image));memcpy(image,planes,sizeof(image));
            memset(marks,0,sizeof(marks));memset(bitmap,0,sizeof(bitmap));
            setVideodirty_total(0);setVideodirty_low(0x80001);setVideodirty_high(-1);
            switch(slot) {
            case 0: Sas.Sas_fills(0xa0000+offset,0x78,0); break;
            case 1: Sas.Sas_fillsw(0xa0000+offset,0x5678,0); break;
            case 2: Sas.Sas_fillsdw(0xa0000+offset,0x12345678u,0); break;
            default: move_span(0x80020,0xa0000+offset,slot-3,0,0); break;
            }
            CHECK(getVideodirty_total()==0 && getVideodirty_low()==0x80001 && getVideodirty_high()==-1);
            CHECK(!memcmp(planes,image,sizeof(image)) && !memcmp(marks,bitmap,sizeof(bitmap)));
        }
        fprintf(stderr,"zero byte spans=24\n");
        for (group = 0; group < 5; ++group)
        for (mode = 0; mode < 5; ++mode)
        for (parity = 0; parity < 4; ++parity)
        for (slot = 0; slot < 6; ++slot)
        /* Mode 1 WORD write/fill must depend only on latches, even with a different high byte. */
        for (variant = 0; variant < (mode == 1 && (slot == 1 || slot == 4) ? 3u : 1u); ++variant)
        for (count = 1; count <= (slot < 3 ? 1 : 9); ++count) {
            const IU32 pattern = patterns[variant];
            width = 1u << (slot % 3);
            bytes = count * width;
            offset = bases[group] + parity;
            rule_mode=mode; rule_parity=parity; rule_slot=slot;
            c_ev_write_ptr = chain2_evid[mode];
            setMarkPointers(0);
            /* Mode 3 needs set/reset bits enabled to expose a truncated input. */
            setVideosr_masked_val(mode == 3 ? 0xffffffffu : 0);
            setVideolatches(mode == 1 ? 0xd4c3b2a1u : 0);
            memset(mode == 1 || mode == 4 ? image : planes, 0x5a, sizeof(image));
            for (i = 0; i < bytes; ++i) {
                IU32 a = offset+i;
                IU8 data = (IU8)(pattern >> (8 * (i % width)));
                if (mode == 1 || mode == 4)
                    image[4u * (a & ~1u) + (a & 1u)] = mode == 1 ? 0xa1 : data;
                else {
                    r1=(IUH)Gdp; r2=a; r3=data;
                    c_ev_write_ptr.b_write(a, data);
                }
            }
            if (mode != 1 && mode != 4) memcpy(image, planes, sizeof(image));
            memset(planes, 0x5a, sizeof(image));
            bank = group & 1 ? 0x4000 : 0;
            setMarkPointers(2);
            setVideov7_bank_vid_copy_off(bank);
            memset(marks,0,sizeof(marks));
            memset(bitmap,0,sizeof(bitmap));
            for (j=0; j<bytes; ++j) bitmap[bank+(offset+j)/4]=1;
            setVideodirty_total(0); setVideodirty_low(0x80001); setVideodirty_high(-1);
            r1=(IUH)Gdp; r2=offset; r3=pattern; r4=count;
            switch(slot) {
            case 0: c_ev_write_ptr.b_write(offset,(IU8)pattern); break;
            case 1: c_ev_write_ptr.w_write(offset,(IU16)pattern); break;
            case 2: Sas.Sas_storedw(0xa0000+offset,pattern); break;
            case 3: Sas.Sas_fills(0xa0000+offset,(IU8)pattern,count); break;
            case 4: Sas.Sas_fillsw(0xa0000+offset,(IU16)pattern,count); break;
            case 5: Sas.Sas_fillsdw(0xa0000+offset,pattern,count); break;
            }
            if (mode == 1) CHECK(getVideolatches() == 0xd4c3b2a1u);
            ++cases;
            if (memcmp(planes,image,sizeof(image))) {
                if (++bad<5) fprintf(stderr,"VRAM mode=%u offset=%x slot=%u count=%u\n",mode,offset,slot,count);
            }
            if (memcmp(marks,bitmap,sizeof(bitmap)) || getVideodirty_low()!=bank+offset/4 ||
                getVideodirty_high()!=bank+(offset+bytes-1)/4 || getVideodirty_total()!=bytes) {
                if (++dirty<5) fprintf(stderr,"MARK mode=%u offset=%x slot=%u count=%u lo=%x hi=%x total=%u\n",
                    mode,offset,slot,count,getVideodirty_low(),getVideodirty_high(),getVideodirty_total());
            }
        }

        {
            /* Check physical dirty cells for SAS transfers in both orders. */
            unsigned failed = 0, total = 0, backward;
            memset(image,0x5a,sizeof(image));
            Sas.Sas_stores(0x80000,input,sizeof(input));
            for (backward = 0; backward < 2; ++backward)
            for (mode = 0; mode < 4; ++mode)
            for (parity = 0; parity < 4; ++parity)
            for (slot = 0; slot < 3; ++slot)
            for (count = 1; count <= 8; ++count) {
                offset = 0x100 + parity;
                bytes = count << slot;
                c_ev_write_ptr = chain2_evid[mode];
                setMarkPointers(2);
                setVideov7_bank_vid_copy_off(0);
                memset(marks,0,sizeof(marks));
                memset(planes,0x5a,sizeof(image));
                setVideodirty_total(0); setVideodirty_low(0x80001); setVideodirty_high(-1);
                move_span(0x80020,0xa0000+offset,slot,count,backward);
                ++total;
                /* A single dirty mark owns 16 bytes. Compare complete unchanged
                 * blocks and inspect the individual marks only on differences. */
                for (j = 0; j < sizeof(image); j += 256) {
                    if (!memcmp(planes+j,image+j,256)) continue;
                    for (i = j; i < j+256; i += 16)
                        if (!marks[i/16] && memcmp(planes+i,image+i,16)) break;
                    if (i != j+256) break;
                }
                if (getVideodirty_total()!=bytes || j != sizeof(image)) {
                    if (++failed < 5) fprintf(stderr,"MOVE mode=%u offset=%x slot=%u bytes=%u got=%u\n",mode,offset,slot,bytes,getVideodirty_total());
                }
            }
            fprintf(stderr,"MOVES cases=%u failed=%u\n",total,failed);
            CHECK(total == 768 && failed == 0);
        }
        setVideosr_masked_val(0);
        setVideov7_bank_vid_copy_off(0);
        setMarkPointers(0);
        fprintf(stderr,"CVID spans=%u VRAM=%u dirty=%u\n",cases,bad,dirty);
        CHECK(bad==0 && dirty==0);
    }
    for (mode = 0; mode < 5; ++mode)
    for (parity = 0; parity < 4; ++parity) {
        offset = 0x100u + parity;
        c_ev_write_ptr = chain2_evid[mode];
        /* Exercise the selected CCPU routes. Backward bulk entries are not
           used by CCPU; their table bindings remain checked above. */
        for (slot = 0; slot < 9; ++slot)
        for (pass = 0; pass < 2; ++pass) {
            rule_mode=mode; rule_parity=parity; rule_slot=slot; rule_flag=1;
            for (i = 0; i < sizeof(expected); ++i)
                planes[i] = (IU8)(i * 37u + (i >> 3));
            Sas.Sas_stores(0x80000, input, sizeof(input));
            switch (slot) {
            case 0: Sas.Sas_store(0xa0000 + offset, 0xa5); break;
            case 1: Sas.Sas_storew(0xa0000 + offset, 0xa5); break;
            case 2: Sas.Sas_storedw(0xa0000 + offset, 0xa5); break;
            case 3: Sas.Sas_fills(0xa0000 + offset, 0xa5, 4); break;
            case 4: Sas.Sas_fillsw(0xa0000 + offset, 0xa5, 4); break;
            case 5: Sas.Sas_fillsdw(0xa0000 + offset, 0xa5, 4); break;
            case 6: Sas.Sas_move_bytes_forward(0x80020, 0xa0000 + offset, 4); break;
            case 7: Sas.Sas_move_words_forward(0x80020, 0xa0000 + offset, 4); break;
            case 8: Sas.Sas_move_doubles_forward(0x80020, 0xa0000 + offset, 4); break;
            }
            r1 = (IUH)Gdp; r2 = 0x500; r3 = 0x69;
            c_ev_write_ptr.b_write(0x500, 0x69);
            if (!pass) memcpy(expected, planes, sizeof(expected));
            else CHECK(memcmp(expected, planes, sizeof(expected)) == 0);
        }
    }
    for (i = 0; i < sizeof(expected); ++i)
        planes[i] = (IU8)(i * 37u + (i >> 3));
    for (mode = 0; mode < 2; ++mode)
    for (parity = 0; parity < 4; ++parity)
    for (slot = 0; slot < 4; ++slot)
    for (flag = 0; flag < 1; ++flag) {
        EVID_READ_POINTERS reader = mode ? read_mode1_evid[1] : read_mode0_evid[1];
        rule_mode=mode; rule_parity=parity; rule_slot=slot; rule_flag=flag;
        IU32 first_value = 0;
        offset = 0x100u + parity;
        for (pass = 0; pass < 2; ++pass) {
            memset(output, 0xcc, sizeof(output));
            r1 = (IUH)Gdp; r2 = (IUH)(output + 24u);
            r3 = offset; r4 = 4; r5 = flag;
            switch (slot) {
            case 0: reader.b_read(offset); break;
            case 1: reader.w_read(offset); break;
            case 2:
                setVideochain(CHAIN_2); setReadPointers(mode ? READ_MODE_1 : READ_MODE_0);
                r2 = Sas.Sas_dw_at(0xa0000 + offset); break;
            case 3:
                setVideochain(CHAIN_2); setReadPointers(mode ? READ_MODE_1 : READ_MODE_0);
                Sas.Sas_loads(0xa0000 + offset, output + 24u, 4); break;
            }
            if (!pass) {
                first_value = (IU32)r2;
                memcpy(first, output, sizeof(first));
            } else {
                if (slot < 3 && first_value != (IU32)r2) {
                    char message[256]; DWORD count;
                    int length=wsprintfA(message,"read replay mode=%u parity=%u slot=%u flag=%u first=%08x second=%08x\r\n",mode,parity,slot,flag,first_value,(IU32)r2);
                    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),message,(DWORD)length,&count,NULL);
                }
                if (slot < 3) CHECK(first_value == (IU32)r2);
                CHECK(memcmp(first, output, sizeof(first)) == 0);
            }
            for (i = 0; i < 8; ++i) {
                CHECK(output[i] == 0xcc);
                CHECK(output[sizeof(output) - 1u - i] == 0xcc);
            }
        }
    }
    c_ev_write_ptr = saved;
    return 0;
}

/* Last check in this process. Back both BIOS text apertures with test RAM
   so an incorrect choice is visible independently of the plane handlers. */
static int check_text_aperture(void)
{
    extern void c_setAX(IU16), c_setBX(IU16), c_setCX(IU16), c_setDX(IU16);
    extern IU16 c_getAX(void), int10_seg;
    extern void vd_read_attrib_char(void), vd_write_char_attrib(void), vd_write_char(void);
    extern void vd_scroll_up(void), vd_scroll_down(void), vd_write_teletype(void);
    extern void io_init(void), c_sas_connect_memory(IU32, IU32, SAS_MEM_TYPE);
    extern IU32 video_pc_low_regen, video_pc_high_regen, gvi_pc_low_regen;
    const IU32 mono = 0xb0000, colour = 0xb8000;
    unsigned wide, down;
    io_init();
    c_sas_connect_memory(mono, 0xbffff, SAS_RAM);
    setVideochain(UNCHAINED);
    EGA_CPU.chain = UNCHAINED;
    video_pc_low_regen = colour;
    video_pc_high_regen = 0xbffff;
    gvi_pc_low_regen = colour;
    Sas.Sas_storew(0x42, int10_seg);
    Sas.Sas_store(0x449, 7);  /* caller selects monochrome in the BIOS data area */
    Sas.Sas_storew(0x44a, 80);
    Sas.Sas_storew(0x44c, 4096);
    Sas.Sas_storew(0x44e, 0);
    Sas.Sas_storew(0x450, 0);
    Sas.Sas_store(0x462, 0);
    Sas.Sas_store(0x484, 24);
    Sas.Sas_storew(mono, 0x1731);
    Sas.Sas_storew(colour, 0x2832);
    c_setBX(0); c_setAX(0x800); vd_read_attrib_char();
    CHECK(c_getAX() == 0x1731);
    c_setBX(0x53); c_setCX(1); c_setAX(0x945); vd_write_char_attrib();
    CHECK(Sas.Sas_w_at(mono) == 0x5345);
    c_setCX(1); c_setAX(0xa46); vd_write_char();
    CHECK(Sas.Sas_w_at(mono) == 0x5346);
    for (wide=0; wide<2; ++wide)
    for (down=0; down<2; ++down) {
        Sas.Sas_storew(mono, 0x1731);
        c_setBX(0x5300); c_setCX(0); c_setDX(wide ? 79 : 1);
        c_setAX(down ? 0x700 : 0x600);
        if (down) vd_scroll_down(); else vd_scroll_up();
        CHECK(Sas.Sas_w_at(mono) == 0x5320);
    }
    c_setBX(0); c_setAX(0xe51); vd_write_teletype();
    CHECK(Sas.Sas_w_at(mono) == 0x5351);
    Sas.Sas_storew(0x450, 0x1800);
    Sas.Sas_storew(mono + 3840, 0x5731);
    Sas.Sas_storew(colour + 3840, 0x3832);
    c_setAX(0xe0a); vd_write_teletype();
    CHECK(Sas.Sas_w_at(mono + 3840) == 0x5720);
    Sas.Sas_storew(0x44e, 0x7ffe);
    c_setBX(0x5300); c_setCX(0); c_setDX(79); c_setAX(0x600); vd_scroll_up();
    CHECK(Sas.Sas_w_at(colour - 2) == 0x5320);
    CHECK(Sas.Sas_w_at(colour) == 0x2832);
    return 0;
}

static int check_inport(void)
{
    half_word value;
    unsigned reg;
    io_define_inb(MOUSE_ADAPTOR, mouse_inb);
    io_define_outb(MOUSE_ADAPTOR, mouse_outb);
    for (reg = MOUSE_PORT_START; reg <= MOUSE_PORT_END; ++reg)
        io_connect_port(reg, MOUSE_ADAPTOR, IO_READ_WRITE);
    inb(MOUSE_PORT_2, &value);
    CHECK(value == 0xde);
    inb(MOUSE_PORT_2, &value);
    CHECK(value == 0x10);
    inb(MOUSE_PORT_0, &value);
    CHECK(value == IO_EMPTY_PORT_BYTE_VALUE);
    for (reg = 0; reg < 8; ++reg) {
        outb(MOUSE_PORT_0, reg);
        value = 0x5a;
        inb(MOUSE_PORT_1, &value);
        CHECK(value == (reg >= 3 && reg <= 6 ? IO_EMPTY_PORT_BYTE_VALUE : 0));
    }
    inb(MOUSE_PORT_3, &value);
    CHECK(value == IO_EMPTY_PORT_BYTE_VALUE);
    return 0;
}

int main(void)
{
    static const IUH values[]={0,0x5a,0x80000000,0xffffffff};
    unsigned i,test;
    HANDLE thread;
    DWORD written;
    CHECK(cvidc_sas_fixture_begin());
    read_pointers = Glue_reads;
    CHECK(sizeof(struct VideoVector)==81*sizeof(void*));
    CHECK(setup_global_data_ptr()!=0);
    memset(Gdp,0,65536);
    setup_vga_globals();
    CHECK(Cpu.Private && Cpu.Private->SetCPL);
    CHECK(Sas.Sas_overwrite_memory==c_sas_overwrite_memory);
    CHECK(Cpu.ClearHwInt==0);
    CHECK(Cpu.SetSTATUS!=0);
    {
        ISM32 cpl, saved = c_getCPL();
        IUH flags;
        IU8 iopl;
        for (cpl = 0; cpl < 4; ++cpl) {
            Cpu.Private->SetCPL(cpl);
            for (iopl = 0; iopl < 4; ++iopl) {
                for (flags = 0; flags < 65536; ++flags) {
                    Cpu.SetIOPL(iopl);
                    Cpu.SetIF(!(flags & 0x200));
                    Cpu.SetSTATUS((IU16)flags);
                    CHECK(Cpu.GetSTATUS() == ((flags & 0x7fd5) | 2));
                }
            }
            CHECK(c_getCPL() == cpl);
        }
        Cpu.Private->SetCPL(saved);
    }
    Cpu.SetSTATUS(0x7fd5);
    CHECK(Cpu.GetNT()==1 && Cpu.GetIOPL()==3 && Cpu.GetOF()==1 &&
          Cpu.GetDF()==1 && Cpu.GetIF()==1 && Cpu.GetTF()==1 &&
          Cpu.GetSF()==1 && Cpu.GetZF()==1 && Cpu.GetAF()==1 &&
          Cpu.GetPF()==1 && Cpu.GetCF()==1);
    Cpu.SetSTATUS(0);
    CHECK(Cpu.GetNT()==0 && Cpu.GetIOPL()==0 && Cpu.GetOF()==0 &&
          Cpu.GetDF()==0 && Cpu.GetIF()==0 && Cpu.GetTF()==0 &&
          Cpu.GetSF()==0 && Cpu.GetZF()==0 && Cpu.GetAF()==0 &&
          Cpu.GetPF()==0 && Cpu.GetCF()==0);
    CHECK(Cpu.Private->GetCpuState==0 && Cpu.Private->SetCpuState==0);
    CHECK(Video.GetVideolatches==C_Video.GetVideolatches);
    CHECK(Video.SetVideolatches==C_Video.SetVideolatches);
    CHECK(Video.setReadPointers==0 && Video.setWritePointers==0 && Video.setMarkPointers==0);
    CHECK(Cpu.GetJumpCalibrateVal()==0 && Cpu.GetJumpInitialVal()==100);
    {
        extern ULONG qevJumpRestart;
        struct CpuPrivateVector *saved_private = Cpu.Private;
        CHECK(Cpu.SetJumpInitialVal == 0);
        qevJumpRestart = 73;
        Cpu.Private = 0;
        Sas.Sas_overwrite_memory = 0;
        memset(&Video, 0, sizeof(Video));
        setup_vga_globals();
        CHECK(memcmp(&Video, &C_Video, sizeof(Video)) == 0);
        CHECK(Cpu.Private == saved_private && Cpu.Private->SetCPL);
        CHECK(Sas.Sas_overwrite_memory==c_sas_overwrite_memory);
        CHECK(Cpu.GetJumpCalibrateVal()==0 && Cpu.GetJumpInitialVal()==73);
        qevJumpRestart = 100;
    }
    for(i=0;i<32;i++) *scratch[i]=100+i;
    for(test=0;test<sizeof(values)/sizeof(values[0]);test++) {
#include "cvidc_accessor_cases.inc"
    }
    memset(Gdp,0,65536); setup_vga_globals();
    CHECK(check_chain2_marks()==0);
    memset(Gdp,0,65536); setup_vga_globals();
    /* Exercise every original C-VID table-selection family.  The fixture
     * verifies publication only; executing selected EGA memory routines is
     * the selected video package's S23 guest-workload responsibility. */
    Video.SetVideolatches(0x12345678); CHECK(Video.GetVideolatches()==0x12345678);
    for(i=UNCHAINED;i<=CHAIN_4;i++) {
        setVideochain(i);
        setReadPointers(READ_MODE_0); CHECK_READ_SELECTION(); CHECK_READ_TABLE(&read_mode0_evid[i]);
        setReadPointers(READ_MODE_1); CHECK_READ_SELECTION(); CHECK_READ_TABLE(&read_mode1_evid[i]);
    }
    setReadPointers(DISABLED_RAM); CHECK_READ_SELECTION(); CHECK_READ_TABLE(&ram_dsbld_read_evid);
    setReadPointers(SIMPLE_READ); CHECK_READ_SELECTION(); CHECK_READ_TABLE(&simple_read_evid);
    {
        EVID_MARK_POINTERS *marks[]={&simple_mark_evid,&cga_mark_evid,
            &unchained_mark_evid,&chain4_mark_evid};
        for(i=SIMPLE_MARK;i<=CHAIN_4_MARK;i++) {
            setMarkPointers(i);
            CHECK(getVideomark_byte()==(IHP)marks[i]->b_mark &&
                  getVideomark_word()==(IHP)marks[i]->w_mark &&
                  getVideomark_string()==(IHP)marks[i]->str_mark);
        }
        /* The original switch leaves the last selection intact for an
         * unknown selector. This is not acceptance of invalid chain indexes. */
        setMarkPointers(5);
        CHECK(getVideomark_byte()==(IHP)marks[CHAIN_4_MARK]->b_mark &&
              getVideomark_word()==(IHP)marks[CHAIN_4_MARK]->w_mark &&
              getVideomark_string()==(IHP)marks[CHAIN_4_MARK]->str_mark);
        setReadPointers(SIMPLE_READ); setReadPointers(4);
        CHECK_READ_TABLE(&simple_read_evid);
    }
    setVideodither(1);
    for(i=MODE_0;i<=MODE_3;i++) {
        setVideowrmode(i); setWritePointers(); CHECK_WRITE_SELECTION(); CHECK_WRITE_TABLE(&dith_evid[i]);
    }
    setVideodither(0);
    for(i=UNCHAINED;i<=CHAIN_4;i+=CHAIN_4) {
        setVideochain(i); setVideorotate(1); setWritePointers(); CHECK_WRITE_SELECTION(); CHECK_WRITE_TABLE(&gricvid_evid);
        setVideorotate(0); setVideowrstate(0);
        for(test=MODE_0;test<=MODE_3;test++) {
            EVID_WRT_POINTERS *table=(i==UNCHAINED?unchained_evid:chain4_evid);
            static const unsigned offsets[]={0,12,13,17};
            setVideowrmode(test); setWritePointers(); CHECK_WRITE_SELECTION(); CHECK_WRITE_TABLE(&table[offsets[test]]);
        }
    }
    setVideochain(CHAIN_2);
    for(i=MODE_0;i<=MODE_3;i++) {
        setVideowrmode(i); setWritePointers(); CHECK_WRITE_SELECTION(); CHECK_WRITE_TABLE(&chain2_evid[i]);
    }
    setVideochain(SIMPLE_WRITES); setWritePointers(); CHECK_WRITE_SELECTION(); CHECK_WRITE_TABLE(&simple_evid);
    /* Original table contract for each write state; these offsets identify
     * generated providers, not just non-null pointers. */
    {
        static const unsigned mode0_index[32]={
            0,1,2,3,2,3,2,3,0,1,2,3,2,3,2,3,
            8,9,10,11,10,11,6,7,8,9,10,11,10,11,10,11};
        static const unsigned mode23_index[16]={0,1,2,3,2,3,2,3,0,1,2,3,2,3,2,3};
        unsigned chain,mode,state,index;
        setVideodither(0); setVideorotate(0);
        for(chain=UNCHAINED;chain<=CHAIN_4;chain+=CHAIN_4) {
            EVID_WRT_POINTERS *table=(chain==UNCHAINED?unchained_evid:chain4_evid);
            setVideochain((IU8)chain);
            for(mode=MODE_0;mode<=MODE_3;mode++) {
                setVideowrmode((IU8)mode);
                for(state=0;state<32;state++) {
                    setVideowrstate((IU8)state); setWritePointers();
                    index=mode==0?mode0_index[state]:mode==1?12:
                        (mode==2?13:17)+mode23_index[state&15];
                    CHECK_WRITE_TABLE(&table[index]);
                }
            }
        }
        setVideochain(SIMPLE_WRITES); setWritePointers();
        CHECK(c_ev_write_ptr.b_write!=chain2_evid[0].b_write);
    }
    /* Execute original generated simple byte routines through the real glue.
     * The guarded local buffer is the fixture's screen memory; the trace ring
     * mirrors the generated runtime precondition without touching guest media. */
    {
        IU8 memory[258]; IUH trace[8]; IU32 saved_base=gvi_pc_low_regen;
        memset(memory,0xa5,sizeof(memory)); memset(trace,0,sizeof(trace));
        ((IUH *)Gdp)[2]=(IUH)&trace[0];
        ((IUH *)Gdp)[3]=(IUH)&trace[0];
        ((IUH *)Gdp)[4]=(IUH)&trace[7];
        setVideoscreen_ptr(memory+1); setVideodirty_total(0);
        gvi_pc_low_regen=0xa0000;
        setVideodither(0); setVideochain(SIMPLE_WRITES); setWritePointers();
        setReadPointers(SIMPLE_READ);
        for(i=0;i<256;i++) {
            write_byte_ev_glue(0xa0000+i,(IU8)i);
            CHECK(memory[i+1]==(IU8)i);
            CHECK((read_byte_ev_glue(0xa0000+i)&0xff)==i);
            CHECK(memory[0]==0xa5 && memory[257]==0xa5);
        }
        CHECK(getVideodirty_total()==256);
        CHECK(trace[0]==2139 && trace[1]==2115);
        /* Both aligned and unaligned offsets exercise the generated byte
         * decomposition and little-endian composition. */
        for(i=0;i<253;i++) {
            IU32 value=0x80f17b00u+i;
            write_word_ev_glue(0xa0000+i,(IU16)value);
            CHECK(memory[i+1]==(IU8)value && memory[i+2]==(IU8)(value>>8));
            CHECK((read_word_ev_glue(0xa0000+i)&0xffff)==(value&0xffff));
            Sas.Sas_storedw(0xa0000+i,value);
            CHECK(memory[i+1]==(IU8)value && memory[i+2]==(IU8)(value>>8) &&
                  memory[i+3]==(IU8)(value>>16) && memory[i+4]==(IU8)(value>>24));
            CHECK(Sas.Sas_dw_at(0xa0000+i)==value);
            /* Exercise CHAIN4 through the same product DWORD path as SIMPLE. */
            setVideorplane(memory+1);
            setVideochain(CHAIN_4); setReadPointers(READ_MODE_0);
            CHECK(Sas.Sas_dw_at(0xa0000+i)==value);
            setVideochain(SIMPLE_WRITES); setReadPointers(SIMPLE_READ);
            CHECK(memory[0]==0xa5 && memory[257]==0xa5);
        }
        gvi_pc_low_regen=saved_base;
    }
    {
        static IU8 planes[4 * 65536];
        IUH trace[64];
        memset(trace,0,sizeof(trace));
        ((IUH *)Gdp)[2]=(IUH)trace;
        ((IUH *)Gdp)[3]=(IUH)trace;
        ((IUH *)Gdp)[4]=(IUH)&trace[63];
        gvi_pc_low_regen=0xa0000;
        setVideorplane(planes); setVideowplane(planes);
        setVideoread_shift_count(0); setMarkPointers(0);
        setVideosr_lookup(sr_lookup);
        setVideodata_and_mask(0xffffffffu);
        setVideoplane_enable(15); setVideoplane_enable_mask(0xffffffffu);
        setVideobit_prot_mask(0xffffffffu);
        __try { CHECK(check_mask_transitions(planes)==0); }
        __except(report_rule_exception(GetExceptionInformation())) { return 1; }
        __try { CHECK(check_chain2_rules(planes)==0); }
        __except(report_rule_exception(GetExceptionInformation())) { return 1; }
        __try { CHECK(check_chain4_reads(planes)==0); }
        __except(report_rule_exception(GetExceptionInformation())) { return 1; }
        __try { CHECK(check_chain4_mode2_writes(planes)==0); }
        __except(report_rule_exception(GetExceptionInformation())) { return 1; }
        CHECK(cvidc_bios_store_checks(planes)==0);
        CHECK(cvidc_bios_pixel_checks(planes)==0);
        CHECK(cvidc_cursor_checks()==0);
        CHECK(cvidc_vga_select_checks()==0);
        CHECK(cvidc_v7_pointer_checks()==0);
    }
    CHECK(check_original_accessors()==0);
    memset(Gdp,0,65536); setup_vga_globals();
    /* Negative control: the original generated setter reproduces the
     * shared-scratch clobber; the newly selected direct setter must not. */
    r21=121;
    C_Video.SetVideodirty_total(1000000);
    CHECK(r21!=121);
    for(i=0;i<32;i++) *scratch[i]=100+i;
    thread=CreateThread(NULL,0,refresh,NULL,0,NULL); CHECK(thread!=NULL);
    for(test=0;test<100000;test++) for(i=0;i<32;i++) CHECK(*scratch[i]==100+i);
    CHECK(WaitForSingleObject(thread,10000)==WAIT_OBJECT_0); CloseHandle(thread);
    CHECK(getVideodirty_total()==1000000);
    for(i=0;i<32;i++) CHECK(*scratch[i]==100+i);
    CHECK(check_text_aperture()==0);
    CHECK(check_inport()==0);
    CHECK(cvidc_gc8_ports()==0);
    CHECK(check_cursor_erase()==0);
    { const char message[]="PASS original C-VID setup: 38 pairs x 4 values, 81 slots, exact read/write/mark selection, 256 write-state cases, 256 simple byte and 253 unaligned word/dword read/write cases with guards, CHAIN2 physical addresses/GC per-plane compare/CCPU SAS loads and moves and fills/subsequent activation, unknown read/mark selectors, negative control, concurrent scratch preservation\r\n";
      WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),message,sizeof(message)-1,&written,NULL); }
    cvidc_sas_fixture_end();
    return 0;
}
