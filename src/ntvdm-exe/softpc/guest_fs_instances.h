#ifndef NTVDM_GUEST_FS_INSTANCES_H
#define NTVDM_GUEST_FS_INSTANCES_H
#include "compat/include/guest_drives.h"
/* CPU-thread owner. Begin before VMM activation; end after producers retire
 * and NIDDB restores its snapshot. Base context remains caller-owned. */
DWORD ntvdm_guest_fs_instances_begin(compat_guest_drives *base);
DWORD ntvdm_guest_fs_instances_end(void);

/* CPU owner only, after stopping ALL worker producers, before memory teardown.
 * Retires all NIDDB VM instances; never use for an individual DOS VM exit. */
DWORD ntvdm_guest_fs_instances_shutdown(void);
#endif
