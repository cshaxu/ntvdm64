/* Product frontend identity. A locator never grants authority: NTSRV also
 * authenticates the owning process/control connection on every operation. */
#ifndef COMMON_FRONTEND_INSTANCE_H
#define COMMON_FRONTEND_INSTANCE_H
#include <stdint.h>
enum frontend_notice {
    FE_NOTICE_DETACHED=1, FE_NOTICE_QUIESCED, FE_NOTICE_RESTORED,
    FE_NOTICE_READY, FE_NOTICE_CLOSE, FE_NOTICE_UNREGISTER
};
typedef struct common_frontend_key {
    uint64_t instance;
    uint32_t generation;
} common_frontend_key;
typedef struct common_frontend_location {
    uint64_t vm;
    uint64_t incarnation;
} common_frontend_location;
#endif
