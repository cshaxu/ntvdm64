#ifndef NTVDM_GUEST_FS_INSTANCES_H
#define NTVDM_GUEST_FS_INSTANCES_H
#include "compat/include/guest_drives.h"
/* CPU-thread owner. Begin before VMM activation; end after producers retire
 * and NIDDB restores its snapshot. Base context remains caller-owned. */
DWORD ntvdm_guest_fs_instances_begin(compat_guest_drives *base);
/* Only worker-final shutdown may retire active VM instances, after all
 * producers have stopped and before guest memory teardown. */
typedef enum { NTVDM_FS_IDLE_ONLY, NTVDM_FS_WORKER_FINAL } ntvdm_fs_retirement;
DWORD ntvdm_guest_fs_instances_end(ntvdm_fs_retirement mode);
#endif
