; Discardable initialization. Do not use process-only AH31/AH49 services.
init:
 mov word [es:bx+3],810ch
 mov word [es:bx+14],0
 mov [es:bx+16],cs
 cmp byte [initialized],0
 jne .ok
 call root_parse_options
 jc .duplicate
%ifndef COMPAT95_NO_LOGO
 call logo_parse_options
%endif
 ; Reject a second instance before changing any vectors.
 mov ax,0e798h
 mov bx,095abh
 int 2fh
 test ax,ax
 jz .duplicate
 call ios_prepare
 jc .duplicate
 mov ax,5200h
 int 21h
 mov [d_dos_segment],es
 ; Original SETVER registers its table at DOSDATA:005D (AH52's ES).
 ; Do not replace another driver's version table.
 cmp dword [es:5dh],0
 jne .duplicate
 mov ax,4310h
 int 2fh
 mov [a_xms_entry],bx
 mov [a_xms_entry+2],es
 mov [a_dos7_descriptor+4],cs
 mov byte [a_enable1612],1
 xor ax,ax
 mov es,ax
 pushf
 cli
 call ios_commit
 push es
 mov es,[d_dos_segment]
 mov word [es:5dh],a_versions
 mov [es:5fh],cs
 pop es
 mov eax,[es:21h*4]
 mov [a_old_21],eax
 mov word [es:21h*4],jft_int21
 mov [es:21h*4+2],cs
 mov eax,[es:13h*4]
 mov [d_old13],eax
 mov word [es:13h*4],d_int13
 mov [es:13h*4+2],cs
 mov eax,[es:19h*4]
 mov [d_old19],eax
 mov word [es:19h*4],d_int19
 mov [es:19h*4+2],cs
 mov eax,[es:25h*4]
 mov [d_old25],eax
 mov eax,[es:26h*4]
 mov [d_old26],eax
 mov word [es:25h*4],d_absolute
 mov [es:25h*4+2],cs
 mov word [es:26h*4],d_absolute
 mov [es:26h*4+2],cs
 mov eax,[es:2fh*4]
 mov [a_old_2f],eax
 mov word [r_old2f],a_handler
 mov [r_old2f+2],cs
 mov word [k_old2f],r_handler
 mov [k_old2f+2],cs
 mov eax,[es:16h*4]
 mov [k_old16],eax
 mov word [es:16h*4],k_int16
 mov [es:16h*4+2],cs
 mov word [es:2fh*4],root_dispatch
 mov [es:2fh*4+2],cs
 popf
 mov [r_rrs_rmd+2],cs
 mov byte [initialized],1
.ok:
 les bx,[request]
 mov word [es:bx+3],0100h
 mov word [es:bx+14],resident_end
 mov [es:bx+16],cs
 jmp interrupt_return
.duplicate:
 les bx,[request]
 jmp interrupt_return
