/******************************Module*Header*******************************\
* Module Name: wowgdip.h                                                   *
*                                                                          *
* Declarations of GDI services provided to WOW.                            *
*                                                                          *
* Created: 30-Jan-1993 13:14:57                                            *
* Author: Charles Whitmer [chuckwh]                                        *
*                                                                          *
* Copyright (c) Microsoft Corporation. All rights reserved.                *
\**************************************************************************/

extern BOOL GdiCleanCacheDC(HDC hdcLocal);
extern DWORD APIENTRY GetGlyphOutlineWow( HDC, UINT, UINT, LPGLYPHMETRICS, DWORD, LPVOID, CONST MAT2* );

