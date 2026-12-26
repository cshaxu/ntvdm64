cpu 386
; Independently authored guest bridge for Unicode file and namespace requests.
bits 32
; Win95 DDK TCB.extErr, corroborated by the installed VWIN32 read/write
; failure return. VMM owns this storage and its thread lifetime.
TCB_EXTERR equ 34h
CB_CLIENT_POINTER equ 8
VMM_CREATE_MUTEX equ 101h
VMM_DESTROY_MUTEX equ 102h
VMM_GET_MUTEX_OWNER equ 103h
VMM_GET_CURRENT_THREAD equ 108h
VMM_ENTER_MUTEX equ 12eh
VMM_LEAVE_MUTEX equ 12fh
%macro vmm_call 1
 int 20h
 dd 10000h + %1
%endmacro
segment _LTEXT public align=16 class=CODE use32
%include "startup.inc"
%include "v86.inc"
%include "routing.inc"
%include "dispatch.inc"
%include "classic.inc"
%include "dos-io.inc"
%include "request.inc"
%include "client.inc"
%include "ioctl.inc"
%include "jft.inc"
%include "data.inc"
