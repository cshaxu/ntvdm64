#pragma once
typedef struct {LUID luid;} compat_base_interactive_scope;
BOOL compat_base_process_logon(HANDLE,LUID *);
const compat_base_interactive_scope *compat_base_bind_interactive_scope(const compat_base_interactive_scope *);
