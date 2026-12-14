; Independently authored NIDDB lifecycle companion, T479 S6 candidate.
; ABI provenance / bounded contract: README.md. Not original INSIGNIA code.
bits 32
%macro vmm_call 1
    int 0x20
    dd 0x00010000 + %1
%endmacro
%macro vpicd_call 1
    int 0x20
    dd 0x00030000 + %1
%endmacro
%macro niddb_call 1
    mov eax,%1
    clc
    db 0xc4,0xc4,0xb1
%endmacro

segment _LTEXT public align=16 class=CODE use32
global control
control:
    pushad
    cmp eax,0                       ; Sys_Critical_Init
    je .allocate
    cmp eax,1                       ; Device_Init, before instance snapshot
    je .instance_byte
    cmp eax,3                       ; Sys_VM_Init
    je .system_vm
    cmp eax,7                       ; Create_VM, before any fallible VM_Init
    je .new_vm
    cmp eax,9                       ; VM_Init
    je .initial_cursor
    cmp eax,0x0f                    ; Set_Device_Focus
    je .focus
    cmp eax,0x0b                    ; VM_Not_Executeable
    je .retire
    cmp eax,5                       ; System_Exit
    je .shutdown
    cmp eax,0x17                    ; Device_Reboot_Notify
    je .shutdown
.ok:
    popad
    clc
    ret
.fail:
    popad
    stc
    ret
.allocate:
    push dword 0
    push dword 4                   ; created flag in each VMM control block
    vmm_call 0xa7
    add esp,8
    test eax,eax
    jz .fail
    mov [vm_offset],eax
    ; VMM owns this immutable, shared V86 callback for the Windows lifetime.
    push dword 4                   ; GVDAParaAlign; not instanced or reclaimed
    push dword 4
    vmm_call 0xa8                   ; _Allocate_Global_V86_Data_Area
    add esp,8
    test eax,eax
    jz .fail
    cmp eax,0xffff0                 ; must be representable as real DS:0000
    ja .fail
    mov dword [eax],0xcbbfc4c4      ; original BOP BF, RETF
    shr eax,4
    mov [mouse_segment],ax
    mov eax,0x2f
    mov esi,mouse_broadcast
    vmm_call 0x41                  ; Hook_V86_Int_Chain
    jc .fail
    jmp .ok
.instance_byte:
    ; Resolve DOS-owned CDS location via the existing authenticated host BOP.
    push ebx
    mov eax,0x4e544d56
    mov ecx,6
    db 0xc4,0xc4,0xb1
    pop ebx
    test eax,eax
    jnz .fail
    mov [directory_instance+8],edx
    mov [directory_instance+12],esi
    push dword 0
    push dword instance_item
    vmm_call 0xa6                   ; _AddInstanceItem, initialization-only
    add esp,8
    test eax,eax
    jz .fail
    push dword 0
    push dword directory_instance
    vmm_call 0xa6
    add esp,8
    test eax,eax
    jz .fail
    jmp .ok
.system_vm:
    niddb_call 3                    ; original snapshot -> system VM instance
    jmp .created
.new_vm:
    mov edi,[vm_offset]
    mov dword [ebx+edi],0           ; do not inherit the system VM's live flag
    ; Allocate before Init_VM/BIOS work can touch the inherited instance.
    niddb_call 9                    ; original snapshot -> fresh child instance
.created:
    jc .fail
    cmp eax,80                     ; original MAX_VMS; never truncate a result
    jae .fail
    mov edx,[ebx+4]
    mov [edx+0x4ac],al
    mov edi,[vm_offset]
    mov dword [ebx+edi],1
    jmp .ok
; If no VMD claimed the callback, follow the VDD's physical display.
; The system VM draws the Windows arrow over every windowed DOS box.
.initial_cursor:
    cmp byte [mouse_claimed],0
    jne .ok
    ; Ask only after the original virtual devices have initialized.
    ; An exclusive request cannot displace another IRQ9 provider.
    cmp dword [mouse_irq_handle],0
    jne .refresh
    mov edi,mouse_irq_descriptor
    vpicd_call 1                    ; Virtualize_IRQ
    jc .refresh
    mov [mouse_irq_handle],eax
    vpicd_call 9                    ; Physically_Unmask
.refresh:
    call .update
    jmp .ok
.focus:
    cmp byte [mouse_claimed],0
    jne .ok
    test edx,edx                   ; all devices or just the display
    jz .display
    cmp edx,0x0a
    jne .ok
.display:
    cmp [display_vm],ebx
    je .ok
    xchg [display_vm],ebx
    test ebx,ebx
    jz .current
    call .update
.current:
    mov ebx,[display_vm]
    call .update
    jmp .ok
.update:
    vmm_call 4                     ; Test_Sys_VM_Handle
    jz .done
    mov esi,refresh_cursor
    vmm_call 0x0f                  ; Schedule_VM_Event in the target VM
.done:
    ret
.retire:
    cmp [display_vm],ebx
    jne .release
    mov dword [display_vm],0
.release:
    mov edi,[vm_offset]
    test edi,edi
    jz .ok
    cmp dword [ebx+edi],0
    je .ok                         ; creation failed before NIDDB registration
    mov dword [ebx+edi],0
    niddb_call 0x0b
    jmp .ok
.shutdown:
    xor eax,eax
    xchg eax,[mouse_irq_handle]
    test eax,eax
    jz .reset
    vpicd_call 0x11                 ; Force_Default_Behavior
.reset:
    ; Reuse the original NIDDB-only reset for this bounded companion.
    ; Original System_Exit additionally calls unavailable VDD instance-page
    ; marking cleanup. This addon registers no such VDD marks. See README.
    niddb_call 0x17
    jmp .ok

; VPICD supplies the IRQ handle in EAX. Route to the display owner,
; including full-screen DOS. Before focus or after retirement use Windows.
mouse_irq:
    push ebx
    mov ebx,[display_vm]
    test ebx,ebx
    jnz .deliver
    vmm_call 3                      ; Get_Sys_VM_Handle
.deliver:
    vpicd_call 2                    ; Set_Int_Request
    pop ebx
    clc
    ret

mouse_eoi:
    push eax
    vpicd_call 4                    ; Phys_EOI
    pop eax
    vpicd_call 3                    ; Clear_Int_Request
    ret

; Protected-mode delivery can still see the system VM's low memory.
; Execute the existing V86 callback just as the mouse provider does.
; BOP BF selects NIDDB from the running VM's instanced BIOS byte.
; Recheck ownership at delivery in case focus changed before dispatch.
refresh_cursor:
    pushad
    mov edi,[vm_offset]
    cmp dword [ebx+edi],1
    jne .out
    sub esp,108
    mov edi,esp
    vmm_call 0x8d                   ; Save_Client_State
    vmm_call 0x82                   ; Begin_Nest_V86_Exec
    mov eax,2
    cmp [display_vm],ebx
    jne .apply
    inc eax
.apply:
    mov [ebp+28],ax
    mov cx,[mouse_segment]
    xor edx,edx
    vmm_call 0x48                   ; Simulate_Far_Call
    vmm_call 0x85                   ; Resume_Exec through the V86 RETF
    vmm_call 0x86                   ; End_Nest_Exec
    mov esi,esp
    vmm_call 0x8e                   ; Restore_Client_State
    add esp,108
.out:
    popad
    ret

; VMD's real-mode driver query. Original NIDDB owns the per-VM state.
; EBP is the VMM Client_Reg_Struc; leave all unrelated broadcasts untouched.
mouse_broadcast:
    cmp word [ebp+28],0x1607
    jne .chain
    cmp word [ebp+16],0x000c
    jne .chain
    cmp word [ebp+24],0
    je .instanced
    cmp word [ebp+24],1
    jne .chain
    push eax
    mov byte [mouse_claimed],1
    mov ax,[mouse_segment]
    mov [ebp+60],ax                 ; Client_DS (not Client_ES)
    pop eax
    mov word [ebp+4],0              ; Client_SI
    mov word [ebp+28],0             ; supported callback
    clc
    ret
.instanced:
    mov word [ebp+24],1             ; mouse state already virtualized by NIDDB
    clc
    ret
.chain:
    stc
    ret

segment _LDATA public align=16 class=DATA use32
global insignia_ddb
insignia_ddb:
    dd 0
    dw 0x300,0                      ; no callable VxD API/device ID
    db 0,1
    dw 0
    db 'NIDDB   '
    dd 0x80000000
    dd control,0,0,0,0,0,0,0
mouse_irq_handle: dd 0
mouse_irq_descriptor:
    dw 9,0
    dd mouse_irq,0,mouse_eoi,0,0,500
vm_offset: dd 0
display_vm: dd 0
mouse_segment: dw 0
mouse_claimed: db 0
    align 4, db 0
instance_item:
    dd 0,0,0x4ac,1,0x200            ; V86 address (not CB_High_Linear), ALWAYS_Field

directory_instance: dd 0,0,0,0,0x200 ; original DOS-owned CDS, ALWAYS_Field
