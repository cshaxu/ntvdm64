#pragma once
typedef struct _BASE_API_MSG CSR_API_MSG, *PCSR_API_MSG;
typedef ULONG CSR_API_NUMBER;
#define BASESRV_SERVERDLL_INDEX 1u
#define CSR_MAKE_API_NUMBER(index,api) (((ULONG)(index)<<16)|(ULONG)(api))
