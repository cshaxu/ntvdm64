/****************************** Module Header ******************************\
* Module Name: wow.h
*
* Copyright (c) 1985 - 1999, Microsoft Corporation
*
* This header file contains macros to be used in rtl\wow.c client\ and kernel\
*
* History:
* 22-AUG-97 CLupu      created
\***************************************************************************/

#if !defined(_WIN64)

/*
 * WIN32 and WOW6432 version of StartValidateHandleMacro
 */
#else  /* _WIN64 */
#if defined(_USERK_)
/*
 * Allow 32bit process running on 64bit OS to mask the uniq bits (WOW64).
 */
#else
#endif

/*
 * WIN64 version of StartValidateHandleMacro
 */
#endif /* _WIN64 */

