; Fault in and lock the source before the original DOS converter reserves its
; transfer buffer. Otherwise a nested file page-in can find no free buffer.
; Lock ownership lives on this synchronous invocation stack, not in globals.
write_source_pages:
 push dword 0                 ; byte count, then page count
 push dword 0                 ; linear page
 pushfd
 pushad
 vmm_call 1
 push dword 0
 push ebx
 movzx eax,word [ebp+28h]
 push eax
 vmm_call 7bh
 add esp,12
 mov ecx,[ebp+18h]
 test edx,00400000h
 jnz .count_ready
 movzx ecx,cx
.count_ready:
 test ecx,ecx
 jz .empty
 push ecx
 call acquire_request
 pop ecx
 jc .recursive
 mov [esp+40],ecx
 mov [client_extent],ecx
 mov eax,[ebp+14h]
 mov [client_offset],eax
 mov ax,[ebp+3ch]
 mov [client_selector],ax
 mov dword [client_write],0
 call map_client_path
 jc .map_failed
 cmp ecx,[esp+40]
 jne .map_failed
 mov eax,esi
 add eax,ecx
 jc .map_failed
 dec eax
 shr eax,12
 shr esi,12
 sub eax,esi
 inc eax
 mov [esp+36],esi
 mov [esp+40],eax
 mov edi,eax
 shl esi,12
.validate:
 push edi
 call readable_page
 pop edi
 jc .map_failed
 add esi,4096
 dec edi
 jnz .validate
 push dword 0
 push dword [esp+44]
 push dword [esp+44]
 vmm_call 67h
 add esp,12
 cmp eax,[esp+40]
 jne .map_failed
 call release_request
 push dword 0
 push dword [esp+44]
 push dword [esp+44]
 vmm_call 63h
 add esp,12
 test eax,eax
 jz .lock_failed
 popad
 popfd
 call [previous_pm]
 pushfd
 pushad
 push dword 0
 push dword [esp+44]
 push dword [esp+44]
 vmm_call 64h
 add esp,12
 popad
 popfd
 lea esp,[esp+8]
 ret
.empty:
 popad
 popfd
 lea esp,[esp+8]
 jmp [previous_pm]
.map_failed:
 call release_request
 mov eax,87
 jmp .error
.lock_failed:
 mov eax,8
 jmp .error
.recursive:
 mov eax,5
.error:
 mov [ebp+1ch],ax
 or dword [ebp+2ch],1
 call publish_error
 popad
 popfd
 lea esp,[esp+8]
 ret
; Win32 DOS 6900 uses a selector and a full-width offset. NTDOS consumes
; a real-mode DS:DX. Reuse the serialized transfer area and DOS volume lookup.
media_query:
 pushfd
 pushad
 call acquire_request
 jc .recursive
 inc dword [requests]
 vmm_call 1
 mov ax,[ebp+3ch]
 mov [client_selector],ax
 mov eax,[ebp+14h]
 mov [client_offset],eax
 mov dword [client_extent],25
 mov dword [client_binary],1
 mov dword [client_write],0
 call map_client_path
 jc .invalid
 cmp ecx,25
 jne .invalid
 mov edi,[path_buffer]
 call copy_path
 jc .invalid
 mov edi,[path_buffer]
 cmp word [edi],0
 jne .invalid
 sub esp,116
 mov edi,esp
 vmm_call 8dh
 vmm_call 82h
 mov eax,[path_buffer]
 shr eax,4
 mov [ebp+3ch],ax
 mov dword [ebp+14h],0
 mov word [ebp+1ch],6900h
 mov eax,21h
 vmm_call 84h
 mov ax,[ebp+1ch]
 mov [esp+108],ax
 mov eax,[ebp+2ch]
 mov [esp+112],eax
 vmm_call 86h
 mov esi,esp
 vmm_call 8eh
 mov ax,[esp+108]
 mov [ebp+1ch],ax
 mov eax,[esp+112]
 and eax,1
 and dword [ebp+2ch],0fffffffeh
 or [ebp+2ch],eax
 add esp,116
 test eax,eax
 jnz .failed
 mov dword [client_write],1
 call map_client_path
 jc .invalid
 cmp ecx,25
 jne .invalid
 mov edi,[path_buffer]
 call copy_path
 jc .invalid
 inc dword [successes]
 jmp .done
.invalid:
 mov word [ebp+1ch],87
 or dword [ebp+2ch],1
.failed:
 call publish_error
 inc dword [failures]
.done:
 mov ax,[ebp+1ch]
 mov [last_ax],ax
 mov eax,[ebp+2ch]
 and eax,1
 mov [last_cf],eax
 call release_request
 popad
 popfd
 ret
.recursive:
 mov word [ebp+1ch],5
 or dword [ebp+2ch],1
 call publish_error
 popad
 popfd
 ret
