#ifndef COMPAT_LOCAL_RAP_H
#define COMPAT_LOCAL_RAP_H

#include <lm.h>
#include <lmsvc.h>

#define RAP_USE_1_SIZE 26
#define RAP_SERVICE_2_SIZE 88

/* Packed OEM offsets are relative to the original buffer. Subtract the
 * returned converter only when consuming a compacted reply. */
WORD __cdecl rap_use_enum(DWORD level, const void *rows, DWORD read, DWORD total, BYTE *buffer,
                          WORD capacity, WORD *entries, WORD *available, WORD *converter);
WORD __cdecl rap_server_enum(DWORD level, const void *rows, DWORD read, DWORD total, BYTE *buffer,
                             WORD capacity, WORD *entries, WORD *available, WORD *converter);
WORD __cdecl rap_use_get(DWORD level, const void *entry, BYTE *buffer, WORD capacity,
                         WORD *available, WORD *converter);
WORD __cdecl rap_service(const SERVICE_INFO_2 *info, BYTE *buffer, WORD capacity);
/* capacity >= RAP_USE_1_SIZE; out has capacity WCHARs of trailing storage. */
WORD __cdecl rap_decode_use(const BYTE *buffer, WORD capacity, USE_INFO_1 *out);

#endif
