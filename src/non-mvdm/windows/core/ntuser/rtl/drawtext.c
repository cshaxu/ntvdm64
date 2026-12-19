/****************************** Module Header ******************************\
* Module Name: drawtext.c
*
* Copyright (c) 1985 - 1999, Microsoft Corporation
*
* This module contains common text drawing functions.
*
* History:
* 02-12-92 mikeke   Moved Drawtext to the client side
\***************************************************************************/


/***************************************************************************\
*  UserIsFullWidth() - Detects East Asia FullWidth character.               *
*                                                                           *
* History:                                                                  *
* 10-Mar-1996 HideyukN  Created                                             *
\***************************************************************************/

typedef struct _FULLWIDTH_UNICODE {
    WCHAR Start;
    WCHAR End;
} FULLWIDTH_UNICODE, *PFULLWIDTH_UNICODE;

#define NUM_FULLWIDTH_UNICODES    4

CONST FULLWIDTH_UNICODE FullWidthUnicodes[] = {
   { 0x4E00, 0x9FFF }, // CJK_UNIFIED_IDOGRAPHS
   { 0x3040, 0x309F }, // HIRAGANA
   { 0x30A0, 0x30FF }, // KATAKANA
   { 0xAC00, 0xD7A3 }  // HANGUL
};

BOOL UserIsFullWidth(DWORD dwCodePage,WCHAR wChar)
{
    INT  index;
    INT  cChars;

    //
    // Early out for ASCII.
    //
    if (wChar < 0x0080) {
        //
        // if the character < 0x0080, it should be a halfwidth character.
        //
        return (FALSE);
    }
    //
    // Scan FullWdith definition table... most of FullWidth character is
    // defined here... this is more faster than call NLS API.
    //
    for (index = 0; index < NUM_FULLWIDTH_UNICODES; index++) {
        if ((wChar >= FullWidthUnicodes[index].Start) &&
            (wChar <= FullWidthUnicodes[index].End)      ) {
            return (TRUE);
        }
    }
    //
    // if this Unicode character is mapped to Double-Byte character,
    // this is also FullWidth character..
    //
    cChars = WideCharToMultiByte((UINT)dwCodePage,0,&wChar,1,NULL,0,NULL,NULL);

    return(cChars > 1 ? TRUE : FALSE);
}
