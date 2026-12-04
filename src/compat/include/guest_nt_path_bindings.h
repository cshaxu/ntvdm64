#ifndef COMPAT_GUEST_NT_PATH_BINDINGS_H
#define COMPAT_GUEST_NT_PATH_BINDINGS_H
/* Only audited guest DOS-name consumers, after native declarations. */
#include "guest_nt_path.h"
#include "guest_fs.h"
#define RtlDosPathNameToNtPathName_U compat_guest_dos_to_nt_path
#define RtlGetFullPathName_U compat_fs_RtlGetFullPathName_U
#endif
