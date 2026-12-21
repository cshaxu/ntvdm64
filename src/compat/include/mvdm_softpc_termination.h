#pragma once
#include <stdint.h>
int mvdm_softpc_termination_bind(void (*)(void));
int mvdm_softpc_terminate_current_session(uint32_t,uint32_t);
void ClearInstanceDataMarking(void);
