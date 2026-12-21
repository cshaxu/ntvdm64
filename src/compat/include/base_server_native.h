#pragma once
#include <ntcsrsrv.h>
PCSR_THREAD OpenNtBaseServerRequestThread(void);
PCSR_THREAD OpenNtBaseBindServerRequestThread(PCSR_THREAD);
const void *OpenNtBaseBindServerRequestMessage(const void *);
