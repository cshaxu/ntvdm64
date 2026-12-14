#ifndef COMPAT_MVDM_COMMAND_TEXT_H
#define COMPAT_MVDM_COMMAND_TEXT_H

#include <windows.h>
#include <winternl.h>

/* Original cmdCreateProcess preparation, shared with saved-VM requests.
 * Inputs remain borrowed and unchanged. A NULL environment preserves native
 * inheritance. On success the caller releases both strings with RtlFreeAnsiString;
 * on failure both outputs are empty. No process, guest or scheduling state changes. */
DWORD ntvdm_command_prepare_text(const char *command, const char *environment,
    PANSI_STRING command_out, PANSI_STRING environment_out);
/* CPU-thread snapshot using the selected filesystem context. NULL input uses
 * its current directory; without mappings NULL leaves the zeroed output empty.
 * Caller initializes output to zero and releases it with RtlFreeAnsiString. */
DWORD ntvdm_command_prepare_directory(const char *,PANSI_STRING,PANSI_STRING);

/* Direct-image branch only; OEM command/environment are captured and bounded.
 * CPU selection, original argument tail preserved. Empty output means no map.
 * Caller frees nonempty output with RtlFreeAnsiString. */
DWORD ntvdm_command_prepare_image(const char *,const char *,PANSI_STRING);

/* Both outputs are initially empty and released with RtlFreeUnicodeString. */
DWORD ntvdm_command_decode_oem(const char *, PUNICODE_STRING);
DWORD ntvdm_command_decode_path(const char *, PUNICODE_STRING);
#endif
