#include "kvm/session/session_interface.h"
#include "lib/console-broker/console_interface.h"

int main(void)
{
    return kvm_session_destroy(LIB_NULL) != lib_console_broker_destroy(LIB_NULL);
}
