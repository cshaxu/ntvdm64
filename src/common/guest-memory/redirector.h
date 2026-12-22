#pragma once
#include <stdint.h>
__declspec(dllexport) int mvdm_redirector_worker_copy_from(uint16_t, uint16_t, uint8_t *, uint32_t);
__declspec(dllexport) int mvdm_redirector_worker_copy_to(uint16_t, uint16_t, const uint8_t *, uint32_t);
