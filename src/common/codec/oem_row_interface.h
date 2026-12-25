#pragma once
#include <windows.h>
#include "compat/console/console_io_interface.h"

/* Convert one clipped row in place or into a wire tile. Never borrow the
   next column unless the console explicitly marked both halves. */
static inline void common_codec_console_encode_oem_row(UINT cp,const CHAR_INFO *src,DWORD width,compat_console_io_cell *row)
{
    const WORD lead=COMMON_LVB_LEADING_BYTE,trail=COMMON_LVB_TRAILING_BYTE;
    for(DWORD i=0;i<width;i++){
        WCHAR ch=src[i].Char.UnicodeChar;
        WORD attr=src[i].Attributes,mark=attr&(lead|trail);
        BYTE glyph=mark==trail?' ':'?';
        if(!mark && ch<128)glyph=(BYTE)ch;
        else if(mark!=trail){
            char bytes[2];
            BOOL loss=FALSE;
            int n=WideCharToMultiByte(cp,WC_NO_BEST_FIT_CHARS,&ch,1,bytes,2,NULL,&loss);
            if(!loss && n==1 && !mark)glyph=(BYTE)bytes[0];
            if(!loss && n==2 && mark==lead && i+1<width &&
               (src[i+1].Attributes&(lead|trail))==trail && src[i+1].Char.UnicodeChar==ch){
                row[i]=(compat_console_io_cell){(BYTE)bytes[0],(BYTE)attr};
                i++;
                glyph=(BYTE)bytes[1];attr=src[i].Attributes;
            }
        }
        row[i]=(compat_console_io_cell){glyph,(BYTE)attr};
    }
}
