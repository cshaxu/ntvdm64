; Independently authored resident IOS TSR-table provider.
; Publishes data once at the original IOS interrupt-chain registration.
%ifdef W9XCORE
segment _LTEXT
ios_control:
%else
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
%endif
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
 ; Qualify the observed IOS handler without version-specific offsets.
 mov edx,esi
 sub edx,eax
 cmp edx,1000h
 jb .chain
 cmp edx,2000h
 jae .chain
 mov edx,esi
 and edx,0fffh
 cmp edx,0ff8h
 ja .chain
 pushad
 mov eax,esi
 shr eax,12
 push dword 0
 push dword 1
 push eax
 vmm_call 67h
 add esp,12
 cmp eax,1
 popad
 jne .chain
 cmp dword [esi],1c7d8166h
 jne .chain
 cmp dword [esi+4],24750300h
 jne .chain
 mov edx,eax
 and edx,0fffh
 cmp edx,0ff2h
 ja .chain
 cmp dword [eax],0fffed2e8h
 jne .chain
 cmp word [eax+4],0e8ffh
 jne .chain
 cmp dword [eax+8],0b8660000h
 jne .chain
 cmp word [eax+12],03d00h
 jne .chain
 ; Derive the cache location only after validating the query page.
 test eax,3
 jnz .chain
 cmp eax,88bh
 jb .chain
 lea ebx,[eax-88bh]
 mov edx,ebx
 and edx,0fffh
 cmp edx,0fbch
 ja .chain
 pushad
 mov eax,ebx
 shr eax,12
 push dword 0
 push dword 1
 push eax
 vmm_call 67h
 add esp,12
 cmp eax,1
 popad
 jne .chain
 ; Qualify the original DOS query and reject offline replacement code.
 cmp dword [ebx],0521d45c6h
 jne .chain
 cmp dword [ebx+4],000021b8h
 jne .chain
 cmp byte [ebx+8],0
 jne .chain
 cmp dword [ebx+32h],1328bf8bh
 jne .chain
 cmp word [ebx+36h],0
 jne .chain
 cmp byte [ebx+38h],0e8h
 jne .chain
 cmp word [ebx+3dh],03d89h
 jne .chain
 mov edi,[ebx+3fh]
 test edi,3
 jnz .chain
 mov edx,edi
 and edx,0fffh
 cmp edx,0ffch
 ja .chain
 pushad
 mov eax,edi
 shr eax,12
 push dword 0
 push dword 1
 push eax
 vmm_call 67h
 add esp,12
 cmp eax,1
 popad
 jne .chain
 ; Uniprocessor VMM: no interrupt may observe publication in progress.
 ; No service calls or allocations inside this critical section.
 cli
 cmp dword [calls],0
 jne .chain
 inc dword [calls]
 mov [caller],eax
 mov [handler],esi
 mov edx,[edi]
 mov [table_seen],edx
 mov dword [edi],owned_table
.chain:
 popad
 popfd
 jmp [previous]
%ifdef W9XCORE
ios_diagnostic:
%else
diagnostic:
%endif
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
%ifdef W9XCORE
segment _LDATA
%else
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
%endif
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
