#pragma once
#include "vdm_protocol.h"
#include <stdint.h>
typedef struct common_frontend_location {
    uint64_t vm, incarnation;
} common_frontend_location;
enum frontend_notice {
    FE_NOTICE_DETACHED=1, FE_NOTICE_QUIESCED, FE_NOTICE_RESTORED,
    FE_NOTICE_READY, FE_NOTICE_CLOSE, FE_NOTICE_UNREGISTER
};
