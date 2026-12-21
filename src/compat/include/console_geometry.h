#pragma once
#include <windows.h>
static inline SHORT ntvdm_console_return_height(SHORT n)
{
    return n<=23?22:n<=26?25:n<=35?28:n<=46?43:50;
}
