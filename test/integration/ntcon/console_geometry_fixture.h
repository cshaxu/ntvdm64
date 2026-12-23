#pragma once
#include "compat/include/console_geometry.h"
#include "compat/include/console_grid.h"

/* The worker selects VGA geometry. Exercise the actual storage primitive. */
static DWORD fixture_fit(HANDLE output,SMALL_RECT *window,COORD size)
{
    if(!window || size.X<=0 || size.Y<=0)return ERROR_INVALID_PARAMETER;
    if(!opennt_console_resize_grid(output,&size,GRID_FIT,NULL))return GetLastError();
    *window=(SMALL_RECT){0,0,size.X-1,size.Y-1};
    return 0;
}
static DWORD test_prepare_vga(HANDLE output,SMALL_RECT *window)
{
    if(!window)return ERROR_INVALID_PARAMETER;
    return fixture_fit(output,window,(COORD){80,ntvdm_console_return_height(window->Bottom-window->Top+1)});
}
