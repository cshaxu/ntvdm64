#ifndef COMPAT_WOW_TEST_EXTRA_FNID
#define COMPAT_WOW_TEST_EXTRA_FNID 0
#endif
#include "wow-class-range.h"
#include "wow-class-table.h"
;
typedef char compat_wow_test_wow_class_capacity[
    WOWCLASS_MAX + 1 + COMPAT_WOW_TEST_EXTRA_FNID <= sizeof(aiClassWow)/sizeof(aiClassWow[0]) ? 1 : -1];
