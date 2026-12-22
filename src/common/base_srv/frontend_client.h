#pragma once
#include <windows.h>
#include "common/protocol/frontend_instance.h"

DWORD OpenNtBaseClientFrontendStartupResult(HANDLE,DWORD);
DWORD OpenNtBaseClientRetireWorkerlessFrontend(const common_frontend_key *,DWORD *);
DWORD OpenNtBaseClientRegisterFrontendRoot(HANDLE,common_frontend_key *,HANDLE *changed);
DWORD OpenNtBaseClientRegisterEmbeddedFrontend(const common_frontend_location *,common_frontend_key *,
    HANDLE *notification,HANDLE *retire,HANDLE *changed);
DWORD OpenNtBaseClientRegisterFrontendLease(const common_frontend_key *,uint64_t,DWORD,BOOL,HANDLE,HANDLE);
DWORD OpenNtBaseClientFrontendJoinCandidate(const common_frontend_key *,DWORD *nonce,DWORD *pid);
DWORD OpenNtBaseClientFrontendJoinDecision(const common_frontend_key *,DWORD,BOOL);
DWORD OpenNtBaseClientFrontendRequest(const common_frontend_key *,DWORD *,HANDLE *);
DWORD OpenNtBaseClientAttachFrontendRequest(const common_frontend_key *,DWORD,HANDLE,HANDLE);
DWORD OpenNtBaseClientFrontendNotice(const common_frontend_key *,enum frontend_notice);
