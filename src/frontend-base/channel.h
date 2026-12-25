#pragma once
#include "common/base-srv/frontend_client_interface.h"
#include "compat/console/console_io_interface.h"

typedef struct frontend_base_cancel { HANDLE stop,worker; } frontend_base_cancel;
typedef struct frontend_base_result { BOOL reply; DWORD terminal_error; } frontend_base_result;
typedef struct frontend_base_ops {
    DWORD (*retirement)(void *,const common_frontend_key *,DWORD);
    DWORD (*prepare_requests)(const common_frontend_key *);
    DWORD (*open)(void *);
    DWORD (*dispatch)(void *,const frontend_base_cancel *,const compat_console_io_request *,compat_console_io_reply *,frontend_base_result *);
    void (*finish)(void *);
} frontend_base_ops;
typedef struct frontend_base_service {
    /* Borrowed through successful stop. One host-owned, zero-initialized instance. */
    const common_frontend_key *key;
    HANDLE notification,broker,changed,input_ready;
    const frontend_base_ops *ops;
    void *context;
    /* Owned by the pump. A successful open has one finish before DETACHED. */
    HANDLE thread,stop,reader,pipe,ready,event;
    frontend_base_cancel cancel;
    BOOL pending;
} frontend_base_service;
DWORD frontend_base_service_start(frontend_base_service *);
DWORD frontend_base_service_stop(frontend_base_service *);
DWORD frontend_base_channel_start(frontend_base_service *,DWORD,HANDLE);
DWORD frontend_base_channel_stop(frontend_base_service *);
