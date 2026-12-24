#pragma once
#include "compat/include/console_geometry.h"

/* The worker selects VGA geometry. Exercise the actual storage primitive. */
static DWORD fixture_fit(HANDLE *output,SMALL_RECT *window,COORD size)
{
    if(!window || size.X<=0 || size.Y<=0)return ERROR_INVALID_PARAMETER;
    HANDLE next;
    DWORD error=grid_page(*output,NULL,size,FALSE,&next);
    if(error)return error;
    CloseHandle(*output);*output=next;
    *window=(SMALL_RECT){0,0,size.X-1,size.Y-1};
    return 0;
}
static DWORD test_prepare_vga(HANDLE *output,SMALL_RECT *window)
{
    if(!window)return ERROR_INVALID_PARAMETER;
    return fixture_fit(output,window,(COORD){80,ntvdm_console_return_height(window->Bottom-window->Top+1)});
}
