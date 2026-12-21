#pragma once
#include <windows.h>
BOOL mvdm_redirector_copy_ansi_to_guest(WORD,WORD,const char *,DWORD);
DWORD mvdm_redirector_copy_wide_to_guest(WORD,WORD,const WCHAR *,DWORD);
#include <stdint.h>
BOOL mvdm_redirector_cd_name_target(WORD,WORD,unsigned,uint32_t *);
