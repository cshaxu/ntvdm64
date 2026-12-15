%define IFS_LIST (0c0h + 26 * 88)
; Independent NTDOS/RMM query adapter. No writes to original executable code.
%ifdef W9XCORE
segment _LTEXT
rmm_control:
%else
bits 32
%ifdef RMM_TEST
org 0
%endif
%macro vmm_call 1
    int 20h
    dd 10000h + %1
%endmacro
segment _LTEXT public align=16 class=CODE use32
control:
%endif
    cmp eax,0
    jne ifs_finish
    pushad
    push dword 4
    push dword 2560
    vmm_call 0a8h
    add esp,8
    test eax,eax
    jz .fail
    cmp eax,0xf0000
    ja .fail
    mov [view],eax
    mov edi,eax
    xor eax,eax
    mov ecx,640
    cld
    rep stosd
    mov edi,[view]
    mov dword [edi],0x434d4d52 ; RMMC diagnostics
    mov dword [edi+4],1
    ; Paragraph-aligned AH=52 view at +40h, DDT at +20h, DPB at +80h.
    mov dword [edi+20h],-1
    mov word [edi+24h],0xffff
    mov byte [edi+80h],0xff
    mov dword [edi+99h],-1
    mov eax,edi
    shr eax,4
    mov [view_segment],ax
    mov word [edi+40h],80h
    mov [edi+42h],ax
    mov word [edi+56h],0c0h
    mov [edi+58h],ax
    mov byte [edi+61h],26
    mov word [edi+66h],80h
    mov [edi+68h],ax
    ; The segment-only +26h access must see the same DPB pointer.
    mov word [edi+26h],80h
    mov [edi+28h],ax
    mov eax,10084h
    mov esi,exec_int
    vmm_call 90h
    jc .fail
    mov [old_exec],esi
    call ifs_prepare
    popad
.ok:
    clc
    ret
.fail:
    popad
    stc
    ret

; Supply IFSMGR with the same no-block-device CDS as RMM. Its startup
; reads the list from IFS$HLP$, not through the RMM Exec_Int query.
; The DOS list and its native file-backed CDS remain owned by NTDOS.
ifs_prepare:
    movzx edx,word [703h]
    shl edx,4
    add edx,26h
    cmp edx,400h
    jb .done
    cmp edx,9ffc0h
    ja .done
    cmp byte [edx+21h],26
    jne .done
    mov eax,[edx+16h]
    call dos_linear
    cmp esi,400h
    jb .done
    cmp esi,9f800h
    ja .done
    cmp word [esi],3a41h
    jne .done
    cmp word [esi+71],3a42h
    jne .done
    jmp find_ifs
.done:
    ret

find_ifs:
    lea esi,[edx+22h]
    mov ecx,32
.next:
    mov eax,[esi]
    cmp ax,-1
    je .done
    call dos_linear
    cmp esi,400h
    jb .done
    cmp esi,9ffc0h
    ja .done
    cmp dword [esi+10],'IFS$'
    jne .skip
    cmp dword [esi+14],'HLP$'
    je ifs_publish
.skip:
    loop .next
.done:
    ret

dos_linear:
    movzx esi,ax
    shr eax,16
    shl eax,4
    add esi,eax
    ret

ifs_publish:
    lea ebx,[esi+30h]
    movzx eax,word [703h]
    shl eax,16
    mov ax,26h
    cmp [ebx],eax
    jne .done
    mov [ifs_saved],eax
    mov [ifs_slot],ebx
    mov esi,edx
    mov edi,[view]
    add edi,IFS_LIST
    mov ecx,16
    cld
    rep movsd
    mov edi,[view]
    mov eax,[edi+56h]
    mov [edi+IFS_LIST+16h],eax
    mov ax,IFS_LIST
    mov [ebx],eax
.done:
    ret

; DOSMGR scans during Init_Complete. Restore before the system VM runs.
ifs_finish:
    cmp eax,3
    jne .ok
    pushad
    xor ebx,ebx
    xchg ebx,[ifs_slot]
    test ebx,ebx
    jz .done
    movzx eax,word [view_segment]
    shl eax,16
    mov ax,IFS_LIST
    cmp [ebx],eax
    jne .done
    mov eax,[ifs_saved]
    mov [ebx],eax
.done:
    popad
.ok:
    clc
    ret

cds_query:
    cmp dword [ifs_slot],0
    je exec_int.chain
    pushad
    mov esi,[esp+32]
    mov eax,esi
    and eax,0fffh
    cmp eax,0fc0h
    ja .chain
    ; Consumers that construct private 88-byte pointer arrays.
    cmp dword [esi],385eb70fh
    jne .scan
    cmp dword [esi+7],104eb70fh
    jne .chain
    cmp dword [esi+34],1643b70fh
    jne .chain
    cmp dword [esi+38],1853b70fh
    jne .chain
    cmp dword [esi+52],58bah
    jne .chain
    mov edx,ebp
    jmp .reply
.scan:
    cmp dword [esi],387ab70fh
    jne .chain
    cmp dword [esi+7],1072b70fh
    jne .chain
    cmp dword [esi+37],0f164e8bh
    jne .chain
    cmp dword [esi+40],14c8a40fh
    jne .chain
    ; This caller retains EBP as a stack frame and uses EDX as client.
    cmp edx,[ebx+8]
    jne .chain
.reply:
    cmp byte [edx+29],52h
    jne .chain
    mov eax,[view]
    inc dword [eax+24]
    mov ax,[view_segment]
    mov [edx+56],ax
    mov word [edx+16],IFS_LIST
    popad
    ret
.chain:
    popad
    jmp [old_exec]

exec_int:
    cmp eax,2fh
    je .ddt
    cmp eax,21h
    jne .chain
    push eax
    mov eax,[esp+4]
    cmp eax,[list_return]
    pop eax
    jne cds_query
    cmp byte [ebp+29],52h
    jne .chain
    cmp ebx,[owner_vm]
    jne .chain
    mov dword [list_return],0
    push eax
    mov eax,[view]
    inc dword [eax+12]
    mov ax,[view_segment]
    mov [ebp+56],ax
    mov word [ebp+16],40h
    pop eax
    ret
.ddt:
    cmp word [ebp+28],0803h
    jne .chain
    pushad
    mov esi,[esp+32]
    mov eax,esi
    and eax,0fffh
    cmp eax,0fc0h
    ja .miss                       ; never inspect across a page boundary
    ; Read-only signature of the registered original RMM query sequence.
    ; Skip relocated global-address operands and VMM service call bytes.
    cmp dword [esi],3c4db70fh
    jne .miss
    cmp dword [esi+4],0f04e1c1h
    jne .miss
    cmp dword [esi+8],030045b7h
    jne .miss
    cmp dword [esi+12],044b03c8h
    jne .miss
    cmp word [esi+16],0d89h
    jne .miss
    cmp dword [esi+22],521d45c6h
    jne .miss
    cmp dword [esi+26],000021b8h
    jne .miss
    cmp byte [esi+30],0
    jne .miss
    cmp dword [esi+37],385db70fh
    jne .miss
    cmp dword [esi+41],0f04e3c1h
    jne .miss
    cmp dword [esi+45],89104db7h
    jne .miss
    lea eax,[esi+37]
    mov [list_return],eax
    mov [owner_vm],ebx
    mov edi,[view]
    inc dword [edi+8]
    mov [edi+16],esi
    mov ax,[view_segment]
    mov [ebp+60],ax
    mov word [ebp],20h
    mov word [ebp+28],0
    popad
    ret
.miss:
    popad
.chain:
    jmp [old_exec]

; Standard VxD API diagnostics (INT 2F/1684, BX=7FE1h).
%ifdef W9XCORE
rmm_diagnostic:
%else
diagnostic:
%endif
    push eax
    mov eax,[view]
    test eax,eax
    jz .done
    mov dword [ebp+28],0x434d4d52
    push edx
    mov edx,[eax+8]
    mov [ebp+16],edx
    mov edx,[eax+12]
    mov [ebp+24],edx
    mov edx,[eax+16]
    mov [ebp+20],edx
    pop edx
.done:
    pop eax
    ret

%ifdef W9XCORE
segment _LDATA
%else
segment _LDATA public align=16 class=DATA use32
global rmmcmp95_ddb
rmmcmp95_ddb:
    dd 0
    dw 300h,7fe1h
    db 0,1
    dw 0
    db 'RMMCMP95'
    dd 010000000h
    dd control,diagnostic,diagnostic,0,0,0,0,0
%endif
ifs_saved dd 0
ifs_slot dd 0
old_exec dd 0
view dd 0
list_return dd 0
owner_vm dd 0
view_segment dw 0
%ifdef RMM_TEST
    dd control,exec_int,view,list_return,owner_vm,old_exec
%endif
