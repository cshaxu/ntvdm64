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
 mov [dos_lists_offset],bx
 ; Original SETVER registers its table at DOSDATA:005D (AH52's ES).
 ; Do not replace another driver's version table.
 cmp dword [es:5dh],0
 jne .duplicate
 call bootstrap_version
 mov ax,4310h
 int 2fh
 ; Extend the original XMS chain so DOS callers with a cached pointer
 ; and Windows callers discovering it later reach the same entry.
 cmp bx,0fffah
 ja .duplicate
 cmp dword [es:bx],909003ebh
 jne .duplicate
 cmp byte [es:bx+4],90h
 jne .duplicate
 add bx,5
 mov [a_xms_entry],bx
 mov [a_xms_entry+2],es
 mov [a_dos7_descriptor+4],cs
 mov byte [a_enable1612],1
 pushf
 cli
 mov word [es:bx-4],a_xms
 mov [es:bx-2],cs
 mov byte [es:bx-5],0eah
 xor ax,ax
 mov es,ax
 call ios_commit
 push es
 mov es,[d_dos_segment]
 mov word [es:5dh],a_versions
 mov [es:5fh],cs
 pop es
 mov eax,[es:21h*4]
 mov [a_old_21],eax
 mov ax,jft_int21
%ifndef COMPAT95_NO_LOGO
 cmp byte [logo_enabled],0
 je .install21
 mov ax,logo_exec
.install21:
%endif
 mov [es:21h*4],ax
 mov [es:21h*4+2],cs
 mov eax,[es:13h*4]
 mov [d_old13],eax
 mov word [es:13h*4],d_int13
 mov [es:13h*4+2],cs
 mov eax,[es:15h*4]
 mov [a_old_15],eax
 mov word [es:15h*4],a_apm
 mov [es:15h*4+2],cs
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

; WININIT runs before Windows broadcasts 1605h. Use the installed VMM's
; Windows version, shared by the unpacked W3 and packed W4 headers.
; Missing or unrecognized images leave the existing 7.10 defaults intact.
bootstrap_version:
 pushad
 push es
 push cs
 pop es
 cld
 mov si,root_path
 mov di,vmm_buffer
 mov cx,[root_length]
 sub cx,12                     ; omit \SYSTEM.DAT and NUL
 cmp cx,128-vmm_suffix_size
 ja .done
 rep movsb
 mov si,vmm_suffix
 mov cx,vmm_suffix_size
 rep movsb
 mov dx,vmm_buffer
 mov ax,3d00h
 int 21h
 jc .done
 mov bx,ax
 mov cx,64
 call .read
 jc .close
 cmp word [vmm_buffer],'MZ'
 jne .close
 mov edx,[vmm_buffer+3ch]
 cmp edx,64
 jb .close
 mov cx,[vmm_buffer+3eh]
 mov ax,4200h
 int 21h
 jc .close
 mov cx,4
 call .read
 jc .close
 mov ax,[vmm_buffer]
 cmp ax,'W3'
 je .version
 cmp ax,'W4'
 jne .close
.version:
 mov di,[vmm_buffer+2]
 cmp di,0400h
 jb .close
 cmp di,045ah
 ja .close
 call a_dos_version
 mov [a_win_version],ax
 mov [a_vmm_version],ax
 mov [a_wininit_version],ax
.close:
 mov ah,3eh
 int 21h
.done:
 pop es
 popad
 ret
.read:
 mov dx,vmm_buffer
 mov ah,3fh
 int 21h
 jc .return
 cmp ax,cx                      ; CF for short read
.return:
 ret
vmm_suffix db '\SYSTEM\VMM32.VXD',0
vmm_suffix_size equ $-vmm_suffix
vmm_buffer times 128 db 0

; Both options have four-letter keys. Search independently so the first
; occurrence wins and a missing or malformed logo never invalidates ROOT.
; EDX=folded key, DS:SI=value on match, ZF=1 absent, CF=1 scan exhausted.
find_option:
 les bx,[cs:request]
 lds si,[es:bx+18]
 mov cx,255
.scan:
 lodsb
 test al,al
 jz .end
 cmp al,13
 je .end
 cmp al,'/'
 jne .next
 cmp cx,6
 jb .bad
 mov eax,[si]
 or eax,20202020h
 cmp eax,edx
 jne .next
 cmp byte [si+4],'='
 jne .next
 add si,5
 push cs
 pop es
 or cx,cx
 ret
.next:
 loop .scan
.bad:
 stc
.end:
 ret

root_suffix db '\SYSTEM.DAT',0
; Invalid /ROOT fails before any vectors change; absent option keeps default.
root_parse_options:
 pushad
 push ds
 push es
 mov edx,'root'
 call find_option
 jc .bad
 jz .ok
 mov di,root_path
 mov cx,110
.copy:
 lodsb
 cmp al,13
 je .end
 test al,al
 jz .end
 cmp al,' '
 je .end
 cmp al,9
 je .end
 cmp al,21h
 jb .bad
 cmp al,7fh
 jae .bad
 cmp al,'"'
 je .bad
 stosb
 loop .copy
 jmp .bad
.end:
 cmp di,root_path+3
 jbe .bad
 cmp byte [es:root_path+1],':'
 jne .bad
 cmp byte [es:root_path+2],'\'
 jne .bad
 cmp byte [es:di-1],'\'
 jne .suffix
 dec di
.suffix:
 push cs
 pop ds
 mov si,root_suffix
 mov cx,12
 rep movsb
 sub di,root_path
 mov [es:root_length],di
 jmp .ok
.bad:
 pop es
 pop ds
 popad
 stc
 ret
.ok:
 pop es
 pop ds
 popad
 clc
 ret

%ifndef COMPAT95_NO_LOGO
logo_parse_options:
 ; DOS INIT request +18 holds the complete CONFIG device command line.
 ; Only a bounded /LOGO=<DOS-path> token opts into the extra vector hook.
 pushad
 push ds
 push es
 mov edx,'logo'
 call find_option
 jbe .done
 mov di,logo_path
 mov cx,127
.copy:
 lodsb
 cmp al,13
 je .end
 cmp al,0
 je .end
 cmp al,' '
 je .end
 cmp al,9
 je .end
 stosb
 loop .copy
 jmp .done                   ; reject truncated path
.end:
 cmp di,logo_path
 je .done
 mov byte [es:di],0
 mov byte [cs:logo_enabled],1
 jmp .done
.done:
 pop es
 pop ds
 popad
 ret
%endif
