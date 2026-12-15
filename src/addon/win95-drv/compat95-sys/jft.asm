; Resident JFT storage owned by COMPAT95; original SFT references are unchanged.
; BX=PSP, CX=requested length. AX=0/ DOS error; CF indicates failure.
; Embedded PSP tables, verified DOS blocks and this manager's tables.
bits 16
jft_resize:
 pushf
 cli
 pushad
 push ds
 push es
 push fs
 push cs
 pop ds
 cmp byte [jft_busy],0
 jne .busy
 mov byte [jft_busy],1
 mov es,bx
 cmp cx,0ffffh
 je .invalid
 cmp cx,20
 jae .normalized
 mov cx,20
.normalized:
 mov dx,[es:32h]
 call jft_identify
 jc .foreign
 cmp cx,dx
 je .success
 ja .grow
 ; Only an arena table can shrink. Reject any live entry in its tail.
 mov si,[jft_old_block]
 lea di,[si+16]
 add di,cx
 sub dx,cx
 xchg cx,dx
 push es
 push cs
 pop es
 mov al,0ffh
 cld
 repe scasb
 pop es
 mov cx,dx
 jne .tail_live
 cmp cx,20
 je .embedded
.resize_in_place:
 mov [si+8],cx
 mov [es:32h],cx
 jmp .success
.tail_live:
 mov ax,4
 jmp .finish
.embedded:
 push si
 add si,16
 mov di,18h
 rep movsb
 pop si
 mov word [es:34h],18h
 mov ax,es
 mov [es:36h],ax
 mov word [es:32h],20
 call jft_free_block
 jmp .success
.grow:
 ; Reuse capacity retained by a previous shrink before allocating.
 mov si,[jft_old_block]
 test si,si
 jz .allocate
 mov ax,[si]
 sub ax,16
 cmp ax,cx
 jb .allocate
 push cx
 push es
 push cs
 pop es
 lea di,[si+16]
 add di,dx
 sub cx,dx
 mov al,0ffh
 cld
 rep stosb
 pop es
 pop cx
 jmp .resize_in_place
.allocate:
 call jft_allocate
 jc .finish
 ; BP holds the replacement header across the register-saving DOS call.
 mov bp,di
 ; Copy the live entries and initialize only the new tail.
 push cx
 push ds
 push es
 mov dx,[es:32h]
 lds si,[es:34h]
 push cs
 pop es
 add di,16
 mov cx,dx
 cld
 rep movsb
 mov cx,[cs:bp+8]
 sub cx,dx
 mov al,0ffh
 rep stosb
 pop es
 pop ds
 pop cx
 mov ax,[jft_old_dos]
 test ax,ax
 jz .publish
 ; No PSP change until the old DOS block was successfully released.
 call jft_release_dos
 jnc .publish
 push ax
 mov si,bp
 call jft_free_block
 pop ax
 jmp .finish
.publish:
 add bp,16
 mov [es:34h],bp
 mov ax,cs
 mov [es:36h],ax
 mov [es:32h],cx
 mov si,[jft_old_block]
 test si,si
 jz .success
 call jft_free_block
.success:
 xor ax,ax
 jmp .finish
.invalid:
 mov ax,1
 jmp .finish
.foreign:
 mov ax,8
.finish:
 mov byte [jft_busy],0
 jmp .return
.busy:
 mov ax,5
.return:
 pop fs
 pop es
 pop ds
 mov bp,sp
 mov [ss:bp+28],ax
 popad
 popf
 ; Return CF set exactly when AX contains a nonzero DOS error.
 cmp ax,1
 cmc
 ret

; BX=ES=PSP, CX=requested, DX=current. CF rejects unrecognized tables.
; Only a verified arena block or DOS segment may be retired.
jft_identify:
 mov word [jft_old_block],0
 mov word [jft_old_dos],0
 cmp dx,20
 jb .foreign
 mov ax,[es:36h]
 mov si,[es:34h]
 cmp ax,bx
 jne .owned
 cmp si,18h
 jne .foreign
 cmp dx,20
 jne .foreign
 clc
 ret
.owned:
 push cs
 pop di
 cmp ax,di
 jne jft_check_dos
 ; jft_find_block accepts only exact arena block starts.
 sub si,16
 jc .foreign
 call jft_find_block
 jc .foreign
 cmp [si+2],bx
 jne .foreign
 cmp [si+8],dx
 jne .foreign
 mov [jft_old_block],si
 clc
 ret
.foreign:
 stc
 ret

jft_check_dos:
 ; Original AH67 allocates a paragraph-aligned, PSP-owned MCB block.
 ; Unknown layouts retain their existing provider; never free by offset alone.
 test si,si
 jnz .foreign
 test ax,ax
 jz .foreign
 cmp cx,dx
 jbe .foreign
 mov di,ax
 dec ax
 mov fs,ax
 cmp byte [fs:0],'M'
 je .dos_signature
 cmp byte [fs:0],'Z'
 jne .foreign
.dos_signature:
 cmp [fs:1],bx
 jne .foreign
 mov ax,dx
 add ax,15
 jc .foreign
 shr ax,4
 cmp [fs:3],ax
 jb .foreign
 mov ax,di
 add ax,[fs:3]
 jc .foreign
 mov [jft_old_dos],di
 clc
 ret
.foreign:
 stc
 ret

; SI must be an actual block start, not merely a pointer inside the arena.
jft_find_block:
 push di
 mov di,jft_pool
.next:
 cmp di,si
 je .found
 ja .bad
 add di,[cs:di]
 cmp di,jft_pool_end
 jb .next
.bad:
 pop di
 stc
 ret
.found:
 pop di
 clc
 ret

; CX length, BX owner. DI block on success; AX error on failure.
jft_allocate:
 mov ax,cx
 add ax,31
 jc .full
 and ax,0fff0h
 cmp ax,JFT_POOL_BYTES
 ja .full
 mov di,jft_pool
.scan:
 cmp word [di+2],0
 jne .next
 cmp [di],ax
 jae .found
.next:
 add di,[di]
 cmp di,jft_pool_end
 jb .scan
.full:
 mov ax,8
 stc
 ret
.found:
 cmp dword [jft_generation],0ffffffffh
 je .full
 mov dx,[di]
 sub dx,ax
 cmp dx,32
 jb .whole
 mov si,di
 add si,ax
 mov [si],dx
 mov word [si+2],0
 mov [di],ax
.whole:
 mov [di+2],bx
 inc dword [jft_generation]
 mov eax,[jft_generation]
 mov [di+4],eax
 mov [di+8],cx
 xor ax,ax
 clc
 ret

; No DOS deallocation: these bytes belong to the resident driver.
jft_free_block:
 mov word [cs:si+2],0
 mov di,jft_pool
.coalesce:
 mov si,di
 add si,[cs:di]
 cmp si,jft_pool_end
 jae .done
 cmp word [cs:di+2],0
 jne .advance
 cmp word [cs:si+2],0
 jne .advance
 mov ax,[cs:si]
 add [cs:di],ax
 jmp .coalesce
.advance:
 mov di,si
 jmp .coalesce
.done:
 ret

; Retire only an already-terminated owner's captured token.
; BX=PSP, SI=data offset, EDX=generation. No PSP is read or written here.
jft_retire:
 pushf
 cli
 pushad
 push ds
 push es
 push cs
 pop ds
 mov ax,5
 cmp byte [jft_busy],0
 jne .return
 mov byte [jft_busy],1
 mov ax,6
 cmp si,jft_pool+16
 jb .finish
 cmp si,jft_pool_end
 jae .finish
 sub si,16
 call jft_find_block
 jc .finish
 cmp [si+2],bx
 jne .finish
 cmp [si+4],edx
 jne .finish
 mov cx,[si+8]
 lea di,[si+16]
.empty:
 cmp byte [di],0ffh
 jne .finish
 inc di
 loop .empty
 call jft_free_block
 xor ax,ax
.finish:
 mov byte [jft_busy],0
.return:
 pop es
 pop ds
 mov bp,sp
 mov [ss:bp+28],ax
 popad
 popf
 test ax,ax
 jz .ok
 stc
 ret
.ok:
 clc
 ret

JFT_POOL_BYTES equ 4096
; All mutable state must be instanced together while Windows manages VMs.
align 16
jft_instance_start:
jft_generation dd 0
jft_busy db 0
jft_active db 0
align 2
jft_old_dos dw 0
jft_old_block dw 0
align 16
jft_pool:
 dw JFT_POOL_BYTES,0
 dd 0
 dw 0
 times 6 db 0
 times JFT_POOL_BYTES-16 db 0
jft_pool_end:
jft_instance_end:

; SYS/VxD private version1 callback. Lifecycle entry is interrupt-style.
; AX0 query current token; AX1 retire BX/CX/EDX; AX2 enable; AX3 disable.
; AX4 resize the current PSP table to CX. CF/AX return DOS status.
jft_release_dos:
 pushad
 push ds
 push es
 push fs
 mov es,ax
 mov ax,4900h
 pushf
 call far [cs:a_old_21]
 pop fs
 pop es
 pop ds
 mov bp,sp
 mov [ss:bp+28],ax
 popad
 ret

jft_multiplex:
 pushf
 cmp ax,1606h
 jne .chain
 test dl,1                     ; A 286 DOS extender exit is not Windows exit.
 jnz .chain
 mov byte [cs:jft_active],0     ; Resident tables remain valid for surviving DOS.
.chain:
 popf
 jmp lfn_query

jft_control:
 cmp ax,0
 je .query
 cmp ax,1
 je .retire
 cmp ax,2
 je .enable
 cmp ax,3
 je .disable
 cmp ax,4
 je .resize
 mov ax,1
 stc
 jmp .result
.query:
 call jft_current_token
 jmp .result
.retire:
 push si
 mov si,cx
 call jft_retire
 pop si
 jmp .result
.enable:
 mov byte [cs:jft_active],1
 xor ax,ax
 jmp .result
.disable:
 mov byte [cs:jft_active],0
 xor ax,ax
 jmp .result
.resize:
 push cx
 mov ax,5100h
 pushf
 call far [cs:a_old_21]
 pop cx
 call jft_resize
.result:
 push bp
 mov bp,sp
 jc .carry
 and word [ss:bp+6],0fffeh
 jmp .done
.carry:
 or word [ss:bp+6],1
.done:
 pop bp
 iret

; Return BX PSP, CX data offset, EDX generation, AX0/6. Does not change tables.
jft_current_token:
 push si
 push di
 push es
 mov ax,5100h
 pushf
 call far [cs:a_old_21]
 mov es,bx
 mov ax,cs
 cmp [es:36h],ax
 jne .foreign
 mov si,[es:34h]
 cmp si,jft_pool+16
 jb .foreign
 cmp si,jft_pool_end
 jae .foreign
 mov cx,si
 sub si,16
 call jft_find_block
 jc .foreign
 cmp [cs:si+2],bx
 jne .foreign
 mov ax,[es:32h]
 cmp [cs:si+8],ax
 jne .foreign
 mov edx,[cs:si+4]
 xor ax,ax
 jmp .done
.foreign:
 mov ax,6
 stc
.done:
 pop es
 pop di
 pop si
 ret

dos_lists_offset dw 0

; AH=52h ES:BX + 4 points to the live NTDOS SFT chain. Let the guest
; page in each block before VDDAllocateDosHandle translates its addresses.
; A JFT byte names an SFT entry, with FFh reserved for an unused slot.
sft_prepare_open:
 push es
 push di
 push bx
 push cx
 mov es,[cs:d_dos_segment]
 mov di,[cs:dos_lists_offset]
 les di,[es:di+4]
 mov cx,255
.table:
 cmp di,0fffah
 ja .invalid
 mov ax,[es:di+4]
 test ax,ax
 jz .invalid
 sub cx,ax
 jc .invalid
 imul bx,ax,33                 ; packed NTDOS DOSSFT entries
 add bx,5                      ; six-byte header, inclusive last byte
 add bx,di
 jc .invalid
 mov ax,di
.page:
 test byte [es:di],1
 add di,4096
 jc .tail
 cmp di,bx
 jb .page
.tail:
 test byte [es:bx],1
 mov di,ax
 cmp word [es:di],0ffffh
 je .ready
 les di,[es:di]
 jmp .table
.invalid:
 mov ax,4                      ; no usable system file slot
 stc
 jmp .done
.ready:
 xor ax,ax
.done:
 pop cx
 pop bx
 pop di
 pop es
 ret

jft_ensure_open:
 cmp byte [cs:jft_active],1
 je .enabled
 clc
 ret
.enabled:
 push cx
 push edx
 push si
 push es
 mov es,bx
 mov cx,[es:32h]
 mov dx,cx
 les si,[es:34h]
 mov ax,2
 test cx,cx
 jz .full
.scan:
 cmp byte [es:si],0ffh
 jne .next
 dec ax
 jz .ready
.next:
 inc si
 loop .scan
.full:
 mov cx,dx
 add cx,16
 jc .invalid
 cmp cx,0ffffh
 je .invalid
 ; Preserve original DOS allocation whenever it can satisfy an unowned table.
 ; Owned resident tables must never reach DOS's offset-zero/free assumption.
 push cx
 call jft_current_token
 pop cx
 jnc .resident
 push bx
 push cx
 mov bx,cx
 mov ax,6700h
 pushf
 call far [cs:a_old_21]
 pop cx
 pop bx
 jnc .done
 cmp ax,8
 jne .dos_error
.resident:
 call jft_resize
 jmp .done
.dos_error:
 stc
 jmp .done
.invalid:
 mov ax,8
 stc
 jmp .done
.ready:
 xor ax,ax
.done:
 pop es
 pop si
 pop edx
 pop cx
 ret

; Managed AH67 only. Everything else retains the original dispatch.
jft_int21:
 cmp ah,67h
 jne a_version
 push bp
 mov bp,sp
 pushad
 push ds
 push es
 call jft_current_token
 jc .chain
 mov cx,[ss:bp-16]
 call jft_resize
 mov [ss:bp-4],ax
 jc .error
 and word [ss:bp+6],0fffeh
 jmp .handled
.error:
 or word [ss:bp+6],1
.handled:
 pop es
 pop ds
 popad
 pop bp
 iret
.chain:
 pop es
 pop ds
 popad
 pop bp
 jmp a_version
