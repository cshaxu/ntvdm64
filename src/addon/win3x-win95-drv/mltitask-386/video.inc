; Nested calls work entirely in the owning VM. INT10 preserves VxD registers.
video_size:
    mov word [ebp+client_eax],0f00h
    call int10
    movzx eax,byte [ebp+client_eax]
    and eax,7fh
    movzx ecx,byte [ebp+client_eax+1]
    movzx edx,byte [ebp+client_ebx+1]
    cmp eax,7
    je .text
    cmp eax,4
    cmc
.text:
    ret

video_rows:
    mov word [ebp+client_eax],1130h
    mov word [ebp+client_ebx],0
    call int10
    movzx ecx,word [ebp+client_ecx]
    movzx eax,byte [ebp+client_edx]
    inc eax
    ret

command_screen:
    mov esi,.capture
    jmp nested
.capture:
    call video_size
    jc video_unsupported
    test ecx,ecx
    jz video_unsupported
    sub esp,screen_header
    mov edi,esp
    mov [edi],ecx
    mov [edi+20],eax
    mov [edi+24],edx
    mov word [ebp+client_eax],0300h
    call int10
    movzx eax,byte [ebp+client_edx]
    mov [edi+8],eax
    movzx eax,byte [ebp+client_edx+1]
    mov [edi+12],eax
    movzx eax,word [ebp+client_ecx]
    mov [edi+16],eax
    mov eax,[vm_offset]
    mov eax,[ebx+eax+vm_codepage]
    mov [edi+28],eax
    call video_rows
    mov [edi+4],eax
    mov [edi+32],ecx
    imul eax,[edi]
    lea eax,[screen_header+eax*2]
    push ebx
    push dword 0
    push eax
    vmm_call 4fh
    pop edx
    pop ecx
    pop ebx
    test eax,eax
    jz .failed
    mov ecx,[vm_offset]
    mov [ebx+ecx+vm_io_buffer],eax
    mov edi,eax
    mov esi,esp
    mov ecx,screen_header/4
    cld
    rep movsd
    add esp,screen_header
    mov esi,edx
    mov edi,eax
    mov edx,eax
    lea eax,[edi+screen_header]
    mov byte [ebp+client_ebx],0
    call video_cells
    test eax,eax
    jnz command_buffer_free
    ret
.failed:
    add esp,screen_header
    mov eax,8
    ret
video_unsupported:
    mov eax,50
    ret
video_invalid:
    mov eax,13
    ret

; Reject unsupported styles and malformed data before touching the guest.
command_screen_apply:
    mov edi,edx
    mov eax,[edi]
    mov ecx,[edi+4]
    cmp eax,255
    ja video_invalid
    cmp ecx,256
    ja video_invalid
    cmp [edi+8],eax
    jae video_invalid
    cmp [edi+12],ecx
    jae video_invalid
    cmp dword [edi+24],7
    ja video_invalid
    imul ecx,eax
    lea edx,[ecx*2+screen_header]
    sub esi,edx
    jb video_invalid
    jz .plain
    cmp esi,1056+16420
    jb video_invalid
    add edx,edi
    cmp dword [edx],31564d56h
    jne video_invalid
    cmp dword [edx+4],1
    jne video_invalid
    cmp dword [edx+1052],1
    jne video_unsupported
    cmp dword [edx+20],0
    jne video_invalid
    cmp [edx+8],eax
    jne video_unsupported
    mov ecx,[edi+4]
    cmp [edx+12],ecx
    jne video_unsupported
    lea ecx,[eax*2]
    cmp [edx+16],ecx
    je .stride
    add ecx,eax
    cmp [edx+16],ecx
    jne video_invalid
.stride:
    imul ecx,[edi+4]
    add ecx,16420
    cmp [edx+24],ecx
    jne video_invalid
    add ecx,1056
    cmp esi,ecx
    jne video_invalid
    lea ecx,[edx+1056]
    mov esi,[ecx]
    dec esi
    cmp esi,31
    ja video_invalid
    inc esi
    cmp [edi+32],esi
    jne video_unsupported
    cmp dword [ecx+4],1
    ja video_invalid
    cmp [ecx+8],eax
    jae video_unsupported
    mov esi,[edi+4]
    cmp [ecx+12],esi
    jae video_unsupported
    cmp dword [ecx+32],1
    ja video_invalid
    jb .shape
    cmp dword [ecx+28],0
    jne video_unsupported
.shape:
    mov esi,[ecx+16]
    cmp esi,31
    ja video_unsupported
    cmp dword [ecx+20],32
    ja video_invalid
    add esi,[ecx+20]
    cmp esi,32
    ja video_unsupported
    mov ecx,16
.colors:
    cmp byte [edx+27+ecx*4],0
    jne video_invalid
    loop .colors
    ; VIDEO is authoritative even when the transaction also wrote cells.
    lea ecx,[eax*2]
    cmp [edx+16],ecx
    je .ready
    mov ecx,eax
    imul ecx,[edi+4]
    lea esi,[edx+1056+16420]
    mov eax,edi
    lea edi,[edi+screen_header]
    cld
.styles:
    cmp byte [esi+2],0
    jne video_unsupported
    movsw
    inc esi
    loop .styles
    mov edi,eax
    jmp .ready
.plain:
    xor edx,edx
.ready:
    mov esi,.paint
    jmp nested
.paint:
    mov esi,edx
    mov edx,2
    call invoke_mouse
    call .apply
    mov edx,1
    jmp invoke_mouse
.apply:
    call video_size
    jc video_unsupported
    cmp eax,[edi+20]
    jne video_unsupported
    cmp ecx,[edi]
    jne video_unsupported
    call video_rows
    cmp eax,[edi+4]
    je .height
    imul eax,ecx
    inc eax
    mov ecx,[edi+32]
    mov dx,1112h
    cmp ecx,8
    je .resize
    dec dx
    cmp ecx,14
    je .resize
    mov dx,1114h
    cmp ecx,16
    jne video_unsupported
.resize:
    mov [ebp+client_eax],dx
    xor edx,edx
    div ecx
    cmp eax,[edi+4]
    jne video_unsupported
    mov word [ebp+client_ebx],0
    call int10
    call video_rows
    cmp eax,[edi+4]
    jne video_unsupported
.height:
    cmp ecx,[edi+32]
    jne video_unsupported
    test esi,esi
    jz .plain_cells
    call video_style
    test eax,eax
    jnz .done
.plain_cells:
    call packed_cells
    mov byte [ebp+client_ebx],1
    call video_cells
    test eax,eax
    jnz .done
    mov al,[edi+8]
    mov ah,[edi+12]
    mov [ebp+client_edx],ax
    mov al,[edi+24]
    mov [ebp+client_ebx+1],al
    mov word [ebp+client_eax],0200h
    call int10
    mov ax,[edi+16]
    mov [ebp+client_ecx],ax
    mov word [ebp+client_eax],0100h
    call int10
    xor eax,eax
.done:
    ret

; Only styled triples require repacking. Read two-byte VIDEO cells in place.
packed_cells:
    lea eax,[edi+screen_header]
    test esi,esi
    jz .done
    mov ecx,[edi]
    add ecx,ecx
    cmp [esi+16],ecx
    jne .done
    lea eax,[esi+1056+16420]
.done:
    ret

; Install the indicated 16-bit routine after the 8 KiB instanced buffer.
video_stage:
    pushad
    mov eax,[directory_buffer]
    shr eax,4
    mov [ebp+56],ax
    mov word [ebp+8],0
    mov eax,3808h
    vmm_call 1ch
    mov [esp+28],eax
    cmp eax,-1
    je .out
    lea edi,[eax+8192]
    mov esi,[esp+4]
    mov ecx,[esp+24]
    cld
    rep movsb
.out:
    popad
    ret

video_run:
    pushad
    mov ecx,[directory_buffer]
    shr ecx,4
    mov [ebp+60],cx
    mov [ebp+client_edx],cx
    mov edx,8192
    vmm_call 48h
    vmm_call 85h
    popad
    ret

; EAX points at packed cells. Client BL selects capture (0) or write (1).
video_cells:
    pushad
    mov edx,[edi]
    imul edx,[edi+4]
    add edx,edx
    cmp edx,8000h
    ja .too_big
    mov esi,text_cells_v86
    mov ecx,text_cells_end-text_cells_v86
    call video_stage
    cmp eax,-1
    je .bad_map
    mov esi,eax
    mov eax,[edi+24]
    mov [ebp+8],ax
    mov edi,[esp+28]
    xor eax,eax
.chunk:
    mov ecx,edx
    sub ecx,eax
    cmp ecx,8192
    jbe .count
    mov ecx,8192
.count:
    mov [ebp+client_eax],dx
    mov [ebp+client_esi],ax
    add eax,ecx
    shr ecx,1
    mov [ebp+client_ecx],cx
    cmp byte [ebp+client_ebx],0
    je .read
    push esi
    xchg esi,edi
    cld
    rep movsw
    mov edi,esi
    pop esi
    call video_run
    jmp .status
.read:
    call video_run
    cmp word [ebp+client_eax],0
    jne .result
    push esi
    cld
    rep movsw
    pop esi
.status:
    cmp word [ebp+client_eax],0
    jne .result
    cmp eax,edx
    jb .chunk
.result:
    movzx eax,word [ebp+client_eax]
    jmp .out
.too_big:
    mov eax,50
    jmp .out
.bad_map:
    mov eax,487
.out:
    mov [esp+28],eax
    popad
    ret

; ESI is the style trailer, EDI the writable screen packet.
video_style:
    mov eax,[esi+1060]
    shl eax,2
    mov [ebp+client_ebx],ax
    mov word [ebp+client_eax],1103h
    call int10
    push esi
    mov esi,font_v86
    mov ecx,font_v86_end-font_v86
    call video_stage
    pop esi
    cmp eax,-1
    je .bad_map
    xor edx,edx
.bank:
    push esi
    push edi
    mov edi,eax
    lea esi,[esi+1092+edx]
    mov ecx,2048
    cld
    rep movsd
    pop edi
    pop esi
    mov cx,[esi+1056]
    mov [ebp+8],cx
    lea ecx,[edx*2]
    mov [ebp],cx
    call video_run
    add edx,8192
    cmp edx,16384
    jb .bank
    call video_rows
    cmp ecx,[esi+1056]
    jne video_invalid
    cmp eax,[edi+4]
    jne video_invalid
    mov word [ebp+client_ebx],0
    mov word [ebp+client_eax],1003h
    call int10
    xor ecx,ecx
.dac:
    mov al,cl
    mov ah,cl
    mov [ebp+client_ebx],ax
    mov word [ebp+client_eax],1000h
    call int10
    mov eax,[esi+28+ecx*4]
    shr eax,2
    and eax,3f3f3fh
    mov [ebp+client_ecx],ax
    shr eax,16
    mov [ebp+client_edx+1],al
    mov [ebp+client_ebx],cx
    mov word [ebp+client_eax],1010h
    call int10
    inc ecx
    cmp ecx,16
    jb .dac
    mov eax,[esi+1064]
    mov [edi+8],eax
    mov eax,[esi+1068]
    mov [edi+12],eax
    mov ax,2000h
    cmp dword [esi+1088],0
    je .cursor
    cmp dword [esi+1076],0
    je .cursor
    mov al,[esi+1076]
    mov ah,[esi+1072]
    add al,ah
    dec al
.cursor:
    mov [edi+16],ax
    xor eax,eax
    ret
.bad_map:
    mov eax,487
    ret

bits 16
text_cells_v86:
    pushf
    push ds
    push es
    push word 40h
    pop ds
    movzx di,byte [62h]
    cmp di,bp
    jne .reject
    mov di,[4eh]
    add ax,di
    jc .reject
    cmp ax,8000h
    ja .reject
    add si,di
    mov ax,0b000h
    cmp byte [49h],7
    je .video
    cmp byte [49h],3
    ja .reject
    mov ax,0b800h
.video:
    xor di,di
    test bl,bl
    jz .copy
    xchg ax,dx
    xchg di,si
.copy:
    mov ds,ax
    mov es,dx
    cld
    rep movsw
    xor ax,ax
    jmp .leave
.reject:
    mov ax,50
.leave:
    pop es
    pop ds
    popf
    retf
text_cells_end:

; DS:0 carries 256 32-byte slots. Write only BP rows of each glyph.
font_v86:
    pushf
    cli
    pusha
    push es
    cld
    mov dx,3c4h
    mov si,8192+.pairs-font_v86
    mov cx,2
.save:
    in al,dx
    push ax
.index:
    cs lodsw
    mov bx,ax
    out dx,al
    inc dx
    in al,dx
    dec dx
    mov ah,al
    mov al,bl
    push ax
    mov ax,bx
    out dx,ax
    loop .index
    cmp dx,3ceh
    je .write
    mov dx,3ceh
    mov cx,6
    jmp .save
.write:
    push word 0a000h
    pop es
    xor si,si
    mov bx,32
    sub bx,bp
    mov dx,256
.glyph:
    mov cx,bp
    rep movsb
    add si,bx
    add di,bx
    dec dx
    jnz .glyph
    mov dx,3ceh
    mov cx,6
.restore:
    pop ax
    out dx,ax
    loop .restore
    pop ax
    out dx,al
    cmp dx,3c4h
    je .leave
    mov dx,3c4h
    mov cx,2
    jmp .restore
.leave:
    pop es
    popa
    popf
    retf
.pairs:
    dw 0402h,0704h
    dw 1,3,0204h,5,0406h,0ff08h
font_v86_end:
bits 32
