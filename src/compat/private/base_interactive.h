#pragma once
typedef struct {LUID luid;} OPENNT_BASE_INTERACTIVE_SCOPE;
BOOL OpenNtBaseProcessLogon(HANDLE,LUID *);
const OPENNT_BASE_INTERACTIVE_SCOPE *OpenNtBaseBindInteractiveScope(const OPENNT_BASE_INTERACTIVE_SCOPE *);
