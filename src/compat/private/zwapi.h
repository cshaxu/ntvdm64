#pragma once
#include "userenvp.h"
#ifndef RTL_CONSTANT_STRING
#define RTL_CONSTANT_STRING(s) {sizeof(s)-sizeof((s)[0]),sizeof(s),(s)}
#endif
