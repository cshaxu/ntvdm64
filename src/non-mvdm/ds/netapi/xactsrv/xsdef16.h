/*++

Copyright (c) 1991  Microsoft Corporation

Module Name:

    XsDef16.h

Abstract:

    Type declarations and constants for default values returned to 16-bit
    clients. Data expected by downlevel clients but not available to NT
    is defined here.

Author:

    David Treadwell (davidtr) 09-Jan-1991

Revision History:

--*/

#ifndef _XSDEF16_

#define _XSDEF16_

//
// The string definitions in this file are put into 16-bit
// structures with a macro that converts Unicode->Ansi.
// Therefore, these definitions should be Unicode.
// All other definitions are Ascii, and should be left alone.
//
// 16-bit info structures for manual filling of defaults.
//

#include <packon.h>

// Pointers are actually Dword offsets (64-bit compat)
#define LPSTR_16_REMOTE DWORD

typedef struct _USE_16_INFO_0 {
    BYTE ui0_local[LM20_DEVLEN + 1];
    BYTE ui0_pad1;
    LPSTR_16_REMOTE ui0_remote;
} USE_16_INFO_0, *PUSE_16_INFO_0;

typedef struct _WKSTA_16_INFO_0 {
    WORD  wki0_reserved_1;
    DWORD wki0_reserved_2;
    LPSTR_16_REMOTE wki0_root;
    LPSTR_16_REMOTE wki0_computername;
    LPSTR_16_REMOTE wki0_username;
    LPSTR_16_REMOTE wki0_langroup;
    BYTE  wki0_ver_major;
    BYTE  wki0_ver_minor;
    DWORD wki0_reserved_3;
    WORD  wki0_charwait;
    DWORD wki0_chartime;
    WORD  wki0_charcount;
    WORD  wki0_reserved_4;
    WORD  wki0_reserved_5;
    WORD  wki0_keepconn;
    WORD  wki0_keepsearch;
    WORD  wki0_maxthreads;
    WORD  wki0_maxcmds;
    WORD  wki0_reserved_6;
    WORD  wki0_numworkbuf;
    WORD  wki0_sizworkbuf;
    WORD  wki0_maxwrkcache;
    WORD  wki0_sesstimeout;
    WORD  wki0_sizerror;
    WORD  wki0_numalerts;
    WORD  wki0_numservices;
    WORD  wki0_errlogsz;
    WORD  wki0_printbuftime;
    WORD  wki0_numcharbuf;
    WORD  wki0_sizcharbuf;
    LPSTR_16_REMOTE wki0_logon_server;
    LPSTR_16_REMOTE wki0_wrkheuristics;
    WORD  wki0_mailslots;
} WKSTA_16_INFO_0, *PWKSTA_16_INFO_0, *LPWKSTA_16_INFO_0;

typedef struct _WKSTA_16_INFO_1 {
    WORD  wki1_reserved_1;
    DWORD wki1_reserved_2;
    LPSTR_16_REMOTE wki1_root;
    LPSTR_16_REMOTE wki1_computername;
    LPSTR_16_REMOTE wki1_username;
    LPSTR_16_REMOTE wki1_langroup;
    BYTE  wki1_ver_major;
    BYTE  wki1_ver_minor;
    DWORD wki1_reserved_3;
    WORD  wki1_charwait;
    DWORD wki1_chartime;
    WORD  wki1_charcount;
    WORD  wki1_reserved_4;
    WORD  wki1_reserved_5;
    WORD  wki1_keepconn;
    WORD  wki1_keepsearch;
    WORD  wki1_maxthreads;
    WORD  wki1_maxcmds;
    WORD  wki1_reserved_6;
    WORD  wki1_numworkbuf;
    WORD  wki1_sizworkbuf;
    WORD  wki1_maxwrkcache;
    WORD  wki1_sesstimeout;
    WORD  wki1_sizerror;
    WORD  wki1_numalerts;
    WORD  wki1_numservices;
    WORD  wki1_errlogsz;
    WORD  wki1_printbuftime;
    WORD  wki1_numcharbuf;
    WORD  wki1_sizcharbuf;
    LPSTR_16_REMOTE wki1_logon_server;
    LPSTR_16_REMOTE wki1_wrkheuristics;
    WORD  wki1_mailslots;
    LPSTR_16_REMOTE wki1_logon_domain;
    LPSTR_16_REMOTE wki1_oth_domains;
    WORD  wki1_numdgrambuf;
} WKSTA_16_INFO_1, *PWKSTA_16_INFO_1, *LPWKSTA_16_INFO_1;

typedef struct _WKSTA_16_INFO_10 {
    LPSTR_16_REMOTE wki10_computername;
    LPSTR_16_REMOTE wki10_username;
    LPSTR_16_REMOTE wki10_langroup;
    BYTE  wki10_ver_major;
    BYTE  wki10_ver_minor;
    LPSTR_16_REMOTE wki10_logon_domain;
    LPSTR_16_REMOTE wki10_oth_domains;
} WKSTA_16_INFO_10, *PWKSTA_16_INFO_10, *LPWKSTA_16_INFO_10;

#define DEF16_wk_username TEXT("")
#define DEF16_wk_keepsearch 600
#define DEF16_wk_numworkbuf 15
#define DEF16_wk_sizeworkbuf 4096
#define DEF16_wk_maxwrkcache 64
#define DEF16_wk_sizerror 512
#define DEF16_wk_numalerts 12
#define DEF16_wk_numservices 8
#define DEF16_wk_errlogsz 100
#define DEF16_wk_printbuftime 60
#define DEF16_wk_numcharbuf 5
#define DEF16_wk_sizcharbuf 512
#define DEF16_wk_logon_server TEXT("")
#define DEF16_wk_mailslots 1
#define DEF16_wk_logon_domain TEXT("")
#define DEF16_wk_oth_domains TEXT("")
#define DEF16_wk_numdgrambuf 14

#include <packoff.h>

#endif // ndef _XSDEF16_
