#pragma once
typedef struct {LUID luid;} OPENNT_BASE_INTERACTIVE_SCOPE;
BOOL OpenNtBaseInitializeInteractiveScope(OPENNT_BASE_INTERACTIVE_SCOPE *);
const OPENNT_BASE_INTERACTIVE_SCOPE *OpenNtBaseBindInteractiveScope(const OPENNT_BASE_INTERACTIVE_SCOPE *);
