#include "compat/xp-abi/nt.h"
#include <string.h>
#define compat_guest_fs_product_path_w compat_wow_test_path
#include "registry_store.h"
#include "compat/wow/wow_registry.c"

void compat_wow_test_seed_keyboard(PCSTR text)
{
    static compat_wow_test_image image;
    compat_wow_test_seed(&image,text);
}
