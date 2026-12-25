#pragma once
#include <windows.h>
#include "common/protocol/frontend_instance_interface.h"

DWORD common_base_srv_client_frontend_startup_result(HANDLE,DWORD);
DWORD common_base_srv_client_retire_workerless_frontend(const common_frontend_key *,DWORD *);
DWORD common_base_srv_client_register_frontend_root(HANDLE,common_frontend_key *,HANDLE *changed);
DWORD common_base_srv_client_register_embedded_frontend(const common_protocol_frontend_location *,common_frontend_key *,
    HANDLE *notification,HANDLE *changed);
DWORD common_base_srv_client_register_frontend_lease(const common_frontend_key *,uint64_t,DWORD,BOOL,HANDLE);
DWORD common_base_srv_client_frontend_join_candidate(const common_frontend_key *,DWORD *nonce,DWORD *pid);
DWORD common_base_srv_client_frontend_join_decision(const common_frontend_key *,DWORD,BOOL);
DWORD common_base_srv_client_frontend_request(const common_frontend_key *,DWORD *,HANDLE *);
DWORD common_base_srv_client_attach_frontend_request(const common_frontend_key *,DWORD,HANDLE,HANDLE);
DWORD common_base_srv_client_frontend_notice(const common_frontend_key *,enum common_protocol_frontend_notice);
