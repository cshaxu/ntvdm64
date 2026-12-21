/* Real 8237 register and transfer implementation, synthetic SAS RAM only. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "insignia.h"
#include "host_def.h"
#include "xt.h"
#include "sas.h"
#include "dma.h"
#include "ntvdm-exe/session/session.h"
extern void sas_init(PHY_ADDR), sas_term(void), c_cpu_init(void);
extern BOOL ntvdm_dpmi_initialize(void);
extern DWORD VDDRequestDMA(HANDLE, WORD, PVOID, DWORD);
extern int mvdm_softpc_guest_memory_begin(session *);
extern void mvdm_softpc_guest_memory_end(session *);
USHORT SbDmaChannel;
static unsigned refreshes, checks, failures;
void SbGetDMAPosition(void) { ++refreshes; }
#define CHECK(x) do { ++checks; if (!(x)) { ++failures; fprintf(stderr,"DMA FAIL line=%d: %s\n",__LINE__,#x); } } while (0)
static void registers(void)
{
    unsigned sb, channel, count, before, controller, local, port;
    half_word value;
    DMA_ADAPT *a = dmaGetAdaptor();
    for (sb = 0; sb < 4; ++sb)
    for (channel = 0; channel < 8; ++channel)
    for (count = 0; count < 2; ++count) {
        DMA_CNTRL *d;
        SbDmaChannel = (USHORT)sb;
        controller = channel / 4; local = channel % 4; d = &a->controller[controller];
        port = controller ? 0xc0 + local * 4 + count * 2 : local * 2 + count;
        d->current_address[local][0] = d->current_count[local][0] = 0x34;
        d->current_address[local][1] = d->current_count[local][1] = 0x12;
        d->first_last = 0; before = refreshes;
        dma_inb((io_addr)port, &value);
        CHECK(value == 0x34 && refreshes == before + (channel == sb));
        before = refreshes; dma_inb((io_addr)port, &value);
        CHECK(value == 0x12 && refreshes == before);
    }
}
static void transfers(void)
{
    const unsigned offsets[] = {0, 1, 2, 3, 4, 0xfffe, 0xffff};
    unsigned channel, dec, direction, entry, i, lane, size, address, unit;
    DMA_ADAPT *a = dmaGetAdaptor();
    unsigned char buffer[32];
    for (channel = 0; channel < 8; ++channel) {
        if (channel == 4) continue; /* hardware cascade channel */
        size = channel < 4 ? 1 : 2;
        for (dec = 0; dec < 2; ++dec)
        for (direction = DMA_WRITE_TRANSFER; direction <= DMA_READ_TRANSFER; ++direction)
        for (entry = 0; entry < sizeof(offsets)/sizeof(offsets[0]); ++entry) {
            DMA_CNTRL *d = &a->controller[channel / 4]; unsigned local = channel % 4;
            unsigned offset = offsets[entry], before = failures;
            dma_post(); d->mask &= ~(1u << local); a->pages.page[channel] = 2;
            d->mode[local].bits.transfer_type = direction;
            d->mode[local].bits.address_dec = dec;
            d->current_address[local][0] = (IU8)offset; d->current_address[local][1] = (IU8)(offset >> 8);
            d->current_count[local][0] = 3; d->current_count[local][1] = 0;
            memset(buffer, 0xa5, sizeof(buffer));
            for (i = 0; i < 4; ++i) {
                unit = (offset + (dec ? 0u - i : i)) & 0xffff;
                address = 0x20000 + unit * size;
                for (lane = 0; lane < size; ++lane) {
                    sas_PW8(address + lane, (IU8)(0x30 + i * size + lane));
                    if (direction == DMA_WRITE_TRANSFER) buffer[8 + i * size + lane] = (IU8)(0x70 + i * size + lane);
                }
            }
            /* Only the public VDD entry requests descending WORDs. Neither
             * mask state transfers data in XP. A return count alone is not
             * evidence that guest or device bytes actually moved. */
            if (dec && size == 2) {
                CHECK(VDDRequestDMA(NULL, (WORD)channel, buffer + 8, 8) == 0);
                d->mask |= 1u << local;
                (void)VDDRequestDMA(NULL, (WORD)channel, buffer + 8, 8);
                CHECK(d->current_count[local][0] == 3 && d->current_count[local][1] == 0);
                CHECK((d->current_address[local][0] | (d->current_address[local][1] << 8)) == offset);
                for (i = 0; i < 8; ++i) {
                    address = 0x20000 + ((offset - i / 2) & 0xffff) * 2 + i % 2;
                    CHECK(sas_PR8(address) == 0x30 + i);
                    CHECK(buffer[8 + i] == (direction == DMA_WRITE_TRANSFER ? 0x70 + i : 0xa5));
                }
                CHECK(buffer[7] == 0xa5 && buffer[16] == 0xa5);
                continue;
            }
            CHECK(dma_request((half_word)channel, (char *)buffer + 8, 4) == FALSE);
            for (i = 0; i < 4; ++i) {
                unit = (offset + (dec ? 0u - i : i)) & 0xffff;
                address = 0x20000 + unit * size;
                for (lane = 0; lane < size; ++lane) {
                    unsigned actual = direction == DMA_WRITE_TRANSFER ? sas_PR8(address + lane) : buffer[8 + i * size + lane];
                    CHECK(actual == (direction == DMA_WRITE_TRANSFER ? 0x70 : 0x30) + i * size + lane);
                }
            }
            CHECK(buffer[7] == 0xa5 && buffer[8 + 4 * size] == 0xa5);
            CHECK(d->current_count[local][0] == 0xff && d->current_count[local][1] == 0xff);
            unit = (offset + (dec ? 0u - 4 : 4)) & 0xffff;
            CHECK((d->current_address[local][0] | (d->current_address[local][1] << 8)) == unit);
            if (failures != before) fprintf(stderr,"DMA scenario channel=%u dec=%u direction=%u offset=%x\n",channel,dec,direction,offset);
        }
    }
}
int main(void)
{
    session owner;
    if (!ntvdm_dpmi_initialize()) return 2;
    session_initialize(&owner, 1);
    if (!session_activate(&owner) || !session_thread_bind(&owner)) return 2;
    sas_init(0x200000); c_cpu_init();
    if (!mvdm_softpc_guest_memory_begin(&owner)) return 2;
    dma_post(); registers(); transfers();
    mvdm_softpc_guest_memory_end(&owner); sas_term(); session_thread_unbind(&owner); session_dispose_with_reason(&owner,NULL,NULL);
    fprintf(stderr,"DMA_TRANSFER checks=%u failures=%u controllers=2 widths=2 directions=2 wrap=1\n",checks,failures);
    return failures ? 1 : 0;
}
