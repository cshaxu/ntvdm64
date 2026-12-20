/*++

Copyright (c) 1991-92  Microsoft Corporation

Module Name:

    tstr.h

Abstract:

    This include file contains manifests and macros to be used to integrate
    the TCHAR and LPTSTR definitions

    Note that our naming convention is that a "size" indicates a number of
    bytes whereas a "length" indicates a number of characters.

Author:

    Richard Firth (rfirth) 02-Apr-1991

--*/

#ifndef _TSTR_H_INCLUDED
#define _TSTR_H_INCLUDED

#include <string.h>             // memcpy(), strlen(), etc.
#include <wchar.h>

#define MAKE_STR_FUNCTION(s)    s

#if defined(UNICODE)
#define STRICMP             (LONG)MAKE_STR_FUNCTION(_wcsicmp)
#define _CHAR_TYPE  WCHAR

#else   // not UNICODE
#define _CHAR_TYPE  TCHAR

#endif // not UNICODE

#define TCHAR_EOS       ((_CHAR_TYPE)'\0')
#define TCHAR_BACKSLASH ((_CHAR_TYPE)'\\')
#define TCHAR_FWDSLASH  ((_CHAR_TYPE)'/')

#define MAKE_TCHAR(c)   ((_CHAR_TYPE)(c))

#define IS_PATH_SEPARATOR(ch) ((ch == TCHAR_BACKSLASH) || (ch == TCHAR_FWDSLASH))

#endif  // _TSTR_H_INCLUDED
