; Independent research RMD transport. Metadata derives from real NTDOS devmark
; records and current device headers, not guessed addresses or an empty chain.
; Win95 DDK July 1995 r_rmd.h / int2fapi.h, packed 16-bit far pointers.



r_old2f dd 0
r_status:
 r_calls dw 0
 r_count dw 0
 r_dos_segment dw 0
 r_himem_header dd 0
 r_install_next dd 0
 r_query_next times 8 dd 0
r_rss:
 r_rrs_rmd dw r_rmd,0
 r_rrs_next dd 0
r_rmd:
 db 7                       ; RMD_TYPE_IOSYS
 dd 0                       ; no further RMD type in this provider
 r_num_entries db 0
r_entries: times 32*20 db 0   ; fixed 20-byte entry with one 5-byte address packet
r_handler:
 cmp ax,0e797h
 jne .ordinary
 cmp bx,095abh
 jne .ordinary
 push cs
 pop es
 mov bx,r_status
 xor ax,ax
 iret
.ordinary:
 cmp ax,1690h
 jne .chain
 push eax
 push fs
 push si
 push di
 mov di,[cs:r_calls]
 cmp di,8
 jae .observed
 shl di,2
 lfs si,[cs:r_himem_header]
 mov eax,[fs:si]
 mov [cs:r_query_next+di],eax
.observed:
 pop di
 pop si
 pop fs
 pop eax
 inc word [cs:r_calls]
 mov [cs:r_rrs_next],bx
 mov [cs:r_rrs_next+2],es
 push cs
 pop es
 mov bx,r_rss
 push bp
 mov bp,sp
 and word [ss:bp+6],0fffeh
 pop bp
 iret
.chain:
 jmp far [cs:r_old2f]
; Collect actual loaded character drivers from NTDOS devmarks. No fake header.
collect_rmd:
 mov byte [r_num_entries],0
 mov word [r_count],0
 mov dword [r_himem_header],0
 mov ax,5200h
 int 21h
 mov [r_dos_segment],es
 add bx,22h
 mov bp,64
.next:
 test bx,bx
 jnz .advance
 mov ax,es
 test ax,ax
 jz .fail
 dec ax
 mov fs,ax
 cmp byte [fs:0],'D'
 jne .advance
 mov ax,es
 cmp word [fs:1],ax
 jne .advance
 cmp word [fs:3],0
 je .advance
 cmp dword [fs:8],'HIME'
 jne .not_himem
 cmp byte [fs:12],'M'
 jne .not_himem
 mov [r_himem_header],bx
 mov [r_himem_header+2],es
.not_himem:
 cmp byte [r_num_entries],32
 jae .fail
 test word [es:bx+4],8000h
 jz .fail
 mov ax,[r_count]
 mov dx,20
 mul dx
 add ax,r_entries
 mov di,ax
 push es
 push cs
 pop es
 mov si,8
 mov cx,8
 fs rep movsb
 mov byte [es:di],'S'
 mov byte [es:di+1],'Y'
 mov byte [es:di+2],'S'
 add di,3
 mov word [es:di],1
 mov byte [es:di+2],0
 mov byte [es:di+3],1
 mov byte [es:di+4],1
 mov word [es:di+5],bx
 pop es
 mov ax,es
 mov [di+7],ax
 inc word [r_count]
 inc byte [r_num_entries]
.advance:
 mov eax,[es:bx]
 cmp ax,0ffffh
 je .complete
 mov bx,ax
 shr eax,16
 mov es,ax
 dec bp
 jnz .next
.fail:
 mov byte [rmd_error],1
 ret
.complete:
 cmp word [r_count],0
 je .fail
 cmp word [r_himem_header+2],0
 je .fail
 lfs si,[r_himem_header]
 mov eax,[fs:si]
 mov [r_install_next],eax
 mov byte [rmd_ready],1
 mov byte [rmd_error],0
 ret
