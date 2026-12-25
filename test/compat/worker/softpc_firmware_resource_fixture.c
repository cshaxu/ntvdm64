#include "compat/worker/mvdm_firmware_interface.h"
#include <stdio.h>
#include <string.h>

int main(void)
{
    static const unsigned char original[] = { 0x11, 0x22, 0x33, 0x44 };
    unsigned char bytes[sizeof(original)];

    memcpy(bytes, original, sizeof(bytes));
    if (mvdm_softpc_firmware_read_embedded_rom(NULL, bytes, sizeof(bytes)) != 0 ||
        mvdm_softpc_firmware_read_embedded_rom("not-a-product-rom", bytes, sizeof(bytes)) != 0 ||
        mvdm_softpc_firmware_read_embedded_rom("bios1.rom", bytes, sizeof(bytes)) != 0 ||
        memcmp(bytes, original, sizeof(bytes)) != 0) return 1;
    puts("PASS absent firmware and invalid names preserve the output");
    return 0;
}
