#include "lib/base/input.h"
#include "lib/types/test_interface.h"
#include "lib/types/os_input_interface.h"

int main(void)
{
    lib_u16 scan = 0;
    lib_u32 key = 0;
    lib_test_assert(base_keyboard_platform_transition(0x1du, LIB_WIN32_KEY_RIGHT_CONTROL, &scan, &key));
    lib_test_assert(key == BASE_KEY_CONTROL && scan == 0x1du);
    return 0;
}
