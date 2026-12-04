#ifndef COMPAT_GUEST_DEVICE_MAP_H
#define COMPAT_GUEST_DEVICE_MAP_H
#include <windows.h>
/* Original ProcessDeviceMap Query ABI: ULONG map plus 32 byte drive types.
 * Only the selected guest caller is bound. Other processes/classes and the
 * no-mapping case retain the native query. No process map is modified. */
LONG NTAPI compat_guest_query_process_information(HANDLE,ULONG,PVOID,ULONG,PULONG);
#endif
