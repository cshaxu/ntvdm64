#pragma once
#include "common/base_srv/frontend_client.h"
#include "compat/include/console_io.h"

typedef struct frontend_base_cancel { HANDLE stop,worker; } frontend_base_cancel;
typedef struct frontend_base_result { BOOL reply; DWORD terminal_error; } frontend_base_result;
typedef struct frontend_base_ops {
    DWORD (*retirement)(void *,DWORD);
    DWORD (*prepare_requests)(void *);
    DWORD (*open)(void *,void **);
    void (*dispose)(void *);
    BOOL (*active)(void *);
    DWORD (*dispatch)(void *,const frontend_base_cancel *,const console_io_request *,console_io_reply *,frontend_base_result *);
    DWORD (*input_pending)(void *,BOOL *);
    void (*finish)(void *);
} frontend_base_ops;
typedef struct frontend_base_service {
    /* Borrowed through successful stop. One host-owned, zero-initialized instance. */
    const common_frontend_key *key;
    HANDLE notification,retire,broker,changed,input_ready;
    const frontend_base_ops *ops;
    void *context,*io;
    /* Owned by the pump. The reader finishes before disposal and DETACHED. */
    HANDLE thread,stop,reader,pipe,ready,event;
    frontend_base_cancel cancel;
    BOOL pending;
} frontend_base_service;
DWORD frontend_base_service_start(frontend_base_service *);
DWORD frontend_base_service_stop(frontend_base_service *);
DWORD frontend_base_channel_start(frontend_base_service *,DWORD,HANDLE);
DWORD frontend_base_channel_stop(frontend_base_service *);
