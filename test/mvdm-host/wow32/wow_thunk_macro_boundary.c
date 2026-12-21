/* Compile under both production WOW profiles to verify thunk macro scope. */
#include <windows.h>

#ifdef WOW_ORIGINAL_THUNK_BUILD
#if !defined(SetWindowWord) || !defined(SetWindowLongA) || !defined(GetWindowThreadProcessId)
#error Original WOW thunk redirects are missing.
#endif
#else
#if defined(SetWindowWord) || defined(SetWindowLongA) || defined(GetWindowThreadProcessId)
#error Original WOW thunk redirects escaped into project-owned code.
#endif
#endif
