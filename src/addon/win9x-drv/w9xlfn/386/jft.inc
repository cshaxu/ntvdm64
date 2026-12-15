; Internal bridge, EAX=operation, ESI=16-byte token/result on ring0 stack.
; The SYS callback owns PSP/table interpretation and all storage mutation.
jft_call:
 pushad
 sub esp,108
 mov edi,esp
 vmm_call 8dh
 vmm_call 1
 mov ebp,[ebx+CB_CLIENT_POINTER]  ; pushad preserves the service caller's EBP.
 vmm_call 82h
 mov esi,[esp+112]
 mov ax,[esp+136]
 mov [ebp+1ch],ax
 mov ax,[esi]
 mov [ebp+10h],ax
 mov ax,[esi+2]
 mov [ebp+18h],ax
 mov eax,[esi+4]
 mov [ebp+14h],eax
 movzx ecx,word [jft_entry+2]
 movzx edx,word [jft_entry]
 vmm_call 4ch
 vmm_call 85h
 mov esi,[esp+112]
 mov ax,[ebp+10h]
 mov [esi],ax
 mov ax,[ebp+18h]
 mov [esi+2],ax
 mov eax,[ebp+14h]
 mov [esi+4],eax
 movzx eax,word [ebp+1ch]
 mov [esi+8],eax
 mov eax,[ebp+2ch]
 mov [esi+12],eax
 vmm_call 86h
 mov esi,esp
 vmm_call 8eh
 add esp,108
 popad
 ret

jft_dos_exit:
 jmp short .body
 jmp [jft_previous_int]
.body:
 pushfd
 cmp eax,21h
 jne .chain
 ; Exec_Int callers may use EBP for their own stack. Read AH from the
 ; same VM client frame that Save_Client_State saves for nested calls.
 pushad
 vmm_call 1
 mov ebp,[ebx+CB_CLIENT_POINTER]
 cmp byte [ebp+1dh],4ch
 popad
 jne .chain
 popfd
 lea esp,[esp-20]
 pushfd
 pushad
 lea esi,[esp+36]
 vmm_call 1
 mov [esi+16],ebx
 mov dword [esi],0
 mov dword [esi+4],0
 xor eax,eax
 call jft_call
 popad
 popfd
 call [jft_previous_int]
 pushfd
 pushad
 lea esi,[esp+36]
 cmp dword [esi+8],0
 jne .done
 test byte [esi+12],1
 jnz .done
 vmm_call 1
 cmp ebx,[esi+16]
 jne .done
 mov eax,1
 call jft_call
.done:
 popad
 popfd
 lea esp,[esp+20]
 ret
.chain:
 popfd
 jmp [jft_previous_int]
