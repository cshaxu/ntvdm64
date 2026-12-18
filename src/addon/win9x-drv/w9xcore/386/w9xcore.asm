cpu 386
%macro vmm_call 1
 int 20h
 dd 10000h+%1
%endmacro
; Static merged core. VMM obtains the real-mode entry from PDB's _RCODE.
bits 32
segment _LTEXT public align=16 class=CODE use32
control:
 ; Win98/Me also send 17h on power-off. Only 18h commits a reboot.
 cmp eax,18h
 jne .normal
 pushad
 vmm_call 1
 mov ebp,[ebx+8]
 sub esp,108                     ; VMM client state including nested frame
 mov edi,esp
 vmm_call 8dh
 vmm_call 82h
 mov word [ebp+28],0e79dh
 mov word [ebp+16],095abh
 mov eax,2fh
 vmm_call 84h
 vmm_call 86h
 mov esi,esp
 vmm_call 8eh
 add esp,108
 popad
.normal:
 cmp eax,3
 je ifs_finish
 test eax,eax
 jnz pdb_control
 cmp dword [stage],0
 jne .repeat
 call rmm_control
 jc fatal
 call ios_control
 jc fatal
 jmp pdb_control
.repeat:
 cmp dword [ready],63
 jne fatal
 clc
 ret

diagnostic:
 cmp dword [ebp+28],7fe1h
 je rmm_diagnostic
 cmp dword [ebp+28],7fe2h
 je ios_diagnostic
 jmp pdb_diagnostic

segment _LDATA public align=16 class=DATA use32
global w9xcore_ddb
w9xcore_ddb:
 dd 0
 dw 300h,7fe3h
 db 0,1
 dw 0
 db 'W9XCORE '
 dd 010000000h
 dd control,diagnostic,diagnostic,0,0,0,0,0

%include "rmm.asm"
%include "ios.asm"
%include "pdb.asm"
