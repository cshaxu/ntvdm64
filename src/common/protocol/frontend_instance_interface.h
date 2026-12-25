#pragma once
#include "vdm_protocol_interface.h"
#include <stdint.h>
typedef struct common_protocol_frontend_location {
    uint64_t vm, incarnation;
} common_protocol_frontend_location;
enum common_protocol_frontend_notice {
    COMMON_PROTOCOL_FE_NOTICE_DETACHED=1, COMMON_PROTOCOL_FE_NOTICE_QUIESCED, COMMON_PROTOCOL_FE_NOTICE_RESTORED,
    COMMON_PROTOCOL_FE_NOTICE_READY, COMMON_PROTOCOL_FE_NOTICE_CLOSE, COMMON_PROTOCOL_FE_NOTICE_UNREGISTER
};
