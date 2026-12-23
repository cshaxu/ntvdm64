; ESI names a nested operation. Return its EAX, EDX, ESI after restoring
; the complete V86 client, including the alternate stack frame.
nested:
    pushad
    sub esp,108
    mov edi,esp
    vmm_call 8dh
    vmm_call 82h
    mov edi,[esp+108]
    mov edx,[esp+128]
    mov ebx,[esp+124]
    call dword [esp+112]
    mov [esp+136],eax
    mov [esp+128],edx
    mov [esp+112],esi
    vmm_call 86h
    mov esi,esp
    vmm_call 8eh
    add esp,108
    popad
    ret

int10:
    pushad
    mov eax,10h
    vmm_call 84h
    popad
    ret

; EDX points to the private directory snapshot. Read DOS in this VM only.
directory:
    push edx
    push ebx
    mov eax,[directory_buffer]
    shr eax,4
    mov [ebp+60],ax
    mov word [ebp+client_esi],0
    mov al,[esp+12+client_eax]
    inc al
    mov [ebp+client_edx],al
    mov word [ebp+client_eax],4700h
    call .dos
    pop ebx
    pop edi
    jc .error
    mov eax,3c04h
    vmm_call 1ch
    cmp eax,-1
    je .bad
    mov esi,eax
    mov ecx,16
    cld
    rep movsd
    mov word [ebp+client_eax],6601h
    call .dos
    jc .error
    movzx eax,word [ebp+client_ebx]
    mov edi,[vm_offset]
    mov [ebx+edi+vm_codepage],eax
    xor eax,eax
    ret
.dos:
    mov eax,21h
    vmm_call 84h
    bt dword [ebp+client_flags],0
    ret
.error:
    movzx eax,word [ebp+client_eax]
    ret
.bad:
    mov eax,487
    ret

command_return:
    pushad
    vmm_call 4ah
    mov ebx,[esp+16]
    mov edi,[vm_offset]
    add edi,ebx
    mov eax,5023
    cmp dword [edi+vm_executable],1
    jne .busy
    bts dword [edi+vm_waiting],0
    jc .busy
    sub esp,64
    mov edx,esp
    mov esi,directory
    call nested
    test eax,eax
    jnz .discard
    call command_screen
    test eax,eax
    jz .admit
.discard:
    add esp,64
    mov dword [edi+vm_waiting],0
.busy:
    mov [ebp+client_eax],al
    and byte [ebp+client_flags],0feh
    popad
    ret
.admit:
    call mouse_install
    mov ecx,esp
    push esi
    push edx
    push ecx
    push dword [ebx+4]
    push ebp
    mov edx,esp
    mov esi,20
    host_notify 7
    add esp,84
    mov ecx,ebx
    mov ebx,[esp+16]
    call command_buffer_free
    test eax,eax
    jnz .finish
    mov [edi+vm_token_low],ecx
    mov [edi+vm_token_high],edx
    mov dword [edi+vm_physical],0
.wait:
    mov ebx,[esp+16]
    mov eax,[edi+vm_semaphore]
    mov ecx,5                     ; keep virtual IRQs enabled while blocked
    vmm_call 27h
    mov ebx,[esp+16]
    mov edi,[vm_offset]
    add edi,ebx
    mov edx,[edi+vm_token_low]
    mov esi,[edi+vm_token_high]
    call command_apply_work
    test eax,eax
    jnz .finish
    test ecx,ecx
    jnz .wait
    host_notify 8
    cmp eax,996
    je .wait
    test eax,eax
    jnz .finish
    test edx,edx
    jnz .reenter
    mov al,bl
.finish:
    mov [ebp+client_eax],al
    and byte [ebp+client_flags],0feh
    jmp .cleanup
.reenter:
    or byte [ebp+client_flags],1
.cleanup:
    mov ebx,[esp+16]
    call mouse_restore
    xor eax,eax
    mov [edi+vm_token_low],eax
    mov [edi+vm_token_high],eax
    mov [edi+vm_waiting],eax
    popad
    ret
command_buffer_free:
    pushad
    mov edi,[vm_offset]
    xor eax,eax
    xchg eax,[ebx+edi+vm_io_buffer]
    test eax,eax
    jz .done
    push dword 0
    push eax
    vmm_call 51h
    add esp,8
.done:
    popad
    ret

; One receipt per output, including a negative application result.
command_apply_work:
    pushad
    xor eax,eax
    mov [esp+24],eax
    times 5 push eax
    push esi
    push edx
    mov edx,esp
    mov esi,28
    host_notify 9
    cmp eax,1168
    je .empty
    cmp eax,122
    jne .return
    mov ecx,[esp+20]
    mov eax,13
    cmp ecx,screen_header
    jb .acknowledge
    cmp ecx,100000h
    ja .acknowledge
    push dword 0
    push ecx
    vmm_call 4fh
    add esp,8
    test eax,eax
    jz .oom
    mov [esp+16],eax
    mov ebx,[esp+44]
    mov edi,[vm_offset]
    mov [ebx+edi+vm_io_buffer],eax
    mov edx,esp
    mov esi,28
    host_notify 9
    test eax,eax
    jnz .acknowledge
    mov ebx,[esp+44]
    mov edx,[esp+16]
    mov esi,[esp+20]
    call command_screen_apply
.screen_applied:
    test eax,eax
    jnz .acknowledge
    pushad
    mov ebx,[esp+76]
    xor eax,eax
    mov ecx,41ah
    xor edx,edx
    xor esi,esi
    int 20h
    dd 170002h                   ; SHELL refresh when VM timers are stalled
    popad
    jmp .acknowledge
.oom:
    mov eax,8
.acknowledge:
    mov [esp+24],eax
    mov ebx,[esp+44]
    call command_buffer_free
    mov edx,esp
    mov esi,28
    host_notify 10
    mov dword [esp+52],1
    jmp .return
.empty:
    xor eax,eax
.return:
    mov [esp+56],eax
    add esp,28
    popad
    ret
