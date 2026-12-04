#ifndef COMPAT_GUEST_OEM_BINDINGS_H
#define COMPAT_GUEST_OEM_BINDINGS_H
/* Include only at the audited OEM thunk boundary, after native declarations.
 * Not a forced include and not a host-wide filesystem hook. The OEM create
 * and RTL directory/path operations require their explicit entry branches. */
#include "guest_fs.h"
#include "guest_oem.h"
#include "guest_file_bindings_w.h"
#endif
