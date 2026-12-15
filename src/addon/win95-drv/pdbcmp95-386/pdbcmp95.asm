; Independently authored, identity-qualified CurrentPDB external adapter.
; No original instruction or DOS data-layout mutation.
%ifdef W9XCORE
segment _LTEXT
pdb_control:
%else
bits 32
%ifdef PDB_TEST
org 200000h
%endif
%macro vmm_call 1
 int 20h
 dd 10000h+%1
%endmacro
segment _LTEXT public align=16 class=CODE use32
control:
%endif
 test eax,eax
 jnz .later
 pushad
 mov dword [stage],1
 mov eax,10142h
 mov esi,psp_service
 vmm_call 90h
 jc .failed
 mov [previous_psp],esi
 mov dword [stage],2
 ; Qualify the unhooked retail service before following its relocated operands.
 cmp word [esi],03d83h
 jne .failed
 cmp word [esi+7],05074h
 jne .failed
 cmp word [esi+59h],0158bh
 jne .failed
 cmp word [esi+5fh],0eaebh
 jne .failed
 mov edi,[esi+5bh]
 mov dword [stage],3
 mov edx,[esi+2]
 lea eax,[edi+4]
 cmp edx,eax
 jne .failed
 cmp dword [edx],0
 jne .failed
 mov [vmm_slot],edi
 mov dword [stage],4
 mov eax,[edi]
 mov [vmm_before],eax
 movzx ecx,word [703h]
 shl ecx,4
 add ecx,330h
 cmp eax,ecx
 jne .failed
 add dword [edi],2
 or dword [ready],1
 mov dword [stage],5
 mov eax,100a7h
 mov esi,cb_area
 vmm_call 90h
 jc .failed
 mov [previous_area],esi
 mov eax,10129h
 mov esi,thread_handle
 vmm_call 90h
 jc .failed
 mov [previous_thread],esi
 mov eax,1013bh
 mov esi,page_io
 vmm_call 90h
 jc .failed
 mov [previous_io],esi
 mov eax,10041h
 mov esi,int_registration
 vmm_call 90h
 jc .failed
 mov [previous_int_registration],esi
 mov eax,1000bh
 mov esi,callback_registration
 vmm_call 90h
 jc .failed
 mov [previous_callback_registration],esi
 mov eax,100c4h
 mov esi,debug_input
 vmm_call 90h
 jc .failed
 mov [previous_debug_input],esi
 or dword [ready],32
 mov dword [stage],6
 popad
 clc
 ret
.failed:
 or dword [fault],1
 popad
 jmp fatal
.later:
 cmp eax,2
 jne .ok
 cmp dword [ready],63
 je .ok
 or dword [fault],2
 jmp fatal
.ok:
 clc
 ret
fatal:
 mov esi,failure_message
 xor eax,eax
 vmm_call 0beh
 ; The VMM contract does not return. Never continue partially adapted.
 ud2

psp_service:
 pushfd
 inc dword [psp_calls]
 test dword [ready],1
 jnz .chain
 or dword [fault],4
.chain:
 popfd
 jmp [previous_psp]

cb_area:
 pushfd
 pushad
 test dword [ready],2
 jnz .chain
 mov esi,[esp+36]
 ; DOSMGR's intervening instructions vary. Locate a unique
 ; LEA EAX,[ECX+330h] / MOV [slot],EAX before the same allocation.
 cmp dword [esi-0ah],0646a006ah
 jne .chain
 sub esi,35h
 mov ecx,35h-2ah+1
 xor edx,edx
.locate:
 cmp dword [esi],0330818dh
 jne .next
 cmp word [esi+4],0
 jne .next
 cmp byte [esi+6],0a3h
 jne .next
 test edx,edx
 jnz .chain
 mov edx,esi
.next:
 inc esi
 loop .locate
 test edx,edx
 jz .chain
 ; The following DOS+323h store must address the next dword.
 cmp dword [edx+11],0323818dh
 jne .chain
 cmp word [edx+15],0
 jne .chain
 cmp byte [edx+17],0a3h
 jne .chain
 mov edi,[edx+7]
 test edi,edi
 jz .bad
 lea eax,[edi+4]
 cmp eax,[edx+18]
 jne .chain
 mov eax,[edi]
 movzx ecx,word [703h]
 shl ecx,4
 add ecx,[ebx+4]
 add ecx,330h
 cmp eax,ecx
 jne .bad
 mov [dosmgr_before],eax
 mov [dosmgr_slot],edi
 add dword [edi],2
 or dword [ready],2
 jmp .chain
.bad:
 or dword [fault],8
.chain:
 popad
 popfd
 jmp [previous_area]

 ; VWIN32 serializes its DOS paging pair inside the same critical section.
 ; Only this caller uses the fallback below. Preserve ordinary DOS dup semantics.
page_io:
 pushfd
 cmp dword [esp+8],21h
 jne .chain
 cmp ah,3fh
 je .read
 cmp ax,4200h
 jne .chain
 push esi
 mov esi,[esp+8]
 ; jc error / mov edx,[ebp+10h] / mov ecx,[ebp+14h]
 ; mov ah,[ebp+20h] / push 21h / call [same VMM service]
 cmp dword [esi],558b1172h
 jne .other
 cmp dword [esi+4],144d8b10h
 jne .other
 cmp dword [esi+8],6a20658ah
 jne .other
 cmp word [esi+12],0ff21h
 jne .other
 cmp byte [esi+14],15h
 jne .other
 cmp word [esi-8],216ah
 jne .other
 cmp word [esi-6],15ffh
 jne .other
 mov esi,[esi+15]
 push edi
 mov edi,[esp+12]
 cmp esi,[edi-4]
 pop edi
 jne .other
 cmp byte [ebp+20h],3fh
 jne .other
 pop esi
 pushad
 ; Fail a nested pair before seeking rather than overwrite the outer position.
 xor eax,eax
 lock cmpxchg [page_frame],ebp
 jne .nested
 mov eax,4201h
 xor ecx,ecx
 xor edx,edx
 push byte 21h
 call [previous_io]
 jc .query_failed
 ; DOS returns DX:AX. The caller restores its PSP only after the read.
 mov [page_low],ax
 mov [page_high],dx
 mov eax,[esp+36]
 add eax,19
 mov [page_return],eax
 popad
 popfd
 push dword [esp+4]
 call [previous_io]
 jnc .done
 mov dword [page_frame],0
.done:
 ret 4
.nested:
 mov eax,21h
 jmp short .error
.query_failed:
 mov dword [page_frame],0
.error:
 mov [esp+28],eax
 popad
 popfd
 stc
 ret 4
.other:
 pop esi
.chain:
 popfd
 jmp [previous_io]
.read:
 test ebp,ebp
 jz .chain
 cmp ebp,[page_frame]
 jne .chain
 push eax
 mov eax,[esp+8]
 cmp eax,[page_return]
 pop eax
 jne .chain
 popfd
 push dword [esp+4]
 call [previous_io]
 pushfd
 pushad
 movzx ecx,word [page_high]
 movzx edx,word [page_low]
 mov eax,4200h
 push byte 21h
 call [previous_io]
 jnc .restored
 test byte [esp+32],1
 jnz .restored
 mov [esp+28],eax
 or byte [esp+32],1
.restored:
 mov dword [page_frame],0
 popad
 popfd
 ret 4


thread_handle:
 pushfd
 pushad
 test dword [ready],4
 jnz .chain
 mov esi,[esp+36]
 ; Register_Win32_Services follows the original cache initialization.
 ; Both qualified layouts contain the same LEA/A3 store, with up to
 ; sixteen intervening bytes of additional original initialization.
 sub esi,55h
 mov ecx,17
.locate_cache:
 cmp dword [esi],03001848dh
 jne .next_cache
 cmp dword [esi+4],0a3000003h
 je .cache_found
.next_cache:
 inc esi
 loop .locate_cache
 jmp .chain
.cache_found:
 mov edi,[esi+8]
 mov eax,[edi]
 movzx ecx,word [703h]
 shl ecx,4
 add ecx,[ebx+4]
 add ecx,330h
 cmp eax,ecx
 jne .bad
 mov [vwin32_before],eax
 mov [vwin32_slot],edi
 add dword [edi],2
 or dword [ready],4
 jmp .chain
.bad:
 or dword [fault],10h
.chain:
 popad
 popfd
 jmp [previous_thread]

; Select only the known DOSMGR registrations. All other devices chain intact.
int_registration:
 pushfd
 pushad
 cmp eax,2fh
 jne .chain
 test dword [ready],8
 jnz .chain
 cmp dword [esi],0801c458bh
 jne .chain
 cmp dword [esi+4],0567448fch
 jne .chain
 cmp dword [esi+32h],03092b70fh
 jne .chain
 cmp word [esi+36h],3
 jne .chain
 mov [original_int2f],esi
 mov eax,[esi+24h]
 mov [dos_base_slot],eax
 mov eax,[esi+60h]
 mov [vm_data_slot],eax
 mov eax,[esi+85h]
 mov [repeat_command],eax
 mov eax,[esi+92h]
 mov [command_segment_slot],eax
 mov dword [esp+4],int2f_handler
 or dword [ready],8
.chain:
 popad
 popfd
 jmp [previous_int_registration]

callback_registration:
 pushfd
 pushad
 test dword [ready],8
 jz .chain
 test dword [ready],16
 jnz .chain
 cmp word [esi+6],0158bh
 jne .chain
 cmp byte [esi+12],0a1h
 jne .chain
 cmp dword [esi+18h],03092b70fh
 jne .chain
 cmp word [esi+1ch],3
 jne .chain
 mov eax,[esi+8]
 cmp eax,[dos_base_slot]
 jne .chain
 mov eax,[esi+13]
 cmp eax,[vm_data_slot]
 jne .chain
 mov dword [esp+4],application_callback
 or dword [ready],16
.chain:
 popad
 popfd
 pushfd
 cmp esi,application_callback
 je .capture
 popfd
 jmp [previous_callback_registration]
.capture:
 popfd
 call [previous_callback_registration]
 mov [application_far],eax
 ret

; Independent operations use NTDOS's real CurrentPDB, never a DTA mirror.
int2f_handler:
 mov eax,[ebp+28]
 cmp ax,1122h
 je .terminate
 cmp ax,4810h
 je .doskey
 jmp [original_int2f]
.terminate:
 inc dword [terminate_calls]
 vmm_call 4
 jz .pass
 mov edx,[dos_base_slot]
 mov edx,[edx]
 add edx,[ebx+4]
 ; NTDOS Exit_Code follows CurrentPDB and ConC_spsave (332h,334h,336h).
 movzx ecx,word [edx+336h]
 movzx edx,word [edx+332h]
 mov esi,edx
 shl esi,4
 add esi,[ebx+4]
 int 20h
 dd 15000eh
.pass:
 stc
 ret
.doskey:
 inc dword [doskey_calls]
 mov edx,[vm_data_slot]
 mov edx,[edx]
 test byte [ebx+edx],1
 jz .pass
 mov eax,[dos_base_slot]
 mov eax,[eax]
 add eax,[ebx+4]
 movzx eax,word [eax+332h]
 cmp [ebx+edx+2],ax
 jne .pass
 mov esi,[repeat_command]
 bts dword [ebx+edx],15
 jc .copy
 mov esi,[command_segment_slot]
 mov esi,[esi]
 add esi,[ebx+4]
 add esi,0afh
.copy:
 cld
 mov dword [ebp+28],0
 movzx eax,byte [esi]
 inc esi
 movzx edi,word [ebp+60]
 shl edi,4
 movzx ecx,word [ebp+20]
 add edi,ecx
 add edi,[ebx+4]
 movzx ecx,byte [edi]
 dec ecx
 cmp ecx,eax
 jb .length
 mov ecx,eax
.length:
 mov al,cl
 inc edi
 mov [edi],cl
 inc edi
 inc ecx
 rep movsb
 clc
 ret

application_callback:
 inc dword [application_calls]
 vmm_call 4ah
 mov edx,[dos_base_slot]
 mov edx,[edx]
 add edx,[ebx+4]
 movzx edx,word [edx+332h]
 mov eax,[vm_data_slot]
 mov eax,[eax]
 or byte [ebx+eax],30h
 cmp word [ebx+eax+2],0
 jne .notify
 mov [ebx+eax+2],dx
.notify:
 mov esi,edx
 shl esi,4
 add esi,[ebx+4]
 int 20h
 dd 15800dh

; The retail debug menu obtains its selection through In_Debug_Chr. Handle
; option 5 independently, then return an unassigned non-cancel selection so
; the original menu loops normally. Other input and other devices are intact.
debug_input:
 call [previous_debug_input]
 pushfd
 pushad
 test dword [esp+32],40h
 jnz .chain
 cmp al,'5'
 jne .chain
 mov esi,[esp+36]
 cmp dword [esi+0bh],0194840fh
 jne .chain
 cmp dword [esi+1ah],0393b70fh
 jne .chain
 cmp dword [esi+0fdh],01a84b70fh
 jne .chain
 cmp dword [esi+101h],330h
 jne .chain
 call display_pdbs
 mov byte [esp+28],0
 and dword [esp+32],~40h
 inc dword [debug_calls]
.chain:
 popad
 popfd
 ret

display_pdbs:
 pushad
 vmm_call 1
 mov ebx,[ebx+4]
 movzx edx,word [ebx+703h]
 shl edx,4
 movzx ebp,word [ebx+edx+332h]
 mov ecx,512
.next:
 test ebp,ebp
 jz .done
 cmp ebp,0ffefh
 ja .invalid
 mov edi,ebp
 shl edi,4
 add edi,ebx
 mov esi,pdb_heading
 call debug_string
 mov eax,ebp
 call debug_hex
 mov esi,parent_heading
 call debug_string
 movzx eax,word [edi+16h]
 call debug_hex
 mov esi,env_heading
 call debug_string
 movzx eax,word [edi+2ch]
 call debug_hex
 mov esi,newline
 call debug_string
 ; Full 256-byte PSP data preserves visibility of all original PDB fields.
 xor edx,edx
.dump:
 movzx eax,word [edi+edx]
 call debug_hex
 mov al,' '
 call debug_char
 add edx,2
 test edx,15
 jnz .row
 mov esi,newline
 call debug_string
.row:
 cmp edx,256
 jb .dump
 movzx eax,word [edi+16h]
 cmp eax,ebp
 je .done
 mov ebp,eax
 dec ecx
 jnz .next
.invalid:
 mov esi,chain_message
 call debug_string
.done:
 popad
 ret
debug_string:
 pushad
 vmm_call 0c2h
 popad
 ret
debug_char:
 pushad
 vmm_call 0c3h
 popad
 ret
debug_hex:
 pushad
 mov edx,eax
 mov ecx,4
.digit:
 rol dx,4
 movzx eax,dl
 and eax,15
 mov al,[hex_digits+eax]
 call debug_char
 loop .digit
 popad
 ret

%ifdef W9XCORE
pdb_diagnostic:
%else
diagnostic:
%endif
 push eax
%ifdef PDB_TEST_API
 cmp dword [ebp+28],3
 je .doskey_fixture
 cmp dword [ebp+28],2
 je .callback_address
%endif
 cmp dword [ebp+28],1
 je .operations
 mov dword [ebp+28],050424450h
 mov eax,[ready]
 mov [ebp+16],eax
 mov eax,[fault]
 mov [ebp+24],eax
 mov eax,[psp_calls]
 mov [ebp+20],eax
 mov eax,[stage]
 mov [ebp+4],eax
 pop eax
 ret
.operations:
 mov dword [ebp+28],050424450h
 mov eax,[terminate_calls]
 mov [ebp+16],eax
 mov eax,[doskey_calls]
 mov [ebp+24],eax
 mov eax,[application_calls]
 mov [ebp+20],eax
 mov eax,[vmm_before]
 mov [ebp+4],eax
 pop eax
 ret
%ifdef PDB_TEST_API
.doskey_fixture:
 pop eax
 ; Test image only: establish a bounded DOSKey request, execute the production
 ; handler on the real VMM, then restore every borrowed data word atomically.
 pushfd
 pushad
 cli
 mov esi,[command_segment_slot]
 push esi
 push dword [esi]
 mov eax,test_command-0afh
 sub eax,[ebx+4]
 mov [esi],eax
 mov edx,[vm_data_slot]
 mov edx,[edx]
 add edx,ebx
 push edx
 push dword [edx]
 or byte [edx],1
 and dword [edx],0ffff7fffh
 mov eax,[dos_base_slot]
 mov eax,[eax]
 add eax,[ebx+4]
 mov ax,[eax+332h]
 mov [edx+2],ax
 cmp dword [ebp+24],2
 jne .fixture_owner
 or word [edx],8000h
.fixture_owner:
 cmp dword [ebp+24],3
 jne .fixture_call
 xor word [edx+2],1
.fixture_call:
 mov dword [ebp+28],4810h
 call int2f_handler
 setc al
 movzx eax,al
 mov [ebp+16],eax
 pop eax
 pop edx
 mov [edx],eax
 pop eax
 pop edx
 mov [edx],eax
 popad
 popfd
 ret
.callback_address:
 mov dword [ebp+28],050424450h
 mov eax,[application_far]
 mov [ebp+16],eax
 pop eax
 ret
%endif
%ifdef W9XCORE
segment _LDATA
%else
segment _LDATA public align=16 class=DATA use32
global pdbcmp95_ddb
pdbcmp95_ddb:
 dd 0
 dw 300h,7fe3h
 db 0,1
 dw 0
 db 'PDBCMP95'
 dd 010000000h
 dd control,diagnostic,diagnostic,0,0,0,0,0
%endif
previous_psp dd 0
previous_area dd 0
previous_thread dd 0
previous_io dd 0
page_frame dd 0
page_return dd 0
page_low dw 0
page_high dw 0
previous_int_registration dd 0
previous_callback_registration dd 0
previous_debug_input dd 0
original_int2f dd 0
dos_base_slot dd 0
vm_data_slot dd 0
repeat_command dd 0
command_segment_slot dd 0
terminate_calls dd 0
doskey_calls dd 0
application_calls dd 0
application_far dd 0
debug_calls dd 0
ready dd 0
stage dd 0
fault dd 0
psp_calls dd 0
vmm_slot dd 0
vmm_before dd 0
dosmgr_slot dd 0
dosmgr_before dd 0
vwin32_slot dd 0
vwin32_before dd 0
failure_message db 'PDBCMP95: incompatible DOS/Windows layout or incomplete adapter initialization.',13,10,0
pdb_heading db 'PDB ',0
parent_heading db ' parent=',0
env_heading db ' environment=',0
chain_message db 'PDB chain invalid or exceeds 512 entries.',13,10,0
newline db 13,10,0
hex_digits db '0123456789ABCDEF'
%ifdef PDB_TEST_API
test_command db 4,'PDB!',13
%endif
; VMM can recycle the last conventional page before DOSMGR saves the
; following MCB. Reserve it only when the header ends exactly on that
; boundary. Walk the loader's own blocks and free space, never DOS data.
%ifndef PDB_TEST
segment _RCODE public align=16 class=RCODE use16
..start:
%else
align 2 ; Match the linked real-mode segment base in the flat test image.
%endif
bits 16
real_init:
 push es
 mov ah,51h
 int 21h
 mov dx,bx
 xor bx,bx
 cmp dx,100h
 jb .done
 mov ax,dx
 dec ax
 cmp ax,0a000h
 jae .done
 mov es,ax
 cmp [es:1],dx
 jne .done
.walk:
 cmp byte [es:0],'M'
 jne .done
 add ax,[es:3]
 jc .done
 inc ax
 jz .done
 cmp ax,0a000h
 jae .done
 mov es,ax
 cmp word [es:1],0
 je .walk
 cmp [es:1],dx
 je .walk
 cmp al,0ffh
 jne .done
 cmp byte [es:0],'M'
 je .reserve
 cmp byte [es:0],'Z'
 jne .done
.reserve:
 mov bx,page_list-real_init
 mov al,ah
 xor ah,ah
 mov [cs:bx],ax
.done:
 pop es
 xor ax,ax
 xor si,si
 xor edx,edx
 ret
align 2
page_list dw 0,0
bits 32

%ifdef PDB_TEST
align 4
dd control,cb_area,thread_handle,psp_service,diagnostic
dd ready,fault,psp_calls,previous_psp,previous_area,previous_thread
dd int_registration,callback_registration,int2f_handler,application_callback
dd debug_input,display_pdbs,previous_debug_input,debug_calls,real_init,page_io,previous_io
%endif
