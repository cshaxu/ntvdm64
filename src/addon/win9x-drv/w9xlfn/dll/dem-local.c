/* Unmodified XP DEM routines compiled into this DLL. No worker state. */
#include <windows.h>
#include <winternl.h>
#include "dem-local.h"
#include "compat/include/ntioapi.h"
#define STATUS_SUCCESS 0
__declspec(dllimport) WCHAR NTAPI RtlUpcaseUnicodeChar(WCHAR);
#define NT_STATUS_FROM_WIN32(e) (0x80070000u | (e))
#define OEM_STRING ANSI_STRING
#define RtlInitOemString RtlInitAnsiString
__declspec(dllimport) NTSTATUS NTAPI RtlOemStringToUnicodeString(PUNICODE_STRING,const ANSI_STRING *,BOOLEAN);
#include "rtl-name-context.inc"
__declspec(dllimport) VOID NTAPI RtlGenerate8dot3Name(PUNICODE_STRING,BOOLEAN,GENERATE_NAME_CONTEXT *,PUNICODE_STRING);
/* Only Unicode input (22h). RtlInitUnicodeString borrows the caller's
 * buffer for this invocation, so no shared TEB descriptor is required. */
#define GET_STATIC_UNICODE_STRING_PTR() (&(UNICODE_STRING){0})
#define UNICODESTRLENGTH(s) ((s)->Length/sizeof(WCHAR))
#define BCS_SRC_WANSI 0
#define BCS_SRC_OEM 1
#define BCS_SRC_UNICODE 2
#define BCS_DST_WANSI 0
#define BCS_DST_OEM 0x10
#define BCS_DST_UNICODE 0x20
#include "dempStringInitZeroUnicode.inc"
#include "dempStringDeleteCharsUnicode.inc"
#include "dempStringFindLastChar.inc"
#include "demLFNGenerateShortFileName.inc"

#define dtfDos 1
#define dtfWin32 0
#define GET_LAST_STATUS() NT_STATUS_FROM_WIN32(GetLastError())
#define DEM_FILE_ATTRIBUTE_VOLUME_ID 8
#include "dempLFNMatchFile.inc"
#include "dempLFNFindNextFile.inc"
/* DemInit epoch, 1980-01-01 UTC in 100 ns units since 1601. */
static const FILETIME gFileTimeDos0 = {0xe1d58000, 0x01a8e79f};
#pragma warning(push)
#pragma warning(disable:4701) /* XP checks the API result before use. */
#include "dem-time-original.inc"
#pragma warning(pop)
typedef DOS_TIME_INFO LFNFILETIMEINFO, *PLFNFILETIMEINFO;
#define CSHORT SHORT
#include "rtl-time-fields.inc"
#undef CSHORT
__declspec(dllimport) VOID NTAPI RtlTimeToTimeFields(PLARGE_INTEGER, TIME_FIELDS *);
__declspec(dllimport) BOOLEAN NTAPI RtlTimeFieldsToTime(TIME_FIELDS *, PLARGE_INTEGER);
#define AlmostTwoSeconds (2*1000*1000*10 - 1)
#define FTCTL_CODEMASK 15
#define FTCTL_UTCTIME 16
#define fnFileTimeToDosDateTime 0
#define fnDosDateTimeToFileTime 1
#pragma warning(push)
#pragma warning(disable:4101) /* Retain original unused local. */
#include "demLFNFileTimeControl.inc"
#pragma warning(pop)
#include "dempUseUTCTimeByHandle.inc"
