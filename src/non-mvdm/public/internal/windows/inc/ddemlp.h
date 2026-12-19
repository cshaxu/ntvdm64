
/*++ BUILD Version: 0001 // Increment this if a change has global effects --*/
/****************************** Module Header ******************************\
* Module Name: ddemlp.h
*
* Copyright (c) Microsoft Corporation. All rights reserved.
*
* This header file contains stuff used by all parts of USER DDEML code.
*
* History:
* 10-28-91 Sanfords     Created
* 4-21-92  Sanfords     Merged into ddeml.w
\***************************************************************************/
#ifndef _INC_DDEMLPH
#define _INC_DDEMLPH
#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#define     CBF_MASK                     0x003ff000L
#define     CBF_MONMASK                  0x0027f000L
#define UM_REGISTER         (WM_USER + 200)
#define UM_UNREGISTER       (WM_USER + 201)
#define     HDATA_READONLY          0x8000
#define     HDATA_NOAPPFREE         0x4000

#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif /* _INC_DDEMLPH */
