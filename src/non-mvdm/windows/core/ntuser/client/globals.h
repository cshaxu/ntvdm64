/****************************** Module Header ******************************\
* Module Name: globals.h
*
* Copyright (c) 1985 - 1999, Microsoft Corporation
*
* This module contains all of USER.DLL's global variables.  These are all
* instance-specific, i.e. each client has his own copy of these.  In general,
* there shouldn't be much reason to create instance globals.
*
* History:
* 10-18-90 DarrinM      Created.
\***************************************************************************/

#ifndef _GLOBALS_
#define _GLOBALS_

// Debug globals

extern CONST ALWAYSZERO gZero;

extern PSERVERINFO gpsi;
extern SHAREDINFO gSharedInfo;

extern HMODULE hmodUser;            // USER.DLL's hmodule
extern ULONG_PTR gHighestUserAddress;

extern BOOL gfSystemInitialized;    // System has been initialized

extern PVOID pUserHeap;

extern CONST CFNSCSENDMESSAGE gapfnScSendMessage[];

extern CONST WCHAR szNull[];


extern HDC    ghdcBits2;
extern HFONT  ghFontSys;

extern PFNWOWTASK16SCHEDNOTIFY pfnWowTask16SchedNotify;

/*
 * UserApiHook
 */
extern HMODULE              ghmodUserApiHook;   // the module containing the UserApiHook hooks

#endif // ifndef _GLOBALS_
