#pragma once
#include "service_interface.h"
DWORD frontend_base_channel_open(frontend_base_service *,DWORD,HANDLE);
DWORD frontend_base_channel_close(frontend_base_service *);
