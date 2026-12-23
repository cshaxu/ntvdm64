; INT16 returns unread host keys before letting BIOS/VKD drain its own ring.
bios_return:
    pushad
    mov cl,[ebp+client_eax+1]
    test cl,0eeh
    jnz .pass
    mov edi,[vm_offset]
    test edi,edi
    jz .pass
    add edi,ebx
    cmp dword [edi+vm_executable],1
    jne .pass
    cmp dword [edi+vm_waiting],0
    jne .pass
    cmp dword [edi+vm_codepage],0
    je .pass
.fetch:
    cmp dword [edi+vm_return_repeat],0
    jne .translate
    push dword [edi+vm_codepage]
    push dword [edi+vm_generation_high]
    push dword [edi+vm_generation_low]
    mov ebx,[esp+28]
    mov edx,esp
    mov esi,12
    host_notify 12
    add esp,12
    cmp eax,259
    je .pass
    test eax,eax
    jz .received
    mov [irq_error],eax
.pass:
    popad
    stc
    ret
.received:
    mov [edi+vm_return_word],ebx
    mov [edi+vm_return_repeat],edx
.translate:
    mov ax,[edi+vm_return_word]
    test cl,10h
    jnz .extended
    cmp ah,0e0h
    jne .standard
    mov ah,1ch
    cmp al,13
    je .ready
    cmp al,10
    je .ready
    mov ah,35h
    jmp .ready
.standard:
    cmp ah,84h
    ja .drop
    test ah,ah
    jz .ready
    cmp al,0e0h
    je .zero
    cmp al,0f0h
    jne .ready
.drop:
    mov dword [edi+vm_return_repeat],0
    jmp .fetch
.extended:
    test ah,ah
    jz .ready
    cmp al,0f0h
    jne .ready
.zero:
    xor al,al
.ready:
    mov [ebp+client_eax],ax
    test cl,1
    jz .consume
    and dword [ebp+client_flags],~40h
    jmp .done
.consume:
    dec dword [edi+vm_return_repeat]
.done:
    popad
    clc
    ret

; One nested client frame per ownership change. Restore exactly the
; visibility calls borrowed from the original per-VM INT33 driver.
mouse_install:
    pushad
    mov esi,borrow_mouse
    jmp run_mouse
mouse_restore:
    pushad
    mov esi,return_mouse
run_mouse:
    mov edi,[vm_offset]
    add edi,ebx
    call nested
    popad
    ret
invoke_mouse:
    pushad
    mov [ebp+client_eax],dx
    mov eax,33h
    vmm_call 84h
    popad
    ret
borrow_mouse:
    mov dword [edi+vm_mouse_saved],1
    mov dword [edi+vm_mouse_mask],7fh
    mov eax,[mouse_callback]
    mov [edi+vm_mouse_address],eax
    call swap_mouse
    mov edx,2ah
    call invoke_mouse
    movsx ecx,word [ebp+client_eax]
    mov dword [edi+vm_mouse_shows],0
    neg ecx
    jle .done
    mov [edi+vm_mouse_shows],ecx
    mov edx,1
.show:
    call invoke_mouse
    loop .show
.done:
    ret
return_mouse:
    cmp dword [edi+vm_mouse_saved],0
    je .done
    mov dword [edi+vm_mouse_saved],0
    xor ecx,ecx
    xchg ecx,[edi+vm_mouse_shows]
    jecxz swap_mouse
    mov edx,2
.hide:
    call invoke_mouse
    loop .hide
    jmp swap_mouse
.done:
    ret
swap_mouse:
    mov ax,[edi+vm_mouse_mask]
    mov [ebp+client_ecx],ax
    mov ax,[edi+vm_mouse_address]
    mov [ebp+client_edx],ax
    mov ax,[edi+vm_mouse_address+2]
    mov [ebp+56],ax                 ; Client_ES
    mov edx,14h
    call invoke_mouse
    mov ax,[ebp+client_ecx]
    mov [edi+vm_mouse_mask],ax
    mov ax,[ebp+client_edx]
    mov [edi+vm_mouse_address],ax
    mov ax,[ebp+56]
    mov [edi+vm_mouse_address+2],ax
    ret

; Both event packets carry the current VM's continuation, never the
; foreground VM's. EDX addresses the BIOS data area, EDI the owner CB.
input_owner:
    mov edi,[vm_offset]
    test edi,edi
    jz .none
    add edi,ebx
    cmp dword [edi+vm_executable],1
    jne .none
    mov edx,[ebx+4]
    add edx,400h
    mov ecx,[edi+vm_token_low]
    or ecx,[edi+vm_token_high]
    ret
.none:
    xor ecx,ecx
    ret
mouse_event:
    pushad
    call input_owner
    jz .done
    movzx eax,byte [edx+96h]
    shl eax,16
    mov ax,[edx+17h]
    push eax
    movzx eax,word [ebp+client_edx]
    shr eax,3
    push eax
    movzx eax,word [ebp+client_ecx]
    shr eax,3
    cmp byte [edx+49h],1
    ja .column
    shr eax,1
.column:
    push eax
    movzx eax,word [ebp+client_ebx]
    push eax
    movzx eax,word [ebp+client_eax]
    push eax
    push dword [edi+vm_token_high]
    push dword [edi+vm_token_low]
    mov edx,esp
    mov esi,28
    host_notify 13
    add esp,28
    test eax,eax
    jz .done
    mov [irq_error],eax
.done:
    popad
    vmm_call 4ah
    ret

; INT15: 4F supplies physical breaks and modifiers. 9102 supplies the
; BIOS-translated make. Roll the ring tail back only after acceptance.
bios_character:
    pushfd
    pushad
    mov ax,[ebp+client_eax]
    cmp ah,4fh
    je .owner
    cmp ax,9102h
    jne .pass
.owner:
    call input_owner
    jz .pass
    mov ecx,[edi+vm_physical]
    cmp ax,9102h
    je .translated
    mov dword [edi+vm_physical],0
    cmp al,0e0h
    jae .pass
    test byte [edx+96h],0c1h
    jnz .pass
    movzx ecx,al
    and ecx,7fh
    jz .pass
    test byte [edx+96h],2
    jz .scan
    or cl,80h
.scan:
    mov [edi+vm_physical],ecx
    xor esi,esi
    xor ebp,ebp
    test al,80h
    jnz .raw
    inc esi
    cmp cl,2ah
    je .raw
    cmp cl,36h
    je .raw
    cmp al,1dh
    je .raw
    cmp al,38h
    je .raw
.pass:
    popad
    popfd
    stc
    ret
.raw:
    xor eax,eax
    jmp .send
.translated:
    test ecx,ecx
    jz .pass
    movzx ebp,word [edx+1ch]
    cmp bp,[edx+1ah]
    je .pass
    movzx eax,word [edx+80h]
    movzx esi,word [edx+82h]
    cmp ebp,eax
    jb .pass
    cmp ebp,esi
    jae .pass
    mov ebx,ebp
    or ebx,eax
    or ebx,esi
    test bl,1
    jnz .pass
    cmp ebp,eax
    jne .tail
    mov ebp,esi
.tail:
    sub ebp,2
    movzx eax,word [edx+ebp]
    mov esi,1
    test ah,ah
    jnz .send
    inc esi
    xor ecx,ecx
.send:
    push edx
    movzx ebx,byte [edx+96h]
    push ebx
    movzx ebx,word [edx+17h]
    push ebx
    push eax
    push esi
    push ecx
    push dword [edi+vm_token_high]
    push dword [edi+vm_token_low]
    mov ebx,[esp+48]
    mov edx,esp
    mov esi,28
    host_notify 11
    cmp dword [esp+16],0
    lea esp,[esp+28]
    pop edx
    jz .pass
    test eax,eax
    jnz .pass
    mov [edx+1ch],bp
    jmp .pass
