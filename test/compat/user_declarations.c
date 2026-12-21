#ifndef TEST_EXTRA_FNID
#define TEST_EXTRA_FNID 0
#endif
#include "wow-class-range.h"
#include "wow-class-table.h"
;
typedef char wow_class_capacity[
    WOWCLASS_MAX + 1 + TEST_EXTRA_FNID <= sizeof(aiClassWow)/sizeof(aiClassWow[0]) ? 1 : -1];
