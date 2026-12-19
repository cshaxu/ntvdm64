/* Exercise the XP copystr routines with a two-byte OEM character on SBCS hosts. */
#include <nt.h>
#include <ntrtl.h>
ULONG NTAPI fixture_oem_size(PCUNICODE_STRING);
NTSTATUS NTAPI fixture_oem_copy(PCHAR,ULONG,PULONG,PCWSTR,ULONG);
#undef RtlUnicodeStringToOemSize
#define RtlUnicodeStringToOemSize fixture_oem_size
#define RtlUnicodeToOemN fixture_oem_copy
