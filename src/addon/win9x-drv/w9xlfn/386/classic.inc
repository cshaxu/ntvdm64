; Inspect decoded components, not DBCS trail bytes. Ordinary DOS spellings,
; including . and .. and wildcard masks, retain the original interrupt frame.
needs_lfn:
 cld
 cmp word [esi+2],':'
 jne .part
 add esi,4
.part:
 mov ecx,8
 xor edx,edx
.next:
 lodsw
 test ax,ax
 jz .short
 cmp ax,'\'
 je .part
 cmp ax,'/'
 je .part
 cmp ax,'.'
 jne .name
 test edx,edx
 jnz .long
 cmp ecx,8
 jne .extension
 cmp word [esi],'.'
 jne .leading
 add esi,2
.leading:
 cmp word [esi],0
 je .short
 cmp word [esi],'\'
 je .next
 cmp word [esi],'/'
 je .next
 jmp .long
.extension:
 inc edx
 mov ecx,3
 jmp .next
.name:
 ; DOS counts bytes. A non-ASCII character can occupy two bytes in
 ; the task code page. Prefer the Unicode provider when in doubt.
 cmp ax,80h
 jb .ascii
 dec ecx
.ascii:
 cmp ax,' '
 je .long
 cmp ax,'+'
 je .long
 cmp ax,','
 je .long
 cmp ax,';'
 je .long
 cmp ax,'='
 je .long
 cmp ax,'['
 je .long
 cmp ax,']'
 je .long
 dec ecx
 jns .next
.long:
 stc
 ret
.short:
 clc
 ret

; Query the actual DOS drive and cwd, including drive-relative names.
path_cwd:
 mov edi,[path_buffer]
 mov word [edi+1570],0
 cmp dword [edi+1048],005c005ch
 je .unc
 ; An absolute name never depends on a valid cwd on that drive.
 cmp word [edi+1050],':'
 jne .query
 cmp word [edi+1052],'\'
 je .absolute
 cmp word [edi+1052],'/'
 jne .query
.absolute:
 mov ax,[edi+1048]
 and ax,0ffdfh
 sub ax,'A'-1
 mov [edi+1034],ax
 mov word [edi+1568],0
 mov word [edi+1572],0
 jmp .unc
.query:
 mov word [edi+1028],11
 call dispatch_request
 test eax,eax
 jz .selected
 movzx eax,word [ebp+1ch]
 stc
 ret
.unc:
 clc
 ret
.selected:
 mov edi,[path_buffer]
 mov ax,[edi+1044]
 mov [edi+1034],ax
 ; DEM leaves only the drive root in an overflowing short CDS.
 cmp byte [edi+1572],0
 jne .decode
 movzx ecx,ax
 vmm_call 1
 mov edx,[cwd_offset]
 bt [ebx+edx],ecx
 setc byte [edi+1570]
.decode:
 lea esi,[edi+1572]
decode_dos_path:
 mov edi,[path_buffer]
 add edi,260
 mov ecx,260
 cld
.copy:
 lodsb
 stosb
 test al,al
 jz .copied
 loop .copy
 mov eax,206
 stc
 ret
.copied:
 mov dword [path_index],1
 mov dword [force_oem],1
 call encode_path
 mov dword [force_oem],0
 ret

; The 4K transfer page leaves room above the wire request for two saved
; UTF-16 names. Resolve both rename operands before changing either object.
; Modern requests also need qualified guest paths. Preserve subfunctions,
; access flags and registers across nested cwd resolution.
prepare_modern:
 mov edi,[path_buffer]
 push dword [ebp+1ch]
 push dword [ebp+18h]
 push dword [edi+1030]
 push dword [edi+1034]
 call prepare_classic
 mov edi,[path_buffer]
 pop dword [edi+1034]
 pop dword [edi+1030]
 pop dword [ebp+18h]
 pop dword [ebp+1ch]
 ret

prepare_classic:
 mov edi,[path_buffer]
 cmp dword [operation],5
 jne .first
 lea esi,[edi+1568]
 add edi,2240
 mov ecx,131
 cld
 rep movsd
.first:
 call classic_resolve
 jc .return
 cmp dword [operation],18
 je .return
 cmp dword [operation],5
 jne .single
 mov edi,[path_buffer]
 lea esi,[edi+1572]
 mov ax,[edi+1568]
 mov [edi+2780],ax
 add edi,2784
 mov ecx,130
 cld
 rep movsd
 mov edi,[path_buffer]
 lea esi,[edi+2244]
 mov ax,[edi+2240]
 mov [edi+1040],ax
 add edi,1048
 mov ecx,130
 rep movsd
 call classic_resolve
 jc .return
 mov edi,[path_buffer]
 lea esi,[edi+2784]
 mov ax,[edi+2780]
 jmp .restore
.single:
 mov edi,[path_buffer]
 lea esi,[edi+1572]
 mov ax,[edi+1568]
.restore:
 mov [edi+1040],ax
 add edi,1048
 mov ecx,130
 cld
 rep movsd
 mov edi,[path_buffer]
 mov eax,[operation]
 mov [edi+1028],ax
 mov word [edi+1570],0
 cmp dword [classic_ax],0
 je .ok
 mov ax,[classic_cx]
 mov [ebp+18h],ax
 mov eax,[classic_ax]
 cmp ah,43h
 jne .delete
 movzx eax,al
 mov [edi+1030],ax
 jmp .ok
.delete:
 cmp ah,41h
 jne .open
 mov word [edi+1034],0
 mov esi,edi
 add esi,1048
.wild:
 lodsw
 cmp ax,'*'
 je .expand
 cmp ax,'?'
 je .expand
 test ax,ax
 jnz .wild
 jmp .ok
.expand:
 mov word [edi+1034],1
 mov word [edi+1032],0
 jmp .ok
.open:
 cmp dword [operation],1
 jne .ok
 cmp ah,6ch
 jne .simple
 mov ax,[ebp+10h]
 mov [edi+1030],ax
 mov ax,[ebp+14h]
 mov [edi+1034],ax
 jmp .ok
.simple:
 cmp ah,3dh
 jne .create
 movzx eax,al
 mov [edi+1030],ax
 mov word [edi+1032],0
 mov word [edi+1034],1
 jmp .ok
.create:
 mov word [edi+1030],2
 mov word [edi+1034],10h
 cmp ah,5bh
 je .ok
 mov word [edi+1034],12h
.ok:
 clc
.return:
 ret

classic_resolve:
 call path_cwd
 jc .return
 mov edi,[path_buffer]
 cmp dword [operation],13
 je .short
 cmp dword [operation],16
 jne .regular
.short:
 ; DOS receives an existing OEM short path, preserving the drive.
 mov word [edi+1028],7
 mov ax,8001h
 jmp .invoke
.regular:
 mov word [edi+1028],18
 xor eax,eax
 cmp dword [operation],18
 jne .invoke
 mov al,[classic_ax+1]
.invoke:
 mov [edi+1030],ax
 call dispatch_request
 test eax,eax
 jz .return
 movzx eax,word [ebp+1ch]
 stc
.return:
 ret

; Keep the original protected-mode provider for FindFirst (including DTA
; ownership) and CreateTempFile. Reserve a local string on the nested
; Win16 stack. The original DS:DX is never rewritten for a read-only call.
classic_dos:
 pushad
 sub esp,120
 mov edi,esp
 vmm_call 8dh
 vmm_call 83h
 mov edi,[path_buffer]
 xor ecx,ecx
.length:
 inc ecx
 cmp byte [edi+ecx-1],0
 jne .length
 mov [esp+108],ecx
 cmp byte [classic_ax+1],5ah
 jne .reserve
 add ecx,9
.reserve:
 inc ecx
 and ecx,-2
 movzx eax,word [ebp+30h]
 sub eax,ecx
 jc .invalid
 cmp eax,128
 jb .invalid
 mov [ebp+30h],ax
 mov [ebp+14h],ax
 mov [client_offset],eax
 mov ax,[ebp+34h]
 mov [client_selector],ax
 mov [ebp+3ch],ax
 mov [client_extent],ecx
 mov dword [client_write],1
 call map_client_path
 jc .invalid
 cmp ecx,[client_extent]
 jne .invalid
 mov edi,[path_buffer]
 call copy_path
 jc .invalid
 mov ax,[classic_ax]
 mov [ebp+1ch],ax
 mov ax,[classic_cx]
 mov [ebp+18h],ax
 movzx ecx,word [old21cs]
 mov edx,[old21ip]
 vmm_call 4ch
 vmm_call 85h
 mov ax,[ebp+1ch]
 mov [esp+112],ax
 mov eax,[ebp+2ch]
 and eax,1
 mov [esp+116],eax
 jnz .restore
 cmp byte [classic_ax+1],5ah
 jne .restore
 mov dword [client_write],0
 call map_client_path
 jc .invalid
 mov edi,[path_buffer]
 call copy_path
 jc .invalid
 jmp .restore
.invalid:
 mov word [esp+112],87
 mov dword [esp+116],1
.restore:
 vmm_call 86h
 mov esi,esp
 vmm_call 8eh
 movzx eax,word [esp+112]
 mov [ebp+1ch],ax
 cmp dword [esp+116],0
 jne .error
 cmp byte [classic_ax+1],5ah
 jne .ok
 mov edi,[path_buffer]
 mov esi,[esp+108]
 lea esi,[edi+esi-1]
 add edi,3328
.end:
 cmp byte [edi],0
 je .suffix
 inc edi
 jmp .end
.suffix:
 mov ecx,10
 cld
.append:
 lodsb
 stosb
 test al,al
 jz .appended
 loop .append
 jmp .bad_output
.appended:
 mov ax,[ebp+3ch]
 mov [client_selector],ax
 mov eax,[ebp+14h]
 mov [client_offset],eax
 mov dword [client_write],1
 mov dword [client_extent],260
 call map_client_path
 jc .bad_output
 mov edi,[path_buffer]
 add edi,3328
 call copy_path
 jc .error
.ok:
 and dword [ebp+2ch],~1
 clc
 jmp .return
.bad_output:
 mov eax,87
.error:
 mov [esp+120+28],eax
 stc
.return:
 lea esp,[esp+120]
 popad
 ret
