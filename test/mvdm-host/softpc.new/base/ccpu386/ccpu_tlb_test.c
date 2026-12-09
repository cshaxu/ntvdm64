#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <insignia.h>
#include <host_def.h>
#include <xt.h>
#include <c_main.h>
#include <c_reg.h>
#include <c_tlb.h>
#include <c_page.h>
#include <ccpusas4.h>
#ifdef SPC486
#include <invlpg.h>
#endif

enum {
    directory = 0x4000, table = 0x5000, linear_page = 0x2000,
    present = 1, writable = 2, user = 4, accessed = 0x20, dirty = 0x40,
    update_flags = 4
};
IU32 CCPU_CR[4];
IU32 CCPU_TR[8];
static IU32 tables[2048];

static IU32 *table_word(PHY_ADDR address)
{
    if (address < directory || address >= directory + sizeof(tables) || (address & 3)) {
        fprintf(stderr, "Unexpected page-table address: %lx\n", (unsigned long)address);
        abort();
    }
    return &tables[(address - directory) / sizeof(tables[0])];
}

IU32 phy_r32(PHY_ADDR address) { return *table_word(address); }
void phy_w32(PHY_ADDR address, IU32 value) { *table_word(address) = value; }

void PF(IU16 error, IU16 reason)
{
    fprintf(stderr, "Unexpected CPU page fault: error=%u reason=%u\n", error, reason);
    abort();
}

static void reset_tables(IU32 flags)
{
    memset(tables, 0, sizeof(tables));
    CCPU_CR[CR_PDBR] = directory;
    *table_word(directory) = table | flags;
    *table_word(table + 8) = 0x8000 | flags;
    flush_tlb();
}

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "line %d: %s\n", __LINE__, #expr); return 1; } } while (0)

int main(void)
{
    PHY_ADDR physical = 0;
    reset_tables(present | writable | user);
    CHECK(lin2phy(linear_page, PG_U | PG_R) == 0x8000);
    *table_word(table + 8) = 0x9000 | present | writable | user;
    CHECK(lin2phy(linear_page, PG_U | PG_W) == 0x9000);
    CHECK(lin2phy(linear_page, PG_U | PG_R) == 0x9000);
    CHECK(xtrn2phy(linear_page, PG_U | PG_R, &physical) && physical == 0x9000);
    puts("CCPU_TLB_DUPLICATE_MAPPING_PASS");

    reset_tables(present | writable);
    CHECK(xtrn2phy(linear_page, PG_S | PG_R, &physical) && physical == 0x8000);
    CHECK(lin2phy(linear_page, PG_S | PG_R) == 0x8000);
    *table_word(table + 8) = 0x9000 | present | writable | user;
    *table_word(directory) = 0;
    CHECK(xtrn2phy(linear_page, PG_S | PG_R, &physical) && physical == 0x8000);
    CHECK(!xtrn2phy(linear_page, PG_U | PG_R, &physical));
    *table_word(directory) = table | present | writable;
    CHECK(xtrn2phy(linear_page, PG_S | PG_W, &physical) && physical == 0x9000);
    CHECK(!xtrn2phy(linear_page + 0x1000, PG_S | PG_R, &physical));
    puts("CCPU_TLB_MONITOR_CACHE_PASS");

    reset_tables(present | writable);
    CHECK(xtrn2phy(linear_page + 0x123, PG_S | PG_W, &physical) && physical == 0x8123);
    CHECK(*table_word(directory) == (table | present | writable));
    CHECK(*table_word(table + 8) == (0x8000 | present | writable));
    CHECK(xtrn2phy(linear_page + 0x123, PG_S | PG_W | update_flags, &physical) && physical == 0x8123);
    CHECK(*table_word(directory) == (table | present | writable | accessed));
    CHECK(*table_word(table + 8) == (0x8000 | present | writable | accessed | dirty));
    puts("CCPU_TLB_PAGE_FLAGS_PASS");
#ifdef SPC486
    reset_tables(present | user | dirty);
    SET_WP(0);
    CHECK(xtrn2phy(linear_page, PG_S | PG_W, &physical) && physical == 0x8000);
    SET_WP(1);
    CHECK(!xtrn2phy(linear_page, PG_S | PG_W, &physical));
    flush_tlb();
    CHECK(!xtrn2phy(linear_page, PG_S | PG_W, &physical));
    CHECK(xtrn2phy(linear_page, PG_U | PG_R, &physical) && physical == 0x8000);
    CHECK(!xtrn2phy(linear_page, PG_U | PG_W, &physical));
    SET_WP(0);
    CHECK(xtrn2phy(linear_page, PG_S | PG_W, &physical) && physical == 0x8000);
    puts("CCPU_SPC486_WRITE_PROTECT_PASS");

    reset_tables(present | writable | user);
    *table_word(table + 12) = 0xa000 | present | writable | user;
    CHECK(lin2phy(linear_page, PG_U | PG_R) == 0x8000);
    CHECK(lin2phy(linear_page + 0x1000, PG_U | PG_R) == 0xa000);
    *table_word(table + 8) = 0x9000 | present | writable | user;
    *table_word(table + 12) = 0xb000 | present | writable | user;
    CHECK(lin2phy(linear_page, PG_U | PG_R) == 0x8000);
    INVLPG(linear_page + 0x123);
    CHECK(lin2phy(linear_page, PG_U | PG_R) == 0x9000);
    CHECK(lin2phy(linear_page + 0x1000, PG_U | PG_R) == 0xa000);
    puts("CCPU_SPC486_INVLPG_PASS");
#endif
    return 0;
}
