/* Read-only 386 page walk used by the test observers. */
#ifndef NTVDM_TEST_CCPU_PAGE_WALK_H
#define NTVDM_TEST_CCPU_PAGE_WALK_H
#include <stdint.h>

typedef int (*ccpu_read_physical)(void *context, uint32_t address, void *data, uint32_t count);

static int ccpu_page_address(ccpu_read_physical read, void *context, uint32_t cr0, uint32_t cr3,
    uint32_t linear, uint32_t *physical, uint32_t *pde, uint32_t *pte)
{
    *pde = 0;
    *pte = 0;
    *physical = linear;
    if (!(cr0 & 0x80000000u)) return 1;
    if (!read(context, (cr3 & 0xfffff000u) + (linear >> 22) * 4u, pde, 4) ||
        !(*pde & 1u) || (*pde & 0x80u)) return 0;
    if (!read(context, (*pde & 0xfffff000u) + ((linear >> 12) & 1023u) * 4u, pte, 4) ||
        !(*pte & 1u)) return 0;
    *physical = (*pte & 0xfffff000u) + (linear & 4095u);
    return 1;
}
#endif
