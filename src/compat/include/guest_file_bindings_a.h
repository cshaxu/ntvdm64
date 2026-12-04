#ifndef COMPAT_GUEST_FILE_BINDINGS_A_H
#define COMPAT_GUEST_FILE_BINDINGS_A_H
/* Audited ANSI host-for-guest file producers only. Include after native and
 * Console declarations. Mixed package/guest units use explicit API calls. */
#include "guest_fs.h"
#ifdef UNICODE
#error This binding is for the selected ANSI COMMAND compilation profile
#endif
#undef CreateFileA
#define CreateFileA compat_fs_CreateFileA
#define DeleteFileA compat_fs_DeleteFileA
#define GetTempFileNameA compat_fs_GetTempFileNameA
#define GetShortPathNameA compat_fs_GetShortPathNameA
#define GetFileAttributesA compat_fs_GetFileAttributesA
#define CreateDirectoryA compat_fs_CreateDirectoryA
#endif
