#pragma once
/* The host error table uses these base/inc/error.h types alongside host/inc/error.h. */
typedef struct { char header, varient; } ERROR_STRUCT;
typedef enum { EH_WARNING, EH_ERROR, EH_CONFIG, EH_INSTALL, EH_LAST } base_error_headers;
typedef enum {
    EV_SIMPLE, EV_EXTRA_CHAR, EV_BAD_FILE, EV_SYS_BAD_VALUE,
    EV_BAD_VALUE, EV_BAD_INPUT, EV_LAST
} base_error_varients;
