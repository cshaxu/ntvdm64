; VMM passes the actual VM in EBX. Administrative B2 calls overwrite it.
control:
    pushad
    test eax,eax
    jz .critical
    cmp eax,5
    je .close
    mov edi,[vm_offset]
    test edi,edi
    jnz .instance
    cmp eax,1
    je .fail
    cmp eax,7
    je .fail
.ok:
    clc
    popad
    ret
.fail:
    stc
    popad
    ret
.close:
    call disarm
    jmp .ok
.retire:
    btr dword [edi+vm_executable],0
    jnc .ok
    mov edx,[edi+vm_generation_low]
    mov esi,[edi+vm_generation_high]
    host_notify 5
    jmp .ok
.destroy:
    call command_buffer_free
    call release_vm
    jmp .ok
.instance:
    add edi,ebx
    cmp eax,0bh
    je .retire
    cmp eax,0ch
    je .destroy
    cmp eax,1
    je .create
    cmp eax,7
    jne .ok
.create:
    cmp dword [edi+vm_executable],0
    jne .ok
    mov edx,[generation]
    mov esi,[generation+4]
    add edx,1
    adc esi,0
    jc .fail
    mov [generation],edx
    mov [generation+4],esi
    push edi
    cld
    xor eax,eax
    mov ecx,vm_size/4
    rep stosd
    pop edi
    mov [edi+vm_generation_low],edx
    mov [edi+vm_generation_high],esi
    vmm_call 25h
    jc .fail
    mov [edi+vm_semaphore],eax
    inc dword [edi+vm_executable]
    cmp dword [esp+28],1
    jne .register
    call arm
    jc .undo
.register:
    mov ebx,[esp+16]
    mov edx,[edi+vm_generation_low]
    mov esi,[edi+vm_generation_high]
    host_notify 4
    test eax,eax
    jnz .rollback
    cmp dword [esp+28],1
    jne .ok
    mov eax,15h
    mov esi,bios_character
    vmm_call 41h
    jc .rollback
    mov eax,16h
    mov esi,bios_return
    vmm_call 41h
    jc .rollback
    jmp .ok
.rollback:
    cmp dword [esp+28],1
    jne .undo
    call disarm
.undo:
    call release_vm
    stc
    popad
    ret
.critical:
    push dword 0
    push dword vm_size
    vmm_call 0a7h
    add esp,8
    test eax,eax
    jz .alloc_failed
    mov [vm_offset],eax
%macro callback 2
    mov esi,%1
    xor edx,edx
    vmm_call 0bh
    test eax,eax
    jz .alloc_failed
    mov [%2],eax
%endmacro
    callback v86_call,v86_callback
    callback command_return,command_callback
    callback mouse_event,mouse_callback
    popad
    ret
.alloc_failed:
    stc
    popad
    ret

release_vm:
    xor eax,eax
    mov [edi+vm_executable],eax
    xchg eax,[edi+vm_semaphore]
    test eax,eax
    jz .done
    vmm_call 26h
.done:
    ret

arm:
    pushad
    push dword 304h
    push dword 8192+font_v86_end-font_v86
    vmm_call 0a8h
    add esp,8
    test eax,eax
    jz .fail
    mov [directory_buffer],eax
    host_notify 0
    test eax,eax
    jnz .fail
    mov edi,irq_descriptor
    mov [edi],bx
    vpicd_call 1
    jc .cancel
    mov [irq_handle],eax
    vpicd_call 9
    xor esi,esi
    mov edx,[command_callback]
    host_notify 1
    test eax,eax
    jz .return
    call disarm
    jmp .fail
.cancel:
    host_notify 3
.fail:
    stc
.return:
    popad
    ret

disarm:
    pushad
    mov eax,[irq_handle]
    test eax,eax
    jz .done
    vpicd_call 8
    host_notify 3
    xor eax,eax
    xchg eax,[irq_handle]
    vpicd_call 11h
.done:
    popad
    ret

; Only dereference a live handle, and require its complete generation.
lookup:
    mov edi,ebx
    vmm_call 3
    mov ecx,ebx
.scan:
    cmp ebx,edi
    je .found
    vmm_call 3bh
    cmp ebx,ecx
    jne .scan
.bad:
    stc
    ret
.found:
    mov edi,[vm_offset]
    add edi,ebx
    cmp dword [edi+vm_executable],1
    jne .bad
    cmp edx,[edi+vm_generation_low]
    jne .bad
    cmp esi,[edi+vm_generation_high]
    jne .bad
    mov eax,[edi+vm_semaphore]
    ret

notification_interrupt:
    pushad
    host_notify 2
    test eax,eax
    jnz .error
    mov [irq_serial_low],edx
    mov [irq_serial_high],esi
.next:
    mov edx,[irq_serial_low]
    mov esi,[irq_serial_high]
    host_notify 6
    cmp eax,259
    je .empty
    test eax,eax
    jnz .error
    call lookup
    jc .next
    vmm_call 28h
    jmp .next
.error:
    mov [irq_error],eax
    mov eax,[irq_handle]
    vpicd_call 8
    jmp .eoi
.empty:
    inc dword [irq_count]
.eoi:
    mov eax,[irq_handle]
    vpicd_call 4
    popad
    clc
    ret

v86_call:
    call api
    vmm_call 4ah
    ret

api:
    pushad
    mov edi,[vm_offset]
    test edi,edi
    jz .reject
    add edi,ebx
    cmp dword [edi+vm_executable],1
    jne .reject
    movzx eax,word [ebp+client_eax]
    cmp eax,9
    ja .reject
    jmp [.dispatch+eax*4]
.dispatch:
    dd .identity,.address,.wait,.signal,.count,.status
%ifdef MLTITASK_DIAGNOSTIC
    dd .publish,.reject,.signal,.command
.publish:
    host_notify 248
    test eax,eax
    jnz .reject
    jmp .pair
%else
    dd .reject,.reject,.reject,.command
%endif
.address:
    mov edx,[v86_callback]
    test edx,edx
    jz .reject
    jmp .write
.command:
    mov edx,[command_callback]
.write:
    mov [ebp+client_edx],edx
    jmp .ok
.wait:
    bts dword [edi+vm_waiting],0
    jc .reject
    mov eax,[edi+vm_semaphore]
    xor ecx,ecx
    vmm_call 27h
    mov edi,[vm_offset]
    add edi,ebx
    mov dword [edi+vm_waiting],0
    cmp dword [edi+vm_executable],1
    je .ok
.reject:
    mov dword [ebp+client_eax],1
    or byte [ebp+client_flags],1
    popad
    ret
.signal:
    mov ebx,[ebp+client_ebx]
    mov edx,[ebp+client_edx]
    mov esi,[ebp+client_esi]
    call lookup
    jc .reject
    mov ecx,[ebx]
    and ecx,400h
    or ecx,[edi+vm_waiting]
    mov [ebp+client_ecx],ecx
%ifdef MLTITASK_DIAGNOSTIC
    cmp word [ebp+client_eax],8
    jne .direct
    host_notify 249
    test eax,eax
    jnz .reject
    jmp .ok
.direct:
%endif
    vmm_call 28h
    jmp .ok
.count:
    mov esi,ebx
    xor ecx,ecx
.more:
    mov edi,[vm_offset]
    add ecx,[ebx+edi+vm_executable]
    vmm_call 3bh
    cmp ebx,esi
    jne .more
    mov eax,ecx
    jmp .return
.status:
    cmp dword [irq_error],0
    jne .reject
    movzx eax,word [irq_descriptor]
    mov [ebp+client_ebx],eax
    mov eax,[irq_count]
    mov [ebp+client_ecx],eax
    mov edx,[irq_serial_low]
    mov esi,[irq_serial_high]
.pair:
    mov [ebp+client_edx],edx
    mov [ebp+client_esi],esi
.ok:
    xor eax,eax
.return:
    mov [ebp+client_eax],eax
    and byte [ebp+client_flags],0feh
    popad
    ret
.identity:
    mov [ebp+client_ebx],ebx
    mov dword [ebp+client_ecx],1
    mov eax,[edi+vm_generation_low]
    mov [ebp+client_edx],eax
    mov eax,[edi+vm_generation_high]
    mov [ebp+client_esi],eax
    mov eax,4e544d56h
    jmp .return
