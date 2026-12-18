cpu 386
; Independently authored NIDDB lifecycle companion, T479 S6 candidate.
; ABI provenance / bounded contract: README.md. Not original INSIGNIA code.
bits 32
%macro vmm_call 1
    int 0x20
    dd 0x00010000 + %1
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
    mov eax,[insignia_ddb+0x2c]    ; DDB_Reference_Data from real-mode init
    test eax,eax
    jz .fail
    mov [directory_instance+8],eax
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
.retire:
    mov edi,[vm_offset]
    test edi,edi
    jz .ok
    cmp dword [ebx+edi],0
    je .ok                         ; creation failed before NIDDB registration
    mov dword [ebx+edi],0
    niddb_call 0x0b
    jmp .ok
.shutdown:
    ; Reuse the original NIDDB-only reset for this bounded companion.
    ; Original System_Exit additionally calls unavailable VDD instance-page
    ; marking cleanup. This addon registers no such VDD marks. See README.
    niddb_call 0x17
    jmp .ok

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
vm_offset: dd 0
mouse_segment: dw 0
instance_item:
    dd 0,0,0x4ac,1,0x200            ; V86 address (not CB_High_Linear), ALWAYS_Field

directory_instance: dd 0,0,0,67+2+2,0x200 ; packed NTDOS CDS, ALWAYS_Field

; Query NTDOS before VMM switches modes. Return V86 NetCDS in EDX.
%ifidn __OUTPUT_FORMAT__,obj
segment _RCODE public align=16 class=RCODE use16
..start:
%endif
bits 16
real_init:
    push es
    mov ah,0x52
    int 0x21
    mov bx,[es:bx+0x6a]            ; SYSINITVAR -> DOSWOWDATA
    movzx edx,word [es:bx+10]      ; lpCDSBuffer far pointer
    shl edx,4
    movzx eax,word [es:bx+8]
    add edx,eax
    pop es
    xor ax,ax
    xor bx,bx
    xor si,si
    ret
bits 32
