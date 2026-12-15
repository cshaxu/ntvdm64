 ; Map the caller's CS width and DS extent from VMM-owned descriptors.
map_client_path:
 push dword 0
 push ebx
 movzx eax,word [ebp+28h]
 push eax
 vmm_call 7bh              ; _GetDescriptor(selector, VM, flags).
 add esp,12
 mov ecx,edx
 and ecx,9800h             ; Present application code descriptor.
 cmp ecx,9800h
 jne .invalid
 mov esi,[client_offset]
 test edx,00400000h
 jnz .wide
 movzx esi,si
 mov [client_offset],esi     ; Nested 71A7 must reuse the checked DI, not stale EDI high bits.
.wide:
 push dword 0
 push ebx
 movzx eax,word [client_selector]
 push eax
 vmm_call 7bh
 add esp,12
 mov ecx,edx
 and ecx,9000h             ; Present application segment.
 cmp ecx,9000h
 jne .invalid
 test edx,0800h
 jz .readable
 test edx,0200h            ; Code segments must be readable.
 jz .invalid
.readable:
 cmp dword [client_write],0
 je .access_ready
 mov ecx,edx
 and ecx,0a00h
 cmp ecx,0200h              ; Writable data, never code.
 jne .invalid
.access_ready:
 mov edi,edx
 shr edi,13
 and edi,3
 movzx ecx,word [ebp+28h]
 and ecx,3
 cmp edi,ecx
 jb .invalid
 movzx ecx,word [client_selector]
 and ecx,3
 cmp edi,ecx
 jb .invalid
 mov ecx,eax
 and ecx,0ffffh
 mov edi,edx
 and edi,000f0000h
 or ecx,edi
 test edx,00800000h
 jz .limit_ready
 shl ecx,12
 or ecx,0fffh
.limit_ready:
 mov edi,edx
 and edi,0c00h
 cmp edi,0400h             ; Expand-down data has an inverted lower bound.
 jne .expand_up
 cmp esi,ecx
 jbe .invalid
 mov ecx,0ffffh
 test edx,00400000h
 jz .expand_up
 mov ecx,-1
.expand_up:
 cmp esi,ecx
 ja .invalid
 sub ecx,esi
 mov edi,[client_extent]
 dec edi
 cmp ecx,edi
 jb .short_extent
 mov ecx,edi
.short_extent:
 inc ecx
 ; Descriptor bounds are logical; VMM owns the VM-specific linear mapping.
 ; In particular, low DOS memory may be exposed through the VM high alias.
 push ecx
 movzx eax,word [client_selector]
 push dword 0
 push eax
 push ebx
 vmm_call 6eh              ; _SelectorMapFlat(VM, selector, flags).
 add esp,12
 pop ecx
 cmp eax,-1
 je .invalid
 add esi,eax
 jc .invalid
 clc
 ret
.invalid:
 stc
 ret

 ; Preserve the caller charset; IFSMGR owns guest code-page tables.
; Scratch: byte string at +0, fixed VDD request at +1024, UTF16 at +1048.
attribute_output:
 mov edi,[path_buffer]
 cmp word [edi+1030],2
 jne .time
 mov ax,[edi+2138]           ; High word of compressed size, low word is AX.
 mov [ebp+14h],ax
 ret
.time:
 cmp word [edi+1030],4
 jb .done
 test word [edi+1030],1
 jnz .done
 mov ax,[edi+2136]           ; Original DOS date/time/hundredths result.
 mov [ebp],ax
 mov ax,[edi+2138]
 mov [ebp+18h],ax
 mov ax,[edi+2140]
 mov [ebp+4],ax
 ret
.done:
 ret

prepare_request:
 mov edi,[path_buffer]
 add edi,1024
 push edi
 xor eax,eax
 mov ecx,289
 cld
 rep stosd
 pop edi
 mov word [edi],1156
 mov word [edi+2],2
 mov eax,[operation]
 mov [edi+4],ax
 mov ax,[ebp+10h]
 cmp dword [operation],7
 jne .not_path_mode
 mov ax,[ebp+18h]
 and ax,8003h
.not_path_mode:
 cmp dword [operation],4
 jne .mode
 movzx ax,al                  ; 7143 subfunction is BL, not the full BX.
.mode:
 cmp dword [operation],14
 jne .mode_ready
 movzx eax,byte [ebp+14h]     ; 7147 drive comes from DL, zero means current.
.mode_ready:
 cmp dword [operation],15
 jne .not_short_mode
 movzx eax,byte [ebp+15h]
.not_short_mode:
 cmp dword [operation],16
 jne .save_mode
 movzx eax,byte [ebp+11h]
.save_mode:
 mov [edi+6],ax
 mov ax,[ebp+18h]
 mov [edi+8],ax
 movzx eax,ax
 mov [volume_capacity],eax
 mov ax,[ebp+4]
 cmp dword [operation],12
 je .action
 mov ax,[ebp+14h]
 cmp dword [operation],8
 jb .action
 mov ax,1                    ; Original DEM DOS-date representation.
.action:
 cmp dword [operation],16
 jne .save_action
 movzx eax,byte [ebp+10h]
.save_action:
 mov [edi+10],ax
 cmp dword [operation],4
 jne .prepared
 cmp word [edi+6],3
 jb .prepared
 mov ax,[ebp]
 mov [edi+1112],ax           ; DOS date from DI.
 mov ax,[ebp+18h]
 mov [edi+1114],ax           ; DOS time from CX.
 cmp word [edi+6],7
 jne .prepared
 mov ax,[ebp+4]
 mov [edi+1116],ax           ; Creation time hundredths only.
.prepared:
 ret

encode_path:
 cmp dword [operation],15
 jne .thread_input_charset
 movzx eax,byte [ebp+14h]
 and eax,0fh
 cmp eax,2
 jne .charset_ready
 mov esi,[path_buffer]
 lea edi,[esi+1048]
 xor ecx,ecx
.copy_unicode:
 lodsw
 stosw
 test ax,ax
 jz .unicode_copied
 inc ecx
 cmp ecx,260
 jb .copy_unicode
 jmp .lossy
.unicode_copied:
 mov edi,[path_buffer]
 mov [edi+1040],cx
 clc
 ret
.thread_input_charset:
 vmm_call 108h
 mov eax,[edi]
 shr eax,16
 and eax,3
 cmp dword [force_oem],0
 je .charset_ready
 mov eax,1
.charset_ready:
%ifdef LFNCMP95_TEST_GATE
 mov edi,[trace_current]
 mov [edi+364],eax
%endif
 cmp eax,1
 ja .unsupported
 mov esi,[path_buffer]
 mov edi,esi
 add edi,1048
 cmp dword [path_index],0
 je .first
 add esi,260
 add edi,524
.first:
 xor ecx,ecx
.length:
 cmp byte [esi+ecx],0
 je .convert
 inc ecx
 jmp .length
.convert:
 push eax
 push ecx
 push esi
 push edi
 int 20h
 dd 00400042h                ; BCSToUni(dst, src, inputBytes, charset).
 add esp,16
%ifdef LFNCMP95_TEST_GATE
 mov ecx,[trace_current]
 mov [ecx+368],eax
 mov [ecx+372],edx
%endif
 test edx,3
 jnz .lossy
 test eax,1
 jnz .lossy
 cmp eax,518
 ja .lossy
 shr eax,1
 mov edi,[path_buffer]
 cmp dword [path_index],0
 jne .second
 mov [edi+1040],ax
 mov word [edi+1048+eax*2],0
 clc
 ret
.second:
 mov [edi+1568],ax
 mov word [edi+1572+eax*2],0
 clc
 ret
.lossy:
 mov eax,123
 stc
 ret
.unsupported:
 mov eax,87
 stc
 ret

; The original protected-mode DOS service owns guest timezone rules.
; The entire 318-byte output was checked and copied before these three calls.
; Restore the original client frame (including search handle/flags) afterwards.
convert_find_times:
 cmp word [ebp+4],1          ; DOS format already came from the original DEM provider.
 je .ok
 pushad
 sub esp,116
 mov edi,esp
 vmm_call 8dh
 mov dword [esp+108],4       ; FILETIME offsets4,12,20 in find data.
 mov dword [esp+112],0
.next:
 mov esi,[path_buffer]
 add esi,[esp+108]
 mov eax,[esi]
 test eax,eax
 jz .advance
 mov [ebp+18h],ax            ; CX = DOS time.
 shr eax,16
 mov [ebp+14h],ax            ; DX = DOS date.
 mov eax,1
 mov [ebp+10h],ax            ; BL1, BH0: original DEM DOS enumeration has no hundredths.
 mov word [ebp+1ch],71a7h
 mov ax,[client_selector]
 mov [ebp+38h],ax
 mov eax,[client_offset]
 add eax,[esp+108]
 mov [ebp],eax               ; ES:DI = caller's checked FILETIME field.
 or dword [ebp+2ch],1
 pushad
 ; The direct vector has no enclosing Exec_PM_Int call. Give the guest
 ; its own protected-mode interrupt frame for the original 71A7 service.
 cmp dword [is_direct],0
 je .pm
 vmm_call 83h                 ; Begin_Nest_Exec
 movzx ecx,word [old21cs]
 mov edx,[old21ip]
 vmm_call 4ch                 ; Build_Int_Stack_Frame for the saved Win16 vector.
 vmm_call 85h                 ; Resume_Exec without re-entering direct21.
 vmm_call 86h                 ; End_Nest_Exec
 jmp .converted
.pm:
 mov eax,21h
 call [previous_pm]
.converted:
 popad
 test dword [ebp+2ch],1
 jz .advance
 movzx eax,word [ebp+1ch]
 mov [esp+112],eax
 jmp .restore
.advance:
 add dword [esp+108],8
 cmp dword [esp+108],28
 jb .next
.restore:
 mov esi,esp
 vmm_call 8eh
 mov eax,[esp+112]
 mov [esp+116+28],eax        ; Result through saved EAX.
 add esp,116
 popad
 test eax,eax
 jz .ok
 stc
 ret
.ok:
 clc
 ret

; Serialize only the DOS ABI's 318 bytes, never host structure padding.
format_find_data:
 vmm_call 108h
 mov eax,[edi]
 shr eax,16
 and eax,3
 cmp eax,1
 ja .bad
 mov [output_charset],eax
 mov dword [conversion_flags],0
 mov edi,[path_buffer]
 xor eax,eax
 mov ecx,80
 cld
 rep stosd
 mov edi,[path_buffer]
 lea esi,[edi+2136]          ; request.find_metadata.
 mov ecx,11
 rep movsd
 mov esi,[path_buffer]
 movzx ecx,word [esi+1040]
 shl ecx,1
 add esi,1048
 mov edi,[path_buffer]
 add edi,44
 mov edx,260
 call unicode_output
 jc .return
 and edx,1
 mov [conversion_flags],edx
 mov esi,[path_buffer]
 movzx ecx,word [esi+1568]
 shl ecx,1
 add esi,1572
 mov edi,[path_buffer]
 add edi,304
 mov edx,14
 call unicode_output
 jc .return
 and edx,1
 shl edx,1
 or [conversion_flags],edx
 clc
.return:
 ret
.bad:
 mov eax,87
 stc
 ret

; IFSMGR owns ANSI/OEM output, including its original 1995 code-page tables.
unicode_output:
 push edi
 push edx
 push dword [output_charset]
 push edx
 push ecx
 push esi
 push edi
 int 20h
 dd 00400040h             ; UniToBCS(dst, src, inputBytes, capacity, charset).
 add esp,20
 pop ecx
 pop edi
 cmp eax,ecx
 jae .large
 mov byte [edi+eax],0
 clc
 ret
.large:
 mov eax,206
 stc
 ret

; ESI linear source, EDI scratch destination, ECX descriptor-bounded maximum.
; Validate and lock only the page currently being read: a valid short string
; at the end of an allocation must not require another mapped page.
copy_path:
 push ebx
 push ebp
 push ecx
 mov ebx,ecx
.page:
 call readable_page
 jc .invalid
 mov eax,esi
 shr eax,12
 push dword 0
 push dword 1
 push eax
 vmm_call 67h              ; _PageCheckLinRange(page, 1, 0).
 add esp,12
 cmp eax,1
 jne .invalid
 mov eax,esi
 shr eax,12
 push dword 0
 push dword 1
 push eax
 vmm_call 63h              ; _LinPageLock(page, 1, 0).
 add esp,12
 test eax,eax
 jz .invalid
 mov ebp,esi
 shr ebp,12
 cld
.byte:
 cmp dword [client_write],0
 jne .output
 lodsb
 stosb
 jmp .copied
.output:
 mov al,[edi]
 mov [esi],al
 inc edi
 inc esi
.copied:
 cmp dword [client_binary],0
 jne .counted
 cmp dword [client_unicode],0
 je .byte_termination
 mov eax,[esp]
 sub eax,ebx                 ; Terminate only after a complete UTF16 code unit.
 test eax,1
 jz .counted
 cmp word [edi-2],0
 je .terminated
 jmp .counted
.byte_termination:
 test al,al
 jz .terminated
.counted:
 dec ebx
 jnz .remaining
 cmp dword [client_binary],0
 jne .terminated
 jmp .exhausted
.remaining:
 test esi,0fffh
 jnz .byte
 call .unlock
 test esi,esi
 jnz .page
 jmp .invalid
.terminated:
 call .unlock
 xor eax,eax
 clc
 jmp .return
.exhausted:
 call .unlock
 mov eax,206
 cmp dword [esp],260
 je .failure
.invalid:
 mov eax,87
.failure:
 stc
.return:
 lea esp,[esp+4]
 pop ebp
 pop ebx
 ret
.unlock:
 push dword 0
 push dword 1
 push ebp
 vmm_call 64h              ; _LinPageUnLock(page, 1, 0).
 add esp,12
 ret
; VMM PageQuery uses the current address context and MEMORY_BASIC_INFORMATION.
; Reservation and lockability alone do not grant caller read permission.
readable_page:
 sub esp,28
 mov eax,esp
 push dword 28
 push eax
 push esi
 vmm_call 134h             ; _PageQuery(address, info, sizeof(info)).
 add esp,12
 cmp eax,28
 jne .invalid
 cmp dword [esp+16],10000h ; No Win32 allocation metadata (e.g. DOS memory).
 je .mapped_page
 cmp dword [esp+16],1000h  ; MEM_COMMIT.
 jne .invalid
 mov eax,[esp+20]
 test eax,101h            ; PAGE_NOACCESS or PAGE_GUARD.
 jnz .invalid
 test eax,0eeh            ; Readable data/code protections.
 jz .invalid
 cmp dword [client_write],0
 je .permitted
 test eax,0cch             ; Writable or copy-on-write data/code.
 jz .invalid
.permitted:
 clc
 jmp .return
.mapped_page:
 ; A missing Win32 allocation record is not proof that a VMM page is absent.
 ; Accept only an existing user-readable mapping; do not fault in a free page.
 mov eax,esi
 shr eax,12
 mov edx,esp
 push dword 0
 push edx
 push dword 1
 push eax
 vmm_call 61h              ; _CopyPageTable(page, 1, entry, 0).
 add esp,16
 test eax,eax
 jz .invalid
 mov eax,[esp]
 cmp dword [client_write],0
 je .read_mapping
 test eax,2
 jz .invalid
.read_mapping:
 and eax,5                ; Present and user-accessible (x86 read permission).
 cmp eax,5
 jne .invalid
 clc
 jmp .return
.invalid:
 stc
.return:
 lea esp,[esp+28]
 ret
publish_error:
 ; Match the original VWIN32 failure contract: AX/CF alone are not
 ; sufficient because the caller subsequently queries INT21/5900.
 vmm_call VMM_GET_CURRENT_THREAD ; Get_Cur_Thread_Handle -> EDI.
 mov ax,[ebp+1ch]
 mov [edi+TCB_EXTERR],ax
 ret
