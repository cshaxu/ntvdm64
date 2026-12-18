#ifndef OPENNT_HOST_NTOS_RTL_ZWAPI_H
#define OPENNT_HOST_NTOS_RTL_ZWAPI_H

/* XP BaseCreate/DestroyVDMEnvironment allocates its own Unicode output.
 * DIVERGENCE(OPENNT-HOST-067): this standalone declaration carrier binds the
 * modern native-size API parameters; SIZE_T remains ULONG on x86. */
NTSYSAPI NTSTATUS NTAPI NtAllocateVirtualMemory(HANDLE ProcessHandle,
    PVOID *BaseAddress, ULONG_PTR ZeroBits, PSIZE_T RegionSize,
    ULONG AllocationType, ULONG Protect);
NTSYSAPI NTSTATUS NTAPI NtFreeVirtualMemory(HANDLE ProcessHandle,
    PVOID *BaseAddress, PSIZE_T RegionSize, ULONG FreeType);

#endif
