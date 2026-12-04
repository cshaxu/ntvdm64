#ifndef WOW_ORIGINAL_THUNK_H
#define WOW_ORIGINAL_THUNK_H
/* Original implementation entries consumed by outer DLL/test composition.
 * No registration state or provider initialization belongs in this header. */
#include "compat/include/wow_thunk_provider.h"

INT WINAPI wow_original_dispatch_exception(DWORD, PEXCEPTION_POINTERS, struct _TD *, DWORD, BOOL);
VOID WINAPI wow_original_thunk_capture(wow_thunk_mode *);
VOID WINAPI wow_original_thunk_restore(const wow_thunk_mode *);
VOID WINAPI wow_original_thunk_frame(struct _VDMFRAME *, wow_thunk_frame *);
#endif
