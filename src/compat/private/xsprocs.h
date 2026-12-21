#pragma once
#include "xstypes.h"
typedef NTSTATUS XS_HANDLER(XS_PARAMETER_HEADER *,void *,char *,char *);
XS_HANDLER XsNetMessageBufferSend,XsNetServerEnum2,XsNetServiceControl,XsNetUseAdd,
    XsNetUseDel,XsNetUseEnum,XsNetUseGetInfo,XsNetWkstaGetInfo;
