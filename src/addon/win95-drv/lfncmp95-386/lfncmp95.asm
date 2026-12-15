; Independently authored guest bridge for Unicode file and namespace requests.
bits 32
; Win95 DDK TCB.extErr, corroborated by the installed VWIN32 read/write
; failure return. VMM owns this storage and its thread lifetime.
TCB_EXTERR equ 34h
CB_CLIENT_POINTER equ 8
VMM_CREATE_MUTEX equ 101h
VMM_DESTROY_MUTEX equ 102h
VMM_GET_MUTEX_OWNER equ 103h
VMM_GET_CURRENT_THREAD equ 108h
VMM_ENTER_MUTEX equ 12eh
VMM_LEAVE_MUTEX equ 12fh
%macro vmm_call 1
 int 20h
 dd 10000h + %1
%endmacro
segment _LTEXT public align=16 class=CODE use32
control:
 cmp eax,2                       ; Init_Complete: reserve callback only
 je allocate_direct
 cmp eax,3                       ; Sys_VM_Init: system VM, before Win16 starts
 je setup_direct
 cmp eax,1
 je initialize
 jmp skip_direct
allocate_direct:
 pushad
 mov esi,direct21
 xor edx,edx
 vmm_call 0ch                    ; Allocate_PM_Call_Back
 mov [callback21],eax
 popad
 clc
 ret
setup_direct:
 pushad
 cmp word [old21cs],0
 jne .done
 mov eax,21h
 vmm_call 44h                    ; Get_PM_Int_Vector
 test cx,cx
 jz .done
 mov [old21cs],cx
 mov [old21ip],edx
 mov ecx,[callback21]
 movzx edx,cx
 shr ecx,16
 jz .done
 mov eax,21h
 vmm_call 45h                    ; Set_PM_Int_Vector
.done:
 popad
 clc
 ret
direct21:
 test dword [ebx],180h           ; VMStat_PM_Use32 | VMStat_VxD_Exec
 jnz .forward
 cmp byte [ebp+1dh],71h
 jne .classic
 call select_lfn
 jnc .forward
 vmm_call 47h                    ; Simulate_Iret before updating client AX/CX/CF
 mov eax,21h
 clc
 pushfd
 pushad
 push dword 1                    ; Keep the entry kind local until the mutex is held.
 jmp exec_pm.acquire
.classic:
 cmp dword [ready],0
 je .forward
%ifdef LFNCMP95_TEST_GATE
 cmp dword [test_armed],0
 je .forward
%endif
 push eax
 movzx eax,byte [ebp+1dh]
 cmp byte [classic_operations+eax],0
 pop eax
 je .forward
 cmp byte [ebp+1dh],43h
 jne .extended
 cmp byte [ebp+1ch],1
 ja .forward
.extended:
 cmp byte [ebp+1dh],6ch
 jne .inspect
 cmp byte [ebp+1ch],0
 jne .forward
.inspect:
 pushfd
 pushad
 push dword 2                    ; Original interrupt frame still live.
 jmp exec_pm.acquire
.forward:
 push eax
 mov ax,[old21cs]
 mov [ebp+28h],ax
 mov eax,[old21ip]
 mov [ebp+24h],eax
 pop eax
 ret
skip_direct:
 cmp eax,23h
 je ioctl
 clc
 ret
initialize:
 pushad
 sub esp,108
 mov edi,esp
 vmm_call 8dh
 vmm_call 1                 ; Get_Cur_VM_Handle, never use a Win32 task as a VM.
 vmm_call 82h
 mov word [ebp+1ch],0e7a5h
 mov word [ebp+10h],4c46h
 mov word [ebp+18h],2
 mov eax,2fh
 vmm_call 84h
 cmp word [ebp+1ch],4c46h
 jne .restore
 cmp word [ebp+18h],2
 jne .restore
 mov ax,[ebp+10h]
 mov [dos_entry],ax
 mov ax,[ebp+14h]
 mov [dos_entry+2],ax
 mov word [ebp+1ch],0e7a5h
 mov word [ebp+10h],4c46h
 mov word [ebp+18h],3
 mov eax,2fh
 vmm_call 84h
 cmp word [ebp+1ch],4c46h
 jne .restore
 cmp word [ebp+18h],1
 jne .restore
 mov ax,[ebp+10h]
 mov [jft_entry],ax
 mov ax,[ebp+14h]
 mov [jft_entry+2],ax
 movzx eax,ax
 shl eax,4
 movzx edx,word [ebp+4]
 add eax,edx
 mov [jft_instance+8],eax
 movzx eax,word [ebp]
 mov [jft_instance+12],eax
.restore:
 vmm_call 86h
 mov esi,esp
 vmm_call 8eh
 add esp,108
 cmp word [dos_entry+2],0
 je .fail
 cmp word [jft_entry+2],0
 je .fail

 push dword 4
 push dword 4096
 vmm_call 0a8h
 add esp,8
 test eax,eax
 jz .fail
 cmp eax,0f0000h
 ja .fail
 mov [path_buffer],eax
 push dword 0
 push dword 0
 vmm_call VMM_CREATE_MUTEX
 add esp,8
 test eax,eax
 jz .fail
 mov [request_mutex],eax
 mov eax,10154h
 mov esi,exec_pm
 vmm_call 90h
 jc .unhooked
 mov [previous_pm],esi
 mov eax,10084h
 mov esi,jft_dos_exit
 vmm_call 90h
 jc .rollback_pm
 mov [jft_previous_int],esi
 ; VMM retains this descriptor until initialization completes.
 ; Register only after fallible hook installation; success stays resident.
 push dword 0
 push dword jft_instance
 vmm_call 0a6h
 add esp,8
 test eax,eax
 jz .rollback_int
 sub esp,16
 mov esi,esp
 mov dword [esi],0
 mov dword [esi+4],0
 mov eax,2
 call jft_call
 add esp,16
 mov dword [ready],1
 popad
 clc
 ret
.rollback_int:
 mov eax,10084h
 mov esi,jft_dos_exit
 vmm_call 11ch
 jc .keep_resident
.rollback_pm:
 mov eax,10154h
 mov esi,exec_pm
 vmm_call 11ch
 jc .keep_resident
 jmp .unhooked
.keep_resident:
 popad
 clc
 ret
.unhooked:
 push dword [request_mutex]
 vmm_call VMM_DESTROY_MUTEX
 add esp,4
.fail:
 popad
 stc
 ret
; One AL -> request mapping for both entry points and request capture.
; Zero retains the original provider (including DOS handle/time A6/A7).
lfn_operations:
%macro lfn_op 2
 times %1-($-lfn_operations) db 0
 db %2
%endmacro
 lfn_op 39h,2
 lfn_op 3ah,3
 lfn_op 3bh,13
 lfn_op 41h,12
 lfn_op 43h,4
 lfn_op 47h,14
 lfn_op 4eh,8
 lfn_op 4fh,9
 lfn_op 56h,5
 lfn_op 60h,7
 lfn_op 6ch,1
 lfn_op 0a0h,6
 lfn_op 0a1h,10
 lfn_op 0a8h,15
 lfn_op 0aah,16
 times 256-($-lfn_operations) db 0
; Classic Win16 AH -> provider. 18 prepares a short name for DOS itself.
classic_operations:
 times 39h db 0
 db 2,3,13,1,1                 ; mkdir, rmdir, chdir, create, open
 times 41h-($-classic_operations) db 0
 db 12,0,4                     ; delete, unused, attributes
 times 4eh-($-classic_operations) db 0
 db 18                         ; FindFirst (DOS owns the DTA and FindNext)
 times 56h-($-classic_operations) db 0
 db 5,0,0,0,18,1               ; rename, temp file, create new
 times 60h-($-classic_operations) db 0
 db 18                         ; truename
 times 6ch-($-classic_operations) db 0
 db 1                          ; extended open
 times 256-($-classic_operations) db 0
%unmacro lfn_op 2

; CF set only for requests owned by the LFN provider. Decide before
; consuming a direct Win16 interrupt frame or chaining Exec_PM_Int.
select_lfn:
%ifdef LFNCMP95_TEST_GATE
 cmp dword [test_armed],0
 je .pass
%endif
 cmp byte [ebp+1dh],71h
 jne .pass
 push eax
 movzx eax,byte [ebp+1ch]
 cmp byte [lfn_operations+eax],0
 pop eax
 je .pass
 cmp word [ebp+1ch],7160h
 jne .not_path_query
 cmp byte [ebp+18h],2
 ja .pass
 test byte [ebp+19h],7fh
 jnz .pass
 jmp .take
.not_path_query:
 cmp word [ebp+1ch],7143h
 jne .not_attributes
 cmp byte [ebp+10h],8         ; Unknown subfunctions retain the original provider.
 ja .pass
 jmp .take
.not_attributes:
 cmp word [ebp+1ch],714eh
 jne .search_next
 cmp word [ebp+4],1           ; FILETIME or original DOS-packed timestamps.
 ja .pass
 jmp .take
.search_next:
 cmp word [ebp+1ch],714fh
 jne .search_close
 cmp word [ebp+4],1
 ja .pass
 jmp .search_handle
.search_close:
 cmp word [ebp+1ch],71a1h
 jne .take
.search_handle:
 test word [ebp+10h],4000h      ; Original DEM search-handle namespace.
 jz .pass
.take:
 stc
 ret
.pass:
 clc
 ret

exec_pm:
 jmp short .body
 jmp [previous_pm]
.body:
%ifdef LFNCMP95_TEST_GATE
 cmp dword [test_armed],0
 je .chain
%endif
 cmp eax,21h
 jne .chain
 cmp byte [ebp+1dh],40h
 je write_source_pages
 cmp word [ebp+1ch],6900h
 je media_query
 cmp word [ebp+1ch],7303h
 je .selected
 call select_lfn
 jnc .chain
.selected:
 clc                         ; Selection CF is private. DOS status lives in Client_EFlags.
 pushfd
 pushad
 push dword 0
.acquire:
 call acquire_request
 pop eax
 jc .recursive
 mov [is_direct],eax
 mov dword [classic_ax],0
 mov dword [search_created],0
 mov dword [client_binary],0
 mov dword [client_unicode],0
 mov dword [force_oem],0
 inc dword [requests]
%ifdef LFNCMP95_TEST_GATE
 mov eax,[requests]
 dec eax
 and eax,15
 imul eax,384
 add eax,trace
 mov [trace_current],eax
 mov edi,eax
 mov esi,ebp
 mov ecx,20
 cld
 rep movsd
%endif
 vmm_call 1
%ifdef LFNCMP95_TEST_GATE
 mov eax,3c04h
 vmm_call 1ch
 mov edi,[trace_current]
 mov [edi+352],eax
 mov eax,[ebx+4]
 mov [edi+356],eax
%endif
 ; Capture inputs before any nested transition changes the client frame.
 mov esi,[ebp+14h]           ; Most first paths use DS:DX.
 cmp dword [is_direct],2
 jne .modern
 movzx eax,byte [ebp+1dh]
 movzx edx,byte [classic_operations+eax]
 mov [operation],edx
 cmp al,60h
 je .si_path
 cmp al,6ch
 je .si_path
 jmp .first_path
.modern:
 cmp word [ebp+1ch],7303h
 jne .lfn
 cmp word [ebp+18h],44
 jb .bad_pointer
 mov dword [operation],17
 jmp .first_path
.lfn:
 movzx eax,byte [ebp+1ch]
 movzx eax,byte [lfn_operations+eax]
 mov [operation],eax
 cmp eax,1                     ; Open, path conversion and short-name generation use DS:SI.
 je .si_path
 cmp eax,7
 je .si_path
 cmp eax,15
 jne .dx_path
.si_path:
 mov esi,[ebp+4]
 jmp .first_path
.dx_path:
 cmp eax,9                     ; Find next, close and getcwd have no input path.
 je .no_path
 cmp eax,10
 je .no_path
 cmp eax,14
 je .no_path
 cmp eax,16
 jne .first_path
 cmp byte [ebp+11h],0          ; Only SUBST create takes a path.
 je .first_path
.no_path:
 call prepare_request
 jmp .enter_dos
.first_path:
 mov [client_offset],esi
 mov ax,[ebp+3ch]
 mov [client_selector],ax
 mov dword [client_extent],260
 cmp dword [operation],15
 jne .input_extent_ready
 movzx eax,byte [ebp+14h]
 mov edx,eax
 and eax,0fh
 shr edx,4
 cmp eax,2
 ja .bad_pointer
 cmp edx,2
 ja .bad_pointer
 cmp byte [ebp+15h],1
 ja .bad_pointer
 cmp eax,2
 jne .input_extent_ready
 mov dword [client_unicode],1
 mov dword [client_extent],520
.input_extent_ready:
 mov dword [client_write],0
 mov dword [path_index],0
 ; Descriptor lookup must name the guest VM, not use the VxD's LDTR.
 call map_client_path
 jc .bad_pointer
%ifdef LFNCMP95_TEST_GATE
 mov edi,[trace_current]
 mov [edi+360],esi
%endif
 ; Page validation uses VMM address services; no nested mode transition.
 mov edi,[path_buffer]
 call copy_path
 jc .error
 jmp .invoke
.bad_pointer:
 mov eax,87
 jmp .error
.invoke:
%ifdef LFNCMP95_TEST_GATE
 mov edi,[trace_current]
 add edi,80
 mov esi,[path_buffer]
 mov ecx,65
 rep movsd
%endif
 call prepare_request
 call encode_path
 jc .error
 cmp dword [operation],5
 jne .captured
 mov ax,[ebp+38h]
 mov [client_selector],ax
 mov eax,[ebp]
 mov [client_offset],eax
 call map_client_path
 jc .bad_pointer
 mov edi,[path_buffer]
 add edi,260
 call copy_path
 jc .error
 mov dword [path_index],1
 call encode_path
 jc .error
.captured:
 cmp dword [is_direct],2
 jne .enter_dos
 mov esi,[path_buffer]
 add esi,1048
 call needs_lfn
 jc .classic
 cmp dword [operation],5
 jne .forward_classic
 mov esi,[path_buffer]
 add esi,1572
 call needs_lfn
 jnc .forward_classic
.classic:
 vmm_call 47h
 mov dword [is_direct],1
 movzx eax,word [ebp+1ch]
 mov [classic_ax],eax
 mov ax,[ebp+18h]
 mov [classic_cx],ax
 cmp byte [classic_ax+1],5ah
 jne .prepare
 ; DOS appends eight characters, an optional separator and a terminator.
 ; Check the caller's writable extent before creating a file or handle.
 mov edi,[path_buffer]
 xor eax,eax
 mov ecx,260
 cld
 repne scasb
 mov eax,269
 sub eax,ecx
 cmp byte [edi-2],'\'
 je .separated
 cmp byte [edi-2],'/'
 jne .temp_extent
.separated:
 dec eax
.temp_extent:
 cmp eax,260
 ja .bad_pointer
 mov [client_extent],eax
 mov dword [client_write],1
 call map_client_path
 jc .bad_pointer
 cmp ecx,[client_extent]
 jne .bad_pointer
 add esi,ecx
 jc .bad_pointer
 dec esi
 call readable_page
 jc .bad_pointer
 mov dword [client_write],0
 ; Keep the caller's original spelling when DOS appends its temp name.
 mov esi,[path_buffer]
 lea edi,[esi+3328]
 mov ecx,260
 cld
 rep movsb
.prepare:
 call prepare_classic
 jc .error
 cmp dword [operation],18
 je .path_output
 jmp .dispatch
.forward_classic:
 call release_request
 popad
 popfd
 jmp direct21.forward
.enter_dos:
 cmp dword [operation],7
 jne .dispatch
 call path_cwd
 jc .error
 mov edi,[path_buffer]
 mov word [edi+1028],7
.dispatch:
 call dispatch_request
 test eax,eax
 jnz .failed
 cmp dword [operation],16
 jne .not_subst_output
 cmp byte [ebp+11h],2
 je .path_output
 jmp .success
.not_subst_output:
 cmp dword [operation],4
 je .attribute_output
 cmp dword [operation],7
 je .path_output
 cmp dword [operation],14
 je .path_output
 cmp dword [operation],15
 je .path_output
 cmp dword [operation],8
 jne .not_first_search
 mov dword [search_created],1
.not_first_search:
 cmp dword [operation],8
 je .search_output
 cmp dword [operation],9
 je .search_output
 cmp dword [operation],17
 je .space_output
 cmp dword [operation],6
 jne .success
 ; Output selector and pages are independently checked for write access.
 mov ax,[ebp+38h]
 mov [client_selector],ax
 mov eax,[ebp]
 mov [client_offset],eax
 mov eax,[volume_capacity]
 cmp eax,32
 jbe .capacity
 mov eax,32
.capacity:
 test eax,eax
 jz .bad_pointer
 mov [client_extent],eax
 mov dword [client_write],1
 call map_client_path
 jc .bad_pointer
 mov edi,[path_buffer]
 add edi,2104                 ; request.filesystem at 1024+1080.
 call copy_path
 jc .error
 mov edi,[path_buffer]
 mov ax,[edi+2092]            ; flags, component and path lengths.
 mov [ebp+10h],ax
 mov ax,[edi+2096]
 mov [ebp+18h],ax
 mov ax,[edi+2100]
 mov [ebp+14h],ax
 jmp .success
.space_output:
 mov ax,[ebp+38h]
 mov [client_selector],ax
 mov eax,[ebp]
 mov [client_offset],eax
 mov dword [client_extent],44
 mov dword [client_write],1
 mov dword [client_binary],1
 call map_client_path
 jc .bad_pointer
 cmp ecx,44
 jne .bad_pointer
 mov edi,[path_buffer]
 add edi,2136                 ; request.space, shared with find_metadata.
 call copy_path
 jc .error
 mov word [ebp+1ch],0
 jmp .success
.attribute_output:
 call attribute_output
 jmp .success
.path_output:
 mov dword [output_extent],260
 mov dword [client_unicode],0
 cmp dword [operation],15
 jne .thread_charset
 mov dword [output_extent],13
 movzx eax,byte [ebp+14h]
 shr eax,4
 cmp eax,2
 jne .output_charset_ready
 mov esi,[path_buffer]
 movzx ecx,word [esi+1568]
 inc ecx
 lea eax,[ecx*2]
 mov [output_extent],eax
 mov edi,esi
 add esi,1572
 cld
 rep movsw
 mov dword [client_binary],1
 jmp .result_destination
.thread_charset:
 vmm_call 108h
 mov eax,[edi]
 shr eax,16
 and eax,3
.output_charset_ready:
 cmp eax,1
 ja .bad_pointer
 mov [output_charset],eax
 mov esi,[path_buffer]
 movzx ecx,word [esi+1568]
 shl ecx,1
 add esi,1572
 mov edi,[path_buffer]
 mov edx,260
 call unicode_output
 jc .error
 test edx,1
 jnz .bad_pointer
 cmp dword [operation],18
 jne .result_destination
 cmp byte [classic_ax+1],60h
 jne .classic_dos
 cmp eax,128
 jae .bad_pointer
 mov dword [output_extent],128
 jmp .result_destination
.classic_dos:
 call classic_dos
 jc .error
 jmp .success
.result_destination:
 mov ax,[ebp+38h]
 mov edx,[ebp]
 cmp dword [operation],16
 jne .not_subst_destination
 mov ax,[ebp+3ch]
 mov edx,[ebp+14h]            ; 71AA query writes DS:DX.
 jmp .path_destination
.not_subst_destination:
 cmp dword [operation],14
 jne .path_destination
 mov ax,[ebp+3ch]             ; 7147 writes DS:SI, unlike 7160 ES:DI.
 mov edx,[ebp+4]
.path_destination:
 mov [client_selector],ax
 mov [client_offset],edx
 mov eax,[output_extent]
 mov [client_extent],eax
 mov dword [client_write],1
 call map_client_path
 jc .bad_pointer
 mov edi,[path_buffer]
 call copy_path
 jc .error
 jmp .success
.search_output:
 call format_find_data
 jc .error
 mov ax,[ebp+38h]
 mov [client_selector],ax
 mov eax,[ebp]
 mov [client_offset],eax
 mov dword [client_extent],318
 mov dword [client_write],1
 mov dword [client_binary],1
 call map_client_path
 jc .bad_pointer
 cmp ecx,318
 jne .bad_pointer
 mov edi,[path_buffer]
 call copy_path
 jc .error
 call convert_find_times
 jc .error
 mov ax,[conversion_flags]
 mov [ebp+18h],ax
 mov dword [search_created],0
.success:
 inc dword [successes]
 jmp .done
.error:
 cmp dword [is_direct],2
 jne .cleanup
 ; Do not retry an unreadable or lossy name through DOS truncation.
 push eax
 vmm_call 47h
 pop eax
.cleanup:
 cmp dword [search_created],0
 je .publish
 push eax
 mov edi,[path_buffer]
 mov word [edi+1028],10
 mov ax,[edi+1044]
 mov [edi+1030],ax
 call dispatch_request
 pop eax
 mov dword [search_created],0
.publish:
 mov [ebp+1ch],ax
 mov [last_ax],ax
 or dword [ebp+2ch],1
 mov dword [last_cf],1
.failed:
 call publish_error
 inc dword [failures]
.done:
 cmp dword [classic_ax],0
 je .record
 cmp byte [classic_ax+1],6ch
 je .record
 cmp word [classic_ax],4300h
 je .record
 mov ax,[classic_cx]
 mov [ebp+18h],ax
.record:
%ifdef LFNCMP95_TEST_GATE
 mov edi,[trace_current]
 mov eax,[last_ax]
 mov [edi+344],eax
 mov eax,[last_cf]
 mov [edi+348],eax
%endif
 call release_request
 popad
 popfd
 ret
.recursive:
 cmp eax,2
 jne .report_recursive
 popad
 popfd
 jmp direct21.forward
.report_recursive:
 mov word [ebp+1ch],5
 or dword [ebp+2ch],1
 call publish_error
 popad
 popfd
 ret
.chain:
%ifdef LFNCMP95_TEST_GATE
 cmp dword [test_armed],0
 je .plain_chain
 cmp eax,21h
 jne .plain_chain
 pushfd
 pushad
 mov eax,[chain_count]
 inc dword [chain_count]
 and eax,127
 movzx edx,word [ebp+1ch]
 movzx ecx,word [ebp+18h]
 shl ecx,16
 or edx,ecx
 mov [chain_codes+eax*4],edx
 popad
 popfd
 cmp word [ebp+1ch],5900h
 jne .plain_chain
 call [previous_pm]
 pushfd
 pushad
 mov esi,ebp
 mov edi,error_frame
 mov ecx,20
 cld
 rep movsd
 popad
 popfd
 ret
.plain_chain:
%endif
 jmp [previous_pm]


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
 cmp dword [edi+1048],005c005ch
 je .unc
 mov word [edi+1028],11
 call dispatch_request
 test eax,eax
 jz .selected
 movzx eax,word [ebp+1ch]
 jmp .failed
.selected:
 mov edi,[path_buffer]
 mov ax,[edi+1044]
 mov [edi+1034],ax
 lea esi,[edi+1572]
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
.failed:
 stc
 ret
.copied:
 mov dword [path_index],1
 mov dword [force_oem],1
 call encode_path
 mov dword [force_oem],0
 ret
.unc:
 clc
 ret

; The 4K transfer page leaves room above the wire request for two saved
; UTF-16 names. Resolve both rename operands before changing either object.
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

; Fault in and lock the source before the original DOS converter reserves its
; transfer buffer. Otherwise a nested file page-in can find no free buffer.
; Lock ownership lives on this synchronous invocation stack, not in globals.
write_source_pages:
 push dword 0                 ; byte count, then page count
 push dword 0                 ; linear page
 pushfd
 pushad
 vmm_call 1
 push dword 0
 push ebx
 movzx eax,word [ebp+28h]
 push eax
 vmm_call 7bh
 add esp,12
 mov ecx,[ebp+18h]
 test edx,00400000h
 jnz .count_ready
 movzx ecx,cx
.count_ready:
 test ecx,ecx
 jz .empty
 push ecx
 call acquire_request
 pop ecx
 jc .recursive
 mov [esp+40],ecx
 mov [client_extent],ecx
 mov eax,[ebp+14h]
 mov [client_offset],eax
 mov ax,[ebp+3ch]
 mov [client_selector],ax
 mov dword [client_write],0
 call map_client_path
 jc .map_failed
 cmp ecx,[esp+40]
 jne .map_failed
 mov eax,esi
 add eax,ecx
 jc .map_failed
 dec eax
 shr eax,12
 shr esi,12
 sub eax,esi
 inc eax
 mov [esp+36],esi
 mov [esp+40],eax
 mov edi,eax
 shl esi,12
.validate:
 push edi
 call readable_page
 pop edi
 jc .map_failed
 add esi,4096
 dec edi
 jnz .validate
 push dword 0
 push dword [esp+44]
 push dword [esp+44]
 vmm_call 67h
 add esp,12
 cmp eax,[esp+40]
 jne .map_failed
 call release_request
 push dword 0
 push dword [esp+44]
 push dword [esp+44]
 vmm_call 63h
 add esp,12
 test eax,eax
 jz .lock_failed
 popad
 popfd
 call [previous_pm]
 pushfd
 pushad
 push dword 0
 push dword [esp+44]
 push dword [esp+44]
 vmm_call 64h
 add esp,12
 popad
 popfd
 lea esp,[esp+8]
 ret
.empty:
 popad
 popfd
 lea esp,[esp+8]
 jmp [previous_pm]
.map_failed:
 call release_request
 mov eax,87
 jmp .error
.lock_failed:
 mov eax,8
 jmp .error
.recursive:
 mov eax,5
.error:
 mov [ebp+1ch],ax
 or dword [ebp+2ch],1
 call publish_error
 popad
 popfd
 lea esp,[esp+8]
 ret
; Win32 DOS 6900 uses a selector and a full-width offset. NTDOS consumes
; a real-mode DS:DX. Reuse the serialized transfer area and DOS volume lookup.
media_query:
 pushfd
 pushad
 call acquire_request
 jc .recursive
 inc dword [requests]
 vmm_call 1
 mov ax,[ebp+3ch]
 mov [client_selector],ax
 mov eax,[ebp+14h]
 mov [client_offset],eax
 mov dword [client_extent],25
 mov dword [client_binary],1
 mov dword [client_write],0
 call map_client_path
 jc .invalid
 cmp ecx,25
 jne .invalid
 mov edi,[path_buffer]
 call copy_path
 jc .invalid
 mov edi,[path_buffer]
 cmp word [edi],0
 jne .invalid
 sub esp,116
 mov edi,esp
 vmm_call 8dh
 vmm_call 82h
 mov eax,[path_buffer]
 shr eax,4
 mov [ebp+3ch],ax
 mov dword [ebp+14h],0
 mov word [ebp+1ch],6900h
 mov eax,21h
 vmm_call 84h
 mov ax,[ebp+1ch]
 mov [esp+108],ax
 mov eax,[ebp+2ch]
 mov [esp+112],eax
 vmm_call 86h
 mov esi,esp
 vmm_call 8eh
 mov ax,[esp+108]
 mov [ebp+1ch],ax
 mov eax,[esp+112]
 and eax,1
 and dword [ebp+2ch],0fffffffeh
 or [ebp+2ch],eax
 add esp,116
 test eax,eax
 jnz .failed
 mov dword [client_write],1
 call map_client_path
 jc .invalid
 cmp ecx,25
 jne .invalid
 mov edi,[path_buffer]
 call copy_path
 jc .invalid
 inc dword [successes]
 jmp .done
.invalid:
 mov word [ebp+1ch],87
 or dword [ebp+2ch],1
.failed:
 call publish_error
 inc dword [failures]
.done:
 mov ax,[ebp+1ch]
 mov [last_ax],ax
 mov eax,[ebp+2ch]
 and eax,1
 mov [last_cf],eax
 call release_request
 popad
 popfd
 ret
.recursive:
 mov word [ebp+1ch],5
 or dword [ebp+2ch],1
 call publish_error
 popad
 popfd
 ret

; Only the owner can touch the DOS transfer buffer and conversion scratch.
; A Win95 thread may be rescheduled during nested DOS execution. Let VMM
; block a competing thread without running VM events on the waiting stack.
; VMM mutexes are recursive, but this transfer buffer is not.
acquire_request:
 push dword [request_mutex]
 vmm_call VMM_GET_MUTEX_OWNER
 add esp,4
 test eax,eax
 jz .enter
 inc dword [reentries]
 vmm_call VMM_GET_CURRENT_THREAD
 cmp eax,edi
 je .recursive
.enter:
 push dword 0
 push dword [request_mutex]
 vmm_call VMM_ENTER_MUTEX
 add esp,8
 mov dword [busy],1
 clc
 ret
.recursive:
 stc
 ret
release_request:
 mov dword [busy],0
 push dword [request_mutex]
 vmm_call VMM_LEAVE_MUTEX
 add esp,4
 ret

dispatch_request:
 sub esp,120
 mov edi,esp
 vmm_call 8dh
 vmm_call 82h
 mov eax,[path_buffer]
 shr eax,4
 mov [ebp+3ch],ax
 mov word [ebp+4],1024
 movzx ecx,word [dos_entry+2]
 movzx edx,word [dos_entry]
 vmm_call 4ch              ; Build_Int_Stack_Frame enters the registered SYS callback.
 vmm_call 85h
 mov ax,[ebp+1ch]
 mov [esp+108],ax
 mov ax,[ebp+18h]
 mov [esp+112],ax
 mov eax,[ebp+2ch]
 mov [esp+116],eax
 vmm_call 86h
 mov esi,esp
 vmm_call 8eh
 mov ax,[esp+108]
 mov [ebp+1ch],ax
 mov [last_ax],ax
 mov ax,[esp+112]
 mov [ebp+18h],ax
 mov eax,[esp+116]
 and eax,1
 and dword [ebp+2ch],0fffffffeh
 or [ebp+2ch],eax
 mov [last_cf],eax
 add esp,120
 ret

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
ioctl:
 mov eax,[esi+12]
 test eax,eax
 jz .ok
 cmp eax,-1
 je .ok
%ifdef LFNCMP95_TEST_GATE
 cmp eax,2
 jne .not_arm
 mov dword [test_armed],1
 jmp .ok
.not_arm:
 cmp eax,3
 jne .not_trace
 cmp dword [esi+28],6740
 jb .bad
 pushad
 mov edx,[esi+32]
 mov edi,[esi+24]
 mov esi,trace
 mov ecx,1685
 rep movsd
 mov dword [edx],6740
 popad
 jmp .ok
.not_trace:
 cmp eax,4
 jne .not_bounds
 cmp dword [esi+20],4
 jne .bad
 cmp dword [esi+28],4
 jb .bad
 pushad
 call acquire_request
 jc .bounds_recursive
 push esi
 mov eax,[esi+16]
 mov esi,[eax]
 mov edi,[path_buffer]
 mov ecx,260
 mov dword [client_write],0
 mov dword [client_binary],0
 call copy_path
 pop esi
 mov edi,[esi+24]
 mov [edi],eax
 mov edi,[esi+32]
 mov dword [edi],4
 call release_request
 popad
 jmp .ok
.bounds_recursive:
 popad
 jmp .bad
.not_bounds:
%endif
 cmp eax,1
 jne .bad
 cmp dword [esi+28],40
 jb .bad
 pushad
 mov edx,[esi+32]
 mov edi,[esi+24]
 mov esi,stats
 mov ecx,10
 cld
 rep movsd
 mov dword [edx],40
 popad
.ok:
 xor eax,eax
 clc
 ret
.bad:
 mov eax,87
 clc
 ret
; Internal bridge, EAX=operation, ESI=16-byte token/result on ring0 stack.
; The SYS callback owns PSP/table interpretation and all storage mutation.
jft_call:
 pushad
 sub esp,108
 mov edi,esp
 vmm_call 8dh
 vmm_call 1
 mov ebp,[ebx+CB_CLIENT_POINTER]  ; pushad preserves the service caller's EBP.
 vmm_call 82h
 mov esi,[esp+112]
 mov ax,[esp+136]
 mov [ebp+1ch],ax
 mov ax,[esi]
 mov [ebp+10h],ax
 mov ax,[esi+2]
 mov [ebp+18h],ax
 mov eax,[esi+4]
 mov [ebp+14h],eax
 movzx ecx,word [jft_entry+2]
 movzx edx,word [jft_entry]
 vmm_call 4ch
 vmm_call 85h
 mov esi,[esp+112]
 mov ax,[ebp+10h]
 mov [esi],ax
 mov ax,[ebp+18h]
 mov [esi+2],ax
 mov eax,[ebp+14h]
 mov [esi+4],eax
 movzx eax,word [ebp+1ch]
 mov [esi+8],eax
 mov eax,[ebp+2ch]
 mov [esi+12],eax
 vmm_call 86h
 mov esi,esp
 vmm_call 8eh
 add esp,108
 popad
 ret

jft_dos_exit:
 jmp short .body
 jmp [jft_previous_int]
.body:
 pushfd
 cmp eax,21h
 jne .chain
 ; Exec_Int callers may use EBP for their own stack. Read AH from the
 ; same VM client frame that Save_Client_State saves for nested calls.
 pushad
 vmm_call 1
 mov ebp,[ebx+CB_CLIENT_POINTER]
 cmp byte [ebp+1dh],4ch
 popad
 jne .chain
 popfd
 lea esp,[esp-20]
 pushfd
 pushad
 lea esi,[esp+36]
 vmm_call 1
 mov [esi+16],ebx
 mov dword [esi],0
 mov dword [esi+4],0
 xor eax,eax
 call jft_call
 popad
 popfd
 call [jft_previous_int]
 pushfd
 pushad
 lea esi,[esp+36]
 cmp dword [esi+8],0
 jne .done
 test byte [esi+12],1
 jnz .done
 vmm_call 1
 cmp ebx,[esi+16]
 jne .done
 mov eax,1
 call jft_call
.done:
 popad
 popfd
 lea esp,[esp+20]
 ret
.chain:
 popfd
 jmp [jft_previous_int]


segment _LDATA public align=16 class=DATA use32
global lfncmp95_ddb
lfncmp95_ddb:
 dd 0
 dw 300h,7fe4h
 db 0,1
 dw 0
 db 'LFNCMP95'
 dd 010000000h
 dd control,0,0,0,0,0,0,0
callback21 dd 0
old21cs dw 0
old21ip dd 0
previous_pm dd 0
path_buffer dd 0
stats:
 dd 314e464ch
ready dd 0
requests dd 0
successes dd 0
failures dd 0
reentries dd 0
busy dd 0
last_ax dd 0
last_cf dd 0
dos_entry dd 0
operation dd 0
is_direct dd 0
classic_ax dd 0
classic_cx dw 0
align 4
path_index dd 0
client_offset dd 0
client_extent dd 260
client_write dd 0
client_selector dw 0
align 4
volume_capacity dd 0
client_binary dd 0
client_unicode dd 0
output_extent dd 260
output_charset dd 0
conversion_flags dd 0
search_created dd 0
force_oem dd 0
request_mutex dd 0

%ifdef LFNCMP95_TEST_GATE
test_armed dd 0
trace_current dd 0
trace times 6144 db 0
chain_count dd 0
chain_codes times 128 dd 0
error_frame times 80 db 0
%endif

jft_entry dd 0
jft_previous_int dd 0
jft_instance dd 0,0,0,0,200h
