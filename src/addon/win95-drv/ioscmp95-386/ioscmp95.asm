; Independently authored resident IOS TSR-table provider.
; Publishes data once at the original IOS interrupt-chain registration.
bits 32
%ifdef TSR_TEST
org 200000h
%endif
%macro vmm_call 1
 int 20h
 dd 10000h+%1
%endmacro
segment _LTEXT public align=16 class=CODE use32
control:
 cmp eax,0
 jne .later
 pushad
 mov eax,10041h
 mov esi,observe
 vmm_call 90h
 jc .failed
 mov [previous],esi
 popad
 clc
 ret
.failed:
 popad
 stc
 ret
.later:
 clc
 ret
observe:
 pushfd
 pushad
 cmp dword [calls],0
 jne .chain
 cmp eax,2ah
 jne .chain
 mov eax,[esp+36]
 mov edx,esi
 sub edx,eax
 cmp edx,14a1h
 jne .chain
 mov edx,eax
 and edx,0fffh
 cmp edx,0ff2h
 ja .chain
 cmp dword [eax],0fffed2e8h
 jne .chain
 cmp dword [eax+4],0189ae8ffh
 jne .chain
 cmp dword [eax+8],0b8660000h
 jne .chain
 cmp word [eax+12],03d00h
 jne .chain
 ; Prove the loaded query is original, not the retired offline replacement call.
 cmp dword [eax-88bh],0521d45c6h
 jne .chain
 cmp dword [eax-887h],000021b8h
 jne .chain
 cmp byte [eax-883h],0
 jne .chain
 test eax,3
 jnz .chain
 ; Uniprocessor VMM: no interrupt may observe publication in progress.
 ; No service calls or allocations inside this critical section.
 cli
 cmp dword [calls],0
 jne .chain
 inc dword [calls]
 mov [caller],eax
 mov [handler],esi
 mov edx,[eax+1f10h]
 mov [table_seen],edx
 mov dword [eax+1f10h],owned_table
.chain:
 popad
 popfd
 jmp [previous]
diagnostic:
 push eax
 mov dword [ebp+28],0x41525354
 mov eax,[calls]
 mov [ebp+16],eax
 mov eax,[caller]
 mov [ebp+24],eax
 mov eax,[table_seen]
 mov [ebp+20],eax
 mov dword [ebp+4],owned_table
 xor eax,eax
 cmp dword [canary_before],0xa55a1234
 jne .reported
 cmp dword [canary_after],0x5aa54321
 jne .reported
 inc eax
.reported:
 mov [ebp],eax
 pop eax
 ret
segment _LDATA public align=16 class=DATA use32
global ioscmp95_ddb
ioscmp95_ddb:
 dd 0
 dw 300h,7fe2h
 db 0,1
 dw 0
 db 'IOSCMP95'
 dd 010000000h
 dd control,diagnostic,diagnostic,0,0,0,0,0
previous dd 0
calls dd 0
caller dd 0
handler dd 0
table_seen dd 0



 align 4
canary_before dd 0xa55a1234
owned_table times 256 db 0
canary_after dd 0x5aa54321


%ifdef TSR_TEST
dd observe,calls,previous,owned_table,diagnostic,control,table_seen,caller
%endif
