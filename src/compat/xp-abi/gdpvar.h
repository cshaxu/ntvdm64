#pragma once
#include <mvdm-host/softpc.new/base/cvidc/gdpvar.h>
#undef GLOBAL_TraceVector
#undef GDP_SIZE
#define GLOBAL_CurrentUniverse (*(IU32 *)((IUH)Gdp + 3512))
#define GDP_SIZE (3516 + GLOBAL_TraceVectorSize)
