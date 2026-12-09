/**************************************************************************\
* Module Name: csenda.c
*
* Copyright (c) 1985 - 1999, Microsoft Corporation
*
* client side sending stubs for ANSI text
*
* History:
* 06-Jan-1992 IanJa
\**************************************************************************/

#define CLIENTSIDE 1

#undef UNICODE

#define NONTOSPINTERLOCK
#include "wow_ansi_client_bindings.h"
#line 23
#include <stdlib.h>

/**************************************************************************\
*
* include the stub definition file
*
\**************************************************************************/

#include "ntcftxt.h"
